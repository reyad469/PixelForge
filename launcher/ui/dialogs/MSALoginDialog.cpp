// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Launcher - Minecraft Launcher
 *  Copyright (C) 2022 Sefa Eyeoglu <contact@scrumplex.net>
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <https://www.gnu.org/licenses/>.
 *
 * This file incorporates work covered by the following copyright and
 * permission notice:
 *
 *      Copyright 2013-2021 MultiMC Contributors
 *
 *      Licensed under the Apache License, Version 2.0 (the "License");
 *      you may not use this file except in compliance with the License.
 *      You may obtain a copy of the License at
 *
 *          http://www.apache.org/licenses/LICENSE-2.0
 *
 *      Unless required by applicable law or agreed to in writing, software
 *      distributed under the License is distributed on an "AS IS" BASIS,
 *      WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *      See the License for the specific language governing permissions and
 *      limitations under the License.
 */

#include "MSALoginDialog.h"
#include "Application.h"
#include "Handle.h"
#include "settings/SettingsObject.h"

#include "ui_MSALoginDialog.h"

#include "DesktopServices.h"
#include "minecraft/auth/AuthFlow.h"
#include "ui/pixelforge/StageRail.h"
#include "ui/pixelforge/Tokens.h"

#include <QApplication>
#include <QClipboard>
#include <QColor>
#include <QPainter>
#include <QPixmap>
#include <QSize>
#include <QUrl>
#include <QtWidgets/QPushButton>

#include <iterator>

#include "qrencode.h"

namespace {
// The sign-in stages shown on the rail, and the rail stage of each AuthFlow step (in the order AuthFlow runs them:
// Microsoft OAuth, Xbox user, XSTS, Minecraft Services login, entitlements, profile, skin).
constexpr int s_stageOfStep[] = { 0, 1, 1, 2, 3, 4, 4 };
int stageOfStep(int step)
{
    if (step < 0) {
        return 0;
    }
    constexpr int count = static_cast<int>(std::size(s_stageOfStep));
    return step < count ? s_stageOfStep[step] : s_stageOfStep[count - 1];
}

QString formatError(const QString& reason)
{
    QString formatted;
    for (const auto& line : reason.split('\n')) {
        if (!line.isEmpty()) {
            formatted += "<span style='color:" + PixelForge::Tokens::color(PixelForge::Tokens::Danger).name() + "'>" + line +
                         "</span><br />";
        } else {
            formatted += "<br />";
        }
    }
    return formatted;
}
}  // namespace

MSALoginDialog::MSALoginDialog(QWidget* parent) : QDialog(parent), ui(new Ui::MSALoginDialog)
{
    ui->setupUi(this);

    // make font monospace
    QFont font;
    font.setPointSize(24);
    font.setBold(true);
    font.setLetterSpacing(QFont::AbsoluteSpacing, 2);
    font.setFamily(APPLICATION->settings()->get("ConsoleFont").toString());
    font.setStyleHint(QFont::Monospace);
    font.setFixedPitch(true);
    ui->code->setFont(font);

    connect(ui->copyCode, &QPushButton::clicked, this, [this] { QApplication::clipboard()->setText(ui->code->text()); });
    connect(ui->loginButton, &QPushButton::clicked, this, [this] {
        if (m_url.isValid()) {
            if (!DesktopServices::openUrl(m_url)) {
                QApplication::clipboard()->setText(m_url.toString());
            }
        }
    });

    ui->buttonBox->button(QDialogButtonBox::Cancel)->setText(tr("Cancel"));

    // PixelForge: stage rail under the heading, primary sign-in button, retry after a failure
    setWindowTitle(tr("Sign in with Microsoft"));
    m_stageRail = new PixelForge::StageRail({ tr("Microsoft"), tr("Xbox Live"), tr("Minecraft"), tr("Ownership"), tr("Profile") }, this);
    ui->verticalLayout_6->insertWidget(2, m_stageRail);
    ui->verticalLayout_6->insertSpacing(3, 4);
    ui->loginButton->setProperty("pfRole", "primary");
    ui->code->setObjectName("pfDeviceCode");
    ui->qr->setObjectName("pfDeviceQr");

    m_retryButton = ui->buttonBox->addButton(tr("Try again"), QDialogButtonBox::ActionRole);
    m_retryButton->setVisible(false);
    connect(m_retryButton, &QPushButton::clicked, this, &MSALoginDialog::startLogin);
}

int MSALoginDialog::exec()
{
    QMetaObject::invokeMethod(this, &MSALoginDialog::startLogin, Qt::QueuedConnection);
    return QDialog::exec();
}

