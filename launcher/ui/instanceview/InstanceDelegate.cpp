// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Launcher - Minecraft Launcher
 *  Copyright (C) 2022 Sefa Eyeoglu <contact@scrumplex.net>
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
 *
 * This file incorporates work covered by the following copyright and
 * permission notice:
 *
 *      Copyright 2013-2021 MultiMC Contributors
 *
 *      Licensed under the Apache License, Version 2.0 (the "License");
 *      you may not use this file except in compliance with the License.
 *      You may obtain a copy of the License at
 *
 *          http://www.apache.org/licenses/LICENSE-2.0
 *
 *      Unless required by applicable law or agreed to in writing, software
 *      distributed under the License is distributed on an "AS IS" BASIS,
 *      WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *      See the License for the specific language governing permissions and
 *      limitations under the License.
 */

#include "InstanceDelegate.h"
#include <QApplication>
#include <QDateTime>
#include <QLocale>
#include <QDebug>
#include <QPainter>
#include <QTextLayout>
#include <QTextOption>
#include <QtMath>

#include <QIcon>
#include <QTextEdit>
#include "BaseInstance.h"
#include "InstanceList.h"
#include "ui/pixelforge/Tokens.h"

ListViewDelegate::ListViewDelegate(QObject* parent) : QStyledItemDelegate(parent) {}

namespace {
// PixelForge instance card geometry (px)
constexpr int CardWidth = 176;
constexpr int CardHeight = 214;
constexpr int CardRadius = PixelForge::Tokens::RadiusLarge;
constexpr int ArtInset = 8;
constexpr int ArtHeight = 120;
constexpr int CardIconSize = 64;
constexpr int TextPadding = 12;

QString relativeLastPlayed(qint64 lastLaunchMs)
{
    if (lastLaunchMs <= 0) {
        return QObject::tr("Never played");
    }
    const auto last = QDateTime::fromMSecsSinceEpoch(lastLaunchMs);
    const qint64 secs = last.secsTo(QDateTime::currentDateTime());
    if (secs < 60) {
        return QObject::tr("Played just now");
    }
    if (secs < 3600) {
        return QObject::tr("Played %1 min ago").arg(secs / 60);
    }
    if (secs < 86400) {
        return QObject::tr("Played %1 h ago").arg(secs / 3600);
    }
    const qint64 days = secs / 86400;
    if (days == 1) {
        return QObject::tr("Played yesterday");
    }
    if (days < 30) {
        return QObject::tr("Played %1 days ago").arg(days);
    }
    return QObject::tr("Played %1").arg(QLocale().toString(last.date(), QLocale::ShortFormat));
}

QRect cardArtRect(const QRect& card)
{
    return QRect(card.left() + ArtInset, card.top() + ArtInset, card.width() - 2 * ArtInset, ArtHeight);
}

QRect cardNameRect(const QRect& card)
{
    const int top = card.top() + ArtInset + ArtHeight + 10;
    return QRect(card.left() + TextPadding, top, card.width() - 2 * TextPadding, card.bottom() - top - 26);
}

void drawStatusPill(QPainter* painter, const QRect& art, const QString& text, const QColor& accent)
{
    QFont font = painter->font();
    font.setPointSizeF(qMax(7.0, font.pointSizeF() - 1.5));
    font.setWeight(QFont::DemiBold);
    const QFontMetrics metrics(font);
    const int dot = 6;
    const QRect pill(art.left() + 8, art.top() + 8, metrics.horizontalAdvance(text) + dot + 20, metrics.height() + 6);
    QColor fill(PixelForge::Tokens::color(PixelForge::Tokens::Background));
    fill.setAlpha(210);
    painter->setPen(Qt::NoPen);
    painter->setBrush(fill);
    painter->drawRoundedRect(pill, pill.height() / 2.0, pill.height() / 2.0);
    painter->setBrush(accent);
    painter->drawEllipse(QRectF(pill.left() + 8, pill.center().y() - dot / 2.0 + 0.5, dot, dot));
    painter->setFont(font);
    painter->setPen(PixelForge::Tokens::color(PixelForge::Tokens::Text));
    painter->drawText(pill.adjusted(dot + 12, 0, 0, 0), Qt::AlignVCenter | Qt::AlignLeft, text);
}
}  // namespace

void ListViewDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    using namespace PixelForge::Tokens;
    QStyleOptionViewItem opt = option;
    initStyleOption(&opt, index);

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setClipRect(opt.rect);

    const bool selected = opt.state.testFlag(QStyle::State_Selected);
    const bool hovered = opt.state.testFlag(QStyle::State_MouseOver);
    const bool enabled = opt.state.testFlag(QStyle::State_Enabled);
    auto* instance = static_cast<BaseInstance*>(index.data(InstanceList::InstancePointerRole).value<void*>());

    // Card body
    const QRectF card = QRectF(opt.rect).adjusted(1, 1, -1, -1);
    QColor body = color(Surface);
    if (hovered && !selected) {
        body = color(SurfaceElevated);
    }
    painter->setPen(QPen(selected ? color(Primary) : (hovered ? color(BorderStrong) : color(Border)), selected ? 2.0 : 1.0));
    painter->setBrush(body);
    painter->drawRoundedRect(card, CardRadius, CardRadius);

    // Art area: dark violet gradient with a soft glow behind the instance icon
    const QRect art = cardArtRect(opt.rect);
    {
        QLinearGradient gradient(art.topLeft(), art.bottomLeft());
        const bool tokens = PixelForge::Tokens::pixelForgeThemeActiveFlag();
        gradient.setColorAt(0.0, tokens ? QColor(0x2A, 0x20, 0x45) : color(SurfaceHover));
        gradient.setColorAt(1.0, tokens ? QColor(0x16, 0x13, 0x22) : color(SurfaceElevated));
        painter->setPen(Qt::NoPen);
        painter->setBrush(gradient);
        painter->drawRoundedRect(art, RadiusMedium, RadiusMedium);

        QRadialGradient glow(art.center(), art.height() * 0.62);
        QColor glowColor = color(Primary);
        glowColor.setAlpha(selected || hovered ? 90 : 55);
        glow.setColorAt(0.0, glowColor);
        glow.setColorAt(1.0, Qt::transparent);
        painter->setBrush(glow);
        painter->drawRoundedRect(art, RadiusMedium, RadiusMedium);
    }

    QIcon::Mode mode = enabled ? QIcon::Normal : QIcon::Disabled;
    const QRect iconRect(art.center().x() - CardIconSize / 2 + 1, art.center().y() - CardIconSize / 2 + 1, CardIconSize, CardIconSize);
    opt.icon.paint(painter, iconRect, Qt::AlignCenter, mode, QIcon::Off);

    if (instance) {
        if (instance->isRunning()) {
            drawStatusPill(painter, art, QObject::tr("Running"), color(Success));
        } else if (instance->hasCrashed() || instance->hasVersionBroken()) {
            drawStatusPill(painter, art, QObject::tr("Needs attention"), color(Danger));
        }
    }

    // Name (up to two lines)
    QFont nameFont = opt.font;
    nameFont.setWeight(QFont::DemiBold);
    painter->setFont(nameFont);
    painter->setPen(enabled ? color(Text) : color(TextFaint));
    const QRect nameRect = cardNameRect(opt.rect);
    const QFontMetrics nameMetrics(nameFont);
    QString name = index.data(Qt::DisplayRole).toString();
    QTextLayout layout(name, nameFont);
    QTextOption textOption;
    textOption.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
    layout.setTextOption(textOption);
    layout.beginLayout();
    qreal y = 0;
    QList<QTextLine> lines;
    while (lines.size() < 2) {
        QTextLine line = layout.createLine();
        if (!line.isValid()) {
            break;
        }
        line.setLineWidth(nameRect.width());
        line.setPosition(QPointF(0, y));
        y += line.height();
        lines.append(line);
    }
    layout.endLayout();
    for (int i = 0; i < lines.size(); ++i) {
        const QTextLine& line = lines.at(i);
        const QPointF pos(nameRect.left(), nameRect.top() + line.y());
        const bool truncated = i == lines.size() - 1 && line.textStart() + line.textLength() < name.length();
        if (truncated) {
            const QString rest = name.mid(line.textStart());
            painter->drawText(QRectF(pos, QSizeF(nameRect.width(), line.height())), Qt::AlignLeft | Qt::AlignTop,
                              nameMetrics.elidedText(rest, Qt::ElideRight, nameRect.width()));
        } else {
            line.draw(painter, pos);
        }
    }

    // Subtitle: last played
    if (instance) {
        QFont metaFont = opt.font;
        metaFont.setPointSizeF(qMax(7.0, metaFont.pointSizeF() - 1.0));
        painter->setFont(metaFont);
        painter->setPen(color(TextMuted));
        const QRect metaRect(opt.rect.left() + TextPadding, opt.rect.bottom() - 30, opt.rect.width() - 2 * TextPadding, 20);
        painter->drawText(metaRect, Qt::AlignLeft | Qt::AlignVCenter,
                          QFontMetrics(metaFont).elidedText(relativeLastPlayed(instance->lastLaunch()), Qt::ElideRight, metaRect.width()));
    }

    // Keyboard focus
    if (opt.state.testFlag(QStyle::State_HasFocus) && !selected) {
        painter->setPen(QPen(color(Secondary), 1.0, Qt::DashLine));
        painter->setBrush(Qt::NoBrush);
        painter->drawRoundedRect(card.adjusted(2, 2, -2, -2), CardRadius - 2, CardRadius - 2);
    }

    painter->restore();
}

