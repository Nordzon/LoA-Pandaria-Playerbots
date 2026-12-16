// Champions (SPEC 4.3, BALANCE §14, change m3 tasks 3.1/3.3): an open-world creature first seen by a real player becomes a
// Champion with Arpg.Champion.Chance %: level / health / damage / monster affixes / minions from the player's level band
// (arpg_monster_band, arpg_monster_affix, Core/MonsterBands). Kill: health orb, loot floor (>= 1 green, Arpg.Champion.
// LootBlueChance % blue), items looted from it roll +1 affix tier.
#ifndef ARPG_MONSTERS_CHAMPIONS_H
#define ARPG_MONSTERS_CHAMPIONS_H

#include "Core/DropTable.h"
#include "Core/Difficulty.h"
#include "Define.h"

#include <string>
#include <vector>

class Creature;
class Player;
struct Loot;

namespace Arpg::Monsters
{
    // Startup / .arpg reload: bands and monster affixes. Returns a one-line summary.
    std::string LoadChampionData();
    // Kill script (orb, loot floor) + the scaling tick's new-candidate roll.
    void InstallChampions();

    // Turns `c` into a Champion for `player` (band by the player's level) and summons its minions.
    // forcedAffixes (tests): use exactly these arpg_monster_affix ids instead of the band's roll.
    bool MakeChampion(Creature* c, Player* player, std::string& out, std::vector<uint32> const& forcedAffixes = {});

    bool IsChampion(Creature* c);
    // m35: the Champion mode's XP multiplier (on top of Arpg.Champion.XpMult); 1 for anything else.
    float ChampionModeXpMult(Creature* c);
    // Champion camps (m9-champion-camps), tests: runs the camp check at the nearest eligible monster:
    // "camp live=0|1 wait=<s> [eligible=N] made=0|1 [champion_entry=E]".
    std::string CampProbe(Player* player);
    // "eligible entry=E ok=0|1" for the nearest creature of that entry (100 yd), or "eligible none".
    std::string EligibleProbe(Player* player, uint32 entry);
    // Tests: forget all camps.
    void ResetCamps();
    // Turns a Champion back into its plain creature now (tests: a probe creature that rolled Champion on first sight):
    // minions despawn, the tag entry, aura and size go, scaling forgets it so it scales like any other creature again.
    bool UnmakeChampion(Creature* c, std::string& out);
    // The Champion's minions (creature guids, raw).
    std::vector<uint64> ChampionMinions(Creature* c);
    // The original creature entry of a tag copy (Champion / Superunique), or the entry itself.
    uint32 BaseEntry(uint32 entry);
    // Tests: the last Champion made for this player (alive or its corpse), on the player's map; null if gone.
    Creature* LastChampionOf(Player* player);
    // The player is looting a killed Champion (its items roll +1 tier).
    bool IsLootingChampion(Player* player);
    // This creature just died as a Champion (its loot gets +1 tier).
    bool WasChampionKill(Creature* c);
    // m39: the Champion mode (0 normal, 1 fewer, 2 duel) of a killed Champion / of the corpse the player is looting.
    int KilledChampionMode(Creature* c);
    int LootingChampionMode(Player* player);

    // Shared with Superuniques: armour type the class wears, a droppable item of a random slot at the loot level, and an
    // extra item added to a corpse's loot (before the loot window opens).
    uint32 ArmorSubclassFor(Player* p);
    uint32 FloorItem(Player* p, uint32 quality);
    void AddLootItem(::Loot& loot, uint32 itemId, uint32 count = 1);
    uint32 const SalvagedEssenceItem = 700010;   // Salvaged Essence (salvage currency; m33: Superunique kills give some)
    // m12-drop-tables: the one item a Champion / Superunique kill gives this player, drawn from the level table (green or
    // blue floor item, or a Unique base: uniqueId, 0 = a random Unique, set pending for the pickup). quality = "green",
    // "blue", "unique" or "none". 0 = nothing.
    // m39: `boost` (difficulty / Champion mode) moves green to blue and multiplies the Unique chance first.
    uint32 DropTableItem(Player* p, Creature* killed, std::vector<Arpg::Core::DropPoint> const& table, uint32 uniqueId,
        std::string& quality, Arpg::Core::RewardBonus const* boost = nullptr);

    // "champion entry=… level=… band=… hp=… minions=… affixes=…" or "not a champion".
    std::string DescribeChampion(Creature* c);
}

#endif
