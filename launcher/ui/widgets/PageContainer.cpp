// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Launcher - Minecraft Launcher
 *  Copyright (C) 2022 Sefa Eyeoglu <contact@scrumplex.net>
 *  Copyright (c) 2022 Jamie Mansfield <jmansfield@cadixdev.org>
 *  Copyright (C) 2023 TheKodeToad <TheKodeToad@proton.me>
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

#include "PageContainer.h"
#include "BuildConfig.h"
#include "PageContainer_p.h"

#include <QDialogButtonBox>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListView>
#include <QPushButton>
#include <QSortFilterProxyModel>
#include <QStackedLayout>
#include <QStyledItemDelegate>
#include <QCoreApplication>
#include <QHash>
#include <QSet>
#include <QUrl>
#include <QVBoxLayout>
#include <utility>

#include "settings/SettingsObject.h"

#include "ui/pixelforge/Polish.h"
#include "ui/widgets/IconLabel.h"

#include "Application.h"
#include "DesktopServices.h"

class PageEntryFilterModel : public QSortFilterProxyModel {
   public:
    explicit PageEntryFilterModel(QObject* parent = nullptr) : QSortFilterProxyModel(parent) {}

   protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex& sourceParent) const override
    {
        const QString pattern = filterRegularExpression().pattern();
        auto* const model = static_cast<PageModel*>(sourceModel());
        auto* const page = model->pages().at(sourceRow);
        if (!page->shouldDisplay()) {
            return false;
        }
        // Regular contents check, then check page-filter.
        return QSortFilterProxyModel::filterAcceptsRow(sourceRow, sourceParent);
    }
};

