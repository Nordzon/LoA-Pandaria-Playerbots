#include "Loot/UniqueEffects.h"
#include "Loot/AffixEffects.h"
#include "Loot/Uniques.h"

#include "ArpgConfig.h"
#include "ArpgHooks.h"
#include "Core/GroundShapes.h"
#include "Monsters/GroundArt.h"
#include "Test/TestEvents.h"

#include "Creature.h"
#include "Group.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "TemporarySummon.h"
#include "Timer.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <list>
#include <map>
#include <mutex>
#include <unordered_map>
#include <vector>

namespace
{
    using Arpg::Core::PowerKind;
    using Arpg::Core::PowerTrigger;
    using Arpg::Loot::ActivePower;

    struct Buff { int pct = 0; uint32 stacks = 0; uint32 until = 0; };   // pct per stack
    std::mutex g_lock;
    std::unordered_map<uint32, std::map<uint32, Buff>> g_buffs;          // player guid -> power id -> damage buff
    std::atomic<int> g_buffed{ 0 };                                      // characters in g_buffs (0 = skip the lookup)

    void Rec(Player* p, std::string const& what)
    {
        if (Arpg::TestEvents::Enabled())
            Arpg::TestEvents::Record(p->GetGUID().GetCounter(), "fx unique " + what);
    }

    // The buff's icon and timer on the player's bar; the first effect's amount when `amount` is not 0.
    void ShowBuff(Player* p, uint32 spell, uint32 ms, int amount)
    {
        if (!spell || !sSpellMgr->GetSpellInfo(spell))
            return;
        Aura* a = p->GetAura(spell);
        if (!a)
            a = p->AddAura(spell, p);
        if (!a)
            return;
        a->SetMaxDuration(int32(ms));
        a->SetDuration(int32(ms));
        if (amount)
            if (AuraEffect* e = a->GetEffect(0))
                e->ChangeAmount(float(amount));
    }

    void AddDamageBuff(Player* p, ActivePower const& a)
    {
        uint32 stacks = 1;
        {
            std::lock_guard<std::mutex> l(g_lock);
            Buff& b = g_buffs[p->GetGUID().GetCounter()][a.powerId];
            uint32 const now = getMSTime();
            if (int32(b.until - now) <= 0)
                b.stacks = 0;
            b.pct = a.magnitude;
            b.stacks = std::min<uint32>(b.stacks + 1, std::max<uint32>(1, a.value2));
            b.until = now + a.durationMs;
            stacks = b.stacks;
            g_buffed = int(g_buffs.size());
        }
        ShowBuff(p, a.value1, a.durationMs, a.magnitude * int(stacks));
        Rec(p, a.name + " damage_pct=" + std::to_string(a.magnitude * int(stacks)) + " stacks=" + std::to_string(stacks));
    }

    int DamageBuffPct(Player* p)
    {
        if (!g_buffed.load())
            return 0;
        std::lock_guard<std::mutex> l(g_lock);
        auto it = g_buffs.find(p->GetGUID().GetCounter());
        if (it == g_buffs.end())
            return 0;
        int pct = 0;
        uint32 const now = getMSTime();
        for (auto b = it->second.begin(); b != it->second.end();)
        {
            if (int32(b->second.until - now) <= 0)
            {
                b = it->second.erase(b);
                continue;
            }
            pct += b->second.pct * int(b->second.stacks);
            ++b;
        }
        if (it->second.empty())
        {
            g_buffs.erase(it);
            g_buffed = int(g_buffs.size());
        }
        return pct;
    }

    void Shield(Player* p, ActivePower const& a)
    {
        uint32 const shield = Arpg::Core::PowerAmount(PowerKind::HealAbsorb, a.magnitude, 0, p->GetMaxHealth());
        Arpg::Loot::AddShieldPool(p, shield);
        Rec(p, a.name + " shield=" + std::to_string(shield));
    }

    // Damage around the player himself (struck / block bursts); frontOnly = the half circle he faces.
    void BurstAround(Player* p, ActivePower const& a, bool frontOnly)
    {
        uint32 const dmg = Arpg::Core::PowerAmount(PowerKind::Damage, a.magnitude, Arpg::Loot::UniquePowerStat(p), p->GetMaxHealth());
        uint32 n = 0;
        for (Unit* u : Arpg::Loot::HostilesNear(p, p, a.radius))
            if (n < a.maxTargets && (!frontOnly || p->HasInArc(float(M_PI), u)) && Arpg::Loot::DealOurDamage(p, u, dmg, a.spellId, a.schoolMask))
                ++n;
        Rec(p, a.name + " dmg=" + std::to_string(dmg) + " targets=" + std::to_string(n));
    }