void MSALoginDialog::startLogin()
{
    auto cancel = ui->buttonBox->button(QDialogButtonBox::Cancel);
    // drop the connections of a previous attempt
    for (const auto& task : { m_authflow_task, m_devicecode_task }) {
        if (task) {
            task->disconnect(this);
            disconnect(cancel, nullptr, task.get(), nullptr);
            if (task->isRunning()) {
                task->abort();
            }
        }
    }
    disconnect(cancel, &QPushButton::clicked, this, &MSALoginDialog::reject);
    cancel->setText(tr("Cancel"));

    m_activeFlow = nullptr;
    m_retryButton->setVisible(false);
    m_stageRail->setCurrent(0);
    ui->browserCard->setVisible(true);
    ui->deviceCard->setVisible(true);
    ui->stackedWidget->setCurrentIndex(0);
    ui->stackedWidget2->setCurrentIndex(0);
    ui->loadingLabel->setText(tr("Please wait..."));
    ui->loadingLabel2->setText(tr("Please wait..."));
    ui->status->clear();
    ui->status2->clear();

    // Setup the login task and start it
    m_account = MinecraftAccount::createBlankMSA();
    m_authflow_task.reset(new AuthFlow(m_account->accountData(), AuthFlow::Action::Login));
    connect(m_authflow_task.get(), &Task::failed, this, &MSALoginDialog::onAuthFlowTaskFailed);
    connect(m_authflow_task.get(), &Task::succeeded, this, &QDialog::accept);
    connect(m_authflow_task.get(), &Task::aborted, this, &MSALoginDialog::reject);
    connect(m_authflow_task.get(), &Task::status, this, &MSALoginDialog::onAuthFlowStatus);
    connect(m_authflow_task.get(), &AuthFlow::authorizeWithBrowser, this, &MSALoginDialog::authorizeWithBrowser);
    connect(m_authflow_task.get(), &AuthFlow::authorizeWithBrowserWithExtra, this, &MSALoginDialog::authorizeWithBrowserWithExtra);
    connect(m_authflow_task.get(), &AuthFlow::stepStarted, this,
            [this](int step) { onStepStarted(m_authflow_task.get(), step); });
    connect(cancel, &QPushButton::clicked, m_authflow_task.get(), &Task::abort);

    m_devicecode_task.reset(new AuthFlow(m_account->accountData(), AuthFlow::Action::DeviceCode));
    connect(m_devicecode_task.get(), &Task::failed, this, &MSALoginDialog::onDeviceCodeTaskFailed);
    connect(m_devicecode_task.get(), &Task::succeeded, this, &QDialog::accept);
    connect(m_devicecode_task.get(), &Task::aborted, this, &MSALoginDialog::reject);
    connect(m_devicecode_task.get(), &Task::status, this, &MSALoginDialog::onDeviceFlowStatus);
    connect(m_devicecode_task.get(), &AuthFlow::authorizeWithBrowser, this, &MSALoginDialog::authorizeWithBrowser);
    connect(m_devicecode_task.get(), &AuthFlow::authorizeWithBrowserWithExtra, this, &MSALoginDialog::authorizeWithBrowserWithExtra);
    connect(m_devicecode_task.get(), &AuthFlow::stepStarted, this,
            [this](int step) { onStepStarted(m_devicecode_task.get(), step); });
    connect(cancel, &QPushButton::clicked, m_devicecode_task.get(), &Task::abort);

    QMetaObject::invokeMethod(m_authflow_task.get(), &Task::start, Qt::QueuedConnection);
    QMetaObject::invokeMethod(m_devicecode_task.get(), &Task::start, Qt::QueuedConnection);
}

void MSALoginDialog::onStepStarted(AuthFlow* flow, int step)
{
    // Step 0 is the Microsoft sign-in itself; both methods wait there. The first one past it is the one the user used.
    if (step >= 1 && !m_activeFlow) {
        focusOn(flow);
    }
    if (flow == m_activeFlow) {
        m_stageRail->setCurrent(stageOfStep(step));
    }
}

void MSALoginDialog::focusOn(AuthFlow* flow)
{
    m_activeFlow = flow;
    // The other method is no longer needed: hide its card and stop listening to it. It is aborted when the dialog closes.
    AuthFlow* other = flow == m_authflow_task.get() ? m_devicecode_task.get() : m_authflow_task.get();
    other->disconnect(this);
    if (other == m_devicecode_task.get()) {
        ui->deviceCard->setVisible(false);
    } else {
        ui->browserCard->setVisible(false);
    }
}

void MSALoginDialog::updateFailureState()
{
    const bool browserFailed = m_authflow_task->getState() == Task::State::Failed;
    const bool deviceFailed = m_devicecode_task->getState() == Task::State::Failed;
    const bool activeFailed = m_activeFlow && m_activeFlow->getState() == Task::State::Failed;
    if (activeFailed || (browserFailed && deviceFailed)) {
        m_stageRail->setFailed(true);
        m_retryButton->setVisible(true);
        auto cancel = ui->buttonBox->button(QDialogButtonBox::Cancel);
        cancel->setText(tr("Close"));
        connect(cancel, &QPushButton::clicked, this, &MSALoginDialog::reject, Qt::UniqueConnection);
    }
}

