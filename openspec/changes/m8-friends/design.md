# m8-friends design

## Sign-up page (`arpg/signup/signup.py`)
- Python 3 stdlib `http.server` (ThreadingHTTPServer); no packages. MySQL through `mysql.exe` + `arpg/scripts/mysql.local.cnf`
  (as every script here). Settings: `arpg/signup/signup.local.json` (git-ignored: bind, port, invite code, cap, realm address
  shown to the player); without it: 127.0.0.1:8090, no invite code, cap 20.
- Rules: name `^[A-Za-z0-9]{3,16}$`, password `^[A-Za-z0-9]{4,16}$` (the same rules as new-account.ps1; MoP's client sends
  upper-case SRP, so case doesn't matter), both password fields equal, reserved prefixes refused (RNDBOT, ARPG), invite code
  compared in constant time, cap counts accounts with `invited_by = 'signup'`, 5 attempts per address per 10 minutes.
- Storage = new-account.ps1: `sha_pass_hash = UPPER(SHA1(UPPER(name):UPPER(pass)))`, `v`/`s` empty (authserver derives them at
  the first login), expansion 4, `realmcharacters` rows, no `account_access` row (player). Plain `INSERT`: an existing name is
  refused, never reset. Inputs are restricted to letters/digits before they reach SQL.
- Log: `D:\WoWMoPProject\ServerData\logs\signup.log` (time, address, name, result - never the password).
- Start: `arpg/scripts/start-signup.ps1` (detached, idempotent); `start-stack.ps1` starts it too when signup.local.json exists.
- Test: `arpg/scripts/test-signup.ps1` - page on a test port; register; DB row; headless login with the new account works and
  a wrong password fails; duplicate, mismatch, bad name, bad invite refused; test account deleted. No server restart.

## Network
Tailscale (WireGuard) tailnet: the owner's PC gets a stable 100.x address and a MagicDNS name. authserver/worldserver BindIP
`0.0.0.0` (or that address), `realmlist.address` = the Tailscale address, `localAddress` 127.0.0.1 + mask so the owner's own
client still connects locally. Windows Firewall: allow inbound 3724/8085 (and 8090 for sign-up) on the Tailscale interface only.

## Client updater (owner 2026-12-22)
- **Publish** (`arpg/scripts/publish-client.ps1`, by hand, never automatic): copies patch, `arpg/addons/Arpg*`, exe and `play.ps1`
  into `ServerData\client-publish\files\<sha256>` and then swaps `manifest.json` (path, size, sha256). Files are stored by
  checksum, so a mate who is mid-download never gets a mix of two versions. Blobs of the previous manifest are kept.
- **Serve:** `signup.py`, same port: `/client/manifest.json`, `/client/files/<sha256>`, `/client/kit.zip`. Names are matched
  exactly (64 hex digits), no path from the request reaches the disk.
- **Update** (`arpg/client-updater/play.ps1` in the mate's `<client>\ArpgUpdater\`, Windows PowerShell 5.1): the allowed paths are
  hard-coded in the script, the manifest cannot widen them. The script updates itself the same way.
- **Kit** = installer + updater only (a few KB): the first run of the updater fetches the rest, so a kit never goes stale.
- **Optional addons** (owner 2026-12-22): packs listed in `arpg/client-updater/addon-packs.json`, copied from the owner's client at
  publish, one zip per pack (2,100 small files one by one would crawl over Tailscale). Checklist = WinForms window in `play.ps1
  -PickAddons`; choice in `ArpgUpdater\addons.json`. Folder and file-name rules are fixed in the script. Addon settings (WTF) are never sent.
- Transport is plain HTTP inside Tailscale's encrypted network. Whoever controls the owner's PC controls what mates install.