    // On-hit powers that are not plain damage. damage = the hit that rolled them.
    void OnHit(Player* p, Unit* victim, uint32 damage, SpellInfo const* spell, bool melee)
    {
        if (!damage || !victim || !victim->IsAlive() || victim == p)
            return;
        for (PowerTrigger trig : { PowerTrigger::ChanceOnHit, PowerTrigger::EveryNthHit })
            for (ActivePower const& a : Arpg::Loot::ActivePowersOf(p, trig))
            {
                if ((a.kind != PowerKind::Bleed && a.kind != PowerKind::ExtraStrikes && a.kind != PowerKind::HasteBuff) ||
                    !Arpg::Loot::UniqueTriggers(p, a))
                    continue;
                if (a.kind == PowerKind::Bleed)
                {
                    uint32 const total = Arpg::Core::PowerAmount(PowerKind::Damage, a.magnitude, Arpg::Loot::UniquePowerStat(p), 0);
                    Arpg::Loot::ApplyOurBleed(p, victim, total, a.durationMs);
                    Rec(p, a.name + " bleed=" + std::to_string(total));
                }
                else if (a.kind == PowerKind::ExtraStrikes)
                {
                    uint32 dmg = uint32(uint64(damage) * uint32(a.magnitude) / 100);
                    bool const physical = melee || (spell && (spell->GetSchoolMask() & SPELL_SCHOOL_MASK_NORMAL));
                    if (physical)   // the triggering hit is measured before armour
                        dmg = p->CalcArmorReducedDamage(victim, dmg, spell, BASE_ATTACK);
                    uint32 n = 0;
                    for (uint32 i = 0; i < std::max<uint32>(1, a.value1); ++i)
                        if (Arpg::Loot::DealOurDamage(p, victim, dmg, a.spellId, physical ? uint32(SPELL_SCHOOL_MASK_NORMAL) : uint32(spell->GetSchoolMask())))
                            ++n;
                    Rec(p, a.name + " strikes=" + std::to_string(n) + " dmg=" + std::to_string(dmg));
                }
                else if (!p->HasAura(a.value1))
                {
                    ShowBuff(p, a.value1, a.durationMs, a.magnitude);
                    Rec(p, a.name + " haste_pct=" + std::to_string(a.magnitude));
                }
            }
    }

    // A monster dies to the player, his pet or one of our procs.
    void OnKill(Player* p, Creature* victim)
    {
        if (victim->GetCreatureTemplate()->type == CREATURE_TYPE_CRITTER)
            return;
        bool const byProc = Arpg::Loot::InOurDamage();
        for (ActivePower const& a : Arpg::Loot::ActivePowersOf(p, PowerTrigger::OnKill))
        {
            if (a.kind == PowerKind::CorpseBurst)
            {
                if (byProc)
                    continue;   // bursts don't set off more bursts
                uint32 const cap = uint32(uint64(Arpg::Loot::UniquePowerStat(p)) * a.value1 / 100);
                uint32 dmg = uint32(uint64(victim->GetMaxHealth()) * uint32(a.magnitude) / 100);
                if (a.value1)
                    dmg = std::min(dmg, cap);
                uint32 n = 0;
                for (Unit* u : Arpg::Loot::HostilesNear(p, victim, a.radius))
                    if (u != victim && n < a.maxTargets && Arpg::Loot::DealOurDamage(p, u, dmg, a.spellId, a.schoolMask))
                        ++n;
                Rec(p, a.name + " dmg=" + std::to_string(dmg) + " targets=" + std::to_string(n));
            }
            else if (a.kind == PowerKind::CooldownCut)
            {
                std::vector<uint32> ids;
                for (auto const& cd : p->GetSpellHistory()->GetCooldowns())
                    if (!cd.second.ItemId && sSpellMgr->GetSpellInfo(cd.first))
                        ids.push_back(cd.first);
                for (uint32 id : ids)
                    p->ModifySpellCooldown(id, -a.magnitude * 1000);
                Rec(p, a.name + " seconds=" + std::to_string(a.magnitude) + " spells=" + std::to_string(ids.size()));
            }
            else if (a.kind == PowerKind::DamageBuff)
                AddDamageBuff(p, a);
        }
    }

