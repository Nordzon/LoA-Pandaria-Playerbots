#include "Loot/AffixEffects.h"
#include "Loot/SpellMight.h"
#include "Character/Difficulty.h"
#include "Monsters/Champions.h"

#include "ArpgConfig.h"
#include "ArpgHooks.h"
#include "Test/TestEvents.h"
#include "Loot/Uniques.h"

#include "CellImpl.h"
#include "Creature.h"
#include "DatabaseEnv.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "Group.h"
#include "Log.h"
#include "Player.h"
#include "Random.h"
#include "ScriptMgr.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "SpellHistory.h"
#include "Spell.h"
#include "Timer.h"

#include <algorithm>
#include <list>
#include <map>
#include <mutex>
#include <unordered_map>

namespace
{
    using Arpg::Core::Effect;
    using Arpg::Core::EffectTotals;
    using Arpg::Core::PctOf;

    struct EffectTuning
    {
        uint32 spellId = 0;
        uint32 hitPct = 0;
        float radius = 0.0f;
        uint32 maxTargets = 1;
        uint32 durationMs = 0;
        uint32 cooldownMs = 0;
        uint32 schoolMask = SPELL_SCHOOL_MASK_NORMAL;
    };

    struct PlayerFx
    {
        EffectTotals totals;
        std::vector<int32> weaponPctLines;   // weapon damage % lines in force: they multiply on the hands (WeaponDamageMultiplier)
        uint32 absorbPool = 0;      // Warding: refilled when a fight starts
        bool inCombat = false;
        uint32 phoenixReadyAt = 0;  // getMSTime() when Phoenix may trigger again
        uint32 lastRegen = 0;
        bool aurasDirty = true;     // move/cast speed auras need a refresh (done in OnUpdate, when in world)
        std::vector<Arpg::Loot::ActivePower> powers;   // equipped Uniques' powers (m3)
        std::map<uint32, uint32> powerReadyAt;          // item guid -> getMSTime() when the power may fire again
        std::map<uint32, int> powerHits;                 // item guid -> hits counted (every Nth hit)
        int32 paragonMove = 0;                           // Paragon Utility: move speed above the cap (hundredths of %)
        int32 moveApplied = 0;                           // move speed in the core's speed (ArpgHooks::SpeedMultiplier)
        std::vector<uint32> pendingCooldowns;            // spells just cast: their cooldown is shortened next update
        std::map<uint32, uint16> skills;                 // profession skill values seen (skill-up affix)
        uint32 lastSkillCheck = 0;
        uint32 procReadyAt = 0;                          // m24: getMSTime() when any proc may fire again (global cooldown)
    };

    // Profession skill lines (primary + secondary) the skill-up affix watches.
    uint32 const ProfessionSkills[] = { 164, 165, 171, 182, 186, 197, 202, 333, 393, 755, 773, 129, 185, 356, 794 };

    enum class CcKind { None, Control, Snare };

    // Hostile crowd control (stun, fear, confuse, charm, silence, pacify) or a snare/root.
    CcKind CcKindOf(SpellInfo const* si)
    {
        CcKind k = CcKind::None;
        for (uint8 i = 0; i < MAX_SPELL_EFFECTS; ++i)
        {
            if (!si->Effects[i].IsAura())
                continue;
            switch (si->Effects[i].ApplyAuraName)
            {
                case SPELL_AURA_MOD_STUN: case SPELL_AURA_MOD_FEAR: case SPELL_AURA_MOD_CONFUSE: case SPELL_AURA_MOD_CHARM:
                case SPELL_AURA_MOD_SILENCE: case SPELL_AURA_MOD_PACIFY_SILENCE: case SPELL_AURA_MOD_PACIFY:
                    return CcKind::Control;
                case SPELL_AURA_MOD_DECREASE_SPEED: case SPELL_AURA_MOD_ROOT:
                    k = CcKind::Snare;
                    break;
                default:
                    break;
            }
        }
        return k;
    }

    std::mutex g_lock;
    std::map<Effect, EffectTuning> g_tuning;
    Arpg::Core::ProcRankTable g_ranks;                   // m24: arpg_proc_rank
    std::unordered_map<uint64, PlayerFx> g_fx;

    // >0 while we deal damage or heal ourselves: our hooks then do nothing (no proc chains, no thorns ping-pong).
    thread_local int t_depth = 0;
    // m24: set by ModifyHealReceived just before the core's DealHeal -> OnHeal: the heal is a HoT tick (heal procs roll at half).
    thread_local bool t_hotTick = false;
    struct Guard { Guard() { ++t_depth; } ~Guard() { --t_depth; } };

    EffectTuning Tuning(Effect e)
    {
        std::lock_guard<std::mutex> l(g_lock);
        auto it = g_tuning.find(e);
        return it == g_tuning.end() ? EffectTuning() : it->second;
    }

    bool TotalsOf(Unit* u, EffectTotals& out)
    {
        Player* p = u ? u->ToPlayer() : nullptr;
        if (!p)
            return false;
        std::lock_guard<std::mutex> l(g_lock);
        auto it = g_fx.find(p->GetGUID().GetCounter());
        if (it == g_fx.end() || !it->second.totals.Any())
            return false;
        out = it->second.totals;
        return true;
    }

    void Record(Player* p, std::string const& line)
    {
        if (Arpg::TestEvents::Enabled())
            Arpg::TestEvents::Record(p->GetGUID().GetCounter(), "fx " + line);
    }

    bool ForceProcs() { return sArpgConfig.Get().forceProcs; }

    bool IsEliteOrBoss(Unit* u)
    {
        Creature* c = u ? u->ToCreature() : nullptr;
        return c && (c->isElite() || c->isWorldBoss() || c->IsDungeonBoss());
    }

    uint32 DealProcDamage(Unit* attacker, Unit* target, uint32 amount, uint32 spellId, uint32 schoolMask)
    {
        if (!amount || !target || !target->IsAlive() || !attacker->IsValidAttackTarget(target))
            return 0;
        Guard g;
        SpellNonMeleeDamage d(attacker, target, spellId, schoolMask);
        d.damage = amount;
        attacker->DealSpellDamage(&d, false);
        attacker->SendSpellNonMeleeDamageLog(&d);
        return amount;
    }

    void Heal(Player* p, Unit* who, uint32 amount, uint32 spellId)
    {
        if (!amount || !who || !who->IsAlive())
            return;
        Guard g;
        if (SpellInfo const* si = spellId ? sSpellMgr->GetSpellInfo(spellId) : nullptr)
            p->HealBySpell(who, si, amount);
        else
            who->ModifyHealth(int32(amount));
    }

    std::list<Unit*> EnemiesNear(Unit* attacker, WorldObject* center, float radius)
    {
        std::list<Unit*> units;
        Trinity::AnyUnfriendlyUnitInObjectRangeCheck check(center, attacker, radius);
        Trinity::UnitListSearcher<Trinity::AnyUnfriendlyUnitInObjectRangeCheck> searcher(center, units, check);
        Cell::VisitAllObjects(center, searcher, radius);
        // Owner 2026-11-22: splash/chain procs only hit what is hostile or already fighting (no neutral turkeys, no critters,
        // no pulling neutral packs). The primary target of a proc is added by the caller, not filtered here.
        units.remove_if([attacker](Unit* u)
        {
            if (!attacker->IsValidAttackTarget(u))
                return true;
            if (Creature* c = u->ToCreature())
                if (c->GetCreatureTemplate() && c->GetCreatureTemplate()->type == CREATURE_TYPE_CRITTER)
                    return true;
            Unit* v = u->GetVictim();
            bool fighting = u->IsInCombatWith(attacker) || (v && (v == attacker || v->IsFriendlyTo(attacker)));
            return !fighting && u->GetReactionTo(attacker) >= REP_NEUTRAL;   // neutral bystanders (turkeys, deer) are left alone
        });
        units.sort([center](Unit* a, Unit* b) { return center->GetExactDist(a) < center->GetExactDist(b); });
        return units;
    }

