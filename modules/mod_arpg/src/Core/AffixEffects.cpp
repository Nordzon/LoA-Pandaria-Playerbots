#include "AffixEffects.h"

#include <algorithm>
#include <map>

namespace Arpg::Core
{
    namespace
    {
        struct Named { Effect e; char const* name; };
        // Names = arpg_affix.effect (modules/mod_arpg/sql/tools/gen_affix_sql.py POOL)
        Named const kNames[] = {
            { Effect::LeechPct, "leech_pct" }, { Effect::HealOnHitPct, "heal_on_hit_pct" },
            { Effect::DmgVsElitePct, "dmg_vs_elite_pct" }, { Effect::WeaponDmgPct, "weapon_dmg_pct" },
            { Effect::SpellPowerPct, "spell_power_pct" }, { Effect::CrushingBlowPct, "crushing_blow_pct" },
            { Effect::PowerOnHitPct, "power_on_hit_pct" }, { Effect::PowerLeechPct, "power_leech_pct" },
            { Effect::ProcFireNova, "proc_fire_nova" }, { Effect::ProcChainLightning, "proc_chain_light" },
            { Effect::ProcFrostNova, "proc_frost_nova" }, { Effect::ProcPoison, "proc_poison" }, { Effect::ProcBleed, "proc_bleed" },
            { Effect::DrVsElitePct, "dr_vs_elite_pct" }, { Effect::ThornsPct, "thorns_pct" }, { Effect::ArmorPct, "armor_pct" },
            { Effect::RegenPct, "regen_pct" }, { Effect::PhoenixHealPct, "phoenix_heal_pct" },
            { Effect::CombatAbsorbPct, "combat_absorb_pct" }, { Effect::ProcStruckChain, "proc_struck_chain" },
            { Effect::CcReductionPct, "cc_reduction_pct" }, { Effect::SnareReductionPct, "snare_reduction_pct" },
            { Effect::MoveSpeedPct, "move_speed_pct" }, { Effect::CastSpeedPct, "cast_speed_pct" },
            { Effect::CooldownRatePct, "cooldown_rate_pct" }, { Effect::OverhealToDmgPct, "overheal_to_dmg_pct" },
            { Effect::HealToDmgPct, "heal_to_dmg_pct" }, { Effect::AtonementPct, "atonement_pct" },
            { Effect::MartyrDmgPct, "martyr_dmg_pct" }, { Effect::GoldFindPct, "gold_find_pct" },
            { Effect::MagicFindPct, "magic_find_pct" }, { Effect::XpPct, "xp_pct" }, { Effect::SkillupPct, "skillup_pct" },
            { Effect::PetRangePct, "pet_range_pct" }, { Effect::PrismaticSocket, "prismatic_socket" },
            { Effect::SpellLeechPct, "spell_leech_pct" }, { Effect::SteadyPct, "steady_pct" }, { Effect::HealShieldPct, "heal_shield_pct" },
            { Effect::HealProcFire, "heal_proc_fire" }, { Effect::HealProcFrost, "heal_proc_frost" },
            { Effect::HealProcNature, "heal_proc_nature" }, { Effect::HealProcHoly, "heal_proc_holy" },
            { Effect::HealNovaFire, "heal_nova_fire" }, { Effect::HealNovaFrost, "heal_nova_frost" },
            { Effect::HealNovaNature, "heal_nova_nature" }, { Effect::HealNovaHoly, "heal_nova_holy" },
            { Effect::AllyAtonementPct, "ally_atonement_pct" },
            { Effect::DotProcNova, "dot_proc_nova" }, { Effect::DotProcChain, "dot_proc_chain" },
            { Effect::DotProcSpread, "dot_proc_spread" },
            { Effect::PhysDrPct, "phys_dr_pct" }, { Effect::MagicDrPct, "magic_dr_pct" },
            { Effect::SpellDmgPct, "spell_dmg_pct" },
        };
    }

    Effect EffectFromName(std::string const& name)
    {
        for (Named const& n : kNames)
            if (name == n.name)
                return n.e;
        return Effect::None;
    }

    char const* EffectName(Effect e)
    {
        for (Named const& n : kNames)
            if (n.e == e)
                return n.name;
        return "none";
    }

    int32_t EffectTotals::Get(Effect e) const
    {
        // Movement speed may go below zero (m17-vows: Juggernaut -10%), never below -50%; everything else is never negative.
        if (e == Effect::MoveSpeedPct)
            return std::max(-5000, std::min(Raw(e), 3000));
        int32_t v = std::max(0, Raw(e));
        switch (e)
        {
            case Effect::MoveSpeedPct: case Effect::CastSpeedPct: case Effect::CooldownRatePct: return std::min(v, 3000);
            case Effect::CcReductionPct: case Effect::SnareReductionPct: return std::min(v, 7500);
            case Effect::LeechPct: case Effect::SpellLeechPct: return std::min(v, 2000);
            case Effect::SteadyPct: return std::min(v, 9000);
            case Effect::HealShieldPct: return std::min(v, 5000);
            case Effect::DrVsElitePct: case Effect::PhysDrPct: case Effect::MagicDrPct: return std::min(v, 5000);
            default: return ProcKindOf(e) != ProcKind::None ? std::min(v, 10000) : v;   // m24: proc chances at most 100%
        }
    }

    bool EffectTotals::Any() const
    {
        for (int32_t v : _v)
            if (v)
                return true;
        return false;
    }

    Effect WardEffect(bool physical)
    {
        return physical ? Effect::PhysDrPct : Effect::MagicDrPct;
    }

    uint32_t AfterWard(uint32_t damage, int32_t hundredths)
    {
        return damage - std::min(damage, PctOf(damage, std::clamp(hundredths, 0, 10000)));
    }

