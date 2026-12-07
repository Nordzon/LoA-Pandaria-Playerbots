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
    struct GuardState
    {
        uint64 guid = 0;          // the live Bodyguard
        uint32 diedAt = 0;        // getMSTime when it died (0 = not waiting)
        uint32 lastTick = 0;
        uint8 level = 0;          // the owner level its stats were set for
    };

    std::mutex g_lock;
    std::unordered_map<uint32, GuardState> g_guards;   // owner guid counter -> state

    Arpg::M9Settings M() { return sArpgConfig.Get().m9; }

    void Rec(Player* p, std::string const& s)
    {
        Arpg::TestEvents::Record(p->GetGUID().GetCounter(), s);
    }

    // Level, faction, health, armor, damage and energy from the owner (summon and every owner level-up).
    void SetUp(Creature* c, Player* p)
    {
        Arpg::M9Settings const m = M();
        uint8 const level = p->GetLevel();
        c->SetLevel(level);
        c->SetFaction(p->GetFaction());
        c->SetOwnerGUID(p->GetGUID());      // the owner's kill (loot, quests) and the owner's side in fights
        c->SetCreatorGUID(p->GetGUID());
        uint32 const hp = std::max<uint32>(1, uint32(uint64(p->GetMaxHealth()) * uint64(m.vowBodyguardHealthPct) / 100u));
        c->SetCreateHealth(hp);
        c->SetMaxHealth(hp);
        c->SetFullHealth();
        CreatureTemplate const* t = c->GetCreatureTemplate();
        if (CreatureBaseStats const* bs = sObjectMgr->GetCreatureBaseStats(level, 1))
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

    // An enemy creature fighting the owner, a group member or one of their pets / guardians (not the Bodyguard).
    bool OnOurSide(Player* owner, Unit* victim)
    {
        if (!victim)
            return false;
        Player* pv = victim->GetCharmerOrOwnerPlayerOrPlayerItself();
        return pv && (pv == owner || owner->IsInSameRaidWith(pv));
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
                me->GetMotionMaster()->MoveFollow(owner, 2.0f, float(M_PI) / 2.0f);
        }

        Unit* PickTarget(Player* owner)
        {
            if (Unit* v = owner->GetVictim())
                if (CanFight(me, v))
                    return v;
            std::list<Unit*> units = UnitsNear(me, M().vowBodyguardTauntRange);
            for (Unit* u : units)
                if (u->GetTypeId() == TYPEID_UNIT && u->IsInCombat() && OnOurSide(owner, u->GetVictim()) && CanFight(me, u))
                    return u;
            return nullptr;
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
                    if (Unit* t = PickTarget(owner))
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
                    me->GetMotionMaster()->MoveFollow(owner, 2.0f, float(M_PI) / 2.0f);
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

    class ArpgBodyguardCreatureScript : public CreatureScript
    {
    public:
        ArpgBodyguardCreatureScript() : CreatureScript("npc_arpg_bodyguard") { }
        CreatureAI* GetAI(Creature* c) const override { return new BodyguardAI(c); }
    };

    void Dismiss(Player* p, uint64 guid)
    {
        if (Creature* c = guid ? ObjectAccessor::GetCreature(*p, ObjectGuid(guid)) : nullptr)
            c->DespawnOrUnsummon();
    }

    class ArpgBodyguardPlayerScript : public PlayerScript
    {
    public:
        ArpgBodyguardPlayerScript() : PlayerScript("arpg_bodyguard_player") { }

        void OnLogout(Player* p) override
        {
            uint64 guid = 0;
            {
                std::lock_guard<std::mutex> l(g_lock);
                auto it = g_guards.find(p->GetGUID().GetCounter());
                if (it == g_guards.end())
                    return;
                guid = it->second.guid;
                g_guards.erase(it);
            }
            Dismiss(p, guid);
        }
    };
}

namespace
{
    // A fresh Bodyguard beside the owner (first appearance, re-summon after zoning, or Summon Bodyguard).
    bool SummonNow(Player* p)
    {
        Arpg::M9Settings const m = M();
        if (!m.vowBodyguardEntry || !sObjectMgr->GetCreatureTemplate(m.vowBodyguardEntry))
            return false;
        Position pos = p->GetNearPosition(2.0f, float(M_PI) / 2.0f);
        TempSummon* s = p->SummonCreature(m.vowBodyguardEntry, pos, TEMPSUMMON_MANUAL_DESPAWN);
        if (!s)
            return false;
        SetUp(s, p);
        s->GetMotionMaster()->MoveFollow(p, 2.0f, float(M_PI) / 2.0f);
        {
            std::lock_guard<std::mutex> l(g_lock);
            GuardState& g = g_guards[p->GetGUID().GetCounter()];
            g.guid = s->GetGUID().GetRawValue();
            g.diedAt = 0;
            g.level = p->GetLevel();
        }
        Rec(p, "bodyguard summoned level=" + std::to_string(s->GetLevel()) + " hp=" + std::to_string(s->GetMaxHealth()));
        return true;
    }

    bool HasLiveGuard(Player* p)
    {
        uint64 guid = 0;
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto it = g_guards.find(p->GetGUID().GetCounter());
            if (it != g_guards.end())
                guid = it->second.guid;
        }
        Creature* c = guid ? ObjectAccessor::GetCreature(*p, ObjectGuid(guid)) : nullptr;
        return c && c->IsAlive();
    }

    // Summon Bodyguard 910146: the Vow's 8 s cast after a death; costs Arpg.Vow.BodyguardSummonCostPct % of the main resource.
    class spell_arpg_bodyguard_summon : public SpellScript
    {
        PrepareSpellScript(spell_arpg_bodyguard_summon);

        SpellCastResult Check()
        {
            Player* p = GetCaster() ? GetCaster()->ToPlayer() : nullptr;
            if (!p)
                return SPELL_FAILED_DONT_REPORT;
            if (HasLiveGuard(p))
                return SPELL_FAILED_ALREADY_HAVE_SUMMON;
            Powers const pw = p->GetPowerType();
            int32 const cost = int32(int64(p->GetMaxPower(pw)) * M().vowBodyguardSummonCostPct / 100);
            if (cost > 0 && p->GetPower(pw) < cost)
                return SPELL_FAILED_NO_POWER;
            return SPELL_CAST_OK;
        }

        void Done()
        {
            Player* p = GetCaster() ? GetCaster()->ToPlayer() : nullptr;
            if (!p || HasLiveGuard(p))
                return;
            Powers const pw = p->GetPowerType();
            int32 const cost = int32(int64(p->GetMaxPower(pw)) * M().vowBodyguardSummonCostPct / 100);
            if (cost > 0)
                p->ModifyPower(pw, -cost);
            {
                std::lock_guard<std::mutex> l(g_lock);
                auto it = g_guards.find(p->GetGUID().GetCounter());
                if (it != g_guards.end() && it->second.guid)
                    if (Creature* old = ObjectAccessor::GetCreature(*p, ObjectGuid(it->second.guid)))
                        old->DespawnOrUnsummon();
            }
            if (SummonNow(p))
                Rec(p, "bodyguard resummoned cost=" + std::to_string(cost));
        }

        void Register() override
        {
            OnCheckCast += SpellCheckCastFn(spell_arpg_bodyguard_summon::Check);
            AfterCast += SpellCastFn(spell_arpg_bodyguard_summon::Done);
        }
    };
}

