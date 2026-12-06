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

#pragma once

#include <QApplication>
#include <QColor>
#include <QLatin1StringView>
#include <QPalette>

// PixelForge design tokens: the single source of truth for colours, spacing, radii and type sizes.
// The stylesheet (PixelForgeTheme) and the custom-painted widgets (Sidebar, NavButton) both read from here.
namespace PixelForge::Tokens {

// Colours (hex strings so they can be used in stylesheets and converted with color())
inline constexpr QLatin1StringView Background{ "#0B0A12" };       // window background
inline constexpr QLatin1StringView SidebarBackground{ "#11101A" };  // navigation rail, toolbars, status bar
inline constexpr QLatin1StringView Surface{ "#191725" };          // cards, panels, lists
inline constexpr QLatin1StringView SurfaceElevated{ "#211D30" };  // buttons, menus, popovers
inline constexpr QLatin1StringView SurfaceHover{ "#2A2540" };     // hover on elevated surfaces
inline constexpr QLatin1StringView Input{ "#13111D" };            // text fields
inline constexpr QLatin1StringView Primary{ "#8B5CF6" };          // accent: primary actions, selection, focus
inline constexpr QLatin1StringView PrimaryHover{ "#9B72F8" };
inline constexpr QLatin1StringView PrimaryPressed{ "#7646E8" };
inline constexpr QLatin1StringView Secondary{ "#A78BFA" };  // links, secondary emphasis
inline constexpr QLatin1StringView Text{ "#F5F3FF" };       // primary text
inline constexpr QLatin1StringView TextMuted{ "#9691A8" };  // labels, metadata
inline constexpr QLatin1StringView TextFaint{ "#6B6680" };  // section labels, disabled text
inline constexpr QLatin1StringView Border{ "#302A40" };     // 1px separators and outlines
inline constexpr QLatin1StringView BorderStrong{ "#433A5A" };
inline constexpr QLatin1StringView Danger{ "#F87171" };
inline constexpr QLatin1StringView Success{ "#4ADE80" };
inline constexpr QLatin1StringView Warning{ "#FBBF24" };

//! Whether the PixelForge application theme is active. With another theme, color() maps the tokens to the
//! application palette so the custom-painted widgets (sidebar, cards, panels) follow that theme.
inline bool& pixelForgeThemeActiveFlag()
{
    static bool active = true;
    return active;
}
inline void setPixelForgeThemeActive(bool active)
{
    pixelForgeThemeActiveFlag() = active;
}

inline QColor color(QLatin1StringView hex)
{
    if (pixelForgeThemeActiveFlag()) {
        return QColor::fromString(hex);
    }
    const QPalette palette = QApplication::palette();
    const bool dark = palette.color(QPalette::Window).lightness() < 128;
    const auto shade = [dark](const QColor& c, int amount) { return dark ? c.lighter(100 + amount) : c.darker(100 + amount); };
    if (hex == Background) {
        return palette.color(QPalette::Window);
    }
    if (hex == SidebarBackground) {
        return dark ? palette.color(QPalette::Window).darker(115) : palette.color(QPalette::Window).darker(104);
    }
    if (hex == Surface || hex == Input) {
        return palette.color(QPalette::Base);
    }
    if (hex == SurfaceElevated) {
        return shade(palette.color(QPalette::Base), 12);
    }
    if (hex == SurfaceHover) {
        return shade(palette.color(QPalette::Base), 24);
    }
    if (hex == Primary) {
        return palette.color(QPalette::Highlight);
    }
    if (hex == PrimaryHover) {
        return palette.color(QPalette::Highlight).lighter(112);
    }
    if (hex == PrimaryPressed) {
        return palette.color(QPalette::Highlight).darker(112);
    }
    if (hex == Secondary) {
        return palette.color(QPalette::Link);
    }
    if (hex == Text) {
        return palette.color(QPalette::WindowText);
    }
    if (hex == TextMuted) {
        return palette.color(QPalette::PlaceholderText);
    }
    if (hex == TextFaint) {
        return palette.color(QPalette::Disabled, QPalette::WindowText);
    }
    if (hex == Border) {
        return shade(palette.color(QPalette::Window), 30);
    }
    if (hex == BorderStrong) {
        return shade(palette.color(QPalette::Window), 50);
    }
    return QColor::fromString(hex);
}

// Translucent accent fills (rgba) for selection and hover states
inline constexpr QLatin1StringView PrimarySoft{ "rgba(139, 92, 246, 0.20)" };
inline constexpr QLatin1StringView PrimarySofter{ "rgba(139, 92, 246, 0.12)" };
inline constexpr QLatin1StringView HoverWash{ "rgba(255, 255, 255, 0.05)" };

// Spacing scale (px)
inline constexpr int Space1 = 4;
inline constexpr int Space2 = 8;
inline constexpr int Space3 = 12;
inline constexpr int Space4 = 16;
inline constexpr int Space5 = 24;
inline constexpr int Space6 = 32;

// Corner radii (px)
inline constexpr int RadiusSmall = 6;  // inputs, buttons
inline constexpr int RadiusMedium = 8;  // nav items, menus, lists
inline constexpr int RadiusLarge = 12;  // cards, dialogs

// Type sizes (pt)
inline constexpr int FontSmall = 8;
inline constexpr int FontBody = 9;
inline constexpr int FontTitle = 11;

// Motion (ms)
inline constexpr int MotionFast = 120;

// Sidebar geometry (px)
inline constexpr int SidebarWidth = 224;
inline constexpr int SidebarCompactWidth = 64;
inline constexpr int SidebarCompactBelow = 940;  // window width under which the sidebar shows icons only

}  // namespace PixelForge::Tokens