    uint32_t CasterWeight(uint32_t weight, bool intellectBuild, uint32_t pct)
    {
        return intellectBuild ? uint32_t(uint64_t(weight) * pct / 100u) : weight;
    }

    int32_t HealProcDamagePct(int32_t chance, bool nova)
    {
        int32_t const c0 = nova ? 1000 : 500, c1 = nova ? 4500 : 3500;   // chance range (T1 .. T5)
        int32_t const d0 = nova ? 1000 : 2000, d1 = nova ? 3000 : 6000;  // damage share range
        int32_t c = std::clamp(chance, c0, c1);
        return d0 + (c - c0) * (d1 - d0) / (c1 - c0);
    }

    int32_t SteadyPackReduction(int32_t steady, int attackers)
    {
        if (steady <= 0 || attackers <= 1)
            return 0;
        int extra = std::min(attackers - 1, 4);
        return std::min(5000, steady / 10 * extra);
    }

    uint32_t PctOf(uint32_t amount, int32_t hundredths)
    {
        if (hundredths <= 0)
            return 0;
        return uint32_t(uint64_t(amount) * uint64_t(hundredths) / 10000u);
    }

    bool ProcRoll(int32_t chanceHundredths, uint32_t roll0to9999, bool force)
    {
        if (chanceHundredths <= 0)
            return false;
        return force || roll0to9999 < uint32_t(chanceHundredths);
    }

    uint32_t CrushingBlowDamage(uint32_t targetCurrentHealth, bool eliteOrBoss, uint32_t triggeringHit)
    {
        uint32_t d = eliteOrBoss ? targetCurrentHealth / 40u : targetCurrentHealth / 10u;
        uint64_t cap = uint64_t(triggeringHit) * 3u;
        return uint32_t(std::min<uint64_t>(d, cap));
    }

    PhoenixResult Phoenix(uint32_t damage, uint32_t currentHealth, uint32_t maxHealth, int32_t valueHundredths, bool ready)
    {
        if (!ready || valueHundredths <= 0 || damage < currentHealth || currentHealth == 0)
            return { false, damage, 0 };
        return { true, currentHealth - 1, PctOf(maxHealth, valueHundredths) };
    }

    uint32_t AbsorbFromPool(uint32_t damage, uint32_t& pool)
    {
        uint32_t taken = std::min(damage, pool);
        pool -= taken;
        return damage - taken;
    }

    ProcKind ProcKindOf(Effect e)
    {
        switch (e)
        {
            case Effect::ProcFireNova: case Effect::ProcChainLightning: case Effect::ProcFrostNova: case Effect::ProcPoison:
            case Effect::ProcBleed: case Effect::ProcStruckChain: case Effect::CrushingBlowPct:
                return ProcKind::Hit;
            case Effect::DotProcNova: case Effect::DotProcChain: case Effect::DotProcSpread:
                return ProcKind::Dot;
            case Effect::HealProcFire: case Effect::HealProcFrost: case Effect::HealProcNature: case Effect::HealProcHoly:
            case Effect::HealNovaFire: case Effect::HealNovaFrost: case Effect::HealNovaNature: case Effect::HealNovaHoly:
                return ProcKind::Heal;
            default:
                return ProcKind::None;
        }
    }

    ProcRankTable::ProcRankTable()
    {
        // Owner 2026-12-10: hit 20-30% .. 70-80%, damage 50% .. 150%; DoT half chance, damage 40% .. 120%; heal 30-40% .. 80-90%.
        for (int i = 0; i < ProcRanks; ++i)
        {
            rows[0][i] = { 2000 + i * 1000, 3000 + i * 1000, 5000 + i * 2000 };
            rows[1][i] = { 1000 + i * 500, 1500 + i * 500, 4000 + i * 1600 };
            rows[2][i] = { 3000 + i * 1000, 4000 + i * 1000, 5000 + i * 2000 };
        }
    }

    ProcRank const& ProcRankTable::Row(ProcKind k, int rank) const
    {
        int const kind = k == ProcKind::None ? 0 : int(k);
        return rows[kind][std::clamp(rank, 1, ProcRanks) - 1];
    }

    int ProcRankForTier(int tier)
    {
        return std::clamp(tier, 1, ProcRanks);
    }

    int ProcRankForBracket(ProcRankTable const& t, int bracket)
    {
        return std::clamp(t.bracketRank[std::clamp(bracket / 10, 1, 9)], 1, ProcRanks);
    }

    int32_t RollProcChance(ProcRank const& r, double roll)
    {
        double const u = std::clamp(roll, 0.0, 0.999999);
        int32_t const v = r.chanceMin + int32_t(u * double(r.chanceMax - r.chanceMin + 1));
        int32_t const tenths = (v + 5) / 10 * 10;   // shown to 0.1%
        return std::clamp(tenths, r.chanceMin, r.chanceMax);
    }

    int32_t RollProcDamage(ProcRankTable const& t, ProcRank const& r, double roll)
    {
        double const u = std::clamp(roll, 0.0, 1.0);
        double const v = double(std::clamp(t.variancePct, 0, 90)) / 100.0;
        return int32_t(double(r.damage) * (1.0 - v + 2.0 * v * u) + 0.5);
    }

    bool InProcWindow(ProcRank const& r, int32_t chance)
    {
        return chance >= r.chanceMin && chance <= r.chanceMax;
    }

    uint32_t ProcDamage(uint32_t power, int32_t damageHundredths)
    {
        return PctOf(power, damageHundredths);
    }

    bool ProcCooldownReady(uint32_t now, uint32_t readyAt)
    {
        return int32_t(now - readyAt) >= 0;
    }
}
