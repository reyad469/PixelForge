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

#include "InstancePanel.h"

#include <QAction>
#include <QEvent>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QMenu>
#include <QPainter>
#include <QScrollArea>
#include <QStackedLayout>
#include <QVBoxLayout>

#include "NavButton.h"
#include "Tokens.h"

namespace PixelForge {

namespace {
constexpr int PanelWidth = 300;
constexpr int PanelNarrowWidth = 264;
constexpr int HideBelow = 720;    // parent width under which the panel is hidden (the library gets the space)
constexpr int NarrowBelow = 1000;  // parent width under which the panel is narrower
constexpr int PlayHeight = 46;
}  // namespace

InstancePanel::InstancePanel(QWidget* parent) : QWidget(parent)
{
    using namespace Tokens;
    setObjectName(QStringLiteral("pfInstancePanel"));
    setFixedWidth(PanelWidth);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
    if (parent) {
        // Responsive: follow the width of the area the panel shares with the library
        parent->installEventFilter(this);
    }

    m_stack = new QStackedLayout(this);
    m_stack->setContentsMargins(0, 0, 0, 0);

    // Empty state
    auto* empty = new QWidget(this);
    auto* emptyLayout = new QVBoxLayout(empty);
    emptyLayout->setContentsMargins(Space5, Space5, Space5, Space5);
    emptyLayout->addStretch(1);
    auto* emptyIcon = new QLabel(empty);
    emptyIcon->setAlignment(Qt::AlignCenter);
    emptyIcon->setPixmap(QIcon(QStringLiteral(":/pixelforge/logo.svg")).pixmap(48, 48));
    emptyLayout->addWidget(emptyIcon);
    auto* emptyTitle = new QLabel(tr("No instance selected"), empty);
    emptyTitle->setAlignment(Qt::AlignCenter);
    emptyTitle->setProperty("pfRole", QStringLiteral("title"));
    emptyLayout->addWidget(emptyTitle);
    auto* emptyText = new QLabel(tr("Select an instance in your library to play it and manage it here."), empty);
    emptyText->setAlignment(Qt::AlignCenter);
    emptyText->setWordWrap(true);
    emptyText->setProperty("pfRole", QStringLiteral("muted"));
    emptyLayout->addWidget(emptyText);
    emptyLayout->addStretch(2);
    m_stack->addWidget(empty);

    // Details (scrollable for short windows)
    auto* scroll = new QScrollArea(this);
    scroll->setObjectName(QStringLiteral("pfInstancePanelScroll"));
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_details = new QWidget(scroll);
    m_details->setObjectName(QStringLiteral("pfInstancePanelBody"));
    auto* detailsLayout = new QVBoxLayout(m_details);
    detailsLayout->setContentsMargins(Space4, Space4, Space4, Space4);
    detailsLayout->setSpacing(Space3);

    auto* hero = new QFrame(m_details);
    hero->setObjectName(QStringLiteral("pfHeroCard"));
    m_heroLayout = new QVBoxLayout(hero);
    m_heroLayout->setContentsMargins(Space4, Space4, Space4, Space4);
    m_heroLayout->setSpacing(Space2);
    m_description = new QLabel(hero);
    m_description->setObjectName(QStringLiteral("pfInstanceDescription"));
    m_description->setProperty("pfRole", QStringLiteral("muted"));
    m_description->setWordWrap(true);
    m_description->setAlignment(Qt::AlignHCenter | Qt::AlignTop);
    m_description->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_heroLayout->addWidget(m_description);
    detailsLayout->addWidget(hero);

    m_statsCard = new QFrame(m_details);
    m_statsCard->setObjectName(QStringLiteral("pfInstanceStats"));
    m_statsGrid = new QGridLayout(m_statsCard);
    m_statsGrid->setContentsMargins(Space3, Space3, Space3, Space3);
    m_statsGrid->setHorizontalSpacing(Space3);
    m_statsGrid->setVerticalSpacing(Space3);
    m_statsCard->hide();
    detailsLayout->addWidget(m_statsCard);

    m_actions = new QVBoxLayout;
    m_actions->setSpacing(2);
    detailsLayout->addLayout(m_actions);
    detailsLayout->addStretch(1);

    scroll->setWidget(m_details);
    m_stack->addWidget(scroll);
    m_stack->setCurrentIndex(0);
}

void InstancePanel::setHeaderWidgets(QWidget* iconButton, QWidget* nameLabel)
{
    // Insert above the description
    m_heroLayout->insertWidget(0, iconButton, 0, Qt::AlignHCenter);
    m_heroLayout->insertWidget(1, nameLabel);
}

void InstancePanel::setLaunchAction(QAction* launch, QAction* kill)
{
    using namespace Tokens;
    m_launchAction = launch;

    auto* row = new QHBoxLayout;
    row->setSpacing(Space1);

    auto* play = new NavButton(m_details);
    play->setObjectName(QStringLiteral("pfPlayButton"));
    play->setAction(launch);
    play->setVariant(NavButton::Variant::Primary);
    play->setMenuOnClick(false);
    play->setCentered(true);
    play->setItemHeight(PlayHeight);
    row->addWidget(play, 1);

    // Launch options (offline / demo / profilers) live in the launch action's menu
    auto* optionsAction = new QAction(QIcon(QStringLiteral(":/pixelforge/chevron-down-light.svg")), tr("Launch options"), this);
    optionsAction->setToolTip(tr("More ways to launch"));
    auto* options = new NavButton(m_details);
    options->setAction(optionsAction);
    options->setVariant(NavButton::Variant::Primary);
    options->setItemHeight(PlayHeight);
    options->setCompact(true);
    options->setFixedWidth(PlayHeight);
    row->addWidget(options);
    connect(optionsAction, &QAction::triggered, this, [this, options] {
        if (m_launchAction && m_launchAction->menu()) {
            m_launchAction->menu()->popup(options->mapToGlobal(QPoint(options->width() - m_launchAction->menu()->sizeHint().width(),
                                                                      options->height() + Space1)));
        }
    });
    auto syncOptions = [this, optionsAction] {
        optionsAction->setEnabled(m_launchAction && m_launchAction->isEnabled() && m_launchAction->menu());
    };
    connect(launch, &QAction::changed, this, syncOptions);
    syncOptions();

    m_actions->addLayout(row);
    m_actions->addSpacing(Space1);

    if (kill) {
        addPanelAction(kill);
    }
}

void InstancePanel::addPanelAction(QAction* action)
{
    auto* button = new NavButton(m_details);
    button->setAction(action);
    m_actions->addWidget(button);
}

void InstancePanel::addSection(const QString& title)
{
    auto* label = new QLabel(title, m_details);
    label->setProperty("pfRole", QStringLiteral("section"));
    m_actions->addSpacing(Tokens::Space2);
    m_actions->addWidget(label);
}

void InstancePanel::addDangerAction(QAction* action)
{
    if (!m_dangerAdded) {
        m_actions->addSpacing(Tokens::Space3);
        m_dangerAdded = true;
    }
    auto* button = new NavButton(m_details);
    button->setAction(action);
    button->setVariant(NavButton::Variant::Danger);
    m_actions->addWidget(button);
}

void InstancePanel::setDescription(const QString& text)
{
    m_description->setText(text);
    m_description->setVisible(!text.isEmpty());
}

void InstancePanel::setStats(const QList<QPair<QString, QString>>& stats)
{
    while (auto* item = m_statsGrid->takeAt(0)) {
        delete item->widget();
        delete item;
    }
    for (int i = 0; i < stats.size(); ++i) {
        auto* tile = new QWidget(m_statsCard);
        auto* tileLayout = new QVBoxLayout(tile);
        tileLayout->setContentsMargins(0, 0, 0, 0);
        tileLayout->setSpacing(2);
        auto* label = new QLabel(stats.at(i).first.toUpper(), tile);
        label->setProperty("pfRole", QStringLiteral("section"));
        auto* value = new QLabel(stats.at(i).second, tile);
        value->setObjectName(QStringLiteral("pfStatValue"));
        value->setWordWrap(true);
        value->setTextInteractionFlags(Qt::TextSelectableByMouse);
        tileLayout->addWidget(label);
        tileLayout->addWidget(value);
        m_statsGrid->addWidget(tile, i / 2, i % 2);
    }
    m_statsCard->setVisible(!stats.isEmpty());
}

bool InstancePanel::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == parentWidget() && event->type() == QEvent::Resize) {
        const int available = parentWidget()->width();
        setFixedWidth(available < NarrowBelow ? PanelNarrowWidth : PanelWidth);
        setVisible(available >= HideBelow);
    }
    return QWidget::eventFilter(watched, event);
}

void InstancePanel::setHasInstance(bool hasInstance)
{
    m_stack->setCurrentIndex(hasInstance ? 1 : 0);
}

void InstancePanel::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    painter.fillRect(rect(), Tokens::color(Tokens::SidebarBackground));
    painter.fillRect(QRect(0, 0, 1, height()), Tokens::color(Tokens::Border));
}

}  // namespace PixelForge