namespace Arpg::Character
{
    void BodyguardTick(Player* p, bool sworn)
    {
        uint32 const key = p->GetGUID().GetCounter();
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
        Creature* c = st.guid ? ObjectAccessor::GetCreature(*p, ObjectGuid(st.guid)) : nullptr;
        if (!sworn)
        {
            Dismiss(p, st.guid);
            std::lock_guard<std::mutex> l(g_lock);
            g_guards.erase(key);
            Rec(p, "bodyguard dismissed");
            return;
        }
        if (!p->IsAlive() || p->IsInFlight() || !p->IsInWorld())
            return;
        Arpg::M9Settings const m = M();
        if (c && !c->IsAlive())
        {
            c->DespawnOrUnsummon(5000);
            std::lock_guard<std::mutex> l(g_lock);
            GuardState& g = g_guards[key];
            g.guid = 0;
            g.diedAt = now;
            Rec(p, "bodyguard died");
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
            // After a death: only Summon Bodyguard brings it back (owner 2026-12-07), unless RespawnMs is set.
            if (st.diedAt && (!m.vowBodyguardRespawnMs || getMSTimeDiff(st.diedAt, now) < m.vowBodyguardRespawnMs))
                return;
            SummonNow(p);
            return;
        }
        // Owner levelled up (or stats changed): new stats.
        if (st.level != p->GetLevel() && !c->IsInCombat())
        {
            SetUp(c, p);
            std::lock_guard<std::mutex> l(g_lock);
            g_guards[key].level = p->GetLevel();
        }
        // Same phase as the owner (phased zones, see the loot companion).
        if (c->GetPhaseMask() != p->GetPhaseMask())
            c->SetPhaseMask(p->GetPhaseMask(), true);
    }

    std::string DescribeBodyguard(Player* p)
    {
        uint64 guid = 0;
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto it = g_guards.find(p->GetGUID().GetCounter());
            if (it != g_guards.end())
                guid = it->second.guid;
        }
        Creature* c = guid ? ObjectAccessor::GetCreature(*p, ObjectGuid(guid)) : nullptr;
        if (!c)
            return "summoned=0";
        return "summoned=1 alive=" + std::string(c->IsAlive() ? "1" : "0") + " level=" + std::to_string(c->GetLevel()) +
            " hp=" + std::to_string(c->GetHealth()) + "/" + std::to_string(c->GetMaxHealth()) + " energy=" +
            std::to_string(c->GetPower(POWER_ENERGY)) + " dist=" + std::to_string(int(c->GetDistance(p)));
    }

    void InstallBodyguard()
    {
        new ArpgBodyguardCreatureScript();
        new ArpgBodyguardPlayerScript();
        RegisterSpellScript(spell_arpg_bodyguard_summon);
    }
}
