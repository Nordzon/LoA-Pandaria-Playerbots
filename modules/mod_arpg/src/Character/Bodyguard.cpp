#include "Character/Bodyguard.h"

#include "ArpgConfig.h"
#include "Test/TestEvents.h"

#include "CellImpl.h"
#include "Creature.h"
#include "CreatureAI.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "Group.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MovementDefines.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"
#include "SpellMgr.h"
#include "TemporarySummon.h"
#include "Timer.h"

#include <list>
#include <mutex>
#include <unordered_map>

namespace
{
    // Vow followers: the Bodyguard (tank, 2026-12-06) and the Mender (ranged healer, 2026-12-11) share summon / tick /
    // resummon; each has its own AI below.
    enum Kind : uint8 { KIND_BODYGUARD = 0, KIND_MENDER = 1 };

    struct GuardState
    {
        uint64 guid = 0;          // the live follower
        uint32 diedAt = 0;        // getMSTime when it died (0 = not waiting)
        uint32 lastTick = 0;
        uint8 level = 0;          // the owner level its stats were set for
    };

    std::mutex g_lock;
    std::unordered_map<uint64, GuardState> g_guards;   // Key(owner, kind) -> state

    Arpg::M9Settings M() { return sArpgConfig.Get().m9; }

    uint64 Key(Player* p, Kind k) { return (uint64(p->GetGUID().GetCounter()) << 8) | k; }
    std::string Tag(Kind k) { return k == KIND_MENDER ? "mender" : "bodyguard"; }
    uint32 EntryOf(Kind k) { return k == KIND_MENDER ? M().vowMenderEntry : M().vowBodyguardEntry; }
    uint32 RespawnMsOf(Kind k) { return k == KIND_MENDER ? M().vowMenderRespawnMs : M().vowBodyguardRespawnMs; }
    int SummonCostPctOf(Kind k) { return k == KIND_MENDER ? M().vowMenderSummonCostPct : M().vowBodyguardSummonCostPct; }
    // The Bodyguard walks at the owner's side, the Mender a little behind.
    float FollowDist(Kind k) { return k == KIND_MENDER ? 3.0f : 2.0f; }
    float FollowAngle(Kind k) { return k == KIND_MENDER ? float(M_PI) : float(M_PI) / 2.0f; }

    void Rec(Player* p, std::string const& s)
    {
        Arpg::TestEvents::Record(p->GetGUID().GetCounter(), s);
    }

    void Bind(Creature* c, Player* p)
    {
        c->SetLevel(p->GetLevel());
        c->SetFaction(p->GetFaction());
        c->SetOwnerGUID(p->GetGUID());      // the owner's kill (loot, quests) and the owner's side in fights
        c->SetCreatorGUID(p->GetGUID());
    }

    void SetHealthPctOfOwner(Creature* c, Player* p, int pct)
    {
        uint32 const hp = std::max<uint32>(1, uint32(uint64(p->GetMaxHealth()) * uint64(pct) / 100u));
        c->SetCreateHealth(hp);
        c->SetMaxHealth(hp);
        c->SetFullHealth();
    }

    // Bodyguard: level, faction, health, armor, damage and energy from the owner (summon and every owner level-up).
    void SetUpBodyguard(Creature* c, Player* p)
    {
        Arpg::M9Settings const m = M();
        Bind(c, p);
        SetHealthPctOfOwner(c, p, m.vowBodyguardHealthPct);
        CreatureTemplate const* t = c->GetCreatureTemplate();
        if (CreatureBaseStats const* bs = sObjectMgr->GetCreatureBaseStats(p->GetLevel(), 1))
        {
            float const dmg = bs->GenerateBaseDamage(t) * float(m.vowBodyguardDamagePct) / 100.0f;
            c->SetBaseWeaponDamage(BASE_ATTACK, MINDAMAGE, dmg);
            c->SetBaseWeaponDamage(BASE_ATTACK, MAXDAMAGE, dmg * 1.5f);
            c->UpdateDamagePhysical(BASE_ATTACK);
            c->SetModifierValue(UNIT_MOD_ARMOR, BASE_VALUE, float(bs->GenerateArmor(t)) * float(m.vowBodyguardArmorPct) / 100.0f);
            c->UpdateArmor();
        }
        c->SetPowerType(POWER_ENERGY);
        c->SetMaxPower(POWER_ENERGY, 100);
        c->SetPower(POWER_ENERGY, 100);
    }

