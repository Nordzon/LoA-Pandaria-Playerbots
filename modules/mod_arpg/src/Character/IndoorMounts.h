// m37-indoor-mounts (owner 2026-12-16): ground-only mounts (arpg_indoor_mount, sql/tools/gen_indoor_mounts.py) lose
// SPELL_ATTR0_OUTDOORS_ONLY in memory, so they can be summoned indoors (caves, dungeons) and are not dropped on entering
// one. Flying mounts keep the rule. The client side is the same rows cleared in SpellMisc.dbc (build-client-patch.py);
// dungeons / raids allow mounts via instance_template.allowMount (same SQL file). Arpg.Mount.IndoorGround (1).
// m82-combat-mounts (owner 2027-01-01): all mounts also lose SPELL_ATTR0_CANT_USED_IN_COMBAT (client: same patch function).
// Dungeons / raids: ground-only mounts only; battlegrounds: none. Arpg.Mount.InCombat, Arpg.Mount.InCombatDungeon.
#ifndef ARPG_CHARACTER_INDOORMOUNTS_H
#define ARPG_CHARACTER_INDOORMOUNTS_H

#include "Define.h"
#include <string>

namespace Arpg::Character
{
    // Startup and .arpg reload: restore the spells changed last time, then (if on) clear the attribute again.
    std::string ApplyIndoorMounts();
    // Tests: whether this spell is outdoors-only right now (after ApplyIndoorMounts).
    bool IsOutdoorsOnly(uint32 spellId);
}

#endif
