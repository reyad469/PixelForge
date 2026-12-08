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

#include "PixelForgeTheme.h"

#include <QObject>

#include <utility>

#include "Tokens.h"

namespace {

// Stylesheet template. @name@ placeholders are replaced with values from Tokens.h.
// Custom-painted PixelForge widgets (sidebar, nav buttons) are not styled here.
constexpr auto s_styleSheet = R"QSS(
QMainWindow, QDialog, QWizard {
    background: @bg@;
}

QToolTip {
    background: @elevated@;
    color: @text@;
    border: 1px solid @borderStrong@;
    border-radius: 6px;
    padding: 6px 8px;
}

/* ---------- Menus ---------- */
QMenuBar {
    background: @sidebar@;
    border-bottom: 1px solid @border@;
}
QMenuBar::item {
    padding: 6px 10px;
    border-radius: 6px;
    background: transparent;
}
QMenuBar::item:selected {
    background: @hoverWash@;
}
QMenu {
    background: @elevated@;
    border: 1px solid @border@;
    border-radius: 8px;
    padding: 6px;
}
QMenu::item {
    padding: 6px 24px 6px 30px;
    border-radius: 6px;
    color: @text@;
}
QMenu::item:selected {
    background: @primarySoft@;
}
QMenu::item:disabled {
    color: @textFaint@;
}
QMenu::icon {
    padding-left: 8px;
}
QMenu::separator {
    height: 1px;
    background: @border@;
    margin: 6px 4px;
}

/* ---------- Buttons ---------- */
QPushButton {
    background: @elevated@;
    color: @text@;
    border: 1px solid @border@;
    border-radius: 6px;
    padding: 6px 14px;
    min-height: 18px;
}
QPushButton:hover {
    background: @surfaceHover@;
    border-color: @borderStrong@;
}
QPushButton:pressed {
    background: @surface@;
}
QPushButton:checked {
    background: @primarySoft@;
    border-color: @primary@;
}
QPushButton:disabled {
    background: @surface@;
    color: @textFaint@;
    border-color: @border@;
}
QPushButton:default, QPushButton[pfRole="primary"] {
    background: @primary@;
    border-color: @primary@;
    color: #FFFFFF;
}
QPushButton:default:hover, QPushButton[pfRole="primary"]:hover {
    background: @primaryHover@;
    border-color: @primaryHover@;
}
QPushButton:default:pressed, QPushButton[pfRole="primary"]:pressed {
    background: @primaryPressed@;
}
QPushButton:default:disabled, QPushButton[pfRole="primary"]:disabled {
    background: @surface@;
    border-color: @border@;
    color: @textFaint@;
}

QToolButton {
    background: transparent;
    color: @text@;
    border: 1px solid transparent;
    border-radius: 6px;
    padding: 4px 6px;
}
QToolButton:hover {
    background: @hoverWash@;
}
QToolButton:pressed, QToolButton:checked {
    background: @primarySoft@;
}
QToolButton:disabled {
    color: @textFaint@;
}

/* ---------- Inputs ---------- */
QLineEdit, QPlainTextEdit, QTextEdit, QSpinBox, QDoubleSpinBox, QComboBox, QKeySequenceEdit {
    background: @input@;
    color: @text@;
    border: 1px solid @border@;
    border-radius: 6px;
    padding: 5px 8px;
    selection-background-color: @primary@;
    selection-color: #FFFFFF;
}
QLineEdit:hover, QPlainTextEdit:hover, QTextEdit:hover, QSpinBox:hover, QDoubleSpinBox:hover, QComboBox:hover {
    border-color: @borderStrong@;
}
QLineEdit:focus, QPlainTextEdit:focus, QTextEdit:focus, QSpinBox:focus, QDoubleSpinBox:focus, QComboBox:focus {
    border-color: @primary@;
}
QLineEdit:disabled, QSpinBox:disabled, QDoubleSpinBox:disabled, QComboBox:disabled {
    color: @textFaint@;
    background: @surface@;
}
QTextBrowser {
    background: @surface@;
}
QComboBox {
    padding-right: 26px;
}
QComboBox::drop-down {
    border: none;
    width: 24px;
}
QComboBox::down-arrow {
    image: url(theme:chevron-down.svg);
    width: 12px;
    height: 12px;
}
QComboBox QAbstractItemView {
    background: @elevated@;
    border: 1px solid @border@;
    border-radius: 6px;
    padding: 4px;
    outline: 0;
    selection-background-color: @primarySoft@;
}
QSpinBox, QDoubleSpinBox {
    padding-right: 22px;
}
QSpinBox::up-button, QDoubleSpinBox::up-button, QSpinBox::down-button, QDoubleSpinBox::down-button {
    border: none;
    width: 20px;
    background: transparent;
}
QSpinBox::up-arrow, QDoubleSpinBox::up-arrow {
    image: url(theme:chevron-up.svg);
    width: 10px;
    height: 10px;
}
QSpinBox::down-arrow, QDoubleSpinBox::down-arrow {
    image: url(theme:chevron-down.svg);
    width: 10px;
    height: 10px;
}
QCheckBox, QRadioButton {
    spacing: 8px;
}

/* ---------- Item views ---------- */
QListView, QTreeView, QTableView, QListWidget, QTreeWidget, QTableWidget, QColumnView {
    background: @surface@;
    alternate-background-color: #1C1A29;
    border: 1px solid @border@;
    border-radius: 8px;
    outline: 0;
}
QListView::item, QTreeView::item, QTableView::item {
    padding: 4px;
}
QListView::item:hover, QTreeView::item:hover, QTableView::item:hover {
    background: @hoverWash@;
}
QListView::item:selected, QTreeView::item:selected, QTableView::item:selected {
    background: @primarySoft@;
    color: @text@;
}
QHeaderView {
    background: transparent;
}
QHeaderView::section {
    background: @surface@;
    color: @textMuted@;
    border: none;
    border-bottom: 1px solid @border@;
    padding: 6px 8px;
}
QTableCornerButton::section {
    background: @surface@;
    border: none;
}

/* The instance grid sits directly on the window background */
InstanceView {
    background: @bg@;
    border: none;
}

/* ---------- Tabs ---------- */
QTabWidget::pane {
    border: 1px solid @border@;
    border-radius: 8px;
    top: -1px;
    background: @surface@;
}
QTabBar::tab {
    background: transparent;
    color: @textMuted@;
    padding: 8px 14px;
    border: none;
    border-bottom: 2px solid transparent;
}
QTabBar::tab:hover {
    color: @text@;
}
QTabBar::tab:selected {
    color: @text@;
    border-bottom: 2px solid @primary@;
}

/* ---------- Containers ---------- */
QGroupBox {
    border: 1px solid @border@;
    border-radius: 8px;
    margin-top: 14px;
    padding: 12px 8px 8px 8px;
}
QGroupBox::title {
    subcontrol-origin: margin;
    left: 10px;
    padding: 0 4px;
    color: @secondary@;
}
QToolBar {
    background: @sidebar@;
    border: none;
    spacing: 4px;
    padding: 6px;
}
QToolBar::separator {
    background: @border@;
    width: 1px;
    height: 1px;
    margin: 4px;
}
QStatusBar {
    background: @sidebar@;
    color: @textMuted@;
    border-top: 1px solid @border@;
}
QStatusBar::item {
    border: none;
}
QSplitter::handle {
    background: @border@;
}

/* ---------- Scroll bars ---------- */
QScrollBar:vertical {
    background: transparent;
    width: 10px;
    margin: 2px;
}
QScrollBar:horizontal {
    background: transparent;
    height: 10px;
    margin: 2px;
}
QScrollBar::handle:vertical, QScrollBar::handle:horizontal {
    background: @borderStrong@;
    border-radius: 3px;
}
QScrollBar::handle:vertical {
    min-height: 28px;
}
QScrollBar::handle:horizontal {
    min-width: 28px;
}
QScrollBar::handle:vertical:hover, QScrollBar::handle:horizontal:hover {
    background: #5A4F78;
}
QScrollBar::add-line, QScrollBar::sub-line {
    width: 0px;
    height: 0px;
}
QScrollBar::add-page, QScrollBar::sub-page {
    background: none;
}

/* ---------- Progress and sliders ---------- */
QProgressBar {
    background: @input@;
    border: 1px solid @border@;
    border-radius: 6px;
    text-align: center;
    color: @text@;
    min-height: 14px;
}
QProgressBar::chunk {
    background: @primary@;
    border-radius: 5px;
}
QSlider::groove:horizontal {
    height: 4px;
    background: @border@;
    border-radius: 2px;
}
QSlider::sub-page:horizontal {
    background: @primary@;
    border-radius: 2px;
}
QSlider::handle:horizontal {
    background: @text@;
    border: 3px solid @primary@;
    width: 10px;
    height: 10px;
    margin: -6px 0;
    border-radius: 8px;
}

/* ---------- Text roles ---------- */
QLabel[pfRole="muted"] {
    color: @textMuted@;
}
QLabel[pfRole="title"] {
    font-size: 15pt;
    font-weight: 600;
}
)QSS";

