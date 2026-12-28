// Pure: effect affixes (SPEC 4.1, change m2-affix-loot task 4.3). No game headers - unit-tested in arpg/unittests.
// Effect values are in hundredths of a percent (250 = 2.5%), as stored in item_instance_arpg_affix.value.
#ifndef ARPG_CORE_AFFIXEFFECTS_H
#define ARPG_CORE_AFFIXEFFECTS_H

#include <array>
#include <cstdint>
#include <string>

namespace Arpg::Core
{
    enum class Effect : int
    {
        None = 0,
        // offense
        LeechPct, HealOnHitPct, DmgVsElitePct, WeaponDmgPct, SpellPowerPct, CrushingBlowPct, PowerOnHitPct, PowerLeechPct,
        ProcFireNova, ProcChainLightning, ProcFrostNova, ProcPoison, ProcBleed,
        // defense
        DrVsElitePct, ThornsPct, ArmorPct, RegenPct, PhoenixHealPct, CombatAbsorbPct, ProcStruckChain, CcReductionPct,
        SnareReductionPct, MoveSpeedPct, CastSpeedPct, CooldownRatePct,
        // healer (BALANCE §10)
        OverhealToDmgPct, HealToDmgPct, AtonementPct, MartyrDmgPct,
        // utility
        GoldFindPct, MagicFindPct, XpPct, SkillupPct, PetRangePct, PrismaticSocket,
        // caster / healer power (owner 2026-11-28; appended: the client patch's display rows use these indexes)
        SpellLeechPct, SteadyPct, HealShieldPct,
        HealProcFire, HealProcFrost, HealProcNature, HealProcHoly,
        HealNovaFire, HealNovaFrost, HealNovaNature, HealNovaHoly,
        // m17-vows Zealot (owner 2026-12-04): like Atonement, but heals only other group members, never the dealer
        AllyAtonementPct,
        // m24-exotic-crafting (owner 2026-12-10): procs on the player's own DoT ticks
        DotProcNova, DotProcChain, DotProcSpread,
        // m41-damage-wards (owner 2026-12-23): less physical / magic damage taken (shields, rings, necks)
        PhysDrPct, MagicDrPct,
        // m69-malefic (owner 2026-12-28): the casters' Cruel, % spell damage and healing (Loot/SpellMight.cpp)
        SpellDmgPct,
        Count
    };

    // arpg_affix.effect string -> Effect (None if unknown or a flat stat).
    Effect EffectFromName(std::string const& name);
    char const* EffectName(Effect e);

    // Summed effect values of everything a character wears, with caps applied by Get().
    class EffectTotals
    {
    public:
        // damage: a proc line's rolled damage % (hundredths of max(AP, SP)), 0 = none. Sources of one effect average it.
        void Add(Effect e, int32_t value, int32_t damage = 0)
        {
            if (!Valid(e)) return;
            _v[size_t(e)] += value;
            if (damage > 0) { _d[size_t(e)] += damage; ++_n[size_t(e)]; }
        }
        void Remove(Effect e, int32_t value, int32_t damage = 0)
        {
            if (!Valid(e)) return;
            _v[size_t(e)] -= value;
            if (damage > 0 && _n[size_t(e)] > 0) { _d[size_t(e)] -= damage; --_n[size_t(e)]; }
        }
        int32_t Raw(Effect e) const { return Valid(e) ? _v[size_t(e)] : 0; }
        // Average damage % of the effect's sources (hundredths); 0 if none carries one.
        int32_t Damage(Effect e) const { return Valid(e) && _n[size_t(e)] > 0 ? _d[size_t(e)] / _n[size_t(e)] : 0; }
        // Capped total in hundredths of a percent (move speed -50%..30%, cast speed 30%, cooldown 30%, CC/snare reduction 75%,
        // leech 20%, damage reduction 50%).
        int32_t Get(Effect e) const;
        bool Any() const;
    private:
        static bool Valid(Effect e) { return int(e) > 0 && int(e) < int(Effect::Count); }
        std::array<int32_t, size_t(Effect::Count)> _v{};
        std::array<int32_t, size_t(Effect::Count)> _d{};
        std::array<int32_t, size_t(Effect::Count)> _n{};
    };