    // Mender: level, faction, health, armor and a full mana pool; no melee (it fights with spells only).
    void SetUpMender(Creature* c, Player* p)
    {
        Arpg::M9Settings const m = M();
        Bind(c, p);
        SetHealthPctOfOwner(c, p, m.vowMenderHealthPct);
        if (CreatureBaseStats const* bs = sObjectMgr->GetCreatureBaseStats(p->GetLevel(), 1))
        {
            c->SetModifierValue(UNIT_MOD_ARMOR, BASE_VALUE,
                float(bs->GenerateArmor(c->GetCreatureTemplate())) * float(m.vowMenderArmorPct) / 100.0f);
            c->UpdateArmor();
        }
        c->SetPowerType(POWER_MANA);
        c->SetMaxPower(POWER_MANA, m.vowMenderManaMax);
        c->SetPower(POWER_MANA, m.vowMenderManaMax);
    }

    void SetUp(Kind k, Creature* c, Player* p)
    {
        if (k == KIND_MENDER)
            SetUpMender(c, p);
        else
            SetUpBodyguard(c, p);
    }

    // A normal creature's average melee hit at this level: the Mender's spells scale from it.
    float BaseHit(Creature* c)
    {
        if (CreatureBaseStats const* bs = sObjectMgr->GetCreatureBaseStats(c->GetLevel(), 1))
        {
            // The Mender's template is expansion 3, a column that is 0 below level 85 in creature_classlevelstats
            // (2026-12-12: every bolt and tick came out as 1): fall back to the base column then.
            float d = bs->GenerateBaseDamage(c->GetCreatureTemplate());
            if (d <= 0.0f)
                d = bs->BaseDamage[0];
            return d * 1.25f;   // middle of min .. 1.5 x min, like the Bodyguard
        }
        return 1.0f;
    }

    Player* OwnerOf(Creature* c)
    {
        TempSummon* s = c->ToTempSummon();
        Unit* u = s ? s->GetSummoner() : nullptr;
        return u ? u->ToPlayer() : nullptr;
    }

    // Every unit near it (the core's "attackable" search already drops neutral ones - 2026-12-07 test: a pulled neutral
    // pack was never taunted); CanFight decides.
    std::list<Unit*> UnitsNear(Creature* me, float range)
    {
        std::list<Unit*> units;
        Trinity::AnyUnitInObjectRangeCheck check(me, range);
        Trinity::UnitListSearcher<Trinity::AnyUnitInObjectRangeCheck> searcher(me, units, check);
        Cell::VisitAllObjects(me, searcher, range);
        return units;
    }

    // A creature it may fight: alive, not friendly, seen - also a NEUTRAL one already fighting our side (the core's
    // IsValidAttackTarget refuses neutral targets for creatures: a pulled neutral animal was ignored, 2026-12-07 test).
    bool CanFight(Creature* me, Unit* u)
    {
        return u && u->IsAlive() && u != me && !u->IsFriendlyTo(me) && me->CanSeeOrDetect(u) &&
            !u->HasUnitState(UNIT_STATE_EVADE) && u->IsInMap(me);
    }

    // The owner, a group member or one of their pets / guardians (the followers too).
    bool OnOurSide(Player* owner, Unit* u)
    {
        if (!u)
            return false;
        Player* pv = u->GetCharmerOrOwnerPlayerOrPlayerItself();
        return pv && (pv == owner || owner->IsInSameRaidWith(pv));
    }

    // What to fight: the owner's target, else an enemy creature fighting our side. Never starts a fight by itself.
    Unit* PickEnemy(Creature* me, Player* owner, float range)
    {
        if (Unit* v = owner->GetVictim())
            if (CanFight(me, v))
                return v;
        std::list<Unit*> units = UnitsNear(me, range);
        for (Unit* u : units)
            if (u->GetTypeId() == TYPEID_UNIT && u->IsInCombat() && OnOurSide(owner, u->GetVictim()) && CanFight(me, u))
                return u;
        return nullptr;
    }

    struct BodyguardAI : public ScriptedAI
    {
        BodyguardAI(Creature* c) : ScriptedAI(c) { }