// PixelForge component styles (kept separate from the base widget styles above; MSVC limits literal length)
constexpr auto s_componentStyleSheet = R"QSS(
/* ---------- Text roles ---------- */
QLabel[pfRole="pageTitle"] {
    color: @text@;
    font-size: 16pt;
    font-weight: 700;
}
QLabel[pfRole="section"] {
    color: @textFaint@;
    font-size: 8pt;
    font-weight: 600;
    padding: 4px 4px 2px 4px;
}
QLabel[pfRole="danger"] {
    color: @danger@;
}
QLabel[pfRole="success"] {
    color: @success@;
}

/* ---------- Check boxes and radio buttons ---------- */
QCheckBox::indicator, QRadioButton::indicator, QGroupBox::indicator {
    width: 16px;
    height: 16px;
    background: @input@;
    border: 1px solid @borderStrong@;
}
QCheckBox::indicator, QGroupBox::indicator {
    border-radius: 4px;
}
QRadioButton::indicator {
    border-radius: 9px;
}
QCheckBox::indicator:hover, QRadioButton::indicator:hover, QGroupBox::indicator:hover {
    border-color: @secondary@;
}
QCheckBox::indicator:checked, QGroupBox::indicator:checked {
    background: @primary@;
    border-color: @primary@;
    image: url(theme:check.svg);
}
QCheckBox::indicator:indeterminate {
    background: @primarySoft@;
    border-color: @primary@;
}
QRadioButton::indicator:checked {
    border: 5px solid @primary@;
    background: @text@;
}
QCheckBox::indicator:disabled, QRadioButton::indicator:disabled {
    background: @surface@;
    border-color: @border@;
}

