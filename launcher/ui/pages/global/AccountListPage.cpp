// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Launcher - Minecraft Launcher
 *  Copyright (C) 2022 Sefa Eyeoglu <contact@scrumplex.net>
 *  Copyright (c) 2022 Jamie Mansfield <jmansfield@cadixdev.org>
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

#include "AccountListPage.h"
#include "ui/dialogs/skins/SkinManageDialog.h"
#include "ui_AccountListPage.h"

#include <QItemSelectionModel>
#include <QMenu>
#include <QPushButton>
#include <QUuid>

#include <QDebug>

#include "ui/dialogs/ChooseOfflineNameDialog.h"
#include "ui/dialogs/CustomMessageBox.h"
#include "ui/dialogs/MSALoginDialog.h"

#include "Application.h"
#include "ui/pixelforge/AccountCardDelegate.h"

AccountListPage::AccountListPage(QWidget* parent) : QMainWindow(parent), ui(new Ui::AccountListPage)
{
    ui->setupUi(this);
    ui->listView->setEmptyString(
        tr("No accounts yet\n\n"
           "Select \"Sign in with Microsoft\" to play the full game with the account that owns Minecraft.\n"
           "An offline account plays the Minecraft Demo."));
    ui->listView->setEmptyMode(VersionListView::String);
    ui->listView->setContextMenuPolicy(Qt::CustomContextMenu);

    m_accounts = APPLICATION->accounts();

    ui->listView->setModel(m_accounts);
    ui->listView->header()->setSectionResizeMode(AccountList::VListColumns::ProfileNameColumn, QHeaderView::Stretch);
    ui->listView->setSelectionMode(QAbstractItemView::SingleSelection);

    // PixelForge: accounts are shown as cards. The type and status columns are painted inside the card.
    ui->listView->setProperty("pfRole", QStringLiteral("accountList"));
    ui->listView->setItemDelegateForColumn(AccountList::VListColumns::ProfileNameColumn, new PixelForge::AccountCardDelegate(ui->listView));
    ui->listView->hideColumn(AccountList::VListColumns::TypeColumn);
    ui->listView->hideColumn(AccountList::VListColumns::StatusColumn);
    ui->listView->header()->hide();
    ui->listView->setAlternatingRowColors(false);
    ui->listView->setIndentation(0);
    ui->listView->setRootIsDecorated(false);
    ui->listView->setFrameShape(QFrame::NoFrame);
    ui->listView->setMouseTracking(true);
    ui->listView->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    ui->listView->setFocusPolicy(Qt::StrongFocus);

    // Expand the account column

    QItemSelectionModel* selectionModel = ui->listView->selectionModel();

    connect(selectionModel, &QItemSelectionModel::selectionChanged, this,
            [this]([[maybe_unused]] const QItemSelection& sel, [[maybe_unused]] const QItemSelection& dsel) { updateButtonStates(); });
    connect(ui->listView, &VersionListView::customContextMenuRequested, this, &AccountListPage::ShowContextMenu);
    connect(ui->listView, &VersionListView::activated, this,
            [this](const QModelIndex& index) { m_accounts->setDefaultAccount(m_accounts->at(index.row())); });

    connect(m_accounts, &AccountList::listChanged, this, &AccountListPage::listChanged);
    connect(m_accounts, &AccountList::listActivityChanged, this, &AccountListPage::listChanged);
    connect(m_accounts, &AccountList::defaultAccountChanged, this, &AccountListPage::listChanged);

    updateButtonStates();

    // Xbox authentication won't work without a client identifier, so disable the button if it is missing
    if (~APPLICATION->capabilities() & Application::SupportsMSA) {
        ui->actionAddMicrosoft->setVisible(false);
        ui->actionAddMicrosoft->setToolTip(tr("No Microsoft Authentication client ID was set."));
    } else if (auto button = ui->toolBar->widgetForAction(ui->actionAddMicrosoft)) {
        // PixelForge: Microsoft sign-in is the main action on this page
        ui->actionAddMicrosoft->setToolTip(tr("Sign in with the Microsoft account that owns Minecraft: Java Edition"));
        button->setProperty("pfRole", QStringLiteral("primary"));
    }
}

AccountListPage::~AccountListPage()
{
    delete ui;
}

void AccountListPage::retranslate()
{
    ui->retranslateUi(this);
}

