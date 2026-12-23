// Superunique Lob (change m19-superunique-lob, owner 2026-12-04). On its own 5-10 s timer a fighting Superunique throws a
// missile at the real player's spot: no cast bar, can't be interrupted, lands Arpg.Lob.FlightMs later whatever the distance
// (the missile spells use the fixed-flight attribute). Where it lands a pool of the Superunique's colour (Core/Lob: venom,
// embers, frost, shadow, radiance, storm) lies for Arpg.Lob.PoolMs, drawn with borrowed ground art scaled to
// Arpg.Lob.PoolRadius. Players and their pets inside carry the colour's debuff (damage over time 10% of max health per second
// in a magic school + slow / silence / miss chance / disarm); stepping out removes it at once (scan every Arpg.Lob.ScanMs).
#ifndef ARPG_MONSTERS_LOB_H
#define ARPG_MONSTERS_LOB_H

#include "Define.h"

#include <string>

class Creature;
class Player;

namespace Arpg::Monsters
{
    // From the Superunique tick (before the ground skills): throws when due. True = thrown (the ground skill waits a tick).
    bool LobTick(Player* player, Creature* superunique);

    // Throws now at the player (tests / owner). colour "" = the Superunique's own.
    // m42: tickPct = a dungeon boss's own share of maximum health per second (-1 = Arpg.Lob.TickPct).
    bool ForceLob(Player* player, Creature* superunique, std::string const& colour, std::string& out, int tickPct = -1);
    // m42: the invisible thrower for a Lob due within a second or so (LobTick does this for Superuniques).
    void PrepareLob(Creature* creature);
    // One of the pool debuffs (their damage is a share of the target's health: dungeon scaling leaves it alone).
    bool IsLobDebuff(uint32 spell);

    // Look only: a helper 15 yd in front of the player throws `missileSpell` at the player's spot and `artSpell` is drawn
    // there (scaled from artRadius yd to Arpg.Lob.PoolRadius) for Arpg.Lob.PoolMs. No damage.
    bool PreviewLob(Player* player, uint32 missileSpell, uint32 artSpell, float artRadius, std::string& out);

    // "colour=<c> next_ms=<n> pools=<n> inside=<0|1> debuff=<0|1>" for the player and that Superunique.
    std::string DescribeLob(Player* player, Creature* superunique);

    // The Superunique's colour name (stable: name words, creature type, entry).
    std::string LobColourOf(Creature* superunique);
}

#endif
