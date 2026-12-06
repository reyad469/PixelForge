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

#include "PageHeader.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QVBoxLayout>

#include "Tokens.h"

namespace PixelForge {

PageHeader::PageHeader(const QString& title, const QString& subtitle, QWidget* parent) : QWidget(parent)
{
    using namespace Tokens;
    setObjectName(QStringLiteral("pfPageHeader"));
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(Space5, Space4 + 2, Space5, Space4);
    layout->setSpacing(Space3);

    auto* texts = new QVBoxLayout;
    texts->setSpacing(2);
    m_title = new QLabel(title, this);
    m_title->setProperty("pfRole", QStringLiteral("pageTitle"));
    m_subtitle = new QLabel(subtitle, this);
    m_subtitle->setProperty("pfRole", QStringLiteral("muted"));
    m_subtitle->setVisible(!subtitle.isEmpty());
    texts->addWidget(m_title);
    texts->addWidget(m_subtitle);
    layout->addLayout(texts, 1);

    m_trailing = new QHBoxLayout;
    m_trailing->setSpacing(Space2);
    layout->addLayout(m_trailing);
}

void PageHeader::setTitle(const QString& title)
{
    m_title->setText(title);
}

void PageHeader::setSubtitle(const QString& subtitle)
{
    m_subtitle->setText(subtitle);
    m_subtitle->setVisible(!subtitle.isEmpty());
}

void PageHeader::addTrailingWidget(QWidget* widget)
{
    m_trailing->addWidget(widget);
}

void PageHeader::paintEvent(QPaintEvent*)
{
    // Hairline separator under the header
    QPainter painter(this);
    painter.fillRect(QRect(0, height() - 1, width(), 1), Tokens::color(Tokens::Border));
}

}  // namespace PixelForge