void AccountListPage::ShowContextMenu(const QPoint& pos)
{
    auto menu = ui->toolBar->createContextMenu(this, tr("Context menu"));
    menu->exec(ui->listView->mapToGlobal(pos));
    delete menu;
}

void AccountListPage::changeEvent(QEvent* event)
{
    if (event->type() == QEvent::LanguageChange) {
        ui->retranslateUi(this);
    }
    QMainWindow::changeEvent(event);
}

QMenu* AccountListPage::createPopupMenu()
{
    QMenu* filteredMenu = QMainWindow::createPopupMenu();
    filteredMenu->removeAction(ui->toolBar->toggleViewAction());
    return filteredMenu;
}

void AccountListPage::listChanged()
{
    updateButtonStates();
}

void AccountListPage::on_actionAddMicrosoft_triggered()
{
    auto account = MSALoginDialog::newAccount(this);
    if (account) {
        m_accounts->addAccount(account);
        if (m_accounts->count() == 1) {
            m_accounts->setDefaultAccount(account);
        }
        // PixelForge: say what the sign-in found, so a missing license is not a surprise at launch
        if (!account->ownsMinecraft()) {
            CustomMessageBox::selectable(this, tr("Minecraft not found"),
                                         tr("You are signed in to Microsoft, but this account does not own Minecraft: Java "
                                            "Edition. It can only play the Minecraft Demo.\n\nIf you bought the game with "
                                            "another Microsoft account, sign in with that account instead."),
                                         QMessageBox::Information)
                ->exec();
        } else if (!account->hasProfile()) {
            CustomMessageBox::selectable(this, tr("Choose a Minecraft name"),
                                         tr("This account owns Minecraft: Java Edition but has no Minecraft profile yet. "
                                            "You will be asked to choose a name the first time you launch the game."),
                                         QMessageBox::Information)
                ->exec();
        }
    }
}

// PixelForge: true if another account already uses this name or the offline UUID derived from it.
// Adding an account with an existing profile ID would silently replace that account.
static bool offlineNameTaken(const AccountList* accounts, const QString& name, const MinecraftAccount* ignore = nullptr)
{
    const QString derivedId = MinecraftAccount::uuidFromUsername(name).toString(QUuid::Id128);
    for (int i = 0; i < accounts->count(); i++) {
        const auto account = accounts->at(i);
        if (account.get() == ignore) {
            continue;
        }
        if (account->profileName().compare(name, Qt::CaseInsensitive) == 0 || account->profileId() == derivedId) {
            return true;
        }
    }
    return false;
}

void AccountListPage::on_actionAddOffline_triggered()
{
    // PixelForge: offline accounts no longer require a Microsoft account. Without a verified
    // Minecraft license they launch the official Demo (see LaunchController::decideLaunchMode).
    ChooseOfflineNameDialog dialog(tr("Enter the display name for your offline account. It is used as your in-game name."), this);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    const QString name = dialog.getUsername();
    if (offlineNameTaken(m_accounts, name)) {
        QMessageBox::warning(this, tr("Account already exists"), tr("An account named '%1' already exists.").arg(name));
        return;
    }

    if (const MinecraftAccountPtr account = MinecraftAccount::createOffline(name)) {
        account->login()->start();  // The task will complete here.
        m_accounts->addAccount(account);
        if (m_accounts->count() == 1) {
            m_accounts->setDefaultAccount(account);
        }

        if (!m_accounts->anyAccountIsValid()) {
            QMessageBox::information(this, tr("Demo mode"),
                                     tr("'%1' was added.\n\nNo Microsoft account with a verified Minecraft license is signed in, "
                                        "so this account plays Minecraft in its official Demo mode.")
                                         .arg(name));
        }
    }
}

void AccountListPage::on_actionRenameOffline_triggered()
{
    QModelIndexList selection = ui->listView->selectionModel()->selectedIndexes();
    if (selection.isEmpty()) {
        return;
    }
    MinecraftAccountPtr account = selection.first().data(AccountList::PointerRole).value<MinecraftAccountPtr>();
    if (!account || account->accountType() != AccountType::Offline) {
        return;
    }

    ChooseOfflineNameDialog dialog(tr("Enter a new display name for this offline account."), this);
    dialog.setWindowTitle(tr("Rename offline account"));
    dialog.setUsername(account->profileName());
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    const QString name = dialog.getUsername();
    if (name == account->profileName()) {
        return;
    }
    if (offlineNameTaken(m_accounts, name, account.get())) {
        QMessageBox::warning(this, tr("Account already exists"), tr("An account named '%1' already exists.").arg(name));
        return;
    }
    account->renameOffline(name);
}

