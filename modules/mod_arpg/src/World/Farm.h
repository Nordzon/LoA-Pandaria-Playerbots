// Sunsong Ranch farm (change q5-sunsong-farm). Each character has up to 16 plots at the ranch (spots = world.arpg_farm_plot_pos);
// while the character is in Sunsong Ranch (area Arpg.Farm.Area) the plots are summoned for them alone (private summons) in the
// state saved in characters.character_arpg_farm_plot. The retail click / seed / tool / harvest spells drive the plots through
// spell scripts; the rules of one plot are Core/Farm. Data: world.arpg_farm_crop / _plot_pos / _unlock (gen_farm_crops.py).
#ifndef ARPG_WORLD_FARM_H
#define ARPG_WORLD_FARM_H

#include <string>
#include <vector>

class Player;

namespace Arpg::World
{
    void InstallFarm();
    std::string LoadFarmData();
    // GM / test: ".arpg farm <char> <op> ..." (ops: status, unlock <n>, till|plant|grow|fix|harvest|clear <plot> ..., cast <plot>
    // <spell>, reset). Returns false with the reason in out.
    bool FarmCommand(Player* player, std::vector<std::string> const& args, std::string& out);
}

#endif
