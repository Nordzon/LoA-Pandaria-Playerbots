// Dungeon boss skills (change m42-boss-skills, owner 2026-12-23: "dungeons seem slightly too easy"). Bosses of 5-man dungeons
// whose original level is at most Arpg.BossSkill.MaxLevel use three Superunique skills in turn, one every EveryMinMs-EveryMaxMs per
// instance however many bosses fight: a quick interruptible ground skill, a slow one that can't be interrupted, a Lob. Smaller
// hits than a Superunique's. Off while a bot is in the instance (Arpg.BossSkill.WithBots). Same files: the melee floor of soft
// bosses (Arpg.Dungeon.BossMinDamage) and the creature-spell growth fix (Arpg.Dungeon.SpellLevelOnce), both hooks in AutoBalance.
#ifndef ARPG_DUNGEONS_BOSSSKILLS_H
#define ARPG_DUNGEONS_BOSSSKILLS_H

#include "Define.h"

#include <string>

class Creature;
class Player;
class SpellInfo;

namespace Arpg::Core { struct SpellLevelRule; }

namespace Arpg::Dungeons
{
    void InstallBossSkills();

    // How the spell's first damage (healing: heal) effect grows with the caster's level; false = by a scaling class, or no such effect.
    bool SpellRuleOf(SpellInfo const* spell, bool healing, Core::SpellLevelRule& out);

    // Nearest living dungeon boss (tests), or null.
    Creature* NearestDungeonBoss(Player* player, float range);
    // "boss entry=… original=… level=… mod=… floor=… skills=0|1 fighting=0|1 next=quick|slow|lob next_ms=…"
    std::string DescribeBoss(Player* player, Creature* boss);
    // Uses a skill now at the player: quick, slow or lob.
    bool ForceBossSkill(Player* player, Creature* boss, std::string const& skill, std::string& out);
}

#endif
