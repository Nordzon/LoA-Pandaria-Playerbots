// Effect affixes in the game (SPEC 4.1, change m2-affix-loot task 4.3): lifesteal, on-hit procs, thorns, move speed...
// Per-character totals are kept in step with equipped items by Loot/AffixStats (same equip/unequip/login hook).
// Tuning (spells for the combat log / roots / DoTs, % of the hit, radius, targets, cooldowns) is in arpg_affix_effect.
#ifndef ARPG_LOOT_AFFIXEFFECTS_H
#define ARPG_LOOT_AFFIXEFFECTS_H

#include "Core/AffixEffects.h"
#include "Loot/AffixRoller.h"
#include "Loot/Uniques.h"

#include "Define.h"

#include <string>
#include <list>
#include <vector>

class Player;
class Unit;
class WorldObject;

namespace Arpg::Loot
{
    // Startup / .arpg reload: reads arpg_affix_effect. Returns a one-line summary.
    std::string LoadEffectData();
    // m24: the proc rank scale (arpg_proc_rank / arpg_proc_bracket, loaded by LoadEffectData).
    Arpg::Core::ProcRankTable ProcRanks();
    // Registers the UnitScript/PlayerScript hooks and the loot-money hook.
    void InstallAffixEffects();

    // Called by AffixStats when an item's lines are applied (equip, login) or removed (unequip, break).
    void ApplyEffectLines(Player* player, std::vector<EffectLine> const& lines, bool apply);
    // Shared with the Vows (m17): enemies near `center` that are hostile or already fighting `attacker` (no critters, no
    // neutral bystanders), nearest first; damage / heal dealt by our code (our damage hooks ignore it: no proc chains).
    std::list<Unit*> HostilesNear(Unit* attacker, WorldObject* center, float radius);
    uint32 DealOurDamage(Unit* attacker, Unit* target, uint32 amount, uint32 spellId, uint32 schoolMask);
    void DealOurHeal(Player* healer, Unit* who, uint32 amount, uint32 spellId);
    bool InOurDamage();   // true while our code deals damage / heals (hooks must not react to it)
    // A DoT tick our own code dealt (m20c: Demonic Siphon): rolls the player's DoT-tick procs (Withering, Blighted, Contagion).
    void FireOurDotProcs(Player* player, Unit* target);
    // Paragon Utility (m4): extra move speed above the affix cap, in hundredths of a percent (set, not added).
    void SetParagonMoveSpeed(Player* player, int32 hundredths);
    // Called by AffixStats on equip/unequip of a Unique: its power becomes active / inactive (idempotent per item).
    void ApplyUniquePower(Player* player, uint32 itemGuid, bool apply);

    // m52, for Loot/UniqueEffects: the character's active powers of a trigger; does one fire now (chance / every Nth, cooldown);
    // Power = max(attack power, spell power); shield pool; a bleed over ms; switching a power on or off without an item (tests).
    std::vector<ActivePower> ActivePowersOf(Player* player, Core::PowerTrigger trigger);
    bool UniqueTriggers(Player* player, ActivePower const& power);
    bool UniqueReady(Player* player, ActivePower const& power);   // cooldown only, nothing rolled or started
    void FireUniqueDamage(Player* player, Unit* target, ActivePower const& power);
    uint32 UniquePowerStat(Player* player);
    void AddShieldPool(Player* player, uint32 amount);
    void ApplyOurBleed(Player* player, Unit* target, uint32 total, uint32 durationMs);
    void SetTestPower(Player* player, ActivePower const& power, bool on);

    // Logout: forget the character.
    void ForgetEffects(uint64 playerGuid);

    // Capped total of one effect for a character (0 if none).
    int32 EffectTotal(Player* player, Core::Effect e);
    // What the weapon damage % lines (Cruel) do to the hands: each line multiplies (25% + 25% = 1.5625), as on the strikes.
    double WeaponDamageMultiplier(Player* player);
    // ".arpg loot effects <char>": every non-zero effect total.
    std::string DescribeEffects(Player* player);
    // ".arpg test effect <char> <name> <value>": adds (or with a negative value removes) a test effect line.
    bool AddTestEffect(Player* player, std::string const& name, int32 value, std::string& message, int32 damage = 0);
}

#endif
