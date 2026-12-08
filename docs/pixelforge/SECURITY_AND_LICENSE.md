# PixelForge — Security and License

## 1. License obligations

| Item | Requirement | Action |
|---|---|---|
| Code | **GPL-3.0-only** (`LICENSE`, `COPYING.md`) | PixelForge stays GPL-3.0-only. Source must be available for every binary distributed (GitHub repo + source tarball in releases satisfies this). |
| File headers | Copyright/license comments in sources | Keep all existing headers. New files get a GPL-3.0-only header with "PixelForge contributors". Modified files may add a PixelForge copyright line; never remove existing ones. |
| `COPYING.md` | Third-party notices (Qt LGPL, libnbtplusplus, LocalPeer, murmur2, cmark, libarchive, tomlplusplus, zlib, qrencode, ...) | Keep; append notices for new dependencies (e.g. Manrope font, OFL-1.1). |
| Prism logo and assets | **CC BY-SA 4.0** | Replace with original PixelForge art. If any upstream asset is kept, attribute it and license that asset CC BY-SA 4.0. |
| Qt (LGPL-3) | Dynamic linking, allow replacement of Qt DLLs, ship license | Upstream build links dynamically; keep it. |
| Prism fork policy (README) | Make clear the fork is not Prism Launcher; change or remove API keys | See BRANDING_PLAN.md §3–4 and §2 below. |
| Trademarks | "Minecraft" belongs to Mojang/Microsoft; "Prism Launcher" name belongs to its project | Do not use either as PixelForge's name or logo; nominative mentions only ("a Minecraft launcher", "fork of Prism Launcher"). |

## 2. API credentials found

| Credential | Location | Status | Required action |
|---|---|---|---|
| `Launcher_MSA_CLIENT_ID` = Prism's Azure app ID | `CMakeLists.txt` ~L274 | Public client ID (not a secret), but registered to Prism and bound to Microsoft's terms under Prism's name | Register PixelForge's own Azure app (public client, device-code flow, Xbox Live scopes). **New apps must request Minecraft API access from Mojang/Microsoft** (the "Minecraft Java Edition API access" review form) before `api.minecraftservices.com` accepts their tokens. Until approved, Microsoft login cannot work with a PixelForge ID. |
| `Launcher_CURSEFORGE_API_KEY` | `CMakeLists.txt` ~L280 | Issued to Prism; CurseForge terms require derivatives to change it | Set default to `""` in Phase 02. Apply for a key at the CurseForge for Studios console; inject via `PF_CURSEFORGE_API_KEY` secret at configure time. |
| Modrinth | no key | Anonymous API; Modrinth asks for an identifying User-Agent | `Launcher_UserAgent` becomes `PixelForge/<version>` after the rename; add a contact URL if Modrinth requests it. |
| Sparkle public key, Apple/GPG/Azure/winget secrets | macOS / CI | Not used for Windows | Remove CI references with the deleted jobs. |

Note: anything compiled into the binary (CurseForge key, MSA client ID) is extractable from the exe. GitHub secrets keep it out of the repository and logs, not out of the binary. This matches how upstream ships.

## 3. Authentication and tokens

### PixelForge account policy (decided 2026-12-06)

- Microsoft sign-in uses PixelForge's own Azure app, client ID `607d8fc4-bf9e-49ee-a101-744dd31c6389` (public client; no client secret anywhere in the app or repo).
- Microsoft sign-in is **on** by default (`Launcher_ENABLE_MSA=ON`): the client ID is on the Minecraft API allowlist. Build with `-D Launcher_ENABLE_MSA=OFF` to leave it out. The Azure app must list the redirect URIs `pixelforge://oauth/microsoft` and `http://localhost` (mobile and desktop platform) and allow public client flows (device code). No client secret is used.
- Offline accounts no longer need a Microsoft account to be created or used. They can be added, renamed (UUID kept), removed and set as default, all locally in `accounts.json`.
- Licensing is unchanged: an offline account launches the full game only while a signed-in Microsoft account with a verified Minecraft license exists. Otherwise it launches Minecraft's official Demo (`--demo`), labelled "Demo" in the accounts list, the accounts menu, the launch prompt and the game log.

- PixelForge keeps upstream's flow: Microsoft OAuth (device code / browser), Xbox Live, XSTS, Minecraft services, then entitlement check. **Ownership verification must not be removed or bypassed.** Offline profiles remain as upstream implements them.
- Tokens are stored in `<data>\accounts.json` (plain JSON, protected only by the user's profile ACL). Optional hardening later: encrypt refresh tokens with Windows DPAPI (`CryptProtectData`). Not in scope for the redesign; separate change with migration.
- Logging: upstream censors tokens in game logs (censor filter in `launch/LaunchTask.cpp`, fed by `minecraft/launch/LauncherPartLaunch.cpp`). New UI code must not log account objects, tokens, or `AuthSession` fields. Review rule for every PR touching `minecraft/auth/` or logs.
- No passwords are ever handled (MSA uses Microsoft's own page).

## 4. Repository hygiene

- Never commit `.env`, keys, certificates, or `accounts.json`.
- Add to `.gitignore`: `*.pfx`, `*.p12`, `*.pem`, `secrets/`.
- Workflow `permissions: {}` at top level with per-job grants (upstream already does this; keep it).
- Third-party actions are version-pinned via `actions.lock`; keep it regenerated.
- NScurl download is SHA-256 verified; keep the check.

## 5. Third-party distribution policies

- **Modrinth:** follow its API terms; respect rate limits; download from Modrinth CDN, do not rehost.
- **CurseForge:** respect the "allow third-party distribution" flag. Upstream's `BlockedModsDialog` already handles mods that must be downloaded manually; keep it.
- **Microsoft / Mojang:** comply with the Minecraft EULA and Usage Guidelines; launcher must not distribute game files, only download them from Mojang's servers.

## 6. Security checklist per PR

- [ ] No secrets or tokens in diff, logs or screenshots
- [ ] No new network endpoints without review
- [ ] No weakening of auth/ownership checks
- [ ] GPL headers intact
- [ ] New dependency licences recorded in `COPYING.md`
