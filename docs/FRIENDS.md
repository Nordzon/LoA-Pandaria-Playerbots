# Playing with friends (m8-friends)

Your mates connect to your PC over **Tailscale**, a free private network between your PCs. Nothing is opened to the internet
and no router port forwarding is needed. They make their own account on a small **sign-up page** and install a small **client kit**
into their own MoP 5.4.8 client; its updater fetches our patch, addons and exe from your PC and keeps them current.

## Once, on your PC (about 15 minutes)
1. **Tailscale:** install from https://tailscale.com/download, sign in. Note your address: `tailscale ip -4` (100.x.y.z).
   In the admin console (https://login.tailscale.com/admin/machines) use **Share** on your PC and send each mate the link:
   they then see only this PC, nothing else of yours.
2. **Firewall, BEFORE sharing the PC** (PowerShell as administrator). Tailscale adds its own rule "Tailscale-In" that lets
   everyone you share with reach **every** port on this PC, MySQL included, so an allow rule for the game ports protects
   nothing. Block the rest (a block rule beats an allow rule):
   ```powershell
   $ts = '<your 100.x address>','<your fd7a: address>'     # tailscale ip
   New-NetFirewallRule -DisplayName 'Pandaria ARPG: block other TCP over Tailscale' -Direction Inbound -Action Block `
     -Protocol TCP -LocalAddress $ts -LocalPort '1-3723','3725-8084','8086-8089','8091-65535'
   New-NetFirewallRule -DisplayName 'Pandaria ARPG: block UDP over Tailscale' -Direction Inbound -Action Block `
     -Protocol UDP -LocalAddress $ts
   Disable-NetFirewallRule -DisplayName 'Port 3307','Port 33070'     # MySQL installer rules: open to the home network
   ```
   Left open: 3724 = login, 8085 = game world, 8090 = sign-up page. The servers use MySQL over 127.0.0.1; SOAP (7878)
   listens on 127.0.0.1 only. If the Tailscale address ever changes, redo the two block rules.
3. **Network settings:** copy `arpg\scripts\network.local.ps1.example` to `network.local.ps1` and put your 100.x address in
   `$RealmAddress` (keep `$BindIP = '0.0.0.0'`; the firewall rule above limits who can reach it).
4. **Sign-up page:** copy `arpg\signup\signup.local.json.example` to `signup.local.json`: `"bind": "0.0.0.0"`, an
   `invite_code` you tell your mates, `realm_address` = your 100.x address (shown on the page).
5. **Apply (one server restart, done with Claude so nobody is mid-game):** `write-confs.ps1` (it now reads `$BindIP`), restart
   the servers, `set-realm-address.ps1`, `start-signup.ps1`. From then on `start-stack.ps1` starts the sign-up page too.
6. **Publish the client files:** `pwsh -File arpg\scripts\publish-client.ps1` -> patch, all `Arpg*` addons and `Wow-64-all.exe`
   become the version mates get; it also builds the kit that the sign-up page offers for download.

Send each mate: the Tailscale share link, the sign-up address `http://<your 100.x address>:8090/` and the invite code.

## What a mate does
1. Install Tailscale, open your share link, sign in.
2. Open the sign-up page, make an account, download the client kit and unzip it.
3. Double-click `Install.cmd` and give it their MoP 5.4.8 (18414) enUS client folder (not inside Program Files).
   It then shows a checklist of optional addons (Bagnon, DBM, WeakAuras, ...); **Pandaria ARPG Addons** on the desktop opens it again.
4. From then on start the game with **Play Pandaria ARPG** on the desktop: it updates first, then starts WoW.

## Sending out a client change
1. Get the change live as usual (client patch installed in your client, addons in `arpg/addons`, server restarted if it needs it).
2. `pwsh -File arpg\scripts\publish-client.ps1` (`-DryRun` first shows what would change for mates). No server restart.
3. Tell mates to restart the game with the shortcut. Nothing reaches them until you publish.

**Your other addons** are offered as optional packs, listed in `arpg\client-updater\addon-packs.json` and taken from your own client when
you publish: update one in your client, publish, and mates who ticked it get it too. For a new addon add a line there (publishing
names installed addons that are in no pack). Your addon settings are not sent. `ArpgGatherData` needs the GatherMate2 pack.

The updater can only touch the patch, `Wow-64-all.exe`, its own folder, `Interface\AddOns\Arpg*` and packs a mate ticked. If a mate already
had such an addon, their copy moves to `ArpgUpdater\your-old-addons`. Test: `test-client-updater.ps1`.

## Good to know
- Your own client keeps connecting to 127.0.0.1; nothing changes for you.
- Accounts from the page are normal players (no GM). Reset a mate's password: `new-account.ps1 -Name X -Password Y`.
  The page never changes an existing account. `signup.log` (ServerData\logs) lists sign-ups, never passwords.
- Turn sign-ups off: `max_accounts` 0 in `signup.local.json`, then `start-signup.ps1 -Stop` and `start-signup.ps1`. (Only `-Stop` also stops client updates.)
- A new kit is only needed when your Tailscale address changes; client changes go through the updater.
- Back to solo: `set-realm-address.ps1 -Reset`, delete `network.local.ps1`, rerun write-confs + restart.
- Accounts and characters are backed up before every rebuild (`ServerData\backups`, last 30); restore steps are in the header of
  `arpg\scripts\backup-db.ps1`.
