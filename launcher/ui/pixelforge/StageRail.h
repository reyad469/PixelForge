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

#include <QStringList>
#include <QWidget>

namespace PixelForge {

//! A horizontal row of numbered stages joined by lines: done stages show a check, the current one is
//! highlighted, and a failed stage turns red. Used by the Microsoft sign-in dialog.
class StageRail : public QWidget {
    Q_OBJECT

   public:
    explicit StageRail(const QStringList& stages, QWidget* parent = nullptr);

    //! Marks every stage before \p index as done and \p index as current.
    void setCurrent(int index);
    //! Marks the current stage as failed (or clears that with false).
    void setFailed(bool failed);
    //! Marks every stage as done.
    void setFinished();

    int current() const { return m_current; }

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

   protected:
    void paintEvent(QPaintEvent* event) override;

   private:
    QStringList m_stages;
    int m_current = 0;
    bool m_failed = false;
};

}  // namespace PixelForge