    void ApplyDot(Player* p, Unit* target, EffectTuning const& t, uint32 total)
    {
        if (!total || !target->IsAlive())
            return;
        Aura* a = nullptr;
        {
            Guard g;
            a = t.spellId ? p->AddAura(t.spellId, target) : nullptr;
        }
        if (!a)
        {
            DealProcDamage(p, target, total, t.spellId, t.schoolMask);   // no aura: deal it at once
            return;
        }
        if (t.durationMs)
        {
            a->SetMaxDuration(int32(t.durationMs));
            a->SetDuration(int32(t.durationMs));
        }
        for (uint8 i = 0; i < MAX_SPELL_EFFECTS; ++i)
            if (AuraEffect* e = a->GetEffect(i))
                if (e->GetAuraType() == SPELL_AURA_PERIODIC_DAMAGE)
                {
                    uint32 amplitude = e->GetAmplitude() > 0 ? uint32(e->GetAmplitude()) : 1000u;
                    uint32 ticks = std::max<uint32>(1, (t.durationMs ? t.durationMs : uint32(a->GetMaxDuration())) / amplitude);
                    e->ChangeAmount(float(std::max<uint32>(1, total / ticks)));
                }
    }

    using Arpg::Loot::ActivePower;
    using Arpg::Core::PowerTrigger;
    using Arpg::Core::PowerKind;

    std::vector<ActivePower> PowersOf(Player* p, PowerTrigger trigger)
    {
        std::vector<ActivePower> out;
        std::lock_guard<std::mutex> l(g_lock);
        auto it = g_fx.find(p->GetGUID().GetCounter());
        if (it != g_fx.end())
            for (ActivePower const& a : it->second.powers)
                if (a.trigger == trigger)
                    out.push_back(a);
        return out;
    }

    // Cooldown + (for every-Nth) the hit counter. True = fire now.
    bool PowerTriggers(Player* p, ActivePower const& a)
    {
        uint32 now = getMSTime();
        std::lock_guard<std::mutex> l(g_lock);
        PlayerFx& fx = g_fx[p->GetGUID().GetCounter()];
        if (!Arpg::Core::PowerReady(now, fx.powerReadyAt[a.itemGuid]))
            return false;
        bool fire;
        if (a.trigger == PowerTrigger::EveryNthHit)
        {
            int& hits = fx.powerHits[a.itemGuid];
            fire = ++hits >= std::max(1, a.triggerValue);
            if (fire)
                hits = 0;
        }
        else
            fire = Arpg::Core::ProcRoll(a.triggerValue * 100, urand(0, 9999), sArpgConfig.Get().forceProcs);
        if (fire && a.cooldownMs)
            fx.powerReadyAt[a.itemGuid] = now + a.cooldownMs;
        return fire;
    }