/* ---------- Shell: headers, panels and navigation ---------- */
#pfPages, #pfLibraryPage, #pfAccountsPage, #pfPageHeader {
    background: @bg@;
}
#pfSearchField {
    background: @input@ url(theme:search.svg) no-repeat;
    background-position: left center;
    background-origin: content;
    padding: 7px 10px 7px 30px;
    border-radius: 17px;
}
#pfInstancePanelScroll, #pfInstancePanelBody {
    background: transparent;
}
#pfHeroCard {
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #2A2045, stop:1 @surface@);
    border: 1px solid @border@;
    border-radius: 12px;
}
#pfHeroCard QToolButton#changeIconButton {
    background: transparent;
    border: none;
    padding: 4px;
}
#pfHeroCard QToolButton#changeIconButton:hover {
    background: @hoverWash@;
}
#pfHeroCard QLabel, #pfHeroCard QLineEdit {
    background: transparent;
}
EditableLabel#nameLabel QLabel {
    color: @text@;
    font-size: 13pt;
    font-weight: 700;
    qproperty-alignment: AlignCenter;
}

/* ---------- Paged dialogs: settings, instance editor, new instance ---------- */
#pfPageNav {
    background: @sidebar@;
    border-right: 1px solid @border@;
}
#pfPageNavList, #pfPageNavList::item {
    background: transparent;
    border: none;
}
#pfPageFooter {
    background: @sidebar@;
    border-top: 1px solid @border@;
}

/* ---------- Command bars (page toolbars) ---------- */
WideBar {
    background: transparent;
    border: none;
    border-bottom: 1px solid @border@;
    padding: 4px 8px 8px 8px;
    spacing: 4px;
}
WideBar QToolButton {
    padding: 6px 10px;
    border-radius: 6px;
    color: @text@;
}
WideBar QToolButton:hover {
    background: @elevated@;
}
WideBar QToolButton::menu-button {
    border: none;
    width: 16px;
}
WideBar QToolButton[pfRole="primary"] {
    background: @primary@;
    color: #FFFFFF;
    font-weight: 600;
}
WideBar QToolButton[pfRole="primary"]:hover {
    background: @primaryHover@;
}
WideBar QToolButton[pfRole="primary"]:pressed {
    background: @primaryPressed@;
}