    // Emberfall Spire: our red circle, then the hit where it was drawn.
    void Meteor(Player* p, Unit* target, ActivePower const& a)
    {
        float const radius = a.radius;
        float x = target->GetPositionX(), y = target->GetPositionY();
        // A monster that chases the caster is well out of a 6 yd circle when it lands: aim where it will be.
        float const gap = p->GetExactDist2d(target) - p->GetCombatReach() - target->GetCombatReach();
        if (gap > 0.0f && target->isMoving() && target->GetVictim() == p)
        {
            float const lead = std::min(gap, target->GetSpeed(MOVE_RUN) * float(a.durationMs) / 1000.0f);
            float const angle = target->GetAngle(p);
            x += std::cos(angle) * lead;
            y += std::sin(angle) * lead;
        }
        float z = p->GetMap()->GetHeight(p->GetPhaseMask(), x, y, target->GetPositionZ() + 5.0f);
        if (z < target->GetPositionZ() - 20.0f)
            z = target->GetPositionZ();
        uint32 const flight = std::max<uint32>(200, a.durationMs);
        Arpg::Monsters::GroundFit const fit = Arpg::Monsters::FitShape(p, Arpg::Core::GroundShape::Circle, radius * 2.0f, x, y, z, 0.0f);
        Arpg::Monsters::DrawShape(p, Arpg::Core::GroundShape::Circle, false, radius * 2.0f, x, y, z, 0.0f, int32(flight + 150), flight, &fit);
        uint32 const map = p->GetMapId(), instance = p->GetInstanceId();
        uint32 const dmg = Arpg::Core::PowerAmount(PowerKind::Damage, a.magnitude, Arpg::Loot::UniquePowerStat(p), 0);
        Rec(p, a.name + " falling ms=" + std::to_string(flight));
        ObjectGuid const aimed = target->GetGUID();
        p->Schedule(Milliseconds(flight), [=](Unit* u)
        {
            Player* pl = u ? u->ToPlayer() : nullptr;
            if (!pl || !pl->IsInWorld() || pl->GetMapId() != map || pl->GetInstanceId() != instance)
                return;
            uint32 const boom = sArpgConfig.Get().m9.mechBoomSmall;
            if (Creature* h = pl->SummonCreature(WORLD_TRIGGER, x, y, z, 0.0f, TEMPSUMMON_TIMED_DESPAWN, Milliseconds(3000)))
            {
                h->SetFaction(35);
                if (boom)
                    h->CastSpell(h, boom, TRIGGERED_FULL_MASK);
            }
            uint32 n = 0;
            std::list<Unit*> around = Arpg::Loot::HostilesNear(pl, pl, 60.0f);
            if (Unit* t = ObjectAccessor::GetUnit(*pl, aimed))   // the target itself also when it is neutral and not fighting yet
                if (std::find(around.begin(), around.end(), t) == around.end())
                    around.push_front(t);
            for (Unit* e : around)   // m58: also up or down the slope, wherever the circle is painted
                if (n < a.maxTargets && (e->GetExactDist(x, y, z) <= radius + e->GetObjectSize() ||
                    (fit.on && e->GetExactDist2d(x, y) <= radius + e->GetObjectSize() && Arpg::Monsters::OnPaintedHeight(fit, e))) &&
                    Arpg::Loot::DealOurDamage(pl, e, dmg, a.spellId, a.schoolMask))
                    ++n;
            Rec(pl, a.name + " dmg=" + std::to_string(dmg) + " targets=" + std::to_string(n));
        });
    }

    class ArpgUniqueUnitScript : public UnitScript
    {
    public:
        ArpgUniqueUnitScript() : UnitScript("arpg_unique_effects_unit") { }

        void ModifyMeleeDamage(Unit* target, Unit* attacker, uint32& damage) override
        {
            if (Arpg::Loot::InOurDamage() || !target || !attacker)
                return;
            if (Player* p = attacker->ToPlayer())
                OnHit(p, target, damage, nullptr, true);
            if (Player* v = target->ToPlayer())
                for (ActivePower const& a : Arpg::Loot::ActivePowersOf(v, PowerTrigger::WhenStruck))
                    if (a.kind == PowerKind::Damage && Arpg::Loot::UniqueTriggers(v, a))
                        BurstAround(v, a, false);
        }