    uint32 PowerOf(Player* p)
    {
        // Spell power that is a share of attack power (Enhancement; m49 raises it with the weapon): procs stay on attack power.
        if (p->HasAuraType(SPELL_AURA_OVERRIDE_SPELL_POWER_BY_AP_PCT))
            return uint32(std::max(0.0f, p->GetTotalAttackPowerValue(BASE_ATTACK)));
        return Arpg::Core::PowerStat(uint32(std::max(0.0f, p->GetTotalAttackPowerValue(BASE_ATTACK))),
            uint32(std::max(0, p->SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_ALL))));
    }

    // A damage power hits the target (radius 0) or the target + enemies around it, up to max_targets.
    void FireDamagePower(Player* p, Unit* target, ActivePower const& a)
    {
        uint32 dmg = Arpg::Core::PowerAmount(PowerKind::Damage, a.magnitude, PowerOf(p), p->GetMaxHealth());
        uint32 n = 0;
        if (a.radius > 0.0f)
        {
            std::list<Unit*> around = EnemiesNear(p, target, a.radius);
            around.remove(target);
            around.push_front(target);
            for (Unit* u : around)
                if (n < a.maxTargets && DealProcDamage(p, u, dmg, a.spellId, a.schoolMask))
                    ++n;
        }
        else if (DealProcDamage(p, target, dmg, a.spellId, a.schoolMask))
            n = 1;
        // m52: Winter's Verdict slows what it hits.
        if (a.value2 && a.value1 && a.durationMs && a.kind == PowerKind::Damage)
        {
            Guard g;
            std::list<Unit*> slowed = a.radius > 0.0f ? EnemiesNear(p, target, a.radius) : std::list<Unit*>{ target };
            for (Unit* u : slowed)
                if (u->IsAlive())
                    if (Aura* s = p->AddAura(a.value1, u))
                    {
                        s->SetMaxDuration(int32(a.durationMs));
                        s->SetDuration(int32(a.durationMs));
                        for (uint8 i = 0; i < MAX_SPELL_EFFECTS; ++i)
                            if (AuraEffect* e = s->GetEffect(i))
                                if (e->GetAuraType() == SPELL_AURA_MOD_DECREASE_SPEED)
                                    e->ChangeAmount(-float(a.value2));
                    }
        }
        Record(p, "unique " + a.name + " dmg=" + std::to_string(dmg) + " targets=" + std::to_string(n));
    }

    // Attacker side, every landed hit (melee or spell): chance-on-hit and every-Nth-hit powers.
    void FireUniquePowersOnHit(Player* p, Unit* victim)
    {
        if (t_depth || !victim || !victim->IsAlive())
            return;
        for (PowerTrigger trig : { PowerTrigger::ChanceOnHit, PowerTrigger::EveryNthHit })
            for (ActivePower const& a : PowersOf(p, trig))
                if (a.kind == PowerKind::Damage && PowerTriggers(p, a))
                    FireDamagePower(p, victim, a);
    }

    // m24 (owner 2026-12-10): one global proc cooldown per player (Arpg.Proc.GlobalCooldownMs; 0 = none, every proc rolls).
    bool ProcReady(Player* p)
    {
        std::lock_guard<std::mutex> l(g_lock);
        auto it = g_fx.find(p->GetGUID().GetCounter());
        return it == g_fx.end() || Arpg::Core::ProcCooldownReady(getMSTime(), it->second.procReadyAt);
    }

    // A proc fired: start the global cooldown. True = the cooldown runs, so no further proc rolls for this event.
    bool ProcUsed(Player* p)
    {
        uint32 const cd = sArpgConfig.Get().m9.procGlobalCooldownMs;
        if (!cd)
            return false;
        std::lock_guard<std::mutex> l(g_lock);
        g_fx[p->GetGUID().GetCounter()].procReadyAt = getMSTime() + cd;
        return true;
    }

    // The effect's damage % (average of its sources); a source without a damage roll (Vows, charms) counts as rank 1.
    int32 ProcDamagePct(EffectTotals const& t, Effect e)
    {
        if (int32 d = t.Damage(e))
            return d;
        std::lock_guard<std::mutex> l(g_lock);
        return g_ranks.Row(Arpg::Core::ProcKindOf(e), 1).damage;
    }

    // Rolls the procs the player has among `effects` in random order (chance / chanceDiv); fire(e) deals one and returns
    // whether it did. Stops after the first one that fired while the global cooldown is on.
    template <class F>
    void RollProcs(Player* p, EffectTotals const& t, std::vector<Effect> effects, int32 chanceDiv, F fire)
    {
        effects.erase(std::remove_if(effects.begin(), effects.end(), [&t](Effect e) { return t.Get(e) <= 0; }), effects.end());
        if (effects.empty() || !ProcReady(p))
            return;
        for (size_t i = effects.size(); i > 1; --i)   // Fisher-Yates: no proc always wins the race for the cooldown
            std::swap(effects[i - 1], effects[urand(0, uint32(i - 1))]);
        bool const force = ForceProcs();
        for (Effect e : effects)
            if (Arpg::Core::ProcRoll(t.Get(e) / std::max(1, chanceDiv), urand(0, 9999), force) && fire(e) && ProcUsed(p))
                return;
    }

    // On-hit procs: Fire Nova (area), Chain Lightning (chain), Frost Nova (area + root), poison/bleed (DoT), crushing blow.
    // m24: damage = max(AP, SP) x the line's damage % (crushing blow keeps its share of the target's health).
    void FireProcs(Player* p, Unit* victim, uint32 hit, EffectTotals const& t)
    {
        if (t_depth || !hit || !victim || !victim->IsAlive())
            return;
        uint32 const power = PowerOf(p);
        RollProcs(p, t, { Effect::CrushingBlowPct, Effect::ProcFireNova, Effect::ProcChainLightning, Effect::ProcFrostNova,
            Effect::ProcPoison, Effect::ProcBleed }, 1, [&](Effect e)
        {
            if (!victim->IsAlive())
                return false;
            EffectTuning const tn = Tuning(e);
            uint32 const dmg = Arpg::Core::ProcDamage(power, ProcDamagePct(t, e));
            uint32 n = 0;
            switch (e)
            {
                case Effect::CrushingBlowPct:
                {
                    // Owner 2026-12-11: the line's damage % scales it (100% = 10% / 2.5% elite of current health, cap 3x the hit).
                    uint32 cb = uint32(uint64(Arpg::Core::CrushingBlowDamage(victim->GetHealth(), IsEliteOrBoss(victim), hit)) *
                        uint64(std::max(0, ProcDamagePct(t, e))) / 10000u);
                    DealProcDamage(p, victim, cb, 0, SPELL_SCHOOL_MASK_NORMAL);
                    Record(p, "proc crushing_blow dmg=" + std::to_string(cb));
                    return true;
                }
                case Effect::ProcFireNova:
                    for (Unit* u : EnemiesNear(p, victim, tn.radius ? tn.radius : 8.0f))
                        if (n < tn.maxTargets && DealProcDamage(p, u, dmg, tn.spellId, tn.schoolMask))
                            ++n;
                    Record(p, "proc fire_nova dmg=" + std::to_string(dmg) + " targets=" + std::to_string(n));
                    return true;
                case Effect::ProcChainLightning:
                {
                    std::list<Unit*> chain = EnemiesNear(p, victim, tn.radius ? tn.radius : 10.0f);
                    chain.remove(victim);
                    chain.push_front(victim);
                    for (Unit* u : chain)
                        if (n < tn.maxTargets && DealProcDamage(p, u, dmg, tn.spellId, tn.schoolMask))
                            ++n;
                    Record(p, "proc chain_lightning dmg=" + std::to_string(dmg) + " targets=" + std::to_string(n));
                    return true;
                }
                case Effect::ProcFrostNova:
                    for (Unit* u : EnemiesNear(p, p, tn.radius ? tn.radius : 8.0f))
                    {
                        if (n >= tn.maxTargets)
                            break;
                        if (DealProcDamage(p, u, dmg, tn.spellId, tn.schoolMask) && u->IsAlive())
                        {
                            Guard g;
                            if (tn.spellId)
                                p->AddAura(tn.spellId, u);   // Frost Nova's aura = the root
                            ++n;
                        }
                    }
                    Record(p, "proc frost_nova dmg=" + std::to_string(dmg) + " targets=" + std::to_string(n));
                    return true;
                case Effect::ProcPoison:
                case Effect::ProcBleed:
                    ApplyDot(p, victim, tn, dmg);
                    Record(p, std::string(e == Effect::ProcPoison ? "proc poison" : "proc bleed") + " total=" + std::to_string(dmg));
                    return true;
                default:
                    return false;
            }
        });
    }

    // m24: procs on the player's own DoT ticks (half chance scale, lower damage - rolled into the lines themselves):
    // Withering = shadow nova at the target, Blighted = shadow chain from it, Contagion = the ticking DoT jumps to a neighbour.
    void FireDotProcs(Player* p, Unit* target, SpellInfo const* spellInfo, EffectTotals const& t)
    {
        if (t_depth || !target || !target->IsAlive())
            return;
        uint32 const power = PowerOf(p);
        RollProcs(p, t, { Effect::DotProcNova, Effect::DotProcChain, Effect::DotProcSpread }, 1, [&](Effect e)
        {
            EffectTuning tn = Tuning(e);
            uint32 const dmg = Arpg::Core::ProcDamage(power, ProcDamagePct(t, e));
            uint32 n = 0;
            if (e == Effect::DotProcNova)
            {
                for (Unit* u : EnemiesNear(p, target, tn.radius ? tn.radius : 8.0f))
                    if (n < tn.maxTargets && DealProcDamage(p, u, dmg, tn.spellId, tn.schoolMask))
                        ++n;
                Record(p, "proc dot_nova dmg=" + std::to_string(dmg) + " targets=" + std::to_string(n));
                return true;
            }
            if (e == Effect::DotProcChain)
            {
                std::list<Unit*> chain = EnemiesNear(p, target, tn.radius ? tn.radius : 10.0f);
                chain.remove(target);
                chain.push_front(target);
                for (Unit* u : chain)
                    if (n < tn.maxTargets && DealProcDamage(p, u, dmg, tn.spellId, tn.schoolMask))
                        ++n;
                Record(p, "proc dot_chain dmg=" + std::to_string(dmg) + " targets=" + std::to_string(n));
                return true;
            }
            // Contagion: the nearest other enemy that does not carry this DoT from us yet gets it, for the proc's damage.
            uint32 const spell = spellInfo ? spellInfo->Id : tn.spellId;
            Unit* to = nullptr;
            for (Unit* u : EnemiesNear(p, target, tn.radius ? tn.radius : 10.0f))
                if (u != target && !u->HasAura(spell, p->GetGUID()))
                {
                    to = u;
                    break;
                }
            if (!to)
                return false;
            tn.spellId = spell;
            if (!tn.durationMs)
                tn.durationMs = 6000;
            ApplyDot(p, to, tn, dmg);
            Record(p, "proc dot_spread spell=" + std::to_string(spell) + " total=" + std::to_string(dmg));
            return true;
        });
    }

    // Move speed and cast speed come from one passive aura each (arpg_affix_effect.spell_id), amount = capped total %.
    void RefreshAura(Player* p, Effect e, int32 totalHundredths)
    {
        EffectTuning tn = Tuning(e);
        if (!tn.spellId || !sSpellMgr->GetSpellInfo(tn.spellId))
            return;
        Guard g;
        if (totalHundredths <= 0)
        {
            p->RemoveAurasDueToSpell(tn.spellId);
            return;
        }
        Aura* a = p->GetAura(tn.spellId);
        if (!a)
            a = p->AddAura(tn.spellId, p);
        if (!a)
            return;
        a->SetMaxDuration(-1);
        a->SetDuration(-1);
        if (AuraEffect* eff = a->GetEffect(0))
            eff->ChangeAmount(float(totalHundredths) / 100.0f);
    }

    // Life leech split by school (owner 2026-11-28): Vampiric = physical, of the Soul-Drinker = spells (and DoT ticks).
    void LeechFor(Player* p, EffectTotals const& t, uint32 damage, bool physical)
    {
        Effect const e = physical ? Effect::LeechPct : Effect::SpellLeechPct;
        if (int32 l = t.Get(e))
        {
            uint32 heal = PctOf(damage, l);
            Heal(p, p, heal, Tuning(Effect::LeechPct).spellId);
            Record(p, std::string(physical ? "leech" : "spell_leech") + " heal=" + std::to_string(heal));
        }
    }

    // Steady (owner 2026-11-28 "protect you on a pack-basis"): less damage per attacker beyond the first.
    void SteadyReduce(Unit* target, uint32& damage)
    {
        EffectTotals vt;
        if (!damage || !TotalsOf(target, vt))
            return;
        int32 const red = Arpg::Core::SteadyPackReduction(vt.Get(Effect::SteadyPct), int(target->getAttackers().size()));
        if (red > 0)
        {
            uint32 const cut = std::max<uint32>(1, PctOf(damage, red));   // small hits still lose a point
            damage -= std::min(cut, damage);
            Record(target->ToPlayer(), "steady cut=" + std::to_string(cut) + " attackers=" + std::to_string(target->getAttackers().size()));
        }
    }

    void LootMoneyHook(Player* player, uint32& gold)
    {
        // Gold find in hundredths of a percent: item / Paragon effects, m39 the difficulty slider where the player stands
        // and, from a Champion's corpse, its mode's bonus (all on the same base).
        int32 g = 0;
        EffectTotals t;
        if (TotalsOf(player, t))
            g += t.Get(Effect::GoldFindPct);
        int32 const slider = int32(Arpg::Character::RewardOf(player).goldFindPct * 100.0f);
        int32 const mode = Arpg::Monsters::IsLootingChampion(player) ? int32(Arpg::Core::ModeReward(
            sArpgConfig.Get().championModeRewards, Arpg::Monsters::LootingChampionMode(player)).goldFindPct * 100.0f) : 0;
        g += slider + mode;
        if (g > 0)
        {
            uint32 extra = PctOf(gold, g);
            gold += extra;
            Record(player, "gold_find extra=" + std::to_string(extra) + " difficulty_pct=" + std::to_string(slider / 100) +
                " mode_pct=" + std::to_string(mode / 100));
        }
    }

    class ArpgEffectsUnitScript : public UnitScript
    {
    public:
        ArpgEffectsUnitScript() : UnitScript("arpg_affix_effects_unit") { }

        // CC / snare reduction: hostile crowd control and snares on the player last shorter.
        void OnAuraApply(Unit* unit, Aura* aura) override
        {
            Player* p = unit ? unit->ToPlayer() : nullptr;
            if (!p || !aura || aura->GetSpellInfo()->IsPositive() || aura->GetCasterGUID() == p->GetGUID() || aura->GetMaxDuration() <= 0)
                return;
            CcKind kind = CcKindOf(aura->GetSpellInfo());
            if (kind == CcKind::None)
                return;
            EffectTotals t;
            if (!TotalsOf(p, t))
                return;
            int32 pct = t.Get(kind == CcKind::Control ? Effect::CcReductionPct : Effect::SnareReductionPct);   // hundredths of %
            if (pct <= 0)
                return;
            int32 base = aura->GetMaxDuration();
            int32 dur = std::max(100, int32(int64(base) * (10000 - std::min(pct, 10000)) / 10000));
            aura->SetMaxDuration(dur);
            aura->SetDuration(dur);
            aura->SetNeedClientUpdateForTargets();
            Record(p, std::string(kind == CcKind::Control ? "cc" : "snare") + " reduced spell=" + std::to_string(aura->GetId()) +
                " " + std::to_string(base) + "->" + std::to_string(dur));
        }

        // White melee hits (before armour): weapon damage %, heal on hit, power on hit, procs; victim: thorns, struck chain.
        void ModifyMeleeDamage(Unit* target, Unit* attacker, uint32& damage) override
        {
            if (t_depth || !target || !attacker)
                return;
            SteadyReduce(target, damage);
            EffectTotals t;
            if (TotalsOf(attacker, t))
            {
                Player* p = attacker->ToPlayer();
                // Weapon damage % is a weapon damage multiplier now (ApplyEffectLines, on the character sheet).
                LeechFor(p, t, damage, true);
                if (int32 h = t.Get(Effect::HealOnHitPct))
                {
                    uint32 heal = PctOf(p->GetMaxHealth(), h);
                    Heal(p, p, heal, 0);
                    Record(p, "heal_on_hit heal=" + std::to_string(heal));
                }
                if (int32 pw = t.Get(Effect::PowerOnHitPct))
                {
                    Powers pt = p->GetPowerType();
                    p->ModifyPower(pt, int32(PctOf(uint32(std::max(0, p->GetMaxPower(pt))), pw)));
                }
                FireProcs(p, target, damage, t);
            }
            if (Player* pa = attacker->ToPlayer())
                FireUniquePowersOnHit(pa, target);
            if (Player* pv = target->ToPlayer())
                for (ActivePower const& a : PowersOf(pv, PowerTrigger::WhenStruck))
                    if (a.kind == PowerKind::HealAbsorb && PowerTriggers(pv, a))
                    {
                        uint32 shield = Arpg::Core::PowerAmount(PowerKind::HealAbsorb, a.magnitude, 0, pv->GetMaxHealth());
                        {
                            std::lock_guard<std::mutex> l(g_lock);
                            g_fx[pv->GetGUID().GetCounter()].absorbPool += shield;
                        }
                        Record(pv, "unique " + a.name + " shield=" + std::to_string(shield));
                    }
            if (TotalsOf(target, t))
            {
                Player* v = target->ToPlayer();
                if (int32 th = t.Get(Effect::ThornsPct))
                {
                    uint32 dmg = DealProcDamage(v, attacker, PctOf(damage, th), 0, SPELL_SCHOOL_MASK_NORMAL);
                    Record(v, "thorns dmg=" + std::to_string(dmg));
                }
                if (!t_depth)
                    RollProcs(v, t, { Effect::ProcStruckChain }, 1, [&](Effect e)
                    {
                        EffectTuning const tn = Tuning(e);
                        uint32 n = 0, dmg = Arpg::Core::ProcDamage(PowerOf(v), ProcDamagePct(t, e));
                        std::list<Unit*> chain = EnemiesNear(v, attacker, tn.radius ? tn.radius : 10.0f);
                        chain.remove(attacker);
                        chain.push_front(attacker);
                        for (Unit* u : chain)
                            if (n < tn.maxTargets && DealProcDamage(v, u, dmg, tn.spellId, tn.schoolMask))
                                ++n;
                        Record(v, "proc struck_chain dmg=" + std::to_string(dmg) + " targets=" + std::to_string(n));
                        return true;
                    });
            }
        }

        // Spell and ability hits: spell power % (non-physical), procs.
        void ModifySpellDamageTaken(Unit* target, Unit* attacker, int32& damage, SpellInfo const* spellInfo) override
        {
            if (t_depth || !target || !attacker || damage <= 0)
                return;
            if (Player* pa = attacker->ToPlayer())
                FireUniquePowersOnHit(pa, target);
            {
                uint32 d = uint32(damage);
                SteadyReduce(target, d);
                damage = int32(d);
            }
            EffectTotals t;
            if (TotalsOf(attacker, t))
                LeechFor(attacker->ToPlayer(), t, uint32(damage), spellInfo && (spellInfo->GetSchoolMask() & SPELL_SCHOOL_MASK_NORMAL));
            if (!TotalsOf(attacker, t))
                return;
            Player* p = attacker->ToPlayer();
            // Spell power % is a spell power aura now (OnUpdate, on the character sheet, DoTs included).
            FireProcs(p, target, uint32(damage), t);
        }

        // DoT ticks: Steady for the victim, spell leech for the attacker (2026-11-28).
        void ModifyPeriodicDamageAurasTick(Unit* target, Unit* attacker, int32& damage, SpellInfo const* spellInfo) override
        {
            if (t_depth || !target || !attacker || damage <= 0)
                return;
            uint32 d = uint32(damage);
            SteadyReduce(target, d);
            damage = int32(d);
            EffectTotals t;
            if (TotalsOf(attacker, t))
            {
                LeechFor(attacker->ToPlayer(), t, d, spellInfo && (spellInfo->GetSchoolMask() & SPELL_SCHOOL_MASK_NORMAL));
                FireDotProcs(attacker->ToPlayer(), target, spellInfo, t);
            }
        }

        // m24: remember whether the heal about to reach OnHeal is a HoT tick (a spell with a periodic heal and no direct heal).
        void ModifyHealReceived(Unit* /*target*/, Unit* /*healer*/, uint32& /*heal*/, SpellInfo const* spellInfo) override
        {
            bool periodic = false, direct = false;
            if (spellInfo)
                for (uint8 i = 0; i < MAX_SPELL_EFFECTS; ++i)
                {
                    if (spellInfo->Effects[i].Effect == SPELL_EFFECT_HEAL)
                        direct = true;
                    if (spellInfo->Effects[i].IsAura() && spellInfo->Effects[i].ApplyAuraName == SPELL_AURA_PERIODIC_HEAL)
                        periodic = true;
                }
            t_hotTick = periodic && !direct;
        }

        // Every damage (after absorbs), proc damage included: attacker leech / power leech / atonement / elite and martyr
        // bonus; victim elite reduction, Warding absorb, Phoenix. No t_depth check here: nothing below starts new procs
        // (procs only start in the hit hooks above, which do check it), so there is no loop.
        void OnDamage(Unit* attacker, Unit* victim, uint32& damage) override
        {
            if (!attacker || !victim || !damage)
                return;
            EffectTotals t;
            if (TotalsOf(attacker, t))
            {
                Player* p = attacker->ToPlayer();
                if (IsEliteOrBoss(victim))
                    damage += PctOf(damage, t.Get(Effect::DmgVsElitePct));
                if (p->GetHealthPct() < 50.0f)
                    damage += PctOf(damage, t.Get(Effect::MartyrDmgPct));
                if (int32 ml = t.Get(Effect::PowerLeechPct))
                    if (p->GetMaxPower(POWER_MANA) > 0)
                        p->ModifyPower(POWER_MANA, int32(PctOf(damage, ml)));
                if (int32 at = t.Get(Effect::AtonementPct))
                {
                    Unit* lowest = p;
                    if (Group* g = p->GetGroup())
                        for (GroupReference* ref = g->GetFirstMember(); ref; ref = ref->next())
                            if (Player* m = ref->GetSource())
                                if (m->IsAlive() && m->IsInMap(p) && p->IsWithinDistInMap(m, 40.0f) && m->GetHealthPct() < lowest->GetHealthPct())
                                    lowest = m;
                    Heal(p, lowest, PctOf(damage, at), 0);
                }
                // Zealot Vow: the most injured OTHER group member within 40 yd (solo: nobody - owner 2026-12-04, healing
                // yourself for 40% of every hit made a character unkillable).
                if (int32 aa = t.Get(Effect::AllyAtonementPct))
                    if (Group* g = p->GetGroup())
                    {
                        Player* lowest = nullptr;
                        for (GroupReference* ref = g->GetFirstMember(); ref; ref = ref->next())
                            if (Player* m = ref->GetSource())
                                if (m != p && m->IsAlive() && m->IsInMap(p) && m->GetHealth() < m->GetMaxHealth()
                                    && p->IsWithinDistInMap(m, 40.0f) && (!lowest || m->GetHealthPct() < lowest->GetHealthPct()))
                                    lowest = m;
                        if (lowest)
                            Heal(p, lowest, PctOf(damage, aa), 0);
                    }
            }
            if (TotalsOf(victim, t))
            {
                Player* v = victim->ToPlayer();
                if (IsEliteOrBoss(attacker))
                    damage -= PctOf(damage, t.Get(Effect::DrVsElitePct));
                uint32 before = damage;
                {
                    std::lock_guard<std::mutex> l(g_lock);
                    auto it = g_fx.find(v->GetGUID().GetCounter());
                    if (it != g_fx.end() && it->second.absorbPool)
                        damage = Arpg::Core::AbsorbFromPool(damage, it->second.absorbPool);
                }
                if (before != damage)
                    Record(v, "warding absorbed=" + std::to_string(before - damage));
                if (int32 ph = t.Get(Effect::PhoenixHealPct))
                {
                    uint32 now = getMSTime();
                    bool ready;
                    {
                        std::lock_guard<std::mutex> l(g_lock);
                        PlayerFx& fx = g_fx[v->GetGUID().GetCounter()];
                        ready = !fx.phoenixReadyAt || int32(now - fx.phoenixReadyAt) >= 0;
                    }
                    Arpg::Core::PhoenixResult r = Arpg::Core::Phoenix(damage, v->GetHealth(), v->GetMaxHealth(), ph, ready);
                    if (r.triggered)
                    {
                        damage = r.damage;
                        // Tuning() takes g_lock itself: read it first (2026-12-13 crash - locking it twice on one thread
                        // throws resource_deadlock_would_occur and stopped the world server).
                        uint32 const cooldown = std::max<uint32>(1000, Tuning(Effect::PhoenixHealPct).cooldownMs);
                        {
                            std::lock_guard<std::mutex> l(g_lock);
                            g_fx[v->GetGUID().GetCounter()].phoenixReadyAt = now + cooldown;
                        }
                        Heal(v, v, r.heal, 0);
                        Record(v, "phoenix heal=" + std::to_string(r.heal));
                    }
                }
            }
        }

        // Healers (BALANCE §10): overheal -> damage (Radiant), healing -> damage (Zealous) to the healer's enemy target.
        void OnHeal(Unit* healer, Unit* receiver, uint32& gain) override
        {
            if (t_depth || !healer || !receiver || !gain)
                return;
            Player* p = healer->ToPlayer();
            if (!p)
                return;
            EffectTotals t;
            TotalsOf(healer, t);   // may be empty: Unique powers still apply
            // Caster / healer power (owner 2026-11-28), on any heal the player casts:
            // of Warding Light - a self-heal also shields (the Warding absorb pool); novas - chance to hit every enemy near.
            if (receiver == healer)
                if (int32 sh = t.Get(Effect::HealShieldPct))
                {
                    uint32 shield = PctOf(gain, sh);
                    {
                        std::lock_guard<std::mutex> l(g_lock);
                        g_fx[p->GetGUID().GetCounter()].absorbPool += shield;
                    }
                    Record(p, "heal_shield shield=" + std::to_string(shield));
                }
            bool const hot = t_hotTick;
            t_hotTick = false;
            Unit* enemy = p->GetSelectedUnit();
            if (!enemy || !p->IsValidAttackTarget(enemy))
                enemy = p->GetVictim();
            // A healer often has an ally selected: then the nearest monster attacking the healer, else the nearest enemy
            // within 30 yd (2026-11-28, heal procs).
            if (!enemy || !p->IsValidAttackTarget(enemy))
            {
                enemy = nullptr;
                for (Unit* a : p->getAttackers())
                    if (p->IsValidAttackTarget(a) && (!enemy || p->GetDistance(a) < p->GetDistance(enemy)))
                        enemy = a;
                if (!enemy)
                    for (Unit* u : EnemiesNear(p, p, 30.0f))
                        if (!enemy || p->GetDistance(u) < p->GetDistance(enemy))
                            enemy = u;
            }
            if (enemy && !p->IsValidAttackTarget(enemy))
                enemy = nullptr;
            // m24 (owner 2026-12-10): heal procs on the new scale (30-90%), damage = max(AP, SP) x damage %, the global proc
            // cooldown; HoT ticks roll at half chance. Novas hit every enemy near the healer, single procs the enemy above.
            uint32 const power = PowerOf(p);
            RollProcs(p, t, { Effect::HealNovaFire, Effect::HealNovaFrost, Effect::HealNovaNature, Effect::HealNovaHoly,
                Effect::HealProcFire, Effect::HealProcFrost, Effect::HealProcNature, Effect::HealProcHoly }, hot ? 2 : 1, [&](Effect e)
            {
                EffectTuning const tn = Tuning(e);
                uint32 const dmg = Arpg::Core::ProcDamage(power, ProcDamagePct(t, e));
                bool const nova = e == Effect::HealNovaFire || e == Effect::HealNovaFrost || e == Effect::HealNovaNature || e == Effect::HealNovaHoly;
                if (nova)
                {
                    uint32 n = 0;
                    for (Unit* u : EnemiesNear(p, p, tn.radius ? tn.radius : 8.0f))
                        if (n < std::max<uint32>(1, tn.maxTargets) && DealProcDamage(p, u, dmg, 0, tn.schoolMask))
                            ++n;
                    Record(p, std::string("heal_nova ") + Arpg::Core::EffectName(e) + " dmg=" + std::to_string(dmg) + " targets=" +
                        std::to_string(n) + (hot ? " hot" : ""));
                    return n > 0;
                }
                if (!enemy)
                    return false;
                uint32 const dealt = DealProcDamage(p, enemy, dmg, 0, tn.schoolMask);
                Record(p, std::string("heal_proc ") + Arpg::Core::EffectName(e) + " dmg=" + std::to_string(dealt) + (hot ? " hot" : ""));
                return dealt > 0;
            });
            if (!enemy)
                return;
            for (ActivePower const& a : PowersOf(p, PowerTrigger::ChanceOnHeal))
                if (a.kind == PowerKind::Damage && PowerTriggers(p, a))
                    FireDamagePower(p, enemy, a);
            uint32 missing = receiver->GetMaxHealth() - receiver->GetHealth();
            uint32 overheal = gain > missing ? gain - missing : 0;
            uint32 dmg = PctOf(overheal, t.Get(Effect::OverhealToDmgPct)) + PctOf(gain, t.Get(Effect::HealToDmgPct));
            if (dmg)
            {
                DealProcDamage(p, enemy, dmg, 0, SPELL_SCHOOL_MASK_HOLY);
                Record(p, "heal_to_damage dmg=" + std::to_string(dmg));
            }
        }
    };

    // Cooldown rate + skill-up (polled: there is no skill-up hook in the core).
    void TickCooldownsAndSkills(Player* player)
    {
        uint64 key = player->GetGUID().GetCounter();
        std::vector<uint32> pending;
        bool checkSkills = false;
        int32 cdPct = 0, skillPct = 0;
        uint32 now = getMSTime();
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto it = g_fx.find(key);
            if (it == g_fx.end())
                return;
            PlayerFx& fx = it->second;
            pending.swap(fx.pendingCooldowns);
            cdPct = fx.totals.Get(Effect::CooldownRatePct);
            skillPct = fx.totals.Get(Effect::SkillupPct);
            if (skillPct > 0 && getMSTimeDiff(fx.lastSkillCheck, now) >= 1000)
            {
                fx.lastSkillCheck = now;
                checkSkills = true;
            }
        }
        if (cdPct > 0)
            for (uint32 spellId : pending)
            {
                auto const& cds = player->GetSpellHistory()->GetCooldowns();
                auto c = cds.find(spellId);
                if (c == cds.end())
                    continue;
                int64 remaining = int64(c->second.CooldownEnd - TimeValue::Now());
                if (remaining <= 1500)   // the global cooldown and tiny ones stay
                    continue;
                int32 cut = int32(remaining * std::min(cdPct, 10000) / 10000);
                player->GetSpellHistory()->ModifyCooldown(spellId, -cut);
                Record(player, "cooldown rate spell=" + std::to_string(spellId) + " cut=" + std::to_string(cut));
            }
        if (!checkSkills)
            return;
        for (uint32 skill : ProfessionSkills)
        {
            uint16 value = player->GetSkillValue(skill);
            uint16 seen = 0;
            bool known = false;
            {
                std::lock_guard<std::mutex> l(g_lock);
                auto& skills = g_fx[key].skills;
                auto s = skills.find(skill);
                known = s != skills.end();
                seen = known ? s->second : 0;
                skills[skill] = value;
            }
            if (!known || !value || value <= seen)
                continue;
            uint16 max = player->GetPureMaxSkillValue(skill);
            for (uint16 gained = value - seen; gained > 0 && value < max; --gained)
                if (Arpg::Core::ProcRoll(skillPct, urand(0, 9999), ForceProcs()))
                {
                    ++value;
                    player->SetSkill(uint16(skill), player->GetSkillStep(uint16(skill)), value, max);
                    Record(player, "skillup extra skill=" + std::to_string(skill) + " value=" + std::to_string(value));
                }
            std::lock_guard<std::mutex> l(g_lock);
            g_fx[key].skills[skill] = value;
        }
    }

    class ArpgEffectsPlayerScript : public PlayerScript
    {
    public:
        ArpgEffectsPlayerScript() : PlayerScript("arpg_affix_effects_player") { }

        void OnGiveXP(Player* player, uint32& amount, Unit* /*victim*/) override
        {
            EffectTotals t;
            if (TotalsOf(player, t))
                if (uint32 extra = PctOf(amount, t.Get(Effect::XpPct)))
                {
                    amount += extra;
                    Record(player, "xp extra=" + std::to_string(extra));
                }
        }

        // Regeneration (every 5 s), Warding pool on entering combat, aura refresh once in the world.
        // Cooldown rate: the spell's cooldown starts after the cast; it is shortened on the next update.
        void OnSpellCast(Player* player, Spell* spell, bool /*skipCheck*/) override
        {
            if (!player || !spell || !spell->GetSpellInfo() || t_depth)
                return;
            EffectTotals t;
            if (!TotalsOf(player, t) || t.Get(Effect::CooldownRatePct) <= 0)
                return;
            std::lock_guard<std::mutex> l(g_lock);
            auto& pending = g_fx[player->GetGUID().GetCounter()].pendingCooldowns;
            if (pending.size() < 16)
                pending.push_back(spell->GetSpellInfo()->Id);
        }

        void OnUpdate(Player* player, uint32 /*diff*/) override
        {
            if (!player->IsInWorld())
                return;
            TickCooldownsAndSkills(player);
            uint64 key = player->GetGUID().GetCounter();
            bool dirty = false, refill = false, regen = false;
            int32 move = 0, cast = 0, absorb = 0, regenPct = 0, steady = 0, spellPower = 0;
            uint32 now = getMSTime();
            {
                std::lock_guard<std::mutex> l(g_lock);
                auto it = g_fx.find(key);
                if (it == g_fx.end())
                    return;
                PlayerFx& fx = it->second;
                dirty = fx.aurasDirty;
                fx.aurasDirty = false;
                move = fx.totals.Get(Effect::MoveSpeedPct);
                for (ActivePower const& a : fx.powers)   // "Long Road": flat move speed ABOVE the affix cap
                    if (a.trigger == PowerTrigger::Passive && a.kind == PowerKind::Flat)
                        move += a.magnitude * 100;
                move += fx.paragonMove;                  // Paragon Utility, also above the cap
                cast = fx.totals.Get(Effect::CastSpeedPct);
                spellPower = fx.totals.Get(Effect::SpellPowerPct);
                steady = fx.totals.Get(Effect::SteadyPct);
                absorb = fx.totals.Get(Effect::CombatAbsorbPct);
                regenPct = fx.totals.Get(Effect::RegenPct);
                bool combat = player->IsInCombat();
                if (combat && !fx.inCombat && absorb > 0)
                {
                    fx.absorbPool = PctOf(player->GetMaxHealth(), absorb);
                    refill = true;
                }
                if (!combat)
                    fx.absorbPool = 0;
                fx.inCombat = combat;
                if (regenPct > 0 && getMSTimeDiff(fx.lastRegen, now) >= 5000)
                {
                    fx.lastRegen = now;
                    regen = true;
                }
            }
            if (dirty)
            {
                // Movement speed: a final multiplier in Unit::UpdateSpeed (mounted, swimming and flying too, stacks with
                // every other speed buff - owner 2026-11-29); the old run-speed aura is removed.
                RefreshAura(player, Effect::MoveSpeedPct, 0);
                bool changed = false;
                {
                    std::lock_guard<std::mutex> l(g_lock);
                    auto it = g_fx.find(key);
                    if (it != g_fx.end() && it->second.moveApplied != move)
                    {
                        it->second.moveApplied = move;
                        changed = true;
                    }
                }
                if (changed)
                    for (UnitMoveType t : { MOVE_RUN, MOVE_SWIM, MOVE_FLIGHT })
                        player->UpdateSpeed(t, true);
                RefreshAura(player, Effect::CastSpeedPct, cast);
                RefreshAura(player, Effect::SteadyPct, steady);   // Suppression: less spell pushback
                RefreshAura(player, Effect::SpellPowerPct, spellPower);   // of the Magus: spell power % (sheet, DoTs)
            }
            Arpg::Loot::UpdateSpellMightFields(player);   // m69 Malefic: the client's spell tooltips
            if (refill)
                Record(player, "warding pool=" + std::to_string(PctOf(player->GetMaxHealth(), absorb)));
            if (regen && player->IsAlive() && player->GetHealth() < player->GetMaxHealth())
                Heal(player, player, PctOf(player->GetMaxHealth(), regenPct), 0);
        }
    };
}

