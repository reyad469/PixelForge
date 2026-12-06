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

#include "NavButton.h"

#include <QAction>
#include <QEnterEvent>
#include <QMenu>
#include <QPainter>
#include <QPainterPath>
#include <QVariantAnimation>

#include "Tokens.h"

namespace PixelForge {

namespace {
constexpr int ItemHeight = 38;
constexpr int AccountItemHeight = 48;
constexpr int IconSize = 18;
constexpr int AccountIconSize = 28;
constexpr int PaddingX = 12;
constexpr int IconTextGap = 10;

QString stripMnemonic(QString text)
{
    // QAction texts use '&' for keyboard mnemonics; "&&" is a literal ampersand
    text.replace(QLatin1String("&&"), QLatin1String("\x01"));
    text.remove(QLatin1Char('&'));
    text.replace(QLatin1Char('\x01'), QLatin1Char('&'));
    return text;
}

QColor mix(const QColor& a, const QColor& b, qreal t)
{
    return QColor::fromRgbF(static_cast<float>(a.redF() + (b.redF() - a.redF()) * t), static_cast<float>(a.greenF() + (b.greenF() - a.greenF()) * t),
                            static_cast<float>(a.blueF() + (b.blueF() - a.blueF()) * t),
                            static_cast<float>(a.alphaF() + (b.alphaF() - a.alphaF()) * t));
}
}  // namespace

NavButton::NavButton(QWidget* parent) : QAbstractButton(parent)
{
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::TabFocus);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setAttribute(Qt::WA_Hover);

    m_hoverAnimation = new QVariantAnimation(this);
    m_hoverAnimation->setDuration(Tokens::MotionFast);
    m_hoverAnimation->setEasingCurve(QEasingCurve::OutCubic);
    connect(m_hoverAnimation, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
        m_hover = value.toReal();
        update();
    });

    connect(this, &QAbstractButton::clicked, this, &NavButton::onClicked);
}

void NavButton::setAction(QAction* action)
{
    if (m_action) {
        disconnect(m_action, nullptr, this, nullptr);
    }
    m_action = action;
    if (m_action) {
        connect(m_action, &QAction::changed, this, &NavButton::syncFromAction);
        syncFromAction();
    }
}

void NavButton::setVariant(Variant variant)
{
    m_variant = variant;
    updateGeometry();
    update();
}

void NavButton::setItemHeight(int height)
{
    m_itemHeight = height;
    updateGeometry();
    update();
}

void NavButton::setCentered(bool centered)
{
    m_centered = centered;
    update();
}

int NavButton::itemHeight() const
{
    if (m_itemHeight > 0) {
        return m_itemHeight;
    }
    return m_variant == Variant::Account ? AccountItemHeight : ItemHeight;
}

void NavButton::setCompact(bool compact)
{
    if (m_compact == compact) {
        return;
    }
    m_compact = compact;
    syncFromAction();
    updateGeometry();
    update();
}

QSize NavButton::sizeHint() const
{
    const int height = itemHeight();
    if (m_compact) {
        return { height, height };
    }
    const int iconSize = m_variant == Variant::Account ? AccountIconSize : IconSize;
    const int textWidth = fontMetrics().horizontalAdvance(text());
    return { PaddingX * 2 + iconSize + IconTextGap + textWidth, height };
}

QSize NavButton::minimumSizeHint() const
{
    const int height = itemHeight();
    return { height, height };
}

void NavButton::syncFromAction()
{
    if (!m_action) {
        return;
    }
    const QString label = stripMnemonic(m_action->iconText().isEmpty() ? m_action->text() : m_action->iconText());
    setText(label);
    setIcon(m_action->icon());
    setEnabled(m_action->isEnabled());
    setVisible(m_action->isVisible());
    setCheckable(m_action->isCheckable());
    setChecked(m_action->isChecked());
    // In compact mode the label is only reachable through the tooltip
    setToolTip(m_compact ? label : m_action->toolTip() == m_action->text() ? QString() : m_action->toolTip());
    updateGeometry();
    update();
}

void NavButton::onClicked()
{
    if (!m_action) {
        return;
    }
    if (QMenu* menu = m_action->menu(); menu && m_menuOnClick) {
        // Open the action's menu to the right of the sidebar item
        const QPoint anchor = mapToGlobal(QPoint(width() + Tokens::Space1, 0));
        menu->popup(anchor);
        setDown(false);
        return;
    }
    m_action->trigger();
}