/* ---------- Dialogs and message boxes ---------- */
QDialogButtonBox QPushButton {
    min-width: 84px;
}
QMessageBox QLabel#qt_msgbox_label {
    color: @text@;
    font-size: 10pt;
    font-weight: 600;
}
QMessageBox QLabel#qt_msgbox_informativelabel {
    color: @textMuted@;
}

/* ---------- Logs and consoles ---------- */
LogView, QPlainTextEdit#text {
    background: #0E0C16;
    border: 1px solid @border@;
    border-radius: 8px;
    selection-background-color: @primarySoft@;
}

/* ---------- Settings sections: group boxes become cards with a heading above ---------- */
QGroupBox {
    background: @surface@;
    border: 1px solid @border@;
    border-radius: 12px;
    margin-top: 26px;
    padding: 10px 6px 6px 6px;
}
QGroupBox::title {
    subcontrol-origin: margin;
    subcontrol-position: top left;
    left: 2px;
    top: 0px;
    padding: 0 0 6px 0;
    color: @text@;
    font-weight: 600;
}
QGroupBox QGroupBox {
    background: @elevated@;
}

/* ---------- Tabs: segmented pills ---------- */
QTabWidget::pane {
    border: none;
    border-top: 1px solid @border@;
    top: -1px;
    background: transparent;
}
QTabBar::tab {
    background: transparent;
    color: @textMuted@;
    border: none;
    border-radius: 8px;
    padding: 7px 14px;
    margin: 0 4px 8px 0;
}
QTabBar::tab:hover {
    background: @hoverWash@;
    color: @text@;
}
QTabBar::tab:selected {
    background: @primarySoft@;
    color: @text@;
    font-weight: 600;
    border: none;
}

/* ---------- Version and account lists: taller, airier rows ---------- */
VersionListView::item {
    padding: 8px 6px;
}
VersionListView::item:selected {
    background: @primarySoft@;
    color: @text@;
}
#pfEmbeddedAccounts VersionListView, #pfAccountsPage VersionListView {
    margin: 12px 20px 20px 20px;
}

/* ---------- Check marks inside lists (mod lists, version lists) ---------- */
QAbstractItemView::indicator {
    width: 16px;
    height: 16px;
    background: @input@;
    border: 1px solid @borderStrong@;
    border-radius: 4px;
}
QAbstractItemView::indicator:checked {
    background: @primary@;
    border-color: @primary@;
    image: url(theme:check.svg);
}

/* ---------- Progress and downloads ---------- */
QProgressBar::chunk {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 @primary@, stop:1 @secondary@);
}
QLabel#globalStatusLabel {
    color: @text@;
    font-size: 11pt;
    font-weight: 600;
}
QLabel#globalStatusDetailsLabel, QLabel#statusDetailsLabel {
    color: @textMuted@;
}
QLabel#statusLabel {
    color: @textMuted@;
}
SubTaskProgressBar QProgressBar {
    max-height: 6px;
    min-height: 6px;
    border: none;
    border-radius: 3px;
}
QScrollArea#taskProgressScrollArea, QWidget#taskProgressContainer {
    background: transparent;
    border: none;
}
QProgressBar[pfRole="thin"] {
    max-height: 4px;
    border: none;
}
)QSS";

// PixelForge dialog and screen styles (third literal for the same MSVC length limit)
constexpr auto s_screenStyleSheet = R"QSS(
/* ---------- Text roles used by redesigned dialogs ---------- */
QLabel[pfRole="dialogTitle"] {
    color: @text@;
    font-size: 14pt;
    font-weight: 700;
}
QLabel[pfRole="warning"] {
    color: @warning@;
}

/* ---------- Notice cards: short explanations at the top of a page or dialog ---------- */
#pfNoticeCard {
    background: @primarySofter@;
    border: 1px solid @border@;
    border-left: 3px solid @primary@;
    border-radius: 10px;
}
#pfNoticeCard QLabel {
    background: transparent;
    color: @text@;
}

/* ---------- Dialog hero: icon, name and identity of what the dialog acts on ---------- */
#pfDialogHero {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #241B3D, stop:1 @surface@);
    border: 1px solid @border@;
    border-radius: 12px;
}
#pfDialogHero QLabel {
    background: transparent;
}
#pfDialogHero QToolButton {
    background: @hoverWash@;
    border: 1px solid @border@;
    border-radius: 12px;
    padding: 6px;
}
#pfDialogHero QToolButton:hover {
    border-color: @primary@;
}