namespace Arpg::Loot
{
    std::string LoadEffectData()
    {
        std::map<Effect, EffectTuning> tuning;
        uint32 missingSpells = 0;
        if (QueryResult r = WorldDatabase.Query("SELECT effect, spell_id, hit_pct, radius, max_targets, duration_ms, cooldown_ms, school_mask FROM arpg_affix_effect"))
            do
            {
                Field* f = r->Fetch();
                Effect e = Core::EffectFromName(f[0].GetString());
                if (e == Effect::None)
                    continue;
                EffectTuning t;
                t.spellId = f[1].GetUInt32();
                t.hitPct = f[2].GetUInt8();
                t.radius = f[3].GetFloat();
                t.maxTargets = std::max<uint32>(1, f[4].GetUInt8());
                t.durationMs = f[5].GetUInt32();
                t.cooldownMs = f[6].GetUInt32();
                t.schoolMask = f[7].GetUInt32();
                if (t.spellId && !sSpellMgr->GetSpellInfo(t.spellId))
                {
                    TC_LOG_ERROR("server.loading", "mod_arpg: arpg_affix_effect %s uses missing spell %u", f[0].GetCString(), t.spellId);
                    ++missingSpells;
                }
                tuning[e] = t;
            } while (r->NextRow());
        // m24: proc rank scale (defaults in Core::ProcRankTable when the tables are empty)
        Arpg::Core::ProcRankTable ranks;
        ranks.variancePct = sArpgConfig.Get().m9.procDamageVariancePct;
        uint32 rankRows = 0;
        if (QueryResult r = WorldDatabase.Query("SELECT kind, `rank`, chance_min, chance_max, damage FROM arpg_proc_rank"))
            do
            {
                Field* f = r->Fetch();
                uint32 kind = f[0].GetUInt8(), rank = f[1].GetUInt8();
                if (kind > 2 || rank < 1 || rank > uint32(Arpg::Core::ProcRanks))
                    continue;
                ranks.rows[kind][rank - 1] = { f[2].GetInt32(), f[3].GetInt32(), f[4].GetInt32() };
                ++rankRows;
            } while (r->NextRow());
        if (QueryResult r = WorldDatabase.Query("SELECT bracket, `rank` FROM arpg_proc_bracket"))
            do
            {
                Field* f = r->Fetch();
                uint32 b = f[0].GetUInt8() / 10;
                if (b >= 1 && b <= 9)
                    ranks.bracketRank[b] = std::clamp<int>(f[1].GetUInt8(), 1, Arpg::Core::ProcRanks);
            } while (r->NextRow());
        std::lock_guard<std::mutex> l(g_lock);
        g_tuning = std::move(tuning);
        g_ranks = ranks;
        std::string msg = "effects=" + std::to_string(g_tuning.size()) + " missing_spells=" + std::to_string(missingSpells) +
            " proc_ranks=" + std::to_string(rankRows);
        TC_LOG_INFO("server.loading", "mod_arpg: affix effect data %s", msg.c_str());
        return msg;
    }

