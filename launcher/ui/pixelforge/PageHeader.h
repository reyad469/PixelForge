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

#include <QWidget>

class QHBoxLayout;
class QLabel;

namespace PixelForge {

// Top header of a shell page: a large title, a muted subtitle and a trailing area for page actions
// (search fields, buttons). Styled through the "pfPageHeader" object name in the PixelForge stylesheet.
class PageHeader : public QWidget {
    Q_OBJECT

   public:
    explicit PageHeader(const QString& title, const QString& subtitle = QString(), QWidget* parent = nullptr);

    void setTitle(const QString& title);
    void setSubtitle(const QString& subtitle);
    //! Add a widget to the right-hand side of the header
    void addTrailingWidget(QWidget* widget);

   protected:
    void paintEvent(QPaintEvent* event) override;

   private:
    QLabel* m_title = nullptr;
    QLabel* m_subtitle = nullptr;
    QHBoxLayout* m_trailing = nullptr;
};

}  // namespace PixelForge