QSize ListViewDelegate::sizeHint([[maybe_unused]] const QStyleOptionViewItem& option, [[maybe_unused]] const QModelIndex& index) const
{
    return { CardWidth, CardHeight };
}

class NoReturnTextEdit : public QTextEdit {
    Q_OBJECT
   public:
    explicit NoReturnTextEdit(QWidget* parent) : QTextEdit(parent)
    {
        setTextInteractionFlags(Qt::TextEditorInteraction);
        setHorizontalScrollBarPolicy(Qt::ScrollBarPolicy::ScrollBarAlwaysOff);
        setVerticalScrollBarPolicy(Qt::ScrollBarPolicy::ScrollBarAlwaysOff);
    }
    bool event(QEvent* event) override
    {
        auto eventType = event->type();
        if (eventType == QEvent::KeyPress || eventType == QEvent::KeyRelease) {
            QKeyEvent* keyEvent = static_cast<QKeyEvent*>(event);
            auto key = keyEvent->key();
            if ((key == Qt::Key_Return || key == Qt::Key_Enter) && eventType == QEvent::KeyPress) {
                emit editingDone();
                return true;
            }
            if (key == Qt::Key_Tab) {
                return true;
            }
        }
        return QTextEdit::event(event);
    }
   signals:
    void editingDone();
};

void ListViewDelegate::updateEditorGeometry(QWidget* editor,
                                            const QStyleOptionViewItem& option,
                                            [[maybe_unused]] const QModelIndex& index) const
{
    // Rename in place over the card's name area
    editor->setGeometry(cardNameRect(option.rect).adjusted(-4, -4, 4, 4));
}

void ListViewDelegate::setEditorData(QWidget* editor, const QModelIndex& index) const
{
    auto text = index.data(Qt::EditRole).toString();
    QTextEdit* realEditor = qobject_cast<NoReturnTextEdit*>(editor);
    realEditor->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    realEditor->append(text);
    realEditor->selectAll();
    realEditor->document()->clearUndoRedoStacks();
}

void ListViewDelegate::setModelData(QWidget* editor, QAbstractItemModel* model, const QModelIndex& index) const
{
    QTextEdit* realEditor = qobject_cast<NoReturnTextEdit*>(editor);
    QString text = realEditor->toPlainText();
    const auto before = model->data(index).toString();
    if (model->setData(index, text)) {
        emit textChanged(before, model->data(index).toString());
    }
}

QWidget* ListViewDelegate::createEditor(QWidget* parent,
                                        [[maybe_unused]] const QStyleOptionViewItem& option,
                                        [[maybe_unused]] const QModelIndex& index) const
{
    auto editor = new NoReturnTextEdit(parent);
    connect(editor, &NoReturnTextEdit::editingDone, this, &ListViewDelegate::editingDone);
    return editor;
}

void ListViewDelegate::editingDone()
{
    NoReturnTextEdit* editor = qobject_cast<NoReturnTextEdit*>(sender());
    emit commitData(editor);
    emit closeEditor(editor);
}

#include "InstanceDelegate.moc"
