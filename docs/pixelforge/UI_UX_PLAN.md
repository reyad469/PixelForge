# PixelForge — UI/UX Plan (Phases 03–08)

Constraint: everything stays Qt 6 Widgets inside the existing C++ app. No web front-end, no QML rewrite.

## 1. Design tokens

Single source of truth: `launcher/ui/pixelforge/Tokens.h` (constexpr colours, spacing, radii, type sizes). The theme QSS and custom-painted widgets both read from it.

| Token | Value | Use |
|---|---|---|
| `bg` | `#0B0A12` | Window background |
| `sidebar` | `#11101A` | Navigation rail |
| `surface` | `#191725` | Cards, panels |
| `surfaceElevated` | `#211D30` | Hover, menus, popovers, dialogs |
| `primary` | `#8B5CF6` | Play button, selection, focus ring |
| `secondary` | `#A78BFA` | Links, secondary emphasis, progress |
| `text` | `#F5F3FF` | Body text |
| `muted` | `#9691A8` | Labels, metadata |
| `border` | `#302A40` | 1 px separators, input borders |
| `danger` / `success` / `warning` | `#EF4444` / `#22C55E` / `#F59E0B` | Status only |

Spacing scale 4/8/12/16/24/32/48. Radii: 6 (inputs, buttons), 10 (cards), 14 (dialogs). Type: **Manrope** (OFL, bundled via Qt resources and `QFontDatabase::addApplicationFont`), sizes 12/13/15/18/24/32; fallback Segoe UI. Contrast check: `text` on `surface` and `muted` on `bg` must meet WCAG AA (verify in Phase 03).

Rules: no gradients except optional instance hero image fade; no glow borders; no glass/blur; motion 120–180 ms ease-out, opacity/position only, disabled when the OS "reduce animations" setting is on.

## 2. Files involved

| New (in `launcher/ui/pixelforge/`) | Purpose |
|---|---|
| `PixelForgeTheme.{h,cpp}` | `ITheme` implementation: `QPalette` + QSS from tokens; registered in `ThemeManager`, default for new installs |
| `NavRail.{h,cpp}` | Left sidebar, custom-painted items, keyboard navigable |
| `ShellWidget.{h,cpp}` | Central widget: `NavRail` + `QStackedWidget` of sections |
| `HomePage`, `InstancesPage`, ... | Sections (see §3) |
| `InstanceCardDelegate.{h,cpp}` | Card painting for grid/list modes |
| `PlayButton`, `EmptyState`, `SectionHeader`, `Toast` | Reusable widgets |

| Modified upstream files (kept small) | Change |
|---|---|
| `ui/MainWindow.{cpp,h,ui}` | Set `ShellWidget` as central widget; hide legacy toolbars by default; expose existing actions to the shell |
| `ui/themes/ThemeManager.cpp` | Register `PixelForgeTheme`; default theme id |
| `launcher/CMakeLists.txt` | Add new sources |
| `ui/instanceview/InstanceView.cpp` | Delegate swap / layout mode hook if needed |

## 3. Navigation map (only functional routes)

| Section | Backed by | Notes |
|---|---|---|
| Home | `InstanceList`, `AccountList`, `LaunchController`, task/progress signals, updater | Dashboard (§4) |
| Instances | `InstanceView` + `InstanceProxyModel`, existing actions | Grid/list, search, group filter |
| Versions | `InstanceWindow` Version page (`VersionPage`) for the selected instance; `NewInstanceDialog` for new ones | Global "versions" list = meta index via `VersionSelectWidget` |
| Mods | `ModFolderPage` for selected instance + `ResourceDownloadDialog` (Modrinth/CurseForge) | Needs a selected instance; empty state otherwise |
| Modpacks | `NewInstanceDialog` modplatform pages (Modrinth, CurseForge, FTB, ATLauncher, Technic, Import) | Embedded, not a new browser |
| Resource Packs | `ResourcePackPage` / `TexturePackPage` | Per instance |
| Shader Packs | `ShaderPackPage` | Per instance |
| Accounts | `AccountListPage` | MSA + offline, unchanged logic |
| Console | `LogPage` for the running/selected instance; `ViewLogWindow` for launcher log | |
| Settings | `PageContainer` with existing global pages | Java, Minecraft, Launcher, Appearance, Language, Proxy, APIs, Tools |

Per-instance sections (Mods, Resource Packs, Shader Packs, Console) show an instance picker in the section header bound to the current selection.

## 4. Dashboard (Phase 04)

Layout (≥ 1100 px wide): header greeting with account avatar/name + switcher; hero card for the selected instance (icon/background, name, MC version, loader, last played, total playtime, **Play** button, kill when running); row of recently played (`InstanceList` sorted by `lastLaunch`); quick actions (New instance, Import, Browse modpacks, Open folder); task panel bound to running `Task`s; update banner from the updater signal.

Empty states: no account (sign in with Microsoft / add offline), no instances (create or import, with modpack shortcut), offline network (cached data shown, banner).

All data already exists; dashboard adds no new back-end.

## 5. Instance manager (Phase 05)

- Grid (cards 220×260: icon/art, name, version + loader chip, play-on-hover) and list (row 56 px) via one delegate, two size hints.
- Search field filtering `InstanceProxyModel`; filters: group, loader, version.
- Context menu and buttons map to existing actions: Launch, Edit (`InstanceWindow`), Clone (`CopyInstanceDialog`), Rename (inline edit already supported), Delete, Change icon (`IconPickerDialog`), Export, Create shortcut, Open folder.
- Instance-specific Java/RAM/JVM args: existing `InstanceSettingsPage` (override settings); no new storage.
- Custom background: store path in `instance.cfg` key `PixelForgeBackground` through the instance `SettingsObject` (new key, backward compatible; Prism ignores unknown keys).

## 6. Settings (Phase 06)

Restyle existing pages: Minecraft (window size, fullscreen, game dir), Java (min/max RAM, executable, JVM args, auto-detect/download), Launcher (download settings, folders), Appearance (theme, icons), Language. Same `SettingsObject` keys; only layout and styling change. RAM input becomes slider + spin box bound to the same setting.

## 7. Console and notifications (Phase 08)

`LogView` restyle (monospace, level colours from tokens, search, copy, upload), crash banner when the game exits non-zero with "Open crash report" (existing crash-report detection in `LogPage`). Toasts for finished downloads/launch errors; never for every progress tick.

## 8. Performance rules

- Card painting in the delegate; no `QWidget` per instance.
- Instance art loaded async, scaled once, cached in `QPixmapCache`.
- No timers polling models; react to model signals.
- Animations through `QVariantAnimation` on one property; none while hidden.
- Measure startup time and memory before/after Phase 03 (Windows Performance Recorder or Qt's `QElapsedTimer` logging) before claiming improvement.

## 9. Review criteria per phase

Screenshot comparison at 1280×800 and 1920×1080, 100% and 150% DPI; keyboard-only navigation pass; existing upstream tests pass; manual smoke: create vanilla instance, Fabric instance, add Modrinth mod, launch offline, launch MSA.
