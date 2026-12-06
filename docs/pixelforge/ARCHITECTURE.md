# PixelForge — Architecture

PixelForge inherits Prism Launcher's architecture unchanged: a single C++20 / Qt 6 Widgets executable, built with CMake, plus a small Java "launcher" jar that bootstraps Minecraft. This document maps that architecture and draws the line between the **engine** (do not touch casually) and the **presentation layer** (where the redesign happens).

## 1. Process and entry points

```
main.cpp -> Application (QApplication subclass, launcher/Application.cpp)
              - resolves data path (portable.txt / UserData / %APPDATA%\<CommonName>)
              - loads settings (INI: <binary>.cfg) -> SettingsObject
              - creates singletons: InstanceList, AccountList, IconList, JavaInstallList,
                MetadataIndex, HttpMetaCache, ThemeManager, NetworkAccessManager, Updater
              - runs SetupWizard if needed
              - shows MainWindow
```

- `APPLICATION` macro gives the global `Application*`; most UI code reaches services through it.
- Single-instance enforcement and IPC via `libraries/LocalPeer`.
- Compile-time constants come from `buildconfig/BuildConfig.cpp.in` (generated from CMake cache variables).

## 2. Engine layers (preserve)

| Layer | Path | Responsibility |
|---|---|---|
| Instances | `BaseInstance`, `InstanceList`, `InstanceTask`, `InstanceCopyTask`, `InstanceImportTask`, `minecraft/MinecraftInstance` | Instance model, on-disk `instance.cfg`, groups, copy/import/export |
| Components / versions | `minecraft/PackProfile`, `Component`, `ComponentUpdateTask`, `meta/` | Vanilla + loader components (Fabric, Forge, NeoForge, Quilt) resolved from the meta server |
| Launch | `LaunchController`, `launch/`, `minecraft/launch/` | Account selection, offline name, launch steps, process monitoring, log capture |
| Auth | `minecraft/auth/` (`AuthFlow`, `steps/`, `AccountList`, `MinecraftAccount`) | MSA (Microsoft, Xbox Live, XSTS, Minecraft services), offline profiles; tokens stored in `accounts.json` |
| Java | `java/`, `java/download/` | Detect, validate (`javacheck`) and download Java runtimes |
| Mod platforms | `modplatform/{modrinth,flame,ftb,atlauncher,technic,packwiz,...}` | Search, install, update mods and modpacks |
| Resources | `minecraft/mod/` | Mod, resource pack, shader pack, texture pack, data pack folder models |
| Networking | `net/` (`NetJob`, `Request`, sinks, `HttpMetaCache`) | Async downloads with checksum validation and caching |
| Tasks | `tasks/` | `Task` / `ConcurrentTask` / `SequentialTask` async job framework with progress signals |
| Settings | `settings/` | `SettingsObject`, `INISettingsObject`, `OverrideSetting` (per-instance overrides of global settings) |
| Updater | `updater/` | `PrismExternalUpdater` + separate `prismupdater` binary that pulls GitHub releases |

**Rule for PixelForge:** UI code may call these classes' public APIs and connect to their signals. Changes inside these layers need a specific functional reason, tests where possible, and their own commit.

## 3. Presentation layer (redesign target)

All under `launcher/ui/`:

| Area | Files | Notes |
|---|---|---|
| Main window | `MainWindow.ui/.cpp/.h` | Owns menus, `mainToolBar`, `instanceToolBar`, `newsToolBar`, status bar, and the `InstanceView`. Hosts ~56 `QAction`s whose slots hold most UI-side flow (launch, kill, copy, delete, export, shortcuts, folders, URL/drag-drop import). |
| Instance grid | `instanceview/InstanceView`, `InstanceDelegate`, `VisualGroup`, `InstanceProxyModel`, `AccessibleInstanceView` | Custom `QAbstractItemView` with group headers; delegate paints icon + label. |
| Instance window | `InstanceWindow.cpp`, `pages/instance/*` | Per-instance pages: Version, Mods, Resource/Shader/Texture/Data packs, Worlds, Servers, Screenshots, Notes, Logs, Settings. |
| Global settings | `pagedialog/PageDialog`, `pages/global/*`, `widgets/PageContainer` | Launcher, Minecraft, Java, Accounts, Language, Appearance, Proxy, APIs, External tools. |
| Content browsers | `pages/modplatform/*`, `dialogs/ResourceDownloadDialog` | Modrinth/CurseForge/FTB/ATLauncher/Technic search pages. |
| Dialogs | `dialogs/*` | New instance, MSA login, offline name, progress, update, about, export, etc. |
| Theming | `themes/*` | `ThemeManager`, `ITheme` (palette + QSS), Dark/Bright/System/Fusion, `CustomTheme` (user JSON/QSS), icon themes, `CatPack` backgrounds. |
| Widgets | `widgets/*` | `LogView`, `ProgressWidget`, `JavaSettingsWidget`, `MinecraftSettingsWidget`, `WideBar`, `PageContainer`, ... |
| First run | `setupwizard/*` | Language, Java, theme, login, paste pages. |
| Resources | `launcher/resources/*` | Icon themes (`breeze_*`, `flat*`, `pe_*`, `multimc`), backgrounds, documents, shaders. |