/* ---------- About ---------- */
#pfAboutHero {
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #241B3D, stop:1 @sidebar@);
    border-right: 1px solid @border@;
}
#pfAboutHero QLabel {
    background: transparent;
}
#pfAboutHero QLabel#title {
    color: @text@;
    font-size: 20pt;
    font-weight: 800;
}
#pfAboutHero QLabel#versionLabel {
    color: @secondary@;
    font-weight: 600;
}
#pfAboutHero QLabel#urlLabel {
    color: @textMuted@;
}
#pfBuildCard {
    background: @surface@;
    border: 1px solid @border@;
    border-radius: 10px;
}
#pfBuildCard QLabel {
    color: @textMuted@;
}

/* ---------- Skins ---------- */
#pfPreviewPanel {
    background: @sidebar@;
    border-right: 1px solid @border@;
}
#pfImportCard {
    background: @surface@;
    border: 1px solid @border@;
    border-radius: 10px;
}

/* ---------- Console bars (instance log, other logs) and browser footers ---------- */
#pfConsoleBar, #pfConsoleFooter, #pfBrowserFooter {
    background: @surface@;
    border: 1px solid @border@;
    border-radius: 10px;
}
#pfConsoleBar QLabel, #pfConsoleFooter QLabel, #pfBrowserFooter QLabel {
    background: transparent;
}
#pfConsoleBar QLineEdit {
    background: @input@ url(theme:search.svg) no-repeat;
    background-position: left center;
    background-origin: content;
    padding-left: 26px;
}
#pfNewInstanceHeader {
    background: @bg@;
}

/* ---------- Instance window header ---------- */
#pfInstanceWindowHeader {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #241B3D, stop:1 @sidebar@);
    border-bottom: 1px solid @border@;
}
#pfInstanceWindowHeader QLabel {
    background: transparent;
}
QLabel#pfInstanceStatus {
    color: @textMuted@;
    background: @hoverWash@;
    border-radius: 9px;
    padding: 1px 10px;
}
QLabel#pfInstanceStatus[running="true"] {
    color: @success@;
    background: rgba(74, 222, 128, 0.14);
}

/* ---------- Project info panel (mods, resource packs) ---------- */
InfoFrame {
    background: @surface@;
    border: 1px solid @border@;
    border-radius: 12px;
}
InfoFrame QLabel, InfoFrame QScrollArea, InfoFrame #scrollAreaWidgetContents_2 {
    background: transparent;
}
InfoFrame QLabel#nameLabel {
    color: @text@;
    font-size: 11pt;
    font-weight: 600;
}

/* ---------- Instance details: stat tiles ---------- */
#pfInstanceStats {
    background: @surface@;
    border: 1px solid @border@;
    border-radius: 12px;
}
#pfInstanceStats QLabel {
    background: transparent;
}
QLabel#pfStatValue {
    color: @text@;
    font-weight: 600;
}

/* ---------- Account cards (painted by AccountCardDelegate) ---------- */
QTreeView[pfRole="accountList"] {
    background: transparent;
    border: none;
}
QTreeView[pfRole="accountList"]::item, QTreeView[pfRole="accountList"]::item:hover, QTreeView[pfRole="accountList"]::item:selected {
    background: transparent;
    border: none;
    padding: 0;
}

/* ---------- Microsoft sign-in ---------- */
QLabel#pfDeviceCode {
    background: @input@;
    border: 1px solid @borderStrong@;
    border-radius: 8px;
    padding: 6px 14px;
    color: @text@;
}
QLabel#pfDeviceQr {
    background: #FFFFFF;
    border: 1px solid @border@;
    border-radius: 8px;
}

/* ---------- Setup wizard ---------- */
QWizard {
    background: @bg@;
}
QWizard QLabel#qt_wizard_title {
    color: @text@;
    font-size: 15pt;
    font-weight: 700;
}
QWizard QLabel#qt_wizard_subtitle {
    color: @textMuted@;
}
QFrame[objectName^="pfChoiceCard"] {
    background: @surface@;
    border: 1px solid @border@;
    border-radius: 10px;
}
QFrame[objectName^="pfChoiceCard"]:hover {
    border-color: @primary@;
}
QFrame[objectName^="pfChoiceCard"] QRadioButton {
    font-weight: 600;
}

/* ---------- Command link buttons (instance settings: "open global settings") ---------- */
QCommandLinkButton {
    background: @surface@;
    border: 1px solid @border@;
    border-radius: 10px;
    padding: 10px 14px;
    color: @text@;
}
QCommandLinkButton:hover {
    border-color: @primary@;
    background: @elevated@;
}
)QSS";

}  // namespace

