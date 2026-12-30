// Jackpot drops (change m77-jackpot, owner 2026-12-30): any monster killed, anywhere, has a small chance (Arpg.Jackpot.ChancePct) to
// drop one more item: blue, purple or Unique. Own roll for every real player of the group near; critters, totems and pets never.
#ifndef ARPG_LOOT_JACKPOT_H
#define ARPG_LOOT_JACKPOT_H

namespace Arpg::Loot
{
    // Before the loot planner (the item gets its affixes with the rest of the corpse).
    void InstallJackpot();
}

#endif