        uint32 tauntMs = 0, strikeMs = 0, energyMs = 1000, scanMs = 0;

        void Reset() override { }

        // Never runs home: back to its owner.
        void EnterEvadeMode(EvadeReason /*why*/) override
        {
            me->CombatStop(true);
            me->RemoveAllAttackers();
            if (Player* owner = OwnerOf(me))
                me->GetMotionMaster()->MoveFollow(owner, FollowDist(KIND_BODYGUARD), FollowAngle(KIND_BODYGUARD));
        }

        void UpdateAI(uint32 diff) override
        {
            Player* owner = OwnerOf(me);
            if (!owner)
            {
                me->DespawnOrUnsummon();
                return;
            }
            Arpg::M9Settings const m = M();
            // Energy, like a warlock's demons.
            if (energyMs <= diff)
            {
                energyMs = 1000;
                me->SetPower(POWER_ENERGY, std::min(100, me->GetPower(POWER_ENERGY) + m.vowBodyguardEnergyPerSec));
            }
            else
                energyMs -= diff;

            if (!me->GetVictim() || !me->GetVictim()->IsAlive())
            {
                if (scanMs <= diff)
                {
                    scanMs = 500;
                    if (Unit* t = PickEnemy(me, owner, m.vowBodyguardTauntRange))
                    {
                        AttackStart(t);
                        return;
                    }
                }
                else
                    scanMs -= diff;
                if (me->IsInCombat())
                    EnterEvadeMode(EVADE_REASON_NO_HOSTILES);
                else if (me->GetMotionMaster()->GetCurrentMovementGeneratorType() != FOLLOW_MOTION_TYPE)
                    me->GetMotionMaster()->MoveFollow(owner, FollowDist(KIND_BODYGUARD), FollowAngle(KIND_BODYGUARD));
                return;
            }

            // Taunt: an enemy that is on the owner / group / their pets and not on us.
            if (tauntMs <= diff)
            {
                tauntMs = 500;
                std::list<Unit*> units = UnitsNear(me, m.vowBodyguardTauntRange);
                for (Unit* u : units)
                    if (u->GetTypeId() == TYPEID_UNIT && u->IsInCombat() && u->GetVictim() != me &&
                        OnOurSide(owner, u->GetVictim()) && CanFight(me, u))
                    {
                        if (m.vowBodyguardTauntSpell && sSpellMgr->GetSpellInfo(m.vowBodyguardTauntSpell))
                            me->CastSpell(u, m.vowBodyguardTauntSpell, true);
                        else
                            u->GetThreatManager().AddThreat(me, float(me->GetMaxHealth()));
                        if (me->GetVictim() != u)
                            AttackStart(u);
                        tauntMs = m.vowBodyguardTauntCdMs;
                        Rec(owner, "bodyguard taunt entry=" + std::to_string(u->GetEntry()));
                        break;
                    }
            }
            else
                tauntMs -= diff;

            // Strike (Torment): energy, then a cooldown.
            if (strikeMs <= diff)
            {
                Unit* v = me->GetVictim();
                if (v && me->IsWithinMeleeRange(v) && me->GetPower(POWER_ENERGY) >= m.vowBodyguardStrikeEnergy &&
                    m.vowBodyguardStrikeSpell && sSpellMgr->GetSpellInfo(m.vowBodyguardStrikeSpell))
                {
                    float const hit = (me->GetFloatValue(UNIT_FIELD_MIN_DAMAGE) + me->GetFloatValue(UNIT_FIELD_MAX_DAMAGE)) / 2.0f;
                    int32 const dmg = std::max(1, int32(hit * float(m.vowBodyguardStrikePct) / 100.0f));
                    me->CastCustomSpell(m.vowBodyguardStrikeSpell, SPELLVALUE_BASE_POINT0, dmg, v, TRIGGERED_FULL_MASK);
                    me->SetPower(POWER_ENERGY, me->GetPower(POWER_ENERGY) - m.vowBodyguardStrikeEnergy);
                    strikeMs = m.vowBodyguardStrikeCdMs;
                    Rec(owner, "bodyguard strike dmg=" + std::to_string(dmg));
                }
                else
                    strikeMs = 250;
            }
            else
                strikeMs -= diff;

            DoMeleeAttackIfReady();
        }
    };

