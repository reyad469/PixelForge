# PixelForge — Branding Plan (Phase 02)

Goal: replace Prism Launcher's product identity with PixelForge's, keep every required copyright/license notice, and make clear PixelForge is an independent, unofficial fork.

## 1. Identity values

| Variable (file) | From | To (proposed) |
|---|---|---|
| `Launcher_CommonName` (`program_info/CMakeLists.txt`) | `PrismLauncher` | `PixelForge` |
| `Launcher_DisplayName` | `Prism Launcher` | `PixelForge` |
| `Launcher_AppID` | `org.prismlauncher.PrismLauncher` | `io.github.<owner>.PixelForge` (reverse-DNS on a domain the owner controls) |
| `Launcher_Domain` | `prismlauncher.org` | owner's domain or `github.com/<owner>/PixelForge` |
| `Launcher_Git` | Prism repo | `https://github.com/<owner>/PixelForge` |
| `Launcher_ENVName` | `PRISMLAUNCHER` | `PIXELFORGE` |
| `Launcher_APP_BINARY_NAME` (`CMakeLists.txt`) | `prismlauncher` | `pixelforge` |
| `Launcher_Copyright` | Prism/PolyMC/MultiMC | `© 2026 PixelForge contributors` **followed by** the existing three lines (must be kept) |
| `Launcher_UPDATER_GITHUB_REPO` | Prism repo | PixelForge repo (or empty to disable until releases exist) |
| `Launcher_BUG_TRACKER_URL` | Prism issues | PixelForge issues |
| `Launcher_NEWS_RSS_URL` / `NEWS_OPEN_URL` | prismlauncher.org | empty (hides news bar) or a PixelForge feed |
| `Launcher_HELP_URL` | Prism wiki | empty or PixelForge docs |
| `Launcher_DISCORD_URL`, `SUBREDDIT_URL`, `TRANSLATIONS_URL` | Prism community | empty (menu items hide) or PixelForge equivalents |
| `Launcher_META_URL` | `meta.prismlauncher.org` | **keep for now** (decision needed; see PROJECT_AUDIT.md §9) |

Owner decisions needed: GitHub owner name, App ID domain, whether PixelForge has its own website/Discord.

## 2. Assets to replace (`program_info/`)

| Asset | Purpose |
|---|---|
| `org.prismlauncher.PrismLauncher.svg`, `_256.png` | App icon (SVG source + raster) |
| `prismlauncher.ico` | Windows exe / installer icon (16–256 px multi-size) |
| `org.prismlauncher.PrismLauncher.logo*.svg`, `*.Source.svg`, `*.Social.svg`, `bigsur.svg`, `prismlauncher-monochrome.Source.svg` | Logos, README, social card |
| `prismlauncher.icns`, `PrismLauncher.icon` | macOS (rename only; not shipped) |
| `prismlauncher.rc.in`, `prismlauncher.manifest.in`, `prismlauncher.qrc.in` | Windows resource/version info, manifest, Qt resource — rename to `pixelforge.*` and update `CMakeLists.txt` references |
| `win_install.nsi.in` | Installer: names come from CMake vars; also the hard-coded `prismlauncher` URL-protocol key (L406) |
| `launcher/resources/backgrounds/*` (Rory/kitteh cat pack) | Prism mascot art: remove from defaults |
| `launcher/resources/multimc/*` logo entries | Check for Prism/MultiMC logos used in About/wizard |

New original artwork (to produce in Phase 02):

- **Mark:** a geometric anvil/hammer fused with a pixel grid (forge + pixel), drawn on a 24-unit grid so it stays crisp at 16 px. Single colour `#8B5CF6` on `#0B0A12`; monochrome variant for tray.
- **Wordmark:** "PixelForge" in Manrope SemiBold (OFL licensed), tight tracking.
- **Splash:** dark `#0B0A12` field, centred mark, small progress line in `#8B5CF6`. Qt `QSplashScreen` or an in-window loading state while `Application` initialises.
- **Release artwork:** 1280×640 GitHub social card, installer header/side bitmaps (NSIS `MUI_HEADERIMAGE` 150×57, `MUI_WELCOMEFINISHPAGE_BITMAP` 164×314).

All artwork must be original. No Prism logo shapes, no Minecraft/Mojang trademarks (blocks, creeper face, Minecraft logotype).

## 3. Code/string changes

- About dialog (`launcher/ui/dialogs/AboutDialog.{ui,cpp}`): PixelForge name, version, links, and a visible line: *"PixelForge is an independent, unofficial fork of Prism Launcher. It is not affiliated with or endorsed by the Prism Launcher project, Mojang Studios or Microsoft."* Keep the existing credits and license tabs.
- ~249 user-visible `"Prism Launcher"` strings in `.cpp`/`.ui`: most already use `BuildConfig.LAUNCHER_DISPLAYNAME`; replace the hard-coded rest with that constant (not with a new literal) so future renames are one-line.
- `Application.cpp` update markers `.prism_launcher_update.*` and log `prism_launcher_update.log`: rename to neutral names in step with the updater.
- `prismlauncher://` import scheme (`MainWindow.cpp` ~L1052): keep accepting it for compatibility; also register `pixelforge://`.
- **Do not** change the GPL header comments (`Prism Launcher - Minecraft Launcher / Copyright ...`) in source files. They are copyright notices.
- Translations: `.ts` files contain "Prism Launcher". Source strings change automatically; existing translations show old text until re-translated. Acceptable for v1.

## 4. README

Rewrite top-level `README.md`:

- PixelForge name, original logo, screenshot.
- Prominent notice: independent unofficial fork of Prism Launcher; not affiliated with Prism Launcher, Mojang or Microsoft; "Minecraft" is a trademark of Mojang/Microsoft.
- Credits to Prism Launcher, PolyMC and MultiMC with links.
- License section: GPL-3.0-only for code; state the license of the new PixelForge artwork; note any CC BY-SA 4.0 upstream assets still shipped.
- Build instructions pointing at WINDOWS_BUILD_PLAN.md.

## 5. Data-directory migration

Renaming `Launcher_CommonName` moves the data dir to `%APPDATA%\PixelForge`. Since no PixelForge build has shipped, no migration is needed for PixelForge users. Optional feature: on first run, if `%APPDATA%\PrismLauncher` exists, offer "Import instances from Prism Launcher" (copy, never move). Model it on the existing PolyMC migration in `Application.cpp` (~L588, `DataMigrationTask`).

## 6. Verification

- Build in CI, download artifact, check: exe name, file properties (Product name, version, copyright), window title, taskbar icon, installer pages, Start-menu shortcut, uninstall entry name, About dialog notice, data dir created at `%APPDATA%\PixelForge`.
- `git grep -n "Prism Launcher" -- launcher ':!*.ts'` should show only copyright headers and the attribution text.
