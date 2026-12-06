#include "ProjectItem.h"

#include <QApplication>

#include <QDebug>
#include <QIcon>
#include <QPainter>
#include <QPainterPath>
#include <QTextLayout>
#include "Common.h"
#include "ui/pixelforge/Tokens.h"

ProjectItemDelegate::ProjectItemDelegate(QWidget* parent) : QStyledItemDelegate(parent) {}

void ProjectItemDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    // PixelForge project row: a rounded card with icon, title, "Installed" pill and a two-line description
    using namespace PixelForge::Tokens;
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);

    QStyleOptionViewItem opt(option);
    initStyleOption(&opt, index);

    const bool isInstalled = index.data(UserDataTypes::INSTALLED).toBool();
    const bool isChecked = opt.checkState == Qt::Checked;
    const bool isSelected = option.state.testFlag(QStyle::State_Selected);
    const bool isHovered = option.state.testFlag(QStyle::State_MouseOver);

    const QStyle* style = opt.widget == nullptr ? QApplication::style() : opt.widget->style();

    // Card
    const QRectF card = QRectF(opt.rect).adjusted(3.5, 2.5, -3.5, -2.5);
    QColor fill = color(Surface);
    if (isSelected) {
        fill = color(Primary);
        fill.setAlpha(40);
    } else if (isHovered) {
        fill = color(SurfaceElevated);
    }
    painter->setPen(QPen(isSelected || isChecked ? color(Primary) : color(Border), 1.0));
    painter->setBrush(fill);
    painter->drawRoundedRect(card, RadiusMedium, RadiusMedium);

    QRect rect = opt.rect.adjusted(10, 6, -12, -6);

    if (opt.features & QStyleOptionViewItem::HasCheckIndicator) {
        QStyleOptionViewItem checkboxOpt = makeCheckboxStyleOption(opt, style);
        style->drawPrimitive(QStyle::PE_IndicatorItemViewItemCheck, &checkboxOpt, painter, opt.widget);
        rect.setLeft(checkboxOpt.rect.right() + 8);
    }

    // Icon
    int iconSide = qMin(opt.decorationSize.height(), rect.height());
    if (!opt.icon.isNull() && iconSide > 0) {
        const QRect iconRect(rect.left(), rect.top() + (rect.height() - iconSide) / 2, iconSide, iconSide);
        QPainterPath clip;
        clip.addRoundedRect(QRectF(iconRect), RadiusSmall, RadiusSmall);
        painter->save();
        painter->setClipPath(clip, Qt::IntersectClip);
        opt.icon.paint(painter, iconRect);
        painter->restore();
        rect.setLeft(iconRect.right() + 14);
    }

    // Title and "Installed" pill
    QFont titleFont = opt.font;
    titleFont.setPointSizeF(titleFont.pointSizeF() + 1.5);
    titleFont.setWeight(QFont::DemiBold);
    const QFontMetrics titleMetrics(titleFont);
    const int titleHeight = titleMetrics.height();
    const QString title = index.data(UserDataTypes::TITLE).toString();

    QFont pillFont = opt.font;
    pillFont.setPointSizeF(qMax(7.0, pillFont.pointSizeF() - 1.0));
    pillFont.setWeight(QFont::DemiBold);
    const QFontMetrics pillMetrics(pillFont);
    const QString pillText = tr("Installed");
    const int pillWidth = isInstalled ? pillMetrics.horizontalAdvance(pillText) + 16 : 0;

    const int titleTop = rect.top() + 2;
    const QString elidedTitle = titleMetrics.elidedText(title, Qt::ElideRight, rect.width() - (pillWidth > 0 ? pillWidth + 8 : 0));
    painter->setFont(titleFont);
    painter->setPen(color(Text));
    painter->drawText(QRect(rect.left(), titleTop, rect.width(), titleHeight), Qt::AlignLeft | Qt::AlignVCenter, elidedTitle);

    if (isInstalled) {
        const int pillLeft = rect.left() + titleMetrics.horizontalAdvance(elidedTitle) + 8;
        const QRect pill(pillLeft, titleTop + (titleHeight - pillMetrics.height() - 4) / 2, pillWidth, pillMetrics.height() + 4);
        QColor pillFill = color(Success);
        pillFill.setAlpha(40);
        painter->setPen(Qt::NoPen);
        painter->setBrush(pillFill);
        painter->drawRoundedRect(pill, pill.height() / 2.0, pill.height() / 2.0);
        painter->setFont(pillFont);
        painter->setPen(color(Success));
        painter->drawText(pill, Qt::AlignCenter, pillText);
    }

    // Description (up to two lines)
    {
        QString description = index.data(UserDataTypes::DESCRIPTION).toString().simplified();
        painter->setFont(opt.font);
        painter->setPen(color(TextMuted));
        const QFontMetrics metrics(opt.font);
        const int descriptionTop = titleTop + titleHeight + 4;
        const int available = rect.bottom() - descriptionTop;
        const int lines = available >= metrics.height() * 2 ? 2 : 1;

        QTextLayout textLayout(description, opt.font);
        qreal height = 0;
        auto cutText = viewItemTextLayout(textLayout, rect.width(), height);
        QString shown;
        if (!cutText.isEmpty()) {
            shown = cutText.first().second;
            if (cutText.size() > 1) {
                if (lines == 1) {
                    shown = metrics.elidedText(description, Qt::ElideRight, rect.width());
                } else if (cutText.size() > 2) {
                    shown += metrics.elidedText(cutText.at(1).second + QLatin1Char(' ') + cutText.at(2).second, Qt::ElideRight, rect.width());
                } else {
                    shown += cutText.at(1).second;
                }
            }
        }
        painter->drawText(QRect(rect.left(), descriptionTop, rect.width(), lines * metrics.height()), Qt::TextWordWrap | Qt::AlignLeft | Qt::AlignTop,
                          shown);
    }

    painter->restore();
}

