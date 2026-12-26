// m54-superunique-movement (owner 2026-12-26): Undertow (suction to the monster), Shockwave (thrown back), Crosswind (wind from
// one side that turns around), Displace (blink to a random spot) - each during a ground skill of Monsters/Mechanics, whose shape is
// the danger. m56: Hook (whoever is still in the lane is yanked in), Headwind (wind away from the monster), Carousel (dragged
// around it), Trade Places (player and monster swap). No stun, no damage of their own. Real players only: the target and its group members near.
#ifndef ARPG_MONSTERS_MOVES_H
#define ARPG_MONSTERS_MOVES_H

#include "Core/Moves.h"

#include "Define.h"

#include <functional>

class Creature;
class Player;

namespace Arpg::Monsters
{
    void InstallMoves();
    // The ground skill of c has just started and takes castMs.
    void StartMove(Player* target, Creature* c, Core::MoveSkill move, uint32 castMs);
    // Hook's lane is full: yanks everybody inside to the monster. True if the target was caught.
    bool Yank(Player* target, Creature* c, std::function<bool(Player*)> const& inside);
    // Trade Places: false (nobody moved) if the way between them is not clear.
    bool SwapPlaces(Player* target, Creature* c);
    // It went off, was interrupted or the monster died: no more drift, no late hop.
    void EndMove(Creature* c);
}

#endif