    // Mender (owner 2026-12-11): "a healer pet - ranged attacker with one DoT and one big heal, decent AI, mana constrained
    // like a Warlock imp"; then "mostly a healer": a heal over time early, 70 mana kept for heals. Each think (0.4 s):
    //   1. Greater Heal on the lowest of owner / group / their pets / itself under HealBelowPct (HealOocBelowPct out of combat);
    //   2. Renew early on the lowest under HotBelowPct that has none of ours;
    //   3. keep its DoT on the target and on up to DotTargets enemies fighting our side;
    //   4. bolt the target.
    // Damage only while DamageReserve mana stays left. It never melees and never pulls: it attacks what the owner attacks or
    // what fights our side, from MenderRange yards. Its mana is its own (the core's creature regeneration is overwritten
    // every second).
    struct MenderAI : public ScriptedAI
    {
        MenderAI(Creature* c) : ScriptedAI(c) { }

        int32 mana = -1;
        uint32 manaMs = 1000, thinkMs = 0;

        static constexpr float HEAL_REACH = 38.0f;
        static constexpr TriggerCastFlags CAST = TriggerCastFlags(TRIGGERED_IGNORE_POWER_AND_REAGENT_COST |
            TRIGGERED_IGNORE_SPELL_AND_CATEGORY_CD | TRIGGERED_IGNORE_GCD);   // keeps the cast time

        void Reset() override { }
        void MoveInLineOfSight(Unit* /*who*/) override { }   // never pulls

        void EnterEvadeMode(EvadeReason /*why*/) override
        {
            me->CombatStop(true);
            me->RemoveAllAttackers();
            if (Player* owner = OwnerOf(me))
                me->GetMotionMaster()->MoveFollow(owner, FollowDist(KIND_MENDER), FollowAngle(KIND_MENDER));
        }

        // Ranged: closes in only until the target is within MenderRange (and in sight).
        void AttackStart(Unit* t) override
        {
            if (t && me->Attack(t, false))
                me->GetMotionMaster()->MoveChase(t, ChaseRange(0.0f, M().vowMenderRange));
        }

        void Spend(int32 cost)
        {
            mana = std::max(0, mana - cost);
            me->SetPower(POWER_MANA, mana);
        }

        void SetMana(int32 v)
        {
            mana = std::clamp(v, 0, M().vowMenderManaMax);
            me->SetPower(POWER_MANA, mana);
        }

        bool InReach(Unit* u, float range) const { return me->IsWithinDistInMap(u, range) && me->IsWithinLOSInMap(u); }

        static bool Known(uint32 spell) { return spell && sSpellMgr->GetSpellInfo(spell); }

        static std::string Who(Creature* me, Unit* u)
        {
            if (u == me)
                return "self";
            if (Player* p = u->ToPlayer())
                return p->GetName();
            return "entry" + std::to_string(u->GetEntry());
        }

        // The lowest of owner / group / their pets / itself under belowPct health and within reach; withoutHot: only units
        // that do not carry its heal over time yet.
        Unit* Lowest(Player* owner, float belowPct, uint32 withoutHot)
        {
            uint64 const mine = me->GetGUID().GetRawValue();
            Unit* best = nullptr;
            float bestPct = belowPct;
            auto consider = [&](Unit* u)
            {
                if (!u || !u->IsAlive() || u->IsTotem() || !OnOurSide(owner, u) || (withoutHot && u->HasAura(withoutHot, mine)))
                    return;
                float const pct = u->GetHealthPct();
                if (pct < bestPct && InReach(u, HEAL_REACH))
                {
                    best = u;
                    bestPct = pct;
                }
            };
            consider(me);
            for (Unit* u : UnitsNear(me, HEAL_REACH))
                consider(u);
            return best;
        }