        void ModifySpellDamageTaken(Unit* target, Unit* attacker, int32& damage, SpellInfo const* spell) override
        {
            if (Arpg::Loot::InOurDamage() || !target || !attacker || damage <= 0 || !spell)
                return;
            if (Player* p = attacker->ToPlayer())
                OnHit(p, target, uint32(damage), spell, false);
        }

        void OnDamage(Unit* attacker, Unit* victim, uint32& damage) override
        {
            if (!victim || !damage)
                return;
            if (attacker && attacker != victim)
            {
                Player* p = attacker->ToPlayer();
                Player* owner = p ? p : attacker->GetCharmerOrOwnerPlayerOrPlayerItself();
                if (p)
                {
                    if (int const pct = DamageBuffPct(p))
                        damage += uint32(uint64(damage) * uint32(pct) / 100);
                }
                else if (owner)
                    for (ActivePower const& a : Arpg::Loot::ActivePowersOf(owner, PowerTrigger::Passive))
                        if (a.kind == PowerKind::PetDamage)
                        {
                            uint32 const extra = uint32(uint64(damage) * uint32(a.magnitude) / 100);
                            damage += extra;
                            Rec(owner, a.name + " pet_extra=" + std::to_string(extra));
                        }
            }
            // The Locket: last, on what every other rule left of the hit (this script is registered after the Vows).
            Player* v = victim->ToPlayer();
            if (v && v->IsAlive() && damage >= v->GetHealth())
                for (ActivePower const& a : Arpg::Loot::ActivePowersOf(v, PowerTrigger::OnFatal))
                    if (a.kind == PowerKind::CheatDeath && Arpg::Loot::UniqueReady(v, a) && Arpg::Loot::UniqueTriggers(v, a))
                    {
                        damage = uint32(v->GetHealth()) - 1;
                        Shield(v, a);
                        break;
                    }
        }

        void OnHeal(Unit* healer, Unit* receiver, uint32& gain) override
        {
            Player* p = healer ? healer->ToPlayer() : nullptr;
            if (!p || !receiver || !gain || Arpg::Loot::InOurDamage())
                return;
            for (ActivePower const& a : Arpg::Loot::ActivePowersOf(p, PowerTrigger::ChanceOnHeal))
            {
                if (a.kind != PowerKind::HealJump)
                    continue;
                std::vector<Unit*> hurt;
                auto add = [&](Unit* u)
                {
                    if (u && u != receiver && u->IsAlive() && u->IsInMap(receiver) && u->GetHealth() < u->GetMaxHealth() &&
                        receiver->IsWithinDistInMap(u, a.radius) && std::find(hurt.begin(), hurt.end(), u) == hurt.end())
                        hurt.push_back(u);
                };
                add(p);
                add(p->GetGuardianPet());
                if (Group* g = p->GetGroup())
                    for (GroupReference* ref = g->GetFirstMember(); ref; ref = ref->next())
                        if (Player* m = ref->GetSource())
                            add(m);
                if (hurt.empty() || !Arpg::Loot::UniqueTriggers(p, a))   // nobody to jump to: no roll, no cooldown
                    continue;
                std::sort(hurt.begin(), hurt.end(), [](Unit* x, Unit* y) { return x->GetHealthPct() < y->GetHealthPct(); });
                uint32 const amount = uint32(uint64(gain) * uint32(a.magnitude) / 100);
                uint32 n = 0;
                for (Unit* u : hurt)
                    if (n < a.maxTargets)
                    {
                        Arpg::Loot::DealOurHeal(p, u, amount, a.spellId);
                        ++n;
                    }
                Rec(p, a.name + " heal=" + std::to_string(amount) + " targets=" + std::to_string(n));
            }
        }
    };

    class ArpgUniquePlayerScript : public PlayerScript
    {
    public:
        ArpgUniquePlayerScript() : PlayerScript("arpg_unique_effects_player") { }

