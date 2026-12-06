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

#include "Polish.h"

#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QLayout>
#include <QWidget>

#include "Tokens.h"

namespace PixelForge {

void polishLayouts(QWidget* root)
{
    if (!root) {
        return;
    }
    const auto layouts = root->findChildren<QLayout*>();
    for (auto* layout : layouts) {
        if (auto* form = qobject_cast<QFormLayout*>(layout)) {
            form->setVerticalSpacing(qMax(form->verticalSpacing(), Tokens::Space3 - 2));
            form->setHorizontalSpacing(qMax(form->horizontalSpacing(), Tokens::Space4));
            form->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        } else if (auto* grid = qobject_cast<QGridLayout*>(layout)) {
            grid->setVerticalSpacing(qMax(grid->verticalSpacing(), Tokens::Space2));
            grid->setHorizontalSpacing(qMax(grid->horizontalSpacing(), Tokens::Space3));
        }
        // Group boxes are drawn as cards: give their content room to breathe
        if (auto* box = qobject_cast<QGroupBox*>(layout->parentWidget()); box && box->layout() == layout) {
            layout->setContentsMargins(Tokens::Space4, Tokens::Space3, Tokens::Space4, Tokens::Space4);
        }
    }
}

}  // namespace PixelForge
