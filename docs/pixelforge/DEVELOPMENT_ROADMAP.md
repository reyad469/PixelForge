# PixelForge — Development Roadmap

Each phase: inspect → plan → implement → build in CI → tests → fix → UI review → docs → PR into `pixel-forge-dev`. A phase is done only when its functionality works in a CI-built binary, not when the UI exists.

Order note: Phase 09 (CI) is pulled forward to run right after Phase 01, because this machine cannot compile and every later phase needs a working Windows build to verify.

| # | Phase | Main work | Exit criteria | Depends on |
|---|---|---|---|---|
| 01 | Audit | These eight documents | Owner approval | — |
| 09a | **CI bootstrap** (early) | Add `origin`, push `pixel-forge-dev`, trim `build.yml` to Windows-MSVC, add push trigger, remove Prism-only workflows, regenerate `actions.lock` | Green CI on unmodified source; downloadable Windows artifacts | Fork URL, `gh` auth, Actions enabled |
| 02 | Branding | Identity variables, original icon/logo/splash, installer strings, About notice, README, blank CurseForge key, updater repo, artifact renames in CI | CI artifacts install as "PixelForge" to `%APPDATA%\PixelForge`; grep check passes | 09a |
| 03 | Design system + shell | Tokens, `PixelForgeTheme`, Manrope bundling, `ShellWidget` + `NavRail`, legacy toolbars hidden | All existing pages readable in the new theme; all old actions reachable; tests green | 02 |
| 04 | Dashboard | Home section, hero card, recents, quick actions, tasks, update banner, empty states | Launch from dashboard works (offline + MSA when available) | 03 |
| 05 | Instance manager | Card delegate, grid/list, search/filters, context actions, backgrounds | Create/clone/rename/delete/edit/icon/launch verified on real instances; old instance dirs untouched | 03 |
| 06 | Versions, accounts, settings | Restyled pages embedded in shell; RAM slider | Settings round-trip to the same `.cfg` keys; MSA + offline add/remove works | 03 |
| 07 | Content management | Mods, Modpacks, Resource/Shader packs sections around existing pages | Install a Modrinth mod and modpack; enable/disable; update | 05 |
| 08 | Console, notifications, diagnostics | Log view restyle, crash banner, toasts | Crash detected and report openable; no token in logs | 03 |
| 09b | Release pipeline | `release.yml` trimmed, `v*` tags, draft releases, optional signing, VC++ runtime check | `v0.1.0` draft release with 3 working Windows assets | 02 |
| 10 | Integration, optimisation, release | Full manual test matrix (Win10/11, 100/150% DPI), profile startup/memory, fix regressions, merge upstream | v1.0.0 release | all |

## Owner decisions needed before Phase 02

1. GitHub owner/repo name and fork default branch.
2. App ID / domain (`io.github.<owner>.PixelForge` suggested).
3. Microsoft login: register own Azure app and apply for Minecraft API access (recommended; login unavailable until approved), or temporarily ship without MSA.
4. CurseForge: apply for own key, or ship with CurseForge disabled.
5. Keep using `meta.prismlauncher.org` for version metadata (recommended short term) or self-host meta.
6. Code signing: none for now, or purchase/Azure Trusted Signing.
7. Updater: disable until first release, or point at PixelForge releases.

## Upstream sync

Merge `upstream/develop` (or the latest `release-N.x`) into `pixel-forge-dev` at the start of each phase. New UI lives in `launcher/ui/pixelforge/` so conflicts concentrate in a handful of upstream files (`MainWindow.*`, `ThemeManager.cpp`, `launcher/CMakeLists.txt`, `program_info/*`).