QString PixelForgeTheme::id()
{
    return QString::fromLatin1(ThemeId);
}

QString PixelForgeTheme::name()
{
    return QObject::tr("PixelForge");
}

QString PixelForgeTheme::tooltip()
{
    return QObject::tr("The PixelForge dark theme");
}

bool PixelForgeTheme::hasStyleSheet()
{
    return true;
}

QString PixelForgeTheme::appStyleSheet()
{
    using namespace PixelForge::Tokens;
    QString qss = QString::fromUtf8(s_styleSheet) + QString::fromUtf8(s_componentStyleSheet) + QString::fromUtf8(s_screenStyleSheet);
    const std::pair<const char*, QLatin1StringView> values[] = {
        { "@bg@", Background },
        { "@sidebar@", SidebarBackground },
        { "@surface@", Surface },
        { "@elevated@", SurfaceElevated },
        { "@surfaceHover@", SurfaceHover },
        { "@input@", Input },
        { "@primary@", Primary },
        { "@primaryHover@", PrimaryHover },
        { "@primaryPressed@", PrimaryPressed },
        { "@primarySoft@", PrimarySoft },
        { "@secondary@", Secondary },
        { "@text@", Text },
        { "@textMuted@", TextMuted },
        { "@textFaint@", TextFaint },
        { "@border@", Border },
        { "@borderStrong@", BorderStrong },
        { "@hoverWash@", HoverWash },
        { "@danger@", Danger },
        { "@success@", Success },
        { "@warning@", Warning },
        { "@primarySofter@", PrimarySofter },
    };
    for (const auto& [key, value] : values) {
        qss.replace(QLatin1StringView(key), value);
    }
    return qss;
}

QPalette PixelForgeTheme::colorScheme()
{
    using namespace PixelForge::Tokens;
    QPalette palette;
    palette.setColor(QPalette::Window, color(Background));
    palette.setColor(QPalette::WindowText, color(Text));
    palette.setColor(QPalette::Base, color(Surface));
    palette.setColor(QPalette::AlternateBase, QColor(0x1C, 0x1A, 0x29));
    palette.setColor(QPalette::ToolTipBase, color(SurfaceElevated));
    palette.setColor(QPalette::ToolTipText, color(Text));
    palette.setColor(QPalette::PlaceholderText, color(TextFaint));
    palette.setColor(QPalette::Text, color(Text));
    palette.setColor(QPalette::Button, color(SurfaceElevated));
    palette.setColor(QPalette::ButtonText, color(Text));
    palette.setColor(QPalette::BrightText, color(Danger));
    palette.setColor(QPalette::Light, color(BorderStrong));
    palette.setColor(QPalette::Midlight, color(Border));
    palette.setColor(QPalette::Mid, color(Border));
    palette.setColor(QPalette::Dark, color(SidebarBackground));
    palette.setColor(QPalette::Shadow, Qt::black);
    palette.setColor(QPalette::Link, color(Secondary));
    palette.setColor(QPalette::LinkVisited, color(Secondary));
    palette.setColor(QPalette::Highlight, color(Primary));
    palette.setColor(QPalette::HighlightedText, Qt::white);
    palette.setColor(QPalette::Accent, color(Primary));
    return fadeInactive(palette, fadeAmount(), fadeColor());
}

double PixelForgeTheme::fadeAmount()
{
    return 0.55;
}

QColor PixelForgeTheme::fadeColor()
{
    return PixelForge::Tokens::color(PixelForge::Tokens::Background);
}

QStringList PixelForgeTheme::searchPaths()
{
    return { QStringLiteral(":/pixelforge") };
}

LogColors PixelForgeTheme::logColorScheme()
{
    // Console colours tuned for the PixelForge console background
    using namespace PixelForge::Tokens;
    LogColors colors;
    colors.foreground[MessageLevel::Launcher] = color(Secondary);
    colors.foreground[MessageLevel::Debug] = color(TextFaint);
    colors.foreground[MessageLevel::Trace] = color(TextFaint);
    colors.foreground[MessageLevel::Warning] = color(Warning);
    colors.foreground[MessageLevel::Error] = color(Danger);
    colors.foreground[MessageLevel::Fatal] = color(Danger);
    colors.background[MessageLevel::Fatal] = QColor(0x3A, 0x12, 0x1A);
    return colors;
}