MSALoginDialog::~MSALoginDialog()
{
    delete ui;
}

void MSALoginDialog::onAuthFlowTaskFailed(QString reason)
{
    // Set message
    m_authflow_task->disconnect(this);
    ui->stackedWidget2->setCurrentIndex(0);
    ui->status2->setText(formatError(reason));
    ui->loadingLabel2->setText(m_authflow_task->getStatus());
    updateFailureState();
}

void MSALoginDialog::onDeviceCodeTaskFailed(QString reason)
{
    // Set message
    m_devicecode_task->disconnect(this);
    ui->stackedWidget->setCurrentIndex(0);
    ui->status->setText(formatError(reason));
    ui->loadingLabel->setText(m_devicecode_task->getStatus());
    updateFailureState();
}

void MSALoginDialog::authorizeWithBrowser(const QUrl& url)
{
    ui->stackedWidget2->setCurrentIndex(1);
    ui->stackedWidget2->adjustSize();
    ui->stackedWidget2->updateGeometry();
    this->adjustSize();
    ui->loginButton->setToolTip(QString("<div style='width: 200px;'>%1</div>").arg(url.toString()));
    m_url = url;
}

void paintQR(QPainter& painter, const QSize canvasSize, const QString& data, QColor fg)
{
    Handle<QRcode, QRcode_free> qr{ QRcode_encodeString(data.toUtf8().constData(), 0, QRecLevel::QR_ECLEVEL_M, QRencodeMode::QR_MODE_8,
                                                        1) };
    if (!qr) {
        qWarning() << "Unable to encode" << data << "as QR code";
        return;
    }

    painter.setPen(Qt::NoPen);
    painter.setBrush(fg);

    // Make sure the QR code fits in the canvas with some padding
    const auto qrSize = qr->width;
    const auto canvasWidth = canvasSize.width();
    const auto canvasHeight = canvasSize.height();
    const auto scale = 0.8 * std::min(canvasWidth / qrSize, canvasHeight / qrSize);

    // Find an offset to center it in the canvas
    const auto offsetX = (canvasWidth - qrSize * scale) / 2;
    const auto offsetY = (canvasHeight - qrSize * scale) / 2;

    for (int y = 0; y < qrSize; y++) {
        for (int x = 0; x < qrSize; x++) {
            auto shouldFillIn = qr->data[y * qrSize + x] & 1;
            if (shouldFillIn) {
                QRectF r(offsetX + x * scale, offsetY + y * scale, scale, scale);
                painter.drawRects(&r, 1);
            }
        }
    }
}

void MSALoginDialog::authorizeWithBrowserWithExtra(QString url, QString code, [[maybe_unused]] int expiresIn)
{
    ui->stackedWidget->setCurrentIndex(1);
    ui->stackedWidget->adjustSize();
    ui->stackedWidget->updateGeometry();
    this->adjustSize();

    const auto displayUrl = url;
    if (url == "https://www.microsoft.com/link" && !code.isEmpty()) {
        url += QString("?otc=%1").arg(code);
    }
    const auto linkString = QString("<a href=\"%1\">%2</a>").arg(url, displayUrl);
    ui->code->setText(code);

    auto size = QSize(150, 150);
    QPixmap pixmap(size);
    pixmap.fill(Qt::white);

    QPainter painter(&pixmap);
    paintQR(painter, size, url, Qt::black);

    // Set the generated pixmap to the label
    ui->qr->setPixmap(pixmap);

    ui->qrMessage->setText(tr("Open %1 or scan the QR and enter the above code if needed.").arg(linkString));
}

void MSALoginDialog::onDeviceFlowStatus(QString status)
{
    ui->stackedWidget->setCurrentIndex(0);
    ui->stackedWidget->adjustSize();
    ui->stackedWidget->updateGeometry();
    this->adjustSize();
    ui->status->setText(status);
}

void MSALoginDialog::onAuthFlowStatus(QString status)
{
    ui->stackedWidget2->setCurrentIndex(0);
    ui->stackedWidget2->adjustSize();
    ui->stackedWidget2->updateGeometry();
    this->adjustSize();
    ui->status2->setText(status);
}

// Public interface
MinecraftAccountPtr MSALoginDialog::newAccount(QWidget* parent)
{
    MSALoginDialog dlg(parent);
    if (dlg.exec() == QDialog::Accepted) {
        return dlg.m_account;
    }
    return nullptr;
}
