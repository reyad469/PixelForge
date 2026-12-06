# PixelForge — GitHub Workflow Plan

## 1. Remotes and branches

```powershell
git remote -v                       # currently: upstream = PrismLauncher/PrismLauncher
git remote add origin https://github.com/<owner>/PixelForge.git
git fetch origin
git remote show origin              # read the fork's real default branch (do not assume main)
```

If the fork already has history, base `pixel-forge-dev` on the fork's default branch, not on `upstream/develop`:

```powershell
git switch -C pixel-forge-dev origin/<default-branch>
git push -u origin pixel-forge-dev
```

Branch model:

| Branch | Role |
|---|---|
| fork default (`develop` if forked as-is, or `main`) | Stable, always buildable; protected; changes via PR only |
| `pixel-forge-dev` | Integration branch for phase work |
| `pf/<phase>-<topic>` | Short-lived feature branches, PR into `pixel-forge-dev` |
| `upstream/*` | Read-only; merge `upstream/develop` (or a `release-N.x`) into `pixel-forge-dev` periodically |

Rules: no force-push, no secrets, small commits, PR per phase.

## 2. Existing workflows and decisions

| File | Decision | Reason |
|---|---|---|
| `build.yml` | **Keep, edit** | Working Windows MSVC build + test + package. Trim matrix; add `push` trigger for dev branches. |
| `release.yml` | **Keep, edit** | Trim asset list to Windows x64; restrict tags to `v*`; rename assets; release name "PixelForge". |
| `publish.yml` | **Delete** | Publishes to winget as `PrismLauncher.PrismLauncher`; needs `WINGET_TOKEN`. |
| `nix.yml`, `update-flake.yml` | Delete | Not Windows. Need Cachix secrets. |
| `backport.yml`, `blocked-prs.yml`, `merge-blocking-pr.yml`, `labels-automation.yml` | Delete | Prism maintainer automation; GitHub App secrets. |
| `clang-tidy.yml` | Keep (optional) | Static analysis on PRs; runs on Linux. Can be dropped to save minutes. |
| `codeql.yml` | Keep (optional) | Security scanning; free on public repos. |
| `actions.lock` | **Regenerate** with `gh actions-lock` after edits | Workflows reference local actions as `uses: $/.github/actions/...`, which relies on the lockfile feature. |

## 3. Target workflows

### A. CI — `build.yml` (edited)

```yaml
on:
  pull_request:
  push:
    branches: [pixel-forge-dev, "pf/**"]
  workflow_call: { ... unchanged ... }
  workflow_dispatch:
    inputs:
      build-type: { type: choice, options: [Debug, Release], default: Release }
```

- Matrix: single entry `windows-2022`, `Windows-MSVC`, `vcvars-arch: amd64`, Qt 6.11.2.
- Steps unchanged: checkout (submodules) → setup-dependencies → configure (`ci` preset) → build → `ctest` → package → upload artifacts.
- Failures surface as failed steps; `ctest` uses `outputOnFailure` and `noTestsAction: error`.
- Concurrency group already cancels superseded runs.

### B. Release — `release.yml` (edited)

- Trigger: `push: tags: ["v*.*.*"]`.
- Calls `build.yml` with `build-type: Release`.
- `create_release` job: downloads the three Windows artifacts, renames to `PixelForge-Windows-MSVC-<tag>.zip`, `-Portable-<tag>.zip`, `-Setup-<tag>.exe`, plus source tarball; `softprops/action-gh-release` as **draft** with `fail_on_unmatched_files: true` (prevents incomplete uploads).
- Permissions: `contents: write` on that job only.

### C. Manual build

Covered by `workflow_dispatch` on `build.yml` (choose Debug/Release); artifacts uploaded with `actions/upload-artifact` (default 90-day retention on public repos). A separate file is not needed.

## 4. Fork-specific requirements

| Need | Setting |
|---|---|
| Actions enabled | Forks have Actions **disabled by default**: Settings → Actions → General → allow actions. |
| Workflow permissions | Default `GITHUB_TOKEN` can stay read-only; workflows declare `permissions` per job (`contents: read`, `packages: write`, `id-token: write`; release job `contents: write`). |
| `packages: write` | Used for the vcpkg NuGet cache under the fork owner's account. Works without extra setup. |
| Third-party actions | If the repo restricts allowed actions, allow: `actions/*`, `ilammy/msvc-dev-cmd`, `jurplel/install-qt-action`, `hendrikmuhs/ccache-action`, `softprops/action-gh-release`, `azure/*` (only if signing). |
| Environment `Release` | `release.yml` passes `environment: Release`. GitHub creates it on first use; optionally add required reviewers. |

## 5. Secrets and variables

| Name | Type | Required? | Purpose |
|---|---|---|---|
| `GITHUB_TOKEN` | automatic | yes | Checkout, packages cache, release upload |
| `PF_CURSEFORGE_API_KEY` | secret | optional | PixelForge's own CurseForge key; CurseForge features off when absent |
| `PF_MSA_CLIENT_ID` | secret or variable | **needed for Microsoft login** | PixelForge's approved Azure app client ID |
| `AZURE_CLIENT_ID`, `AZURE_TENANT_ID`, `AZURE_SUBSCRIPTION_ID` + var `CI_HAS_ACCESS_TO_AZURE` | secret / variable | optional | Code signing (also change `trusted-signing-account-name` / `certificate-profile-name` from `PrismLauncher`) |
| `WINGET_TOKEN`, `GPG_*`, `APPLE_*`, `SPARKLE_*`, Cachix | — | not used | Remove references with the deleted jobs |

Secrets are not passed to workflows triggered by PRs from other forks; builds still succeed because keys default to empty.

## 6. Verification plan (Phase 09)

1. Push workflow edits on `pf/09-ci`; open PR into `pixel-forge-dev`; CI must go green.
2. Run `workflow_dispatch` with Release; download the three artifacts; smoke-test on Windows 10 and 11 (install, launch, offline profile, create vanilla instance, launch game).
3. Test the release job by pushing tag `v0.1.0`. It creates a **draft** release only; review the assets and delete the draft and tag if anything is wrong.
4. Record timings and cache hit rates in WINDOWS_BUILD_PLAN.md §5.

## 7. What needs the owner

- Real fork URL and default branch.
- `gh` installed and authenticated (`winget install GitHub.cli`, then `gh auth login`) or a PAT, so this session can push and open PRs.
- Enable Actions on the fork.
- Create secrets in §5 when keys exist.
