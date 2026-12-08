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

#include "StageRail.h"

#include <QFontMetrics>
#include <algorithm>
#include <QPainter>
#include <QPainterPath>

#include "Tokens.h"

namespace PixelForge {

namespace {
constexpr int Dot = 26;       // circle diameter
constexpr int LabelGap = 6;   // circle to label
constexpr int LinePad = 6;    // gap between circle and connecting line
}  // namespace

StageRail::StageRail(const QStringList& stages, QWidget* parent) : QWidget(parent), m_stages(stages)
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setAttribute(Qt::WA_TranslucentBackground);
}

void StageRail::setCurrent(int index)
{
    index = std::clamp(index, 0, static_cast<int>(m_stages.size()));
    if (index == m_current && !m_failed) {
        return;
    }
    m_current = index;
    m_failed = false;
    update();
}

void StageRail::setFailed(bool failed)
{
    m_failed = failed;
    update();
}

void StageRail::setFinished()
{
    m_current = static_cast<int>(m_stages.size());
    m_failed = false;
    update();
}

QSize StageRail::sizeHint() const
{
    const QFontMetrics fm(font());
    return { 520, Dot + LabelGap + fm.height() + 4 };
}

QSize StageRail::minimumSizeHint() const
{
    const QFontMetrics fm(font());
    return { static_cast<int>(m_stages.size()) * (Dot + 24), Dot + LabelGap + fm.height() + 4 };
}

void StageRail::paintEvent(QPaintEvent*)
{
    const int count = static_cast<int>(m_stages.size());
    if (count == 0) {
        return;
    }

    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    const QColor primary = Tokens::color(Tokens::Primary);
    const QColor danger = Tokens::color(Tokens::Danger);
    const QColor border = Tokens::color(Tokens::BorderStrong);
    const QColor surface = Tokens::color(Tokens::SurfaceElevated);
    const QColor text = Tokens::color(Tokens::Text);
    const QColor muted = Tokens::color(Tokens::TextMuted);
    const QColor faint = Tokens::color(Tokens::TextFaint);

    const qreal slot = static_cast<qreal>(width()) / count;
    const qreal cy = Dot / 2.0 + 1;

    // connecting lines first, so the circles sit on top of them
    for (int i = 0; i + 1 < count; i++) {
        const qreal x1 = slot * (i + 0.5) + Dot / 2.0 + LinePad;
        const qreal x2 = slot * (i + 1.5) - Dot / 2.0 - LinePad;
        if (x2 <= x1) {
            continue;
        }
        p.setPen(QPen(i < m_current ? primary : border, 2, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(QPointF(x1, cy), QPointF(x2, cy));
    }

    QFont numberFont = font();
    numberFont.setBold(true);
    QFont labelFont = font();

    for (int i = 0; i < count; i++) {
        const qreal cx = slot * (i + 0.5);
        const QRectF circle(cx - Dot / 2.0, cy - Dot / 2.0, Dot, Dot);
        const bool done = i < m_current;
        const bool active = i == m_current;
        const bool failed = active && m_failed;

        if (failed) {
            p.setPen(Qt::NoPen);
            p.setBrush(danger);
        } else if (done) {
            p.setPen(Qt::NoPen);
            p.setBrush(primary);
        } else if (active) {
            QColor halo = primary;
            halo.setAlphaF(0.22f);
            p.setPen(Qt::NoPen);
            p.setBrush(halo);
            p.drawEllipse(circle.adjusted(-4, -4, 4, 4));
            p.setPen(QPen(primary, 2));
            p.setBrush(surface);
        } else {
            p.setPen(QPen(border, 1.5));
            p.setBrush(surface);
        }
        p.drawEllipse(circle);

        if (done) {
            // check mark
            QPainterPath check;
            check.moveTo(cx - 5.5, cy + 0.5);
            check.lineTo(cx - 1.5, cy + 4.5);
            check.lineTo(cx + 6, cy - 4);
            p.setPen(QPen(Qt::white, 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.setBrush(Qt::NoBrush);
            p.drawPath(check);
        } else if (failed) {
            p.setPen(QPen(Qt::white, 2.2, Qt::SolidLine, Qt::RoundCap));
            p.drawLine(QPointF(cx - 4, cy - 4), QPointF(cx + 4, cy + 4));
            p.drawLine(QPointF(cx + 4, cy - 4), QPointF(cx - 4, cy + 4));
        } else {
            p.setFont(numberFont);
            p.setPen(active ? text : faint);
            p.drawText(circle, Qt::AlignCenter, QString::number(i + 1));
        }

        p.setFont(labelFont);
        p.setPen(failed ? danger : (active || done) ? text : muted);
        const QRectF labelRect(cx - slot / 2.0, Dot + LabelGap, slot, height() - Dot - LabelGap);
        const QString label = QFontMetrics(labelFont).elidedText(m_stages.at(i), Qt::ElideRight, static_cast<int>(slot) - 4);
        p.drawText(labelRect, Qt::AlignHCenter | Qt::AlignTop, label);
    }
}

}  // namespace PixelForge