        // 1. Greater Heal on the lowest under HealBelowPct (HealOocBelowPct out of combat);
        // 2. else (or without mana for it) Renew early on the lowest under HotBelowPct that has none of ours.
        bool TryHeal(Player* owner, Arpg::M9Settings const& m)
        {
            bool const fight = me->IsInCombat() || owner->IsInCombat();
            if (Known(m.vowMenderHealSpell) && mana >= m.vowMenderHealCost)
                if (Unit* u = Lowest(owner, float(fight ? m.vowMenderHealBelowPct : m.vowMenderHealOocBelowPct), 0))
                {
                    int const pct = int(u->GetHealthPct());
                    int32 const amount = std::max(1, int32(uint64(u->GetMaxHealth()) * uint64(m.vowMenderHealPct) / 100u));
                    me->StopMoving();
                    me->CastCustomSpell(m.vowMenderHealSpell, SPELLVALUE_BASE_POINT0, amount, u, CAST);
                    Spend(m.vowMenderHealCost);
                    Rec(owner, "mender heal who=" + Who(me, u) + " pct=" + std::to_string(pct) + " amount=" +
                        std::to_string(amount) + " mana=" + std::to_string(mana));
                    return true;
                }
            if (Known(m.vowMenderHotSpell) && mana >= m.vowMenderHotCost)
                if (Unit* u = Lowest(owner, float(m.vowMenderHotBelowPct), m.vowMenderHotSpell))
                {
                    int const pct = int(u->GetHealthPct());
                    int32 const tick = std::max(1, int32(uint64(u->GetMaxHealth()) * uint64(m.vowMenderHotTickPct) / 100u));
                    me->CastCustomSpell(m.vowMenderHotSpell, SPELLVALUE_BASE_POINT0, tick, u, CAST);
                    Spend(m.vowMenderHotCost);
                    Rec(owner, "mender hot who=" + Who(me, u) + " pct=" + std::to_string(pct) + " tick=" +
                        std::to_string(tick) + " mana=" + std::to_string(mana));
                    return true;
                }
            return false;
        }

        // The victim if it lacks our DoT, else another enemy fighting our side without it while fewer than DotTargets have it.
        Unit* DotTarget(Player* owner, Unit* victim, Arpg::M9Settings const& m, float reach)
        {
            if (!Known(m.vowMenderDotSpell) || m.vowMenderDotTargets <= 0)
                return nullptr;
            uint64 const mine = me->GetGUID().GetRawValue();
            if (!victim->HasAura(m.vowMenderDotSpell, mine))
                return InReach(victim, reach) ? victim : nullptr;
            int have = 1;
            Unit* next = nullptr;
            for (Unit* u : UnitsNear(me, reach))
            {
                if (u == victim || u->GetTypeId() != TYPEID_UNIT || !u->IsInCombat() || !OnOurSide(owner, u->GetVictim()) ||
                    !CanFight(me, u))
                    continue;
                if (u->HasAura(m.vowMenderDotSpell, mine))
                    ++have;
                else if (!next && InReach(u, reach))
                    next = u;
            }
            return have < m.vowMenderDotTargets ? next : nullptr;
        }

        void UpdateAI(uint32 diff) override
        {
            Player* owner = OwnerOf(me);
            if (!owner)
            {
                me->DespawnOrUnsummon();
                return;
            }
            Arpg::M9Settings const m = M();
            if (mana < 0)
                mana = me->GetPower(POWER_MANA);
            if (manaMs <= diff)
            {
                manaMs = 1000;
                bool const fight = me->IsInCombat() || owner->IsInCombat();
                mana = std::min(m.vowMenderManaMax, mana + (fight ? m.vowMenderManaPerSec : m.vowMenderManaPerSecOoc));
                me->SetMaxPower(POWER_MANA, m.vowMenderManaMax);
                me->SetPower(POWER_MANA, mana);
            }
            else
                manaMs -= diff;

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
            if (thinkMs > diff)
            {
                thinkMs -= diff;
                return;
            }
            thinkMs = 400;

            if (TryHeal(owner, m))
                return;

            float const reach = m.vowMenderRange + 2.0f;
            Unit* v = me->GetVictim();
            if (!CanFight(me, v))
            {
                v = PickEnemy(me, owner, HEAL_REACH);
                if (v)
                    AttackStart(v);
            }
            if (!v)
            {
                if (me->IsInCombat())
                    EnterEvadeMode(EVADE_REASON_NO_HOSTILES);
                else if (me->GetMotionMaster()->GetCurrentMovementGeneratorType() != FOLLOW_MOTION_TYPE)
                    me->GetMotionMaster()->MoveFollow(owner, FollowDist(KIND_MENDER), FollowAngle(KIND_MENDER));
                return;
            }

            int32 const reserve = m.vowMenderDamageReserve;   // damage never dips into the heals' mana
            if (mana - m.vowMenderDotCost >= reserve)
                if (Unit* d = DotTarget(owner, v, m, reach))
                {
                    int32 const tick = std::max(1, int32(BaseHit(me) * float(m.vowMenderDotTickPct) / 100.0f));
                    me->CastCustomSpell(m.vowMenderDotSpell, SPELLVALUE_BASE_POINT0, tick, d, CAST);
                    Spend(m.vowMenderDotCost);
                    Rec(owner, "mender dot entry=" + std::to_string(d->GetEntry()) + " tick=" + std::to_string(tick) +
                        " mana=" + std::to_string(mana));
                    return;
                }
            if (Known(m.vowMenderBoltSpell) && mana - m.vowMenderBoltCost >= reserve && InReach(v, reach))
            {
                int32 const dmg = std::max(1, int32(BaseHit(me) * float(m.vowMenderBoltPct) / 100.0f));
                me->StopMoving();
                me->CastCustomSpell(m.vowMenderBoltSpell, SPELLVALUE_BASE_POINT0, dmg, v, CAST);
                Spend(m.vowMenderBoltCost);
                Rec(owner, "mender bolt dmg=" + std::to_string(dmg) + " mana=" + std::to_string(mana));
            }
        }
    };