void AccountListPage::on_actionRemove_triggered()
{
    auto response = CustomMessageBox::selectable(this, tr("Remove account?"), tr("Do you really want to delete this account?"),
                                                 QMessageBox::Question, QMessageBox::Yes | QMessageBox::No, QMessageBox::No)
                        ->exec();
    if (response != QMessageBox::Yes) {
        return;
    }
    QModelIndexList selection = ui->listView->selectionModel()->selectedIndexes();
    if (selection.size() > 0) {
        QModelIndex selected = selection.first();
        m_accounts->removeAccount(selected);
    }
}

void AccountListPage::on_actionRefresh_triggered()
{
    QModelIndexList selection = ui->listView->selectionModel()->selectedIndexes();
    if (selection.size() > 0) {
        QModelIndex selected = selection.first();
        MinecraftAccountPtr account = selected.data(AccountList::PointerRole).value<MinecraftAccountPtr>();
        m_accounts->requestRefresh(account->internalId());
    }
}

void AccountListPage::on_actionSetDefault_triggered()
{
    QModelIndexList selection = ui->listView->selectionModel()->selectedIndexes();
    if (selection.size() > 0) {
        QModelIndex selected = selection.first();
        MinecraftAccountPtr account = selected.data(AccountList::PointerRole).value<MinecraftAccountPtr>();
        m_accounts->setDefaultAccount(account);
    }
}

void AccountListPage::on_actionNoDefault_triggered()
{
    m_accounts->setDefaultAccount(nullptr);
}

void AccountListPage::updateButtonStates()
{
    // If there is no selection, disable buttons that require something selected.
    QModelIndexList selection = ui->listView->selectionModel()->selectedIndexes();
    bool hasSelection = !selection.empty();
    bool accountIsReady = false;
    bool accountIsOnline = false;
    bool accountIsOffline = false;
    bool accountCanMoveUp = false;
    bool accountCanMoveDown = false;
    if (hasSelection) {
        QModelIndex selected = selection.first();
        MinecraftAccountPtr account = selected.data(AccountList::PointerRole).value<MinecraftAccountPtr>();
        accountIsReady = !account->isActive();
        accountIsOnline = account->accountType() != AccountType::Offline;
        accountIsOffline = account->accountType() == AccountType::Offline;

        accountCanMoveUp = selected.row() > 0;
        int indexOfLast = m_accounts->count() - 1;
        accountCanMoveDown = selected.row() < indexOfLast;
    }
    ui->actionRemove->setEnabled(accountIsReady);
    ui->actionRenameOffline->setEnabled(accountIsReady && accountIsOffline);
    ui->actionSetDefault->setEnabled(accountIsReady);
    ui->actionManageSkins->setEnabled(accountIsReady && accountIsOnline);
    ui->actionRefresh->setEnabled(accountIsReady && accountIsOnline);

    if (m_accounts->defaultAccount().get() == nullptr) {
        ui->actionNoDefault->setEnabled(false);
        ui->actionNoDefault->setChecked(true);
    } else {
        ui->actionNoDefault->setEnabled(true);
        ui->actionNoDefault->setChecked(false);
    }
    ui->actionMoveUp->setEnabled(accountCanMoveUp);
    ui->actionMoveDown->setEnabled(accountCanMoveDown);
    ui->listView->resizeColumnToContents(3);
}

void AccountListPage::on_actionManageSkins_triggered()
{
    QModelIndexList selection = ui->listView->selectionModel()->selectedIndexes();
    if (selection.size() > 0) {
        QModelIndex selected = selection.first();
        MinecraftAccountPtr account = selected.data(AccountList::PointerRole).value<MinecraftAccountPtr>();
        SkinManageDialog dialog(this, account);
        dialog.exec();
    }
}

void AccountListPage::on_actionMoveUp_triggered()
{
    QModelIndexList selection = ui->listView->selectionModel()->selectedIndexes();
    if (selection.size() > 0) {
        QModelIndex selected = selection.first();
        m_accounts->moveAccount(selected, -1);
    }
}

void AccountListPage::on_actionMoveDown_triggered()
{
    QModelIndexList selection = ui->listView->selectionModel()->selectedIndexes();
    if (selection.size() > 0) {
        QModelIndex selected = selection.first();
        m_accounts->moveAccount(selected, 1);
    }
}