    Arpg::Core::ProcRankTable ProcRanks()
    {
        std::lock_guard<std::mutex> l(g_lock);
        return g_ranks;
    }

    // ArpgHooks::ChargeRegen (m66): cooldown affixes shorten the recharge of spells with charges, as they do cooldowns.
    void ChargeRegenHook(Player* player, uint32& regenMs)
    {
        EffectTotals t;
        if (!TotalsOf(player, t))
            return;
        int32 const cd = t.Get(Effect::CooldownRatePct);
        if (cd > 0)
            regenMs -= uint32(uint64(regenMs) * uint32(std::min(cd, 9000)) / 10000);
    }

    // ArpgHooks::SpeedMultiplier: 1 + the player's movement speed affixes (hundredths of a percent).
    float SpeedMultiplierHook(Unit* unit)
    {
        Player* p = unit ? unit->ToPlayer() : nullptr;
        if (!p)
            return 1.0f;
        std::lock_guard<std::mutex> l(g_lock);
        auto it = g_fx.find(p->GetGUID().GetCounter());
        if (it == g_fx.end() || it->second.moveApplied == 0)
            return 1.0f;
        // Negative totals slow (m17-vows: Juggernaut -10%), never below half speed.
        return std::max(0.5f, 1.0f + float(it->second.moveApplied) / 10000.0f);
    }