namespace {
// PixelForge navigation: which category each page belongs to, and a one-line description shown under the page title.
// Pages that are not listed simply have no category heading or description.
struct PageInfo {
    const char* category;
    const char* description;
};

PageInfo pageInfo(const QString& id, bool newInstanceDialog)
{
    static const QHash<QString, PageInfo> pages = {
        { "launcher-settings", { QT_TRANSLATE_NOOP("PageContainer", "General"), QT_TRANSLATE_NOOP("PageContainer", "Updates, folders, user interface and behaviour") } },
        { "appearance-settings", { QT_TRANSLATE_NOOP("PageContainer", "General"), QT_TRANSLATE_NOOP("PageContainer", "Theme, icons and background art") } },
        { "language-settings", { QT_TRANSLATE_NOOP("PageContainer", "General"), QT_TRANSLATE_NOOP("PageContainer", "Display language and translations") } },
        { "minecraft-settings", { QT_TRANSLATE_NOOP("PageContainer", "Game"), QT_TRANSLATE_NOOP("PageContainer", "Game window, launch behaviour and game options") } },
        { "java-settings", { QT_TRANSLATE_NOOP("PageContainer", "Game"), QT_TRANSLATE_NOOP("PageContainer", "Java installations, memory and JVM arguments") } },
        { "accounts", { QT_TRANSLATE_NOOP("PageContainer", "Accounts"), QT_TRANSLATE_NOOP("PageContainer", "Microsoft accounts and offline profiles") } },
        { "apis", { QT_TRANSLATE_NOOP("PageContainer", "Services"), QT_TRANSLATE_NOOP("PageContainer", "Download services, metadata and API keys") } },
        { "proxy-settings", { QT_TRANSLATE_NOOP("PageContainer", "Services"), QT_TRANSLATE_NOOP("PageContainer", "Route launcher traffic through a proxy") } },
        { "external-tools", { QT_TRANSLATE_NOOP("PageContainer", "Services"), QT_TRANSLATE_NOOP("PageContainer", "Profilers and external editors") } },
        { "version", { QT_TRANSLATE_NOOP("PageContainer", "Setup"), QT_TRANSLATE_NOOP("PageContainer", "Minecraft version, mod loader and libraries") } },
        { "managed_pack", { QT_TRANSLATE_NOOP("PageContainer", "Setup"), QT_TRANSLATE_NOOP("PageContainer", "Modpack details and updates") } },
        { "settings", { QT_TRANSLATE_NOOP("PageContainer", "Setup"), QT_TRANSLATE_NOOP("PageContainer", "Settings that override the global defaults for this instance") } },
        { "mods", { QT_TRANSLATE_NOOP("PageContainer", "Content"), QT_TRANSLATE_NOOP("PageContainer", "Mods installed in this instance") } },
        { "coremods", { QT_TRANSLATE_NOOP("PageContainer", "Content"), QT_TRANSLATE_NOOP("PageContainer", "Core mods installed in this instance") } },
        { "nilmods", { QT_TRANSLATE_NOOP("PageContainer", "Content"), QT_TRANSLATE_NOOP("PageContainer", "Nilmods installed in this instance") } },
        { "resourcepacks", { QT_TRANSLATE_NOOP("PageContainer", "Content"), QT_TRANSLATE_NOOP("PageContainer", "Resource packs for this instance") } },
        { "texturepacks", { QT_TRANSLATE_NOOP("PageContainer", "Content"), QT_TRANSLATE_NOOP("PageContainer", "Texture packs for this instance") } },
        { "shaderpacks", { QT_TRANSLATE_NOOP("PageContainer", "Content"), QT_TRANSLATE_NOOP("PageContainer", "Shader packs for this instance") } },
        { "datapacks", { QT_TRANSLATE_NOOP("PageContainer", "Content"), QT_TRANSLATE_NOOP("PageContainer", "Data packs for this world") } },
        { "worlds", { QT_TRANSLATE_NOOP("PageContainer", "Worlds & Media"), QT_TRANSLATE_NOOP("PageContainer", "Single-player worlds") } },
        { "servers", { QT_TRANSLATE_NOOP("PageContainer", "Worlds & Media"), QT_TRANSLATE_NOOP("PageContainer", "Saved multiplayer servers") } },
        { "screenshots", { QT_TRANSLATE_NOOP("PageContainer", "Worlds & Media"), QT_TRANSLATE_NOOP("PageContainer", "Screenshots taken in this instance") } },
        { "console", { QT_TRANSLATE_NOOP("PageContainer", "Diagnostics"), QT_TRANSLATE_NOOP("PageContainer", "Live game output") } },
        { "logs", { QT_TRANSLATE_NOOP("PageContainer", "Diagnostics"), QT_TRANSLATE_NOOP("PageContainer", "Previous game logs and crash reports") } },
        { "notes", { QT_TRANSLATE_NOOP("PageContainer", "Diagnostics"), QT_TRANSLATE_NOOP("PageContainer", "Your notes for this instance") } },
        { "vanilla", { QT_TRANSLATE_NOOP("PageContainer", "Create"), QT_TRANSLATE_NOOP("PageContainer", "Choose a Minecraft version and a mod loader") } },
        { "import", { QT_TRANSLATE_NOOP("PageContainer", "Create"), QT_TRANSLATE_NOOP("PageContainer", "Import an instance or modpack from a file or link") } },
    };
    static const QHash<QString, QString> sources = {
        { "modrinth", "Modrinth" }, { "flame", "CurseForge" }, { "atl", "ATLauncher" }, { "ftb", "FTB" },
        { "legacy_ftb", "FTB Legacy" }, { "import_ftb", "FTB App" }, { "technic", "Technic" },
    };
    if (auto it = pages.constFind(id); it != pages.constEnd()) {
        return it.value();
    }
    if (sources.contains(id)) {
        return { newInstanceDialog ? QT_TRANSLATE_NOOP("PageContainer", "Modpacks") : QT_TRANSLATE_NOOP("PageContainer", "Sources"), nullptr };
    }
    return { nullptr, nullptr };
}
}  // namespace