## 4. Exact files responsible for the current interface

Primary:

- `launcher/ui/MainWindow.ui`, `launcher/ui/MainWindow.cpp`, `launcher/ui/MainWindow.h`
- `launcher/ui/instanceview/InstanceView.cpp`, `InstanceDelegate.cpp`, `VisualGroup.cpp`
- `launcher/ui/themes/ThemeManager.cpp`, `ITheme.cpp`, `DarkTheme.cpp`, `CustomTheme.cpp`
- `launcher/ui/widgets/PageContainer.cpp` (+ `PageContainer_p.h`)
- `launcher/ui/InstanceWindow.cpp`
- `launcher/ui/pagedialog/PageDialog.cpp`

Secondary (restyle mostly via theme/QSS, not code): `ui/pages/**`, `ui/dialogs/**`, `ui/widgets/**`, `ui/setupwizard/**`.

## 5. Recommended redesign approach

1. **Theme first.** Add `PixelForgeTheme : ITheme` (palette + QSS built from design tokens), registered in `ThemeManager` and made the default. This restyles every existing page and dialog without touching their logic, and keeps the user-theme system intact.
2. **New shell, old actions.** Build a new shell in a new folder `launcher/ui/pixelforge/` (sidebar navigation + `QStackedWidget` of sections). Sections reuse existing models (`InstanceList`, `AccountList`, ...) and **trigger existing `MainWindow` `QAction`s / slots** rather than re-implementing launch, delete, copy, etc.
3. **Keep `MainWindow` as host** at first: replace its central widget and hide the legacy toolbars. All ~56 actions, menus and shortcuts stay alive, and a hidden "classic layout" fallback is possible during development.
4. **Instance cards via a delegate**, not a new view framework: a new `InstanceCardDelegate` for `InstanceView` (or a `QListView` in icon mode over `InstanceProxyModel`) gives grid/list layouts with cheap painting and no widget-per-item cost.
5. **Embed existing pages** for Accounts (`AccountListPage`), Java, Minecraft settings, Language, etc. inside the new shell through `PageContainer` instead of forking them.
6. **Engine untouched.** No changes to `minecraft/`, `launch/`, `modplatform/`, `net/`, `java/`, `settings/` are needed for the redesign.

## 6. Data and settings locations (Windows)

| Data | Location |
|---|---|
| Root data dir | `%APPDATA%\<Launcher_CommonName>` (`QStandardPaths::AppDataLocation/..`), or exe folder in portable mode (`portable.txt`), or `<exe>\UserData` |
| Global settings | `<data>\<binary>.cfg` (INI) |
| Accounts / tokens | `<data>\accounts.json` |
| Instances | `<data>\instances\<id>\instance.cfg`, `mmc-pack.json`, `minecraft\` |
| Meta cache | `<data>\meta\`, `<data>\cache\` |

Changing `Launcher_CommonName` or `Launcher_APP_BINARY_NAME` changes these paths; see PROJECT_AUDIT.md §9.

## 7. Build architecture

CMake (>= 3.28) + vcpkg manifest mode (`vcpkg.json`, toolchain from the `cmake/vcpkg` submodule) + Qt from aqtinstall. Presets in `CMakePresets.json`: `default`, `ci` (adds artifact/platform IDs and warnings-as-errors), `asan-tidy`. Generator: Ninja Multi-Config. Install components: default (`install/`) and `portable` (adds `portable.txt`). NSIS template: `program_info/win_install.nsi.in`. Details in WINDOWS_BUILD_PLAN.md.
