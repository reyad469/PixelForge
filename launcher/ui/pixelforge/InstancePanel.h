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

#pragma once

#include <QList>
#include <QPair>
#include <QWidget>

class QAction;
class QGridLayout;
class QLabel;
class QStackedLayout;
class QVBoxLayout;

namespace PixelForge {

class NavButton;

// Detail panel for the selected instance on the dashboard. It shows the instance's icon, name and
// description, a large Play button with a launch-options menu, and the instance actions.
// All behaviour comes from the MainWindow's existing QActions.
class InstancePanel : public QWidget {
    Q_OBJECT

   public:
    explicit InstancePanel(QWidget* parent = nullptr);

    //! Place the existing icon button and rename label in the panel's hero card
    void setHeaderWidgets(QWidget* iconButton, QWidget* nameLabel);
    //! Play button (mirrors the launch action) plus a menu button for the launch action's menu
    void setLaunchAction(QAction* launch, QAction* kill);
    void addPanelAction(QAction* action);
    void addSection(const QString& title);
    void addDangerAction(QAction* action);

    void setDescription(const QString& text);
    //! Label/value tiles under the hero card (version, loader, last played, play time)
    void setStats(const QList<QPair<QString, QString>>& stats);
    //! Show the "nothing selected" state instead of the details
    void setHasInstance(bool hasInstance);

   protected:
    void paintEvent(QPaintEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

   private:
    QStackedLayout* m_stack = nullptr;
    QWidget* m_details = nullptr;
    QVBoxLayout* m_heroLayout = nullptr;
    QVBoxLayout* m_actions = nullptr;
    QLabel* m_description = nullptr;
    QWidget* m_statsCard = nullptr;
    QGridLayout* m_statsGrid = nullptr;
    QAction* m_launchAction = nullptr;
    bool m_dangerAdded = false;
};

}  // namespace PixelForge