    std::vector<ActivePower> ActivePowersOf(Player* player, Core::PowerTrigger trigger) { return PowersOf(player, trigger); }
    bool UniqueTriggers(Player* player, ActivePower const& power) { return PowerTriggers(player, power); }
    bool UniqueReady(Player* player, ActivePower const& power)
    {
        std::lock_guard<std::mutex> l(g_lock);
        auto it = g_fx.find(player->GetGUID().GetCounter());
        if (it == g_fx.end())
            return false;
        auto r = it->second.powerReadyAt.find(power.itemGuid);
        return r == it->second.powerReadyAt.end() || Arpg::Core::PowerReady(getMSTime(), r->second);
    }
    void FireUniqueDamage(Player* player, Unit* target, ActivePower const& power) { FireDamagePower(player, target, power); }
    uint32 UniquePowerStat(Player* player) { return PowerOf(player); }
    void AddShieldPool(Player* player, uint32 amount)
    {
        std::lock_guard<std::mutex> l(g_lock);
        g_fx[player->GetGUID().GetCounter()].absorbPool += amount;
    }
    void ApplyOurBleed(Player* player, Unit* target, uint32 total, uint32 durationMs)
    {
        EffectTuning t = Tuning(Effect::ProcBleed);
        t.durationMs = durationMs;
        ApplyDot(player, target, t, total);
    }
    void SetTestPower(Player* player, ActivePower const& power, bool on)
    {
        std::lock_guard<std::mutex> l(g_lock);
        PlayerFx& fx = g_fx[player->GetGUID().GetCounter()];
        fx.powers.erase(std::remove_if(fx.powers.begin(), fx.powers.end(), [&](ActivePower const& x) { return x.itemGuid == power.itemGuid; }),
            fx.powers.end());
        fx.powerReadyAt.erase(power.itemGuid);
        fx.powerHits.erase(power.itemGuid);
        if (on)
            fx.powers.push_back(power);
        fx.aurasDirty = true;
    }