bool ProjectItemDelegate::editorEvent(QEvent* event,
                                      QAbstractItemModel* model,
                                      const QStyleOptionViewItem& option,
                                      const QModelIndex& index)
{
    if (!(event->type() == QEvent::MouseButtonRelease || event->type() == QEvent::MouseButtonPress ||
          event->type() == QEvent::MouseButtonDblClick))
        return false;

    auto mouseEvent = (QMouseEvent*)event;

    if (mouseEvent->button() != Qt::LeftButton)
        return false;

    QStyleOptionViewItem opt(option);
    initStyleOption(&opt, index);

    const QStyle* style = opt.widget == nullptr ? QApplication::style() : opt.widget->style();

    const QStyleOptionViewItem checkboxOpt = makeCheckboxStyleOption(opt, style);

    if (!checkboxOpt.rect.contains(mouseEvent->pos().x(), mouseEvent->pos().y()))
        return false;

    // swallow other events
    // (prevents item being selected or double click action triggering)
    if (event->type() != QEvent::MouseButtonRelease)
        return true;

    emit checkboxClicked(index);
    return true;
}

QStyleOptionViewItem ProjectItemDelegate::makeCheckboxStyleOption(const QStyleOptionViewItem& opt, const QStyle* style) const
{
    QStyleOptionViewItem checkboxOpt = opt;

    checkboxOpt.state &= ~QStyle::State_HasFocus;

    if (checkboxOpt.checkState == Qt::Checked)
        checkboxOpt.state |= QStyle::State_On;
    else
        checkboxOpt.state |= QStyle::State_Off;

    QRect checkboxRect = style->subElementRect(QStyle::SE_ItemViewItemCheckIndicator, &checkboxOpt, opt.widget);
    // 5px is the typical top margin for image
    // we don't want the checkboxes to be all over the place :)
    checkboxOpt.rect = QRect(opt.rect.x() + 5, opt.rect.y() + (opt.rect.height() / 2 - checkboxRect.height() / 2), checkboxRect.width(),
                             checkboxRect.height());

    return checkboxOpt;
}
