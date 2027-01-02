// m84-escort-pace: escorted quest NPCs run at their player's speed on foot and wait for him when he falls behind.
#ifndef ARPG_WORLD_ESCORTPACE_H
#define ARPG_WORLD_ESCORTPACE_H

#include <string>

class Creature;

namespace Arpg::World
{
    void InstallEscortPace();
    // Which SmartAI creatures are escorts: those whose script walks a path and completes a quest (smart_scripts).
    std::string LoadEscortPace();
}

#endif
