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

## Revised 2026-12-03 21:50 (owner: still "?" on the Paladin and the Monk)
Measured on the owner's cache (Cache\ADB\enUS\Item-sparse.adb): the client fetched 5,800 -> 7,200 records in ~2 minutes,
lowest id first (max 44997), none of ours (700001+); it stamps the cache with the time of the save, not the newest record.
So dating the list at login only restarted a queue that never reaches our items. Now:
- `Arpg.Hotfix.PushOnLogin = 1`: right after login the server sends the Item and Item-sparse records of every item from
  `Arpg.Hotfix.PushFromEntry` (700000) on as SMSG_DB_REPLY, unasked (~6.6k small packets).
- `Arpg.Hotfix.FreshOnLogin` stays available, default 0.
