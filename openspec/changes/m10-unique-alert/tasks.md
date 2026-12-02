# Tasks: m10-unique-alert

- [x] 1 Server: SendUniqueAlert (once per player + creature), Superunique tick + goblin spawn, setting AlertRange
- [x] 2 ArpgUI UniqueAlert.lua (banner, sound, chat, TomTom, target button, /arpgalert), toc, installed in the client
- [x] 3 GM tests 31 (Superunique alert) and 60 (goblin alert)
- [x] 4 Owner 2026-11-29: drop NPCScan (moved to AddOns_disabled; ArpgNPCScan + gen_npcscan.py removed), classic rares
      (ScanRaresNear every 2 s, `.arpg test rarescan`, GM test 31), bottom-right queue (6 rows, click target / right-click dismiss)
- [x] 5 Rebuild, full run (43/44, the gap in 31 fixed and passed alone 19:39)
- [x] 6 Owner 2026-11-29: Champions own kind, options panel (Queue/Alert per kind), rolling 10 queue with x dismiss (until
      logout), server follows announced monsters (ARPGX when dead/gone/beyond leave distance), sliders (`.alertrange set`);
      TomTom AddMFWaypoint. ALL OK 44 GM files 20:42
- [x] 7 Owner check (OWNER-CHECKS P, confirmed 2026-12-01)
- [x] 8 Owner 2026-12-02: queue box options - newest at the top or bottom, Size (scales text + box), Lines (1-20), unlock
      to drag the title line (position per character, `/arpgalert reset`); installed in the client
- [ ] 9 Owner check (OWNER-CHECKS AM), then merge the spec delta and archive