    class ArpgBodyguardCreatureScript : public CreatureScript
    {
    public:
        ArpgBodyguardCreatureScript() : CreatureScript("npc_arpg_bodyguard") { }
        CreatureAI* GetAI(Creature* c) const override { return new BodyguardAI(c); }
    };

    class ArpgMenderCreatureScript : public CreatureScript
    {
    public:
        ArpgMenderCreatureScript() : CreatureScript("npc_arpg_mender") { }
        CreatureAI* GetAI(Creature* c) const override { return new MenderAI(c); }
    };

    Creature* Live(Player* p, uint64 guid)
    {
        return guid ? ObjectAccessor::GetCreature(*p, ObjectGuid(guid)) : nullptr;
    }

    void Dismiss(Player* p, uint64 guid)
    {
        if (Creature* c = Live(p, guid))
            c->DespawnOrUnsummon();
    }

    uint64 GuidOf(Player* p, Kind k)
    {
        std::lock_guard<std::mutex> l(g_lock);
        auto it = g_guards.find(Key(p, k));
        return it != g_guards.end() ? it->second.guid : 0;
    }

    class ArpgBodyguardPlayerScript : public PlayerScript
    {
    public:
        ArpgBodyguardPlayerScript() : PlayerScript("arpg_bodyguard_player") { }

        void OnLogout(Player* p) override
        {
            for (Kind k : { KIND_BODYGUARD, KIND_MENDER })
            {
                uint64 guid = 0;
                {
                    std::lock_guard<std::mutex> l(g_lock);
                    auto it = g_guards.find(Key(p, k));
                    if (it == g_guards.end())
                        continue;
                    guid = it->second.guid;
                    g_guards.erase(it);
                }
                Dismiss(p, guid);
            }
        }
    };
}

namespace
{
    // A fresh follower beside the owner (first appearance, re-summon after zoning, or the Vow's summon spell).
    bool SummonNow(Player* p, Kind k)
    {
        uint32 const entry = EntryOf(k);
        if (!entry || !sObjectMgr->GetCreatureTemplate(entry))
            return false;
        Position pos = p->GetNearPosition(FollowDist(k), FollowAngle(k));
        TempSummon* s = p->SummonCreature(entry, pos, TEMPSUMMON_MANUAL_DESPAWN);
        if (!s)
            return false;
        SetUp(k, s, p);
        s->GetMotionMaster()->MoveFollow(p, FollowDist(k), FollowAngle(k));
        {
            std::lock_guard<std::mutex> l(g_lock);
            GuardState& g = g_guards[Key(p, k)];
            g.guid = s->GetGUID().GetRawValue();
            g.diedAt = 0;
            g.level = p->GetLevel();
        }
        Rec(p, Tag(k) + " summoned level=" + std::to_string(s->GetLevel()) + " hp=" + std::to_string(s->GetMaxHealth()));
        return true;
    }

    bool HasLive(Player* p, Kind k)
    {
        Creature* c = Live(p, GuidOf(p, k));
        return c && c->IsAlive();
    }

