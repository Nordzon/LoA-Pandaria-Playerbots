// m11f-hotfix-fresh (owner 2026-12-03: custom items showed "?" again after a login on a second character - "should we think
// of a permanent fix?"). The 5.4.8 client asks for a hotfix record (our custom items, blank bases, charms...) only when the
// date in SMSG_HOTFIX_INFO is newer than its own cache file. A cache that lost our records (client closed during the
// background fetch) kept them lost until the next rebuild re-stamped hotfix_data. With Arpg.Hotfix.FreshOnLogin the login
// list carries the login time, so the client re-checks every record at every login and heals itself.
#ifndef ARPG_ITEMS_HOTFIXFRESH_H
#define ARPG_ITEMS_HOTFIXFRESH_H

namespace Arpg::Items
{
    void InstallHotfixFresh();
}

#endif
