// SPDX-License-Identifier: GPL-3.0-only
/*
 *  PixelForge - Minecraft Launcher
 *  Copyright (C) 2026 PixelForge Contributors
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
 */

#include "Sidebar.h"

#include <QEvent>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QPainter>
#include <QResizeEvent>
#include <QVBoxLayout>

#include "BuildConfig.h"
#include "NavButton.h"
#include "Tokens.h"

namespace PixelForge {

Sidebar::Sidebar(QWidget* parent) : QWidget(parent)
{
    using namespace Tokens;
    setObjectName(QStringLiteral("pfSidebar"));
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
    setFixedWidth(SidebarWidth);

    updateLabelStyle();

    m_layout = new QVBoxLayout(this);
    m_layout->setContentsMargins(Space3, Space4, Space3, Space3);
    m_layout->setSpacing(2);

    // Brand header
    m_brand = new QWidget(this);
    auto* brandLayout = new QHBoxLayout(m_brand);
    brandLayout->setContentsMargins(Space1, 0, 0, Space4);
    brandLayout->setSpacing(Space2 + 2);
    auto* logo = new QLabel(m_brand);
    logo->setPixmap(QIcon(QStringLiteral(":/pixelforge/logo.svg")).pixmap(30, 30));
    logo->setFixedSize(30, 30);
    m_brandName = new QLabel(BuildConfig.LAUNCHER_DISPLAYNAME, m_brand);
    m_brandName->setObjectName(QStringLiteral("pfBrandName"));
    brandLayout->addWidget(logo);
    brandLayout->addWidget(m_brandName, 1);
    m_layout->addWidget(m_brand);
}

NavButton* Sidebar::addButton(QAction* action)
{
    auto* button = new NavButton(this);
    button->setAction(action);
    button->setCompact(m_compact);
    m_buttons.append(button);
    m_layout->addWidget(button);
    return button;
}

NavButton* Sidebar::addPrimary(QAction* action)
{
    auto* button = addButton(action);
    button->setVariant(NavButton::Variant::Primary);
    m_layout->addSpacing(Tokens::Space2);
    return button;
}

NavButton* Sidebar::addItem(QAction* action)
{
    return addButton(action);
}

NavButton* Sidebar::addAccount(QAction* action)
{
    auto* button = addButton(action);
    button->setVariant(NavButton::Variant::Account);
    return button;
}

void Sidebar::addSection(const QString& title)
{
    auto* label = new QLabel(title, this);
    label->setObjectName(QStringLiteral("pfSection"));
    label->setVisible(!m_compact);
    m_sections.append(label);
    m_layout->addWidget(label);
}

void Sidebar::addStretch()
{
    m_layout->addStretch(1);
}

void Sidebar::setCompact(bool compact)
{
    if (m_compact == compact) {
        return;
    }
    m_compact = compact;
    setFixedWidth(compact ? Tokens::SidebarCompactWidth : Tokens::SidebarWidth);
    m_layout->setContentsMargins(compact ? Tokens::Space2 : Tokens::Space3, Tokens::Space4, compact ? Tokens::Space2 : Tokens::Space3,
                                 Tokens::Space3);
    m_brandName->setVisible(!compact);
    for (auto* section : m_sections) {
        section->setVisible(!compact);
    }
    for (auto* button : m_buttons) {
        button->setCompact(compact);
    }
}

void Sidebar::showEvent(QShowEvent* event)
{
    QWidget::showEvent(event);
    if (QWidget* top = window(); top != m_watchedWindow) {
        if (m_watchedWindow) {
            m_watchedWindow->removeEventFilter(this);
        }
        m_watchedWindow = top;
        m_watchedWindow->installEventFilter(this);
    }
    updateCompactFromWindow();
}

bool Sidebar::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_watchedWindow && event->type() == QEvent::Resize) {
        updateCompactFromWindow();
    }
    return QWidget::eventFilter(watched, event);
}

void Sidebar::updateCompactFromWindow()
{
    if (m_watchedWindow) {
        setCompact(m_watchedWindow->width() < Tokens::SidebarCompactBelow);
    }
}

void Sidebar::updateLabelStyle()
{
    // Label colours follow the design tokens, which follow the active theme's palette (see Tokens::color)
    setStyleSheet(QStringLiteral("QLabel#pfBrandName { color: %1; font-size: 13pt; font-weight: 700; }"
                                 "QLabel#pfSection { color: %2; font-size: 8pt; font-weight: 600; padding: 12px 12px 4px 12px; }")
                      .arg(Tokens::color(Tokens::Text).name(), Tokens::color(Tokens::TextFaint).name()));
}

void Sidebar::changeEvent(QEvent* event)
{
    QWidget::changeEvent(event);
    if (event->type() == QEvent::PaletteChange && !m_updatingStyle) {
        m_updatingStyle = true;
        updateLabelStyle();
        m_updatingStyle = false;
    }
}

void Sidebar::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    painter.fillRect(rect(), Tokens::color(Tokens::SidebarBackground));
    painter.fillRect(QRect(width() - 1, 0, 1, height()), Tokens::color(Tokens::Border));
}

}  // namespace PixelForge