    // Summon Bodyguard 910146 / Summon Mender 910148: the Vow's 8 s cast after a death; costs SummonCostPct % of the main
    // resource.
    class spell_arpg_follower_summon : public SpellScript
    {
        PrepareSpellScript(spell_arpg_follower_summon);

    public:
        explicit spell_arpg_follower_summon(Kind k) : _kind(k) { }

    private:
        Kind _kind;

        SpellCastResult Check()
        {
            Player* p = GetCaster() ? GetCaster()->ToPlayer() : nullptr;
            if (!p)
                return SPELL_FAILED_DONT_REPORT;
            if (HasLive(p, _kind))
                return SPELL_FAILED_ALREADY_HAVE_SUMMON;
            Powers const pw = p->GetPowerType();
            int32 const cost = int32(int64(p->GetMaxPower(pw)) * SummonCostPctOf(_kind) / 100);
            if (cost > 0 && p->GetPower(pw) < cost)
                return SPELL_FAILED_NO_POWER;
            return SPELL_CAST_OK;
        }

        void Done()
        {
            Player* p = GetCaster() ? GetCaster()->ToPlayer() : nullptr;
            if (!p || HasLive(p, _kind))
                return;
            Powers const pw = p->GetPowerType();
            int32 const cost = int32(int64(p->GetMaxPower(pw)) * SummonCostPctOf(_kind) / 100);
            if (cost > 0)
                p->ModifyPower(pw, -cost);
            Dismiss(p, GuidOf(p, _kind));   // a dead body still around
            if (SummonNow(p, _kind))
                Rec(p, Tag(_kind) + " resummoned cost=" + std::to_string(cost));
        }

        void Register() override
        {
            OnCheckCast += SpellCheckCastFn(spell_arpg_follower_summon::Check);
            AfterCast += SpellCastFn(spell_arpg_follower_summon::Done);
        }
    };

    // Once a second per player and kind: sworn -> keep one follower with the player; not sworn -> none.
    void FollowerTick(Player* p, Kind k, bool sworn)
    {
        uint64 const key = Key(p, k);
        uint32 const now = getMSTime();
        GuardState st;
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto it = g_guards.find(key);
            if (!sworn && it == g_guards.end())
                return;
            GuardState& g = g_guards[key];
            if (g.lastTick && getMSTimeDiff(g.lastTick, now) < 1000)
                return;
            g.lastTick = now;
            st = g;
        }
        Creature* c = Live(p, st.guid);
        if (!sworn)
        {
            Dismiss(p, st.guid);
            std::lock_guard<std::mutex> l(g_lock);
            g_guards.erase(key);
            Rec(p, Tag(k) + " dismissed");
            return;
        }
        if (!p->IsAlive() || p->IsInFlight() || !p->IsInWorld())
            return;
        if (c && !c->IsAlive())
        {
            c->DespawnOrUnsummon(5000);
            std::lock_guard<std::mutex> l(g_lock);
            GuardState& g = g_guards[key];
            g.guid = 0;
            g.diedAt = now;
            Rec(p, Tag(k) + " died");
            return;
        }
        // Lost (zoned, teleported, too far): a fresh one next to the owner.
        if (c && (c->GetMapId() != p->GetMapId() || !c->IsWithinDistInMap(p, 80.0f)))
        {
            c->DespawnOrUnsummon();
            c = nullptr;
        }
        if (!c)
        {
            // After a death: only the summon spell brings it back (owner 2026-12-07), unless RespawnMs is set.
            uint32 const respawnMs = RespawnMsOf(k);
            if (st.diedAt && (!respawnMs || getMSTimeDiff(st.diedAt, now) < respawnMs))
                return;
            SummonNow(p, k);
            return;
        }
        // Owner levelled up (or stats changed): new stats.
        if (st.level != p->GetLevel() && !c->IsInCombat())
        {
            SetUp(k, c, p);
            std::lock_guard<std::mutex> l(g_lock);
            g_guards[key].level = p->GetLevel();
        }
        // Same phase as the owner (phased zones, see the loot companion).
        if (c->GetPhaseMask() != p->GetPhaseMask())
            c->SetPhaseMask(p->GetPhaseMask(), true);
    }
}

