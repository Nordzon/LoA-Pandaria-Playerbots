# m11f-hotfix-fresh: custom items never stay "?"

## Why
Owner 2026-12-03 (Paladin login after a rebuild): custom items showed "?" again - "should we think of a permanent fix?".
The 5.4.8 client fetches a hotfix record only when the date in SMSG_HOTFIX_INFO (sent at login) is newer than its own cache
file. The 2026-12-02 fix re-stamps hotfix_data on every rebuild, so a cache that loses our records (e.g. the client closes
before its background fetch finished) stays broken until the next rebuild.

## Scope
- Core hook `ArpgHooks::HotfixTimestamp` (CharacterHandler, SMSG_HOTFIX_INFO): the date sent per row.
- mod_arpg sends the login time (`Arpg.Hotfix.FreshOnLogin = 1`): every login, the client re-checks all 16.4k records
  (99.99% ours) in the background and repairs a damaged cache by itself. 0 = old behaviour (stored dates).
- The re-stamp SQL stays (harmless; covers FreshOnLogin = 0).
