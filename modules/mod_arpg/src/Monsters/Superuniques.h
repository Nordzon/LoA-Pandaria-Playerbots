// Superuniques (SPEC 4.3, BALANCE §14, change m3 task 3.4): every zone with a pool (arpg_superunique) keeps
// Arpg.Superunique.PerZone of them alive while a real player is in the zone. Power from arpg_monster_band kind 1 by the
// player's level (Scaling::Pin), abilities from the kit (arpg_superunique_ability, damage = % of max health). After a kill,
// Arpg.Superunique.RespawnDelay later a DIFFERENT one spawns at one of its own points (Core::NextSuperunique). Kill:
// health orb, a guaranteed blue, a Unique ladder (Arpg.Superunique.UniqueChance + UniqueBadLuckStep per kill without one).
#ifndef ARPG_MONSTERS_SUPERUNIQUES_H
#define ARPG_MONSTERS_SUPERUNIQUES_H

#include "Define.h"

#include <string>
#include <vector>

class Creature;
class Map;
class Player;
struct Position;
class Unit;

namespace Arpg::Monsters
{
    std::string LoadSuperuniqueData();
    void InstallSuperuniques();

    // Tests: spawns Superunique `id` (0 = the rotation's pick) for the player's zone next to the player, replacing the live one.
    bool SpawnSuperuniqueNear(Player* player, uint32 id, std::string& out);
    // Tests: the next spawn in the player's zone happens on the next tick (skips the delay).
    void SkipSuperuniqueDelay(Player* player);
    // m61: the spawn points of the player's zone and how many are nearer than 10 yd to water; 10 picks per Superunique, as a spawn does.
    std::string DescribeDrySpots(Player* player);
    // m83-gauntlet: `count` Superuniques for a level (Core::GauntletOpponents; none that can only fly), leaving out `without`.
    std::vector<uint32> GauntletLineUp(int level, int count, std::vector<uint32> const& without);
    // Spawns one in the player's Gauntlet instance, at the players' level (null + reason in `out` when it cannot).
    Creature* SpawnGauntletOpponent(Player* player, uint32 id, Position const& pos, std::string& out);
    // The home zone of a Superunique id (0 = unknown).
    uint32 SuperuniqueZone(uint32 id);
    // A Gauntlet run ended: drops what is tracked for its instance.
    void ForgetInstance(uint32 instanceId);
    // Yards to the nearest water or lava, at most `want`.
    float SpotDryRadius(Map* map, Position const& pos, float want);
    // The live Superunique of the player's zone (on the player's map), or null.
    Creature* ZoneSuperunique(Player* player);
    // The last Superunique killed by this player (its corpse), or null.
    Creature* LastKilledSuperunique(Player* player);
    // "superunique zone=12 pool=5 alive=1 [id=3 entry=471 level=.. hp=.. abilities=..] respawn_in=0 last_killed=0"
    std::string DescribeSuperuniques(Player* player);
    // A native spawn of a creature that is in a Superunique pool (the rare's own spawn, not ours): it is despawned on sight so
    // the zone only has the Superunique version.
    bool IsNativeSuperuniqueRare(Creature* c);
    // m18: is this creature (raw guid) one of our live Superuniques?
    bool IsLiveSuperunique(uint64 creatureGuid);
    // One of this live Superunique's own abilities (their damage is a % of the target's health).
    bool IsSuperuniqueAbility(Unit* attacker, uint32 spell);
    // The closest living Superunique within range of the player (nullptr = none). m13 marker spike.
    Creature* NearestSuperunique(Player* p, float range, uint32 baseEntry = 0);   // baseEntry 0 = any
    // The nearest one that is running a ground mechanic right now (tests kick that one, not a neighbour), else nearest.
    Creature* MechanicSuperunique(Player* p, float range);

    // Unique alert (m10-unique-alert, owner 2026-11-29: _NPCScan misses them - its creature-cache trick sees each monster once):
    // a hidden system line "ARPGU|<kind>|<name>|<map x>|<map y>|<yards>|<area>" for ArpgUI (UniqueAlert.lua: banner, sound,
    // chat line, TomTom arrow, target button). Once per player and creature; kind = superunique / goblin.
    void SendUniqueAlert(Player* player, Creature* creature, char const* kind);
    // Classic Blizzard rares (rank rare / rare elite) within AlertRange get the same alert, kind = rare (the tick does this
    // every 2 s; tests call it directly).
    void ScanRaresNear(Player* player);
    // Each announced monster is followed: dead / gone / farther than the leave distance -> a hidden "ARPGX|<kind>|<id>" line
    // (ArpgUI drops its queue row) and it is forgotten, so coming back within the alert distance announces it again.
    void UpdateAlerts(Player* player);
    // The player's own distances (ArpgUI options -> ".alertrange set <alert> <leave>"); 0 = the arpg.conf defaults.
    void SetAlertRanges(Player* player, float alert, float leave);
    void GetAlertRanges(Player* player, float& alert, float& leave);
}

#endif