PageContainer::PageContainer(BasePageProvider* pageProvider, QString defaultId, QWidget* parent)
    : QWidget(parent), m_proxyModel(new PageEntryFilterModel(this)), m_model(new PageModel(this))
{
    createUI();
    useSidebarStyle(true);

    int counter = 0;
    auto pages = pageProvider->getPages();
    for (auto* page : pages) {
        auto* widget = dynamic_cast<QWidget*>(page);
        widget->setParent(this);
        PixelForge::polishLayouts(widget);
        page->stackIndex = m_pageStack->addWidget(widget);
        page->listIndex = counter;
        page->setParentContainer(this);
        counter++;
    }
    m_model->setPages(pages);

    // Navigation categories (only when the dialog has more than one category, otherwise headings are noise)
    {
        bool newInstanceDialog = false;
        for (auto* page : pages) {
            newInstanceDialog = newInstanceDialog || page->id() == QLatin1String("vanilla");
        }
        QHash<QString, QString> categories;
        QSet<QString> distinct;
        for (auto* page : pages) {
            const PageInfo info = pageInfo(page->id(), newInstanceDialog);
            if (info.category) {
                const QString category = QCoreApplication::translate("PageContainer", info.category);
                categories.insert(page->id(), category);
                distinct.insert(category);
            }
        }
        if (distinct.size() > 1) {
            m_model->m_categories = categories;
        }
    }

    m_proxyModel->setSourceModel(m_model);
    m_proxyModel->setFilterCaseSensitivity(Qt::CaseInsensitive);

    m_pageList->setIconSize(QSize(pageIconSize, pageIconSize));
    m_pageList->setSelectionMode(QAbstractItemView::SingleSelection);
    m_pageList->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_pageList->setSizeAdjustPolicy(QAbstractScrollArea::AdjustToContents);
    m_pageList->setModel(m_proxyModel);
    connect(m_pageList->selectionModel(), &QItemSelectionModel::currentRowChanged, this, &PageContainer::currentChanged);
    m_pageStack->setStackingMode(QStackedLayout::StackOne);
    m_pageList->setFocus();
    selectPage(std::move(defaultId));
}

bool PageContainer::selectPage(QString pageId)
{
    // now find what we want to have selected...
    auto* page = m_model->findPageEntryById(pageId);
    QModelIndex index;
    if (page) {
        index = m_proxyModel->mapFromSource(m_model->index(page->listIndex));
    }
    if (!index.isValid()) {
        index = m_proxyModel->index(0, 0);
    }
    if (index.isValid()) {
        m_pageList->setCurrentIndex(index);
        return true;
    }
    return false;
}

BasePage* PageContainer::getPage(QString pageId)
{
    return m_model->findPageEntryById(pageId);
}

BasePage* PageContainer::selectedPage() const
{
    return m_currentPage;
}

const QList<BasePage*>& PageContainer::getPages() const
{
    return m_model->pages();
}

void PageContainer::refreshContainer()
{
    m_proxyModel->invalidate();
    if (!m_currentPage->shouldDisplay()) {
        auto index = m_proxyModel->index(0, 0);
        if (index.isValid()) {
            m_pageList->setCurrentIndex(index);
        } else {
            // FIXME: unhandled corner case: what to do when there's no page to select?
        }
    }
}

void PageContainer::createUI()
{
    // PixelForge layout: a navigation column on the left, then a header, the page and the buttons on the right
    m_pageStack = new QStackedLayout;
    m_pageList = new PageView;
    m_header = new QLabel();
    m_header->setProperty("pfRole", QStringLiteral("pageTitle"));
    m_subtitle = new QLabel();
    m_subtitle->setProperty("pfRole", QStringLiteral("muted"));
    m_subtitle->setWordWrap(true);

    auto* nav = new QWidget(this);
    nav->setObjectName(QStringLiteral("pfPageNav"));
    nav->setAttribute(Qt::WA_StyledBackground, true);
    auto* navLayout = new QVBoxLayout(nav);
    navLayout->setContentsMargins(0, 12, 0, 12);
    navLayout->setSpacing(0);
    navLayout->addWidget(m_pageList);

    auto* headerHLayout = new QVBoxLayout;
    headerHLayout->setSpacing(2);
    headerHLayout->addWidget(m_header);
    headerHLayout->addWidget(m_subtitle);
    headerHLayout->setContentsMargins(24, 20, 24, 14);

    m_pageStack->setContentsMargins(24, 4, 24, 12);
    m_pageStack->addWidget(new QWidget(this));

    m_layout = new QGridLayout;
    m_layout->addLayout(headerHLayout, 0, 1, 1, 1);
    m_layout->addWidget(nav, 0, 0, 3, 1);
    m_layout->addLayout(m_pageStack, 1, 1, 1, 1);
    m_layout->setColumnStretch(1, 4);
    m_layout->setContentsMargins(0, 0, 0, 0);
    m_layout->setSpacing(0);
    setLayout(m_layout);
}