        void OnSpellCast(Player* player, Spell* spell, bool /*skipCheck*/) override
        {
            SpellInfo const* si = spell ? spell->GetSpellInfo() : nullptr;
            // The player's own casts: no procs, items, wand shots or auto shots.
            if (!player || !si || Arpg::Loot::InOurDamage() || spell->IsTriggered() || spell->m_CastItem || si->IsPassive() ||
                si->IsAutoRepeatRangedSpell() || !Arpg::Loot::HasUniqueTrigger(player, PowerTrigger::OnCast))
                return;
            bool harmful = !si->IsPositive();
            for (uint8 i = 0; i < MAX_SPELL_EFFECTS; ++i)   // a meteor would break the crowd control just cast
                if (si->Effects[i].IsAura() && (si->Effects[i].ApplyAuraName == SPELL_AURA_MOD_CONFUSE || si->Effects[i].ApplyAuraName == SPELL_AURA_MOD_FEAR))
                    harmful = false;
            Unit* target = spell->m_targets.GetUnitTarget();
            if (!target || !player->IsValidAttackTarget(target))
                target = player->GetSelectedUnit();
            Arpg::Loot::UniqueCast(player, target, harmful);
        }

        // The player's, his pet's (// ARPG hook in Unit::Kill) or one of our procs' killing blow.
        void OnCreatureKill(Player* killer, Creature* killed) override
        {
            if (killer && killed && killer->IsAlive() && !killed->IsPet() && !killed->IsTotem())
                OnKill(killer, killed);
        }

        void OnLogout(Player* player) override
        {
            std::lock_guard<std::mutex> l(g_lock);
            g_buffs.erase(player->GetGUID().GetCounter());
            g_buffed = int(g_buffs.size());
        }
    };

    ArpgHooks::HitDealtFn g_prevHitDealt = nullptr;

    // Wall of the Black Ox: the player blocked a hit.
    void HitDealtHook(Unit* attacker, Unit* victim, uint32 damage, bool crit, uint32 blocked, SpellInfo const* spell)
    {
        if (g_prevHitDealt)
            g_prevHitDealt(attacker, victim, damage, crit, blocked, spell);
        Player* p = victim ? victim->ToPlayer() : nullptr;
        if (!p || !attacker || Arpg::Loot::InOurDamage() || (!blocked && !sArpgConfig.Get().forceProcs))
            return;
        for (ActivePower const& a : Arpg::Loot::ActivePowersOf(p, PowerTrigger::OnBlock))
            if (a.kind == PowerKind::Damage && Arpg::Loot::UniqueTriggers(p, a))
                BurstAround(p, a, a.value1 != 0);
    }
}

namespace Arpg::Loot
{
    bool HasUniqueTrigger(Player* player, Core::PowerTrigger trigger)
    {
        return player && !ActivePowersOf(player, trigger).empty();
    }

    void UniqueDodge(Player* player)
    {
        for (ActivePower const& a : ActivePowersOf(player, PowerTrigger::OnDodge))
            if (a.kind == PowerKind::DamageBuff)
                AddDamageBuff(player, a);
    }

    void UniquePotion(Player* player)
    {
        if (!player->IsInCombat())
            return;   // shields end with the fight
        for (ActivePower const& a : ActivePowersOf(player, PowerTrigger::OnPotion))
            if (a.kind == PowerKind::HealAbsorb)
                Shield(player, a);
    }

    void UniqueCast(Player* player, Unit* target, bool harmful)
    {
        for (ActivePower const& a : ActivePowersOf(player, PowerTrigger::OnCast))
        {
            if (a.kind == PowerKind::HealAbsorb)
            {
                if ((player->IsInCombat() || harmful) && UniqueTriggers(player, a))
                    Shield(player, a);
            }
            else if (a.kind == PowerKind::Meteor && harmful && target && target->IsAlive() && target->IsInMap(player) &&
                player->IsValidAttackTarget(target) && UniqueTriggers(player, a))
                Meteor(player, target, a);
        }
    }

    std::string DescribeUniqueBuffs(Player* player)
    {
        return "damage_buff_pct=" + std::to_string(DamageBuffPct(player));
    }

    void InstallUniqueEffects()
    {
        g_prevHitDealt = ArpgHooks::HitDealt;
        ArpgHooks::HitDealt = &HitDealtHook;
        new ArpgUniqueUnitScript();
        new ArpgUniquePlayerScript();
    }
}
