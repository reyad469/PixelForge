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

#include <QAbstractButton>
#include <QPointer>

class QAction;
class QVariantAnimation;

namespace PixelForge {

// A custom-painted sidebar item. It can mirror an existing QAction (text, icon, tooltip, enabled and
// visible state, and its menu), so the sidebar reuses the launcher's actions instead of duplicating them.
class NavButton : public QAbstractButton {
    Q_OBJECT

   public:
    enum class Variant { Normal, Primary, Account, Danger };

    explicit NavButton(QWidget* parent = nullptr);

    //! Mirror this action. Clicking triggers it, or opens its menu if it has one.
    void setAction(QAction* action);
    QAction* action() const { return m_action; }

    void setVariant(Variant variant);
    //! When false, clicking always triggers the action, even if it has a menu (use a separate button for the menu)
    void setMenuOnClick(bool menuOnClick) { m_menuOnClick = menuOnClick; }
    //! Fixed height in px; 0 uses the variant default
    void setItemHeight(int height);
    //! Centre icon and label (used for large call-to-action buttons)
    void setCentered(bool centered);
    void setCompact(bool compact);
    bool isCompact() const { return m_compact; }

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

   protected:
    void paintEvent(QPaintEvent* event) override;
    void enterEvent(QEnterEvent* event) override;
    void leaveEvent(QEvent* event) override;

   private:
    void syncFromAction();
    void onClicked();
    int itemHeight() const;
    void animateHover(bool hovered);

    QPointer<QAction> m_action;
    Variant m_variant = Variant::Normal;
    bool m_compact = false;
    bool m_menuOnClick = true;
    bool m_centered = false;
    int m_itemHeight = 0;
    qreal m_hover = 0.0;
    QVariantAnimation* m_hoverAnimation = nullptr;
};

}  // namespace PixelForge