    void InstallAffixEffects()
    {
        ArpgHooks::SpeedMultiplier = &SpeedMultiplierHook;
        ArpgHooks::LootMoney = &LootMoneyHook;
        ArpgHooks::ChargeRegen = &ChargeRegenHook;
        new ArpgEffectsUnitScript();
        new ArpgEffectsPlayerScript();
    }

    std::list<Unit*> HostilesNear(Unit* attacker, WorldObject* center, float radius) { return EnemiesNear(attacker, center, radius); }
    uint32 DealOurDamage(Unit* attacker, Unit* target, uint32 amount, uint32 spellId, uint32 schoolMask)
    {
        return DealProcDamage(attacker, target, amount, spellId, schoolMask);
    }
    void DealOurHeal(Player* healer, Unit* who, uint32 amount, uint32 spellId) { Guard g; Heal(healer, who, amount, spellId); }
    bool InOurDamage() { return t_depth > 0; }
    void FireOurDotProcs(Player* player, Unit* target)
    {
        EffectTotals t;
        if (player && target && TotalsOf(player, t))
            FireDotProcs(player, target, nullptr, t);   // no spell: Contagion spreads its own DoT, not the Siphon debuff
    }

    void ApplyEffectLines(Player* player, std::vector<EffectLine> const& lines, bool apply)
    {
        if (!player || lines.empty())
            return;
        {
            std::lock_guard<std::mutex> l(g_lock);
            PlayerFx& fx = g_fx[player->GetGUID().GetCounter()];
            for (EffectLine const& el : lines)
            {
                if (apply)
                    fx.totals.Add(Effect(el.effect), el.value, el.damage);
                else
                    fx.totals.Remove(Effect(el.effect), el.value, el.damage);
                if (Effect(el.effect) == Effect::WeaponDmgPct && el.value > 0)
                {
                    if (apply)
                        fx.weaponPctLines.push_back(el.value);
                    else if (auto w = std::find(fx.weaponPctLines.begin(), fx.weaponPctLines.end(), el.value); w != fx.weaponPctLines.end())
                        fx.weaponPctLines.erase(w);
                }
            }
            fx.aurasDirty = true;
        }
        // Armour % and weapon damage %: a multiplier per line, symmetric with the remove (no game call needs the lock). Both
        // show on the character sheet (owner 2026-12-09: weapon damage % did not, it only touched white hits).
        for (EffectLine const& el : lines)
        {
            if (el.value <= 0)
                continue;
            if (Effect(el.effect) == Effect::ArmorPct)
                player->HandleStatModifier(UNIT_MOD_ARMOR, TOTAL_PCT, float(el.value) / 100.0f, apply);
            else if (Effect(el.effect) == Effect::WeaponDmgPct)
                for (UnitMods m : { UNIT_MOD_DAMAGE_MAINHAND, UNIT_MOD_DAMAGE_OFFHAND, UNIT_MOD_DAMAGE_RANGED })
                    player->HandleStatModifier(m, TOTAL_PCT, float(el.value) / 100.0f, apply);
        }
    }

