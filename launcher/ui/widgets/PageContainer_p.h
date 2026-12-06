/* Copyright 2013-2021 MultiMC Contributors
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#pragma once

#include <QEvent>
#include <QHash>
#include <QListView>
#include <QIcon>
#include <QPainter>
#include <QScrollBar>
#include <QStyledItemDelegate>

#include "ui/pixelforge/Tokens.h"

class BasePage;
const int pageIconSize = 24;
//! Model role holding the navigation category of a page (PixelForge grouped navigation)
const int PageCategoryRole = Qt::UserRole + 1;
//! Height of a category heading drawn above the first page of a category
const int PageCategoryHeading = 30;

inline bool pageStartsCategory(const QModelIndex& index)
{
    const QString category = index.data(PageCategoryRole).toString();
    if (category.isEmpty()) {
        return false;
    }
    if (index.row() == 0) {
        return true;
    }
    return index.sibling(index.row() - 1, 0).data(PageCategoryRole).toString() != category;
}

// PixelForge navigation item for paged dialogs (settings, instance editor, new instance...)
class PageViewDelegate : public QStyledItemDelegate {
   public:
    PageViewDelegate(QObject* parent) : QStyledItemDelegate(parent) {}
    QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const override
    {
        QSize size = QStyledItemDelegate::sizeHint(option, index);
        size.setHeight(qMax(size.height(), 38) + (pageStartsCategory(index) ? PageCategoryHeading : 0));
        size.setWidth(size.width() + 28);
        return size;
    }
    void paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override
    {
        using namespace PixelForge::Tokens;
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        QRect itemRect = option.rect;
        if (pageStartsCategory(index)) {
            // Category heading
            QFont headingFont = option.font;
            headingFont.setPointSizeF(qMax(7.0, headingFont.pointSizeF() - 1.0));
            headingFont.setWeight(QFont::DemiBold);
            headingFont.setCapitalization(QFont::AllUppercase);
            headingFont.setLetterSpacing(QFont::AbsoluteSpacing, 0.6);
            painter->setFont(headingFont);
            painter->setPen(color(TextFaint));
            const QRect headingRect(option.rect.left() + 18, option.rect.top() + 6, option.rect.width() - 30, PageCategoryHeading - 6);
            painter->drawText(headingRect, Qt::AlignLeft | Qt::AlignVCenter, index.data(PageCategoryRole).toString());
            itemRect.setTop(itemRect.top() + PageCategoryHeading);
        }
        const QRectF box = QRectF(itemRect).adjusted(6.5, 1.5, -6.5, -1.5);
        const bool selected = option.state.testFlag(QStyle::State_Selected);
        const bool hovered = option.state.testFlag(QStyle::State_MouseOver);
        if (selected) {
            QColor fill = color(Primary);
            fill.setAlpha(46);
            painter->setPen(Qt::NoPen);
            painter->setBrush(fill);
            painter->drawRoundedRect(box, RadiusMedium, RadiusMedium);
            painter->fillRect(QRectF(box.left(), box.top() + box.height() * 0.28, 3, box.height() * 0.44), color(Primary));
        } else if (hovered) {
            painter->setPen(Qt::NoPen);
            QColor hoverFill = color(Text);
            hoverFill.setAlpha(14);
            painter->setBrush(hoverFill);
            painter->drawRoundedRect(box, RadiusMedium, RadiusMedium);
        }
        const int iconSize = 18;
        const QRect iconRect(static_cast<int>(box.left()) + 12, itemRect.center().y() - iconSize / 2 + 1, iconSize, iconSize);
        const QIcon icon = index.data(Qt::DecorationRole).value<QIcon>();
        icon.paint(painter, iconRect, Qt::AlignCenter, option.state.testFlag(QStyle::State_Enabled) ? QIcon::Normal : QIcon::Disabled);
        QFont font = option.font;
        if (selected) {
            font.setWeight(QFont::DemiBold);
        }
        painter->setFont(font);
        painter->setPen(selected || hovered ? color(Text) : color(TextMuted));
        const QRect textRect(iconRect.right() + 11, itemRect.top(), static_cast<int>(box.right()) - iconRect.right() - 19, itemRect.height());
        painter->drawText(textRect, Qt::AlignVCenter | Qt::AlignLeft,
                          QFontMetrics(font).elidedText(index.data(Qt::DisplayRole).toString(), Qt::ElideRight, textRect.width()));
        painter->restore();
    }
};

class PageModel : public QAbstractListModel {
   public:
    PageModel(QObject* parent = 0) : QAbstractListModel(parent)
    {
        QPixmap empty(pageIconSize, pageIconSize);
        empty.fill(Qt::transparent);
        m_emptyIcon = QIcon(empty);
    }
    virtual ~PageModel() {}

    int rowCount(const QModelIndex& parent = QModelIndex()) const { return parent.isValid() ? 0 : m_pages.size(); }
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const
    {
        switch (role) {
            case Qt::DisplayRole:
                return m_pages.at(index.row())->displayName();
            case Qt::DecorationRole: {
                QIcon icon = m_pages.at(index.row())->icon();
                if (icon.isNull())
                    icon = m_emptyIcon;
                // HACK: fixes icon stretching on windows. TODO: report Qt bug for this
                return QIcon(icon.pixmap(QSize(48, 48)));
            }
            case PageCategoryRole:
                return m_categories.value(m_pages.at(index.row())->id());
        }
        return QVariant();
    }

    void setPages(const QList<BasePage*>& pages)
    {
        beginResetModel();
        m_pages = pages;
        endResetModel();
    }
    const QList<BasePage*>& pages() const { return m_pages; }

    BasePage* findPageEntryById(QString id)
    {
        for (auto page : m_pages) {
            if (page->id() == id)
                return page;
        }
        return nullptr;
    }

    QList<BasePage*> m_pages;
    QHash<QString, QString> m_categories;
    QIcon m_emptyIcon;
};

class PageView : public QListView {
   public:
    PageView(QWidget* parent = 0) : QListView(parent)
    {
        setSizePolicy(QSizePolicy::MinimumExpanding, QSizePolicy::Expanding);
        setItemDelegate(new PageViewDelegate(this));
        setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        setObjectName(QStringLiteral("pfPageNavList"));
        setFrameShape(QFrame::NoFrame);
        setMouseTracking(true);
        viewport()->setAttribute(Qt::WA_Hover);
    }

    virtual QSize sizeHint() const
    {
        int width = qMax(196, sizeHintForColumn(0) + frameWidth() * 2 + 5);
        if (verticalScrollBar()->isVisible())
            width += verticalScrollBar()->width();
        return QSize(width, 100);
    }

    virtual bool eventFilter(QObject* obj, QEvent* event)
    {
        if (obj == verticalScrollBar() && (event->type() == QEvent::Show || event->type() == QEvent::Hide))
            updateGeometry();
        return QListView::eventFilter(obj, event);
    }
};
