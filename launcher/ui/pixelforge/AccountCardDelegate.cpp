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

#include "AccountCardDelegate.h"

#include <QPainter>
#include <QPainterPath>

#include "Tokens.h"
#include "minecraft/auth/AccountList.h"
#include "minecraft/auth/MinecraftAccount.h"

namespace PixelForge {

using namespace Tokens;

namespace {
constexpr int CardHeight = 72;
constexpr int CardGap = 8;
constexpr int Avatar = 44;

QColor statusColor(const MinecraftAccountPtr& account)
{
    if (!account) {
        return color(TextMuted);
    }
    if (account->accountType() == AccountType::Offline) {
        return color(TextMuted);
    }
    switch (account->accountState()) {
        case AccountState::Online:
            return color(Success);
        case AccountState::Working:
        case AccountState::Unchecked:
            return color(Secondary);
        case AccountState::Offline:
            return color(TextMuted);
        case AccountState::Disabled:
        case AccountState::Expired:
            return color(Warning);
        case AccountState::Errored:
        case AccountState::Gone:
            return color(Danger);
    }
    return color(TextMuted);
}

QRectF drawChip(QPainter* p, const QPointF& topLeft, const QString& text, const QColor& fg, const QColor& bg, const QFont& font)
{
    const QFontMetrics fm(font);
    const QRectF r(topLeft, QSizeF(fm.horizontalAdvance(text) + 16, fm.height() + 6));
    p->setPen(Qt::NoPen);
    p->setBrush(bg);
    p->drawRoundedRect(r, r.height() / 2, r.height() / 2);
    p->setFont(font);
    p->setPen(fg);
    p->drawText(r, Qt::AlignCenter, text);
    return r;
}
}  // namespace

QSize AccountCardDelegate::sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    Q_UNUSED(index)
    return { option.rect.width(), CardHeight + CardGap };
}

bool AccountCardDelegate::editorEvent(QEvent* event, QAbstractItemModel* model, const QStyleOptionViewItem& option, const QModelIndex& index)
{
    // The default check box is not painted, so do not let clicks toggle it; activation and the toolbar set the default.
    Q_UNUSED(event)
    Q_UNUSED(model)
    Q_UNUSED(option)
    Q_UNUSED(index)
    return false;
}

void AccountCardDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);

    const auto account = index.data(AccountList::PointerRole).value<MinecraftAccountPtr>();
    const bool isDefault = index.data(Qt::CheckStateRole).toInt() == Qt::Checked;
    const bool selected = option.state & QStyle::State_Selected;
    const bool hovered = option.state & QStyle::State_MouseOver;

    const QRectF card = QRectF(option.rect).adjusted(0.5, 0.5, -0.5, -CardGap - 0.5);
    QColor fill = color(Surface);
    if (selected) {
        fill = color(SurfaceElevated);
    } else if (hovered) {
        fill = color(SurfaceElevated);
        fill.setAlpha(200);
    }
    painter->setPen(QPen(selected ? color(Primary) : color(Border), selected ? 1.5 : 1.0));
    painter->setBrush(fill);
    painter->drawRoundedRect(card, RadiusLarge, RadiusLarge);

    if (isDefault) {
        // accent strip on the default account
        QPainterPath clip;
        clip.addRoundedRect(card, RadiusLarge, RadiusLarge);
        painter->save();
        painter->setClipPath(clip);
        painter->fillRect(QRectF(card.left(), card.top(), 4, card.height()), color(Primary));
        painter->restore();
    }

    // avatar
    const QRectF avatarRect(card.left() + 18, card.center().y() - Avatar / 2.0, Avatar, Avatar);
    QPixmap face;
    if (account) {
        face = account->getFace(Avatar, Avatar);
    }
    if (face.isNull()) {
        face = index.data(Qt::DecorationRole).value<QPixmap>();
    }
    QPainterPath avatarPath;
    avatarPath.addRoundedRect(avatarRect, RadiusMedium, RadiusMedium);
    painter->save();
    painter->setClipPath(avatarPath);
    painter->fillRect(avatarRect, color(SurfaceHover));
    if (!face.isNull()) {
        painter->setRenderHint(QPainter::SmoothPixmapTransform, false);
        painter->drawPixmap(avatarRect.toRect(), face);
    }
    painter->restore();

    const qreal textLeft = avatarRect.right() + 16;
    QFont nameFont = option.font;
    nameFont.setPointSizeF(FontTitle);
    nameFont.setWeight(QFont::DemiBold);
    QFont smallFont = option.font;
    smallFont.setPointSizeF(FontSmall);
    smallFont.setWeight(QFont::DemiBold);

    // right side: default chip
    qreal rightEdge = card.right() - 18;
    if (isDefault) {
        const QString text = tr("DEFAULT");
        const QFontMetrics fm(smallFont);
        const qreal w = fm.horizontalAdvance(text) + 16;
        QColor bg = color(Primary);
        bg.setAlpha(60);
        drawChip(painter, QPointF(rightEdge - w, card.center().y() - (fm.height() + 6) / 2.0), text, color(Text), bg, smallFont);
        rightEdge -= w + 12;
    } else if (hovered || selected) {
        painter->setFont(smallFont);
        painter->setPen(color(TextFaint));
        painter->drawText(QRectF(textLeft, card.top(), rightEdge - textLeft, card.height()), Qt::AlignRight | Qt::AlignVCenter,
                          tr("Double-click to make default"));
    }

    // name
    const QString name = index.data(Qt::DisplayRole).toString();
    painter->setFont(nameFont);
    painter->setPen(color(Text));
    const QFontMetrics nfm(nameFont);
    const QRectF nameRect(textLeft, card.center().y() - nfm.height() - 1, rightEdge - textLeft, nfm.height());
    painter->drawText(nameRect, Qt::AlignLeft | Qt::AlignVCenter, nfm.elidedText(name, Qt::ElideRight, int(nameRect.width())));

    // type badge and status
    const QString type = index.siblingAtColumn(AccountList::TypeColumn).data(Qt::DisplayRole).toString();
    const QString status = index.siblingAtColumn(AccountList::StatusColumn).data(Qt::DisplayRole).toString();
    const bool msa = account && account->accountType() == AccountType::MSA;
    QColor badgeBg = msa ? color(Primary) : color(SurfaceHover);
    badgeBg.setAlpha(msa ? 50 : 255);
    const QRectF badge = drawChip(painter, QPointF(textLeft, card.center().y() + 4), msa ? tr("Microsoft") : type,
                                  msa ? color(Secondary) : color(TextMuted), badgeBg, smallFont);

    const QColor dot = statusColor(account);
    painter->setPen(Qt::NoPen);
    painter->setBrush(dot);
    painter->drawEllipse(QPointF(badge.right() + 14, badge.center().y()), 3.5, 3.5);
    QFont statusFont = option.font;
    statusFont.setPointSizeF(FontSmall + 0.5);
    painter->setFont(statusFont);
    painter->setPen(color(TextMuted));
    painter->drawText(QRectF(badge.right() + 24, badge.top(), rightEdge - badge.right() - 24, badge.height()), Qt::AlignLeft | Qt::AlignVCenter,
                      status);

    painter->restore();
}

}  // namespace PixelForge