void PageContainer::retranslate()
{
    if (m_currentPage) {
        m_header->setText(m_currentPage->displayName());
    }

    for (auto* page : m_model->pages()) {
        page->retranslate();
    }
}

namespace {
// Footer bar for dialog buttons, separated from the page by a hairline (see "pfPageFooter" in the stylesheet)
QWidget* makeFooter(QWidget* parent, QHBoxLayout*& layout)
{
    auto* footer = new QWidget(parent);
    footer->setObjectName(QStringLiteral("pfPageFooter"));
    footer->setAttribute(Qt::WA_StyledBackground, true);
    layout = new QHBoxLayout(footer);
    layout->setContentsMargins(24, 12, 24, 14);
    return footer;
}
}  // namespace

void PageContainer::addButtons(QWidget* buttons)
{
    QHBoxLayout* layout = nullptr;
    QWidget* footer = makeFooter(this, layout);
    buttons->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(buttons);
    m_layout->addWidget(footer, 2, 1, 1, 2);
}

void PageContainer::addButtons(QLayout* buttons)
{
    QHBoxLayout* layout = nullptr;
    QWidget* footer = makeFooter(this, layout);
    layout->addLayout(buttons);
    m_layout->addWidget(footer, 2, 1, 1, 2);
}

void PageContainer::useSidebarStyle(bool sidebar)
{
    m_pageList->setProperty("_kde_side_panel_view", sidebar);
}

void PageContainer::showPage(int row)
{
    if (m_currentPage) {
        m_currentPage->closed();
        if (m_saveOnPageChange) {
            m_currentPage->apply();
        }
    }
    if (row != -1) {
        m_currentPage = m_model->pages().at(row);
    } else {
        m_currentPage = nullptr;
    }
    if (m_currentPage) {
        m_pageStack->setCurrentIndex(m_currentPage->stackIndex);
        m_header->setText(m_currentPage->displayName());
        {
            const PageInfo info = pageInfo(m_currentPage->id(), false);
            m_subtitle->setText(info.description ? QCoreApplication::translate("PageContainer", info.description) : QString());
            m_subtitle->setVisible(info.description != nullptr);
        }
        m_currentPage->opened();
    } else {
        m_pageStack->setCurrentIndex(0);
        m_header->setText(QString());
    }
}

void PageContainer::help()
{
    if (m_currentPage) {
        QString pageId = m_currentPage->helpPage();
        if (pageId.isEmpty()) {
            return;
        }
        DesktopServices::openUrl(QUrl(BuildConfig.HELP_URL.arg(pageId)));
    }
}

void PageContainer::currentChanged(const QModelIndex& current)
{
    int selectedIndex = current.isValid() ? m_proxyModel->mapToSource(current).row() : -1;

    Q_ASSERT(selectedIndex < m_model->pages().size() && selectedIndex >= 0);

    auto* selected = m_model->pages().at(selectedIndex);
    auto* previous = m_currentPage;

    emit selectedPageChanged(previous, selected);

    showPage(selectedIndex);
}

bool PageContainer::prepareToClose()
{
    if (!m_saveOnPageChange && !saveAll()) {
        return false;
    }
    if (m_currentPage) {
        if (m_saveOnPageChange) {
            // NOTE: we only need to save the current page if we're saving on page change
            m_currentPage->apply();
        }
        m_currentPage->closed();
    }
    return true;
}

bool PageContainer::saveAll()
{
    for (auto* page : m_model->pages()) {
        if (!page->apply()) {
            return false;
        }
    }
    return true;
}

void PageContainer::changeEvent(QEvent* event)
{
    if (event->type() == QEvent::LanguageChange) {
        retranslate();
    }
    QWidget::changeEvent(event);
}
