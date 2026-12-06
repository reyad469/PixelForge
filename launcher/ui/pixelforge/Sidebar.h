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
#include <QWidget>

class QAction;
class QLabel;
class QVBoxLayout;

namespace PixelForge {

class NavButton;

// The PixelForge navigation rail. It is built from the launcher's existing QActions and switches to an
// icon-only layout when the window is narrow (see Tokens::SidebarCompactBelow).
class Sidebar : public QWidget {
    Q_OBJECT

   public:
    explicit Sidebar(QWidget* parent = nullptr);

    NavButton* addPrimary(QAction* action);
    NavButton* addItem(QAction* action);
    NavButton* addAccount(QAction* action);
    void addSection(const QString& title);
    void addStretch();

    void setCompact(bool compact);
    bool isCompact() const { return m_compact; }

   protected:
    void paintEvent(QPaintEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void changeEvent(QEvent* event) override;

   private:
    NavButton* addButton(QAction* action);
    void updateCompactFromWindow();
    void updateLabelStyle();

    QVBoxLayout* m_layout = nullptr;
    QWidget* m_brand = nullptr;
    QLabel* m_brandName = nullptr;
    QList<NavButton*> m_buttons;
    QList<QLabel*> m_sections;
    QWidget* m_watchedWindow = nullptr;
    bool m_compact = false;
    bool m_updatingStyle = false;
};

}  // namespace PixelForge
