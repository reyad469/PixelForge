# PixelForge — Windows Build Plan

Target: Windows 10/11 x64, Release, MSVC, Qt 6, CMake + Ninja. Reuse upstream's working pipeline; change only what PixelForge needs.

## 1. Upstream Windows build (as audited)

| Step | Tool | Source |
|---|---|---|
| Runner | `windows-2022` | `build.yml` matrix entry `Windows-MSVC` |
| MSVC env | `ilammy/msvc-dev-cmd@v1.13.0`, arch `amd64` | `actions/setup-dependencies/windows` |
| JDK 17 (Zulu) | `actions/setup-java` | same |
| vcpkg | runner's `VCPKG_INSTALLATION_ROOT` + manifest `vcpkg.json`; triplet `x64-windows` | same + `setup-dependencies/action.yml` |
| vcpkg binary cache | GitHub Packages NuGet feed of `github.repository_owner`, **Debug builds only** | needs `packages: write` |
| Qt | `jurplel/install-qt-action@v4.5.0`, Qt **6.11.2**, modules `qtimageformats qtnetworkauth` | same |
| Compiler cache | sccache via `hendrikmuhs/ccache-action`, Debug only | same |
| Configure | `cmake --preset ci -D VCPKG_HOST_TRIPLET=x64-windows -D VCPKG_TARGET_TRIPLET=x64-windows` | `build.yml` |
| Build | `cmake --build --preset ci --config Release` | |
| Test | `ctest --preset ci --build-config Release` | |
| Package | `cmake --install build`; portable component; NSIS `makensis` with NScurl plugin (SHA-256 pinned) | `actions/package/windows` |
| Signing | Azure Trusted Signing, **skipped** when `CI_HAS_ACCESS_TO_AZURE` var / Azure secrets absent (emits a warning only) | |
| Artifacts | `PrismLauncher-<artifact>-<sha>-<type>` (install dir), `-Portable-`, `-Setup-` | |

Key point: **the upstream pipeline already runs in a fork without secrets.** Signing is skipped and the vcpkg NuGet cache uses the fork owner's own package feed via `GITHUB_TOKEN`.

## 2. Changes for PixelForge

1. Matrix: keep only `Windows-MSVC` (x64). Drop Linux, macOS, MinGW, arm64 to cut runner time.
2. Artifact names: replace literal `PrismLauncher-` prefixes in `actions/package/windows/action.yml` and `release.yml` with `PixelForge-`. The installer output name follows `Launcher_CommonName` (`PixelForge-Setup.exe`) after Phase 02, so the "Upload installer" and "Sign installer" paths must change **in the same commit** as the rename.
3. Release builds currently get no compiler/vcpkg cache (both gated on Debug). Option: enable vcpkg binary cache for Release too (safe: keyed by triplet + port ABI hash). Keep sccache Debug-only (LTO Release builds gain little).
4. Keep `Launcher_WARNING_AS_ERROR=ON` (ci preset).
5. Keep Qt pinned (6.11.2) and update deliberately.
6. Pass PixelForge API keys from secrets at configure time (see SECURITY_AND_LICENSE.md): `-D Launcher_CURSEFORGE_API_KEY="$CF_KEY" -D Launcher_MSA_CLIENT_ID="$MSA_ID"`, empty when secrets are absent so PR builds from forks still compile.

## 3. Distributables

| Artifact | Contents | Produced by |
|---|---|---|
| `PixelForge-Windows-MSVC-<ver>.zip` | Install tree (exe, Qt DLLs/plugins, vcpkg DLLs, jars) | `cmake --install` |
| `PixelForge-Windows-MSVC-Portable-<ver>.zip` | Same + `portable.txt` | `--component portable` |
| `PixelForge-Windows-MSVC-Setup-<ver>.exe` | NSIS per-user installer (`%LOCALAPPDATA%\Programs\PixelForge`) | `makensis` |

Runtime dependencies: Qt and vcpkg DLLs are deployed by the install step. MSVC runtime: the CMake files do not use `InstallRequiredSystemLibraries`, so check whether the install tree bundles `vcruntime140*.dll`/`msvcp140*.dll` or relies on the runtime already present in Windows. Verify on a clean Windows 10 VM in Phase 09; if missing, add `include(InstallRequiredSystemLibraries)` or ship the VC++ redistributable with the installer.

Unsigned builds trigger Windows SmartScreen warnings. Code signing needs a certificate (Azure Trusted Signing or OV/EV cert). Optional, owner decision, cost involved.

## 4. Local build (optional; not currently possible on this machine)

This machine has no Visual Studio, Qt, CMake, Ninja or JDK. To build locally:

1. Visual Studio 2022 Build Tools with "Desktop development with C++" (MSVC v143, Windows SDK).
2. Qt 6.11.2 MSVC 2022 64-bit + Qt Image Formats + Qt Network Authorization (Qt online installer or `aqt`).
3. CMake ≥ 3.28 and Ninja (both ship with VS 2022).
4. JDK 17.
5. `git submodule update --init --recursive`.
6. From a "x64 Native Tools Command Prompt":

```powershell
$env:Qt6_DIR = "C:\Qt\6.11.2\msvc2022_64"
cmake --preset default -D VCPKG_TARGET_TRIPLET=x64-windows -D VCPKG_HOST_TRIPLET=x64-windows
cmake --build --preset default --config Release
ctest --preset default --build-config Release
cmake --install build --config Release
```

First configure builds vcpkg ports from source (~15–30 min).

## 5. Expected CI timings (estimate, to be measured)

Cold Release build with LTO on `windows-2022`: roughly 35–50 min (vcpkg ports + Qt download + compile). Warm Debug with caches: 15–20 min. Measure in Phase 09 and record here.