    // m24-exotic-crafting: chance-based procs and their rank scale (arpg_proc_rank).
    enum class ProcKind : int { None = -1, Hit = 0, Dot = 1, Heal = 2 };
    // Hit: on-hit / spell-hit / when-struck procs and crushing blow; Dot: DoT-tick procs; Heal: heal procs and heal novas.
    ProcKind ProcKindOf(Effect e);
    constexpr int ProcRanks = 6;
    struct ProcRank { int32_t chanceMin = 0, chanceMax = 0, damage = 0; };   // hundredths of a percent
    struct ProcRankTable
    {
        ProcRank rows[3][ProcRanks];   // [kind][rank - 1]
        int bracketRank[10] = { 1, 1, 2, 2, 3, 3, 4, 4, 5, 6 };   // [bracket / 10] -> rank (index 0 unused)
        int variancePct = 10;          // damage window = rank damage +- this %
        ProcRankTable();               // the owner's defaults (2026-12-10)
        ProcRank const& Row(ProcKind k, int rank) const;
    };
    // Affix tier -> rank (T1..T5 = 1..5, Ascended T6-T8 = 6); Workbench bracket (10..90) -> rank.
    int ProcRankForTier(int tier);
    int ProcRankForBracket(ProcRankTable const& t, int bracket);
    // Rolls in [0, 1): chance within the rank window (rounded to tenths), damage within +- variance of the rank damage.
    int32_t RollProcChance(ProcRank const& r, double roll);
    int32_t RollProcDamage(ProcRankTable const& t, ProcRank const& r, double roll);
    // True when `value` lies in the rank window (migration check of stored lines).
    bool InProcWindow(ProcRank const& r, int32_t chance);
    // Proc damage = power x damage hundredths.
    uint32_t ProcDamage(uint32_t power, int32_t damageHundredths);
    // Global proc cooldown: ready when now has reached readyAt (wrap-safe).
    bool ProcCooldownReady(uint32_t now, uint32_t readyAt);

    // Heal procs (heal_proc_* / heal_nova_*): the damage share (hundredths of a percent of the heal) follows the proc chance:
    // single target 5 % -> 20 %, 35 % -> 60 %; nova (all enemies near) 10 % -> 10 %, 45 % -> 30 %. Clamped to those ends.
    int32_t HealProcDamagePct(int32_t chanceHundredths, bool nova);
    // Steady: damage reduction (hundredths) against a pack: steady / 10 per attacker beyond the first, at most 4 extra.
    int32_t SteadyPackReduction(int32_t steadyHundredths, int attackers);

    // Percent-of helper: amount * hundredths / 10000, rounded down, never negative.
    uint32_t PctOf(uint32_t amount, int32_t hundredths);

    // m41: the effect that lowers this kind of damage taken, and what is left of a hit (total in hundredths of a percent).
    Effect WardEffect(bool physical);
    uint32_t AfterWard(uint32_t damage, int32_t hundredths);

    // m69: roll weight of a caster affix: weight x pct % for an Intellect build, unchanged for the others.
    uint32_t CasterWeight(uint32_t weight, bool intellectBuild, uint32_t pct);
    // Proc check: chance in hundredths of a percent vs a roll in [0, 10000). Force = always.
    bool ProcRoll(int32_t chanceHundredths, uint32_t roll0to9999, bool force);

    // Crushing blow: extra damage = value-independent 10% of the target's CURRENT health, capped to 2.5% for elites/bosses
    // (D2's quarter for bosses) and to 3x the triggering hit so trash fights stay fast but bosses don't melt.
    uint32_t CrushingBlowDamage(uint32_t targetCurrentHealth, bool eliteOrBoss, uint32_t triggeringHit);

    // Phoenix (cheat death): if lethal and ready, the damage is reduced to leave 1 HP and the victim heals value% of max health.
    struct PhoenixResult { bool triggered; uint32_t damage; uint32_t heal; };
    PhoenixResult Phoenix(uint32_t damage, uint32_t currentHealth, uint32_t maxHealth, int32_t valueHundredths, bool ready);

    // Absorb pool: takes what it can from damage; returns the damage left, updates the pool.
    uint32_t AbsorbFromPool(uint32_t damage, uint32_t& pool);
}

#endif