namespace Arpg::Character
{
    void BodyguardTick(Player* p, bool sworn) { FollowerTick(p, KIND_BODYGUARD, sworn); }
    void MenderTick(Player* p, bool sworn) { FollowerTick(p, KIND_MENDER, sworn); }

    std::string DescribeFollower(Player* p, std::string const& kind, int setMana)
    {
        Kind const k = kind == "mender" ? KIND_MENDER : KIND_BODYGUARD;
        Creature* c = Live(p, GuidOf(p, k));
        if (!c)
            return "summoned=0";
        Powers const pw = k == KIND_MENDER ? POWER_MANA : POWER_ENERGY;
        if (setMana >= 0 && k == KIND_MENDER)
            if (MenderAI* ai = dynamic_cast<MenderAI*>(c->AI()))
                ai->SetMana(setMana);
        if (setMana == -2 && c->IsAlive())   // tests: the follower dies (then only the summon spell brings it back)
            c->Kill(c, false);
        return "summoned=1 alive=" + std::string(c->IsAlive() ? "1" : "0") + " level=" + std::to_string(c->GetLevel()) +
            " hp=" + std::to_string(c->GetHealth()) + "/" + std::to_string(c->GetMaxHealth()) + " power=" +
            std::to_string(c->GetPower(pw)) + "/" + std::to_string(c->GetMaxPower(pw)) + " dist=" +
            std::to_string(int(c->GetDistance(p)));
    }

    // The Mender's spells are borrowed priest spells (Smite, Shadow Word: Pain, Greater Heal, Renew) with spell scaling: the
    // core recomputes their base points from the caster's level and ignores the value we cast them with (2026-12-12: Smite
    // and Pain hit for 1200-3000 at level 46). These hooks put our amounts back; they run only for the Mender's own spells.
    class ArpgMenderAmountUnitScript : public UnitScript
    {
    public:
        ArpgMenderAmountUnitScript() : UnitScript("arpg_mender_amounts") { }

        static Creature* Mender(Unit* u)
        {
            Creature* c = u ? u->ToCreature() : nullptr;
            return c && c->AI() && dynamic_cast<MenderAI*>(c->AI()) ? c : nullptr;
        }

        void ModifySpellDamageTaken(Unit* /*target*/, Unit* attacker, int32& damage, SpellInfo const* si) override
        {
            Creature* c = si && damage > 0 ? Mender(attacker) : nullptr;
            if (!c)
                return;
            Arpg::M9Settings const m = M();
            if (si->Id == m.vowMenderBoltSpell)
                damage = std::max(1, int32(BaseHit(c) * float(m.vowMenderBoltPct) / 100.0f));
        }

        void ModifyPeriodicDamageAurasTick(Unit* /*target*/, Unit* attacker, int32& damage, SpellInfo const* si) override
        {
            Creature* c = si && damage > 0 ? Mender(attacker) : nullptr;
            if (!c)
                return;
            Arpg::M9Settings const m = M();
            if (si->Id == m.vowMenderDotSpell)
                damage = std::max(1, int32(BaseHit(c) * float(m.vowMenderDotTickPct) / 100.0f));
        }

        void ModifyHealReceived(Unit* target, Unit* healer, uint32& heal, SpellInfo const* si) override
        {
            Creature* c = si && target && heal > 0 ? Mender(healer) : nullptr;
            if (!c)
                return;
            Arpg::M9Settings const m = M();
            uint64 const maxHp = target->GetMaxHealth();
            if (si->Id == m.vowMenderHealSpell)
                heal = uint32(std::max<uint64>(1, maxHp * uint64(m.vowMenderHealPct) / 100u));
            else if (si->Id == m.vowMenderHotSpell)
                heal = uint32(std::max<uint64>(1, maxHp * uint64(m.vowMenderHotTickPct) / 100u));
        }
    };

    void InstallBodyguard()
    {
        new ArpgMenderAmountUnitScript();
        new ArpgBodyguardCreatureScript();
        new ArpgMenderCreatureScript();
        new ArpgBodyguardPlayerScript();
        RegisterSpellScriptWithArgs(spell_arpg_follower_summon, "spell_arpg_bodyguard_summon", KIND_BODYGUARD);
        RegisterSpellScriptWithArgs(spell_arpg_follower_summon, "spell_arpg_mender_summon", KIND_MENDER);
    }
}