void NavButton::enterEvent(QEnterEvent* event)
{
    animateHover(true);
    QAbstractButton::enterEvent(event);
}

void NavButton::leaveEvent(QEvent* event)
{
    animateHover(false);
    QAbstractButton::leaveEvent(event);
}

void NavButton::animateHover(bool hovered)
{
    m_hoverAnimation->stop();
    m_hoverAnimation->setStartValue(m_hover);
    m_hoverAnimation->setEndValue(hovered ? 1.0 : 0.0);
    m_hoverAnimation->start();
}

void NavButton::paintEvent(QPaintEvent*)
{
    using namespace Tokens;
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    const QRectF box = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    QPainterPath shape;
    shape.addRoundedRect(box, RadiusMedium, RadiusMedium);

    // Background
    QColor fill(Qt::transparent);
    QColor textColor = color(TextMuted);
    if (m_variant == Variant::Primary) {
        fill = mix(color(Primary), color(PrimaryHover), m_hover);
        if (isDown()) {
            fill = color(PrimaryPressed);
        }
        textColor = Qt::white;
    } else if (m_variant == Variant::Danger) {
        QColor danger = color(Danger);
        danger.setAlpha(static_cast<int>(20 + 40 * m_hover));
        fill = danger;
        textColor = color(Danger);
    } else {
        QColor hoverFill = color(Text);
        hoverFill.setAlpha(14);
        QColor checkedFill = color(Primary);
        checkedFill.setAlpha(46);
        QColor noFill = hoverFill;
        noFill.setAlpha(0);
        fill = isChecked() ? checkedFill : mix(noFill, hoverFill, m_hover);
        if (isChecked() || m_hover > 0.5 || m_variant == Variant::Account) {
            textColor = color(Text);
        }
    }
    if (!isEnabled()) {
        textColor = color(TextFaint);
        if (m_variant == Variant::Primary) {
            fill = color(SurfaceElevated);
        }
    }
    painter.fillPath(shape, fill);

    if (m_variant == Variant::Account) {
        painter.setPen(QPen(color(Border), 1.0));
        painter.drawPath(shape);
    }

    // Active indicator for the current page
    if (isChecked() && m_variant == Variant::Normal) {
        painter.fillRect(QRectF(0, height() * 0.28, 3, height() * 0.44), color(Primary));
    }

    // Keyboard focus ring
    if (hasFocus()) {
        painter.setPen(QPen(color(Secondary), 1.0));
        painter.drawPath(shape);
    }

    // Icon
    const int iconSize = m_variant == Variant::Account ? AccountIconSize : IconSize;
    QRect iconRect(0, (height() - iconSize) / 2, iconSize, iconSize);
    QFont labelFont = font();
    if (m_variant != Variant::Normal || isChecked()) {
        labelFont.setWeight(QFont::DemiBold);
    }
    if (m_centered && m_variant == Variant::Primary) {
        labelFont.setPointSizeF(labelFont.pointSizeF() + 1.5);
    }
    if (m_compact) {
        iconRect.moveLeft((width() - iconSize) / 2);
    } else if (m_centered) {
        const int contentWidth = iconSize + IconTextGap + QFontMetrics(labelFont).horizontalAdvance(text());
        iconRect.moveLeft(qMax(PaddingX, (width() - contentWidth) / 2));
    } else {
        iconRect.moveLeft(PaddingX);
    }
    if (!icon().isNull()) {
        icon().paint(&painter, iconRect, Qt::AlignCenter, isEnabled() ? QIcon::Normal : QIcon::Disabled);
    }

    // Label
    if (!m_compact) {
        painter.setFont(labelFont);
        painter.setPen(textColor);
        const int textLeft = iconRect.right() + 1 + IconTextGap;
        QRect textRect(textLeft, 0, width() - textLeft - PaddingX, height());
        const QString elided = QFontMetrics(labelFont).elidedText(text(), Qt::ElideRight, textRect.width());
        painter.drawText(textRect, Qt::AlignVCenter | Qt::AlignLeft, elided);

        // Menu hint
        if (m_action && m_action->menu() && m_menuOnClick && m_variant != Variant::Primary) {
            painter.setPen(QPen(color(TextFaint), 1.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            const qreal cx = width() - PaddingX - 3.0;
            const qreal cy = height() / 2.0;
            const QPointF chevron[3] = { { cx - 2.5, cy - 4.0 }, { cx + 1.5, cy }, { cx - 2.5, cy + 4.0 } };
            painter.drawPolyline(chevron, 3);
        }
    }
}

}  // namespace PixelForge