    void ApplyUniquePower(Player* player, uint32 itemGuid, bool apply)
    {
        ActivePower a;
        if (!player || !PowerFor(itemGuid, a))
            return;
        std::lock_guard<std::mutex> l(g_lock);
        PlayerFx& fx = g_fx[player->GetGUID().GetCounter()];
        auto it = std::find_if(fx.powers.begin(), fx.powers.end(), [itemGuid](ActivePower const& x) { return x.itemGuid == itemGuid; });
        if (apply && it == fx.powers.end())
            fx.powers.push_back(a);
        else if (!apply && it != fx.powers.end())
            fx.powers.erase(it);
        fx.aurasDirty = true;
    }

    void ForgetEffects(uint64 playerGuid)
    {
        std::lock_guard<std::mutex> l(g_lock);
        g_fx.erase(playerGuid);
    }

    int32 EffectTotal(Player* player, Core::Effect e)
    {
        EffectTotals t;
        return TotalsOf(player, t) ? t.Get(e) : 0;
    }

    double WeaponDamageMultiplier(Player* player)
    {
        double m = 1.0;
        std::lock_guard<std::mutex> l(g_lock);
        auto it = player ? g_fx.find(player->GetGUID().GetCounter()) : g_fx.end();
        if (it != g_fx.end())
            for (int32 v : it->second.weaponPctLines)
                m *= 1.0 + v / 10000.0;
        return m;
    }

    std::string DescribeEffects(Player* player)
    {
        EffectTotals t;
        std::string out = "effects";
        if (TotalsOf(player, t))   // a Unique with no affixes still has its power's aura: no early "none"
            for (int i = 1; i < int(Effect::Count); ++i)
                if (int32 v = t.Get(Effect(i)))
                    out += std::string(" ") + Core::EffectName(Effect(i)) + "=" + std::to_string(v);
        // Movement speed in the core's speed (percent, as the old aura showed it) and the live aura amounts (both refreshed
        // on the next player update after a change).
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto it = g_fx.find(player->GetGUID().GetCounter());
            if (it != g_fx.end() && it->second.moveApplied != 0)
                out += " aura_move_speed_pct=" + std::to_string(it->second.moveApplied / 100) + " speed_mult=" +
                    std::to_string(1.0f + float(it->second.moveApplied) / 10000.0f).substr(0, 5) + " run_rate=" +
                    std::to_string(player->GetSpeedRate(MOVE_RUN)).substr(0, 5);
        }
        for (Effect e : { Effect::CastSpeedPct, Effect::SteadyPct })
            if (uint32 spell = Tuning(e).spellId)
                if (Aura* a = player->GetAura(spell))
                    if (AuraEffect* eff = a->GetEffect(0))
                        out += std::string(" aura_") + Core::EffectName(e) + "=" + std::to_string(eff->GetAmount());
        return out == "effects" ? out + " none" : out;
    }

    void SetParagonMoveSpeed(Player* player, int32 hundredths)
    {
        std::lock_guard<std::mutex> l(g_lock);
        PlayerFx& fx = g_fx[player->GetGUID().GetCounter()];
        fx.paragonMove = std::max(0, hundredths);
        fx.aurasDirty = true;
    }

    bool AddTestEffect(Player* player, std::string const& name, int32 value, std::string& message, int32 damage)
    {
        Effect e = Core::EffectFromName(name);
        if (e == Effect::None || value == 0)
        {
            message = "unknown effect " + name;
            return false;
        }
        ApplyEffectLines(player, { EffectLine{ int(e), value > 0 ? value : -value, damage } }, value > 0);
        message = DescribeEffects(player);
        return true;
    }
}
