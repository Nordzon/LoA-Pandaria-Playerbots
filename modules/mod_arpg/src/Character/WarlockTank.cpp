#include "Character/WarlockTank.h"

#include "ArpgConfig.h"
#include "Core/WarlockTank.h"
#include "Loot/AffixEffects.h"
#include "Test/TestEvents.h"

#include "ArpgHooks.h"
#include "Player.h"
#include "Pet.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "AreaTrigger.h"
#include "ScriptMgr.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "World.h"
#include "DatabaseEnv.h"
#include "DBCStores.h"

#include <cstdio>
#include <list>
#include <map>
#include <mutex>
#include <vector>

// m20 (owner 2026-12-04) + m20b-warlock-tank (owner 2026-12-05): while Dark Apotheosis is up the warlock carries
// Demonic Hide (less chance to be crit, more stamina, more item armor), builds spell-power Vengeance and Demonic Fury from
// hits taken, Demonic Slash heals, Unending Resolve has a shorter cooldown and the pet's auto-cast taunts are off.
// Everything ends with the stance (no Vengeance carried into Metamorphosis). Numbers: arpg.conf Arpg.Warlock.*.
namespace
{
    uint32 const DarkApotheosis = 114168;
    uint32 const DemonicHide = 910170;
    uint32 const DemonicVengeance = 910171;
    uint32 const DemonicSlash = 114175;
    uint32 const UnendingResolve = 104773;
    uint32 const DemonicBulwark = 910172;
    uint32 const Hellfire = 1949;
    uint32 const Provocation = 97827;
    uint32 const DemonicSiphon = 910173;
    // m20c-warlock-tank-dps (owner 2026-12-15)
    uint32 const SoulFire = 6353;
    uint32 const SoulFireMeta = 104027;
    uint32 const MoltenCore = 122355;
    uint32 const MoltenCoreXerrath = 140074;
    uint32 const WildImp = 55659;              // Wild Imps / Imp Swarm guardian (npc_wild_imp)
    uint32 const WildImpSummon = 104317;
    uint32 const SlashChargeCategory = 1358;   // SpellCategory.dbc "Demonic Slash": 3 charges, 4500 ms refill

    std::mutex g_lock;
    std::map<uint64, std::vector<uint32>> g_petTaunts;   // warlock guid -> pet auto-cast taunts we switched off
    std::map<uint64, uint32> g_aoeTauntAt;               // warlock guid -> getMSTime() of the last Hellfire taunt
    uint32 const SiphonDot = 910174;                     // the debuff that shows the Siphon stacks on the enemy
    // Siphon damage over time: warlock -> enemy -> stacks (under g_lock).
    std::map<uint64, std::map<uint64, std::vector<Arpg::Core::SiphonStack>>> g_siphonDots;
    uint64 g_siphonOrder = 0;

    // By value: ArpgConfig::Get() returns a copy, a reference into it would dangle.
    Arpg::M9Settings M() { return sArpgConfig.Get().m9; }

    // Demonic Siphon numbers (owner 2026-12-06: tuned in the DB, arpg_warlock_siphon; a row wins over arpg.conf).
    uint32 const HarvestLife = 108371;
    uint32 const GlyphOfDrainLife = 63302;   // heal bonus of Drain Life (EFFECT_0 %); Siphon gets SiphonDrainGlyphPct of it
    std::map<std::string, float> g_siphonDb;   // under g_lock

    struct SiphonTuning
    {
        int fury; float range; int spPct; int basePerLevel; float healPct; uint32 cdMs;
        float harvestDamagePct; float harvestHealPct; bool canCrit; bool doneBonuses;
        int upfrontPct; uint32 dotMs; uint32 dotTickMs; int dotMaxStacks;   // owner 2026-12-06: 20% now, the rest as a DoT
        float singleMult;   // m20c (owner 2026-12-15): damage x this when exactly one enemy is hit (healing unchanged)
    };

    SiphonTuning Siphon()
    {
        Arpg::M9Settings const m = M();
        SiphonTuning t{ m.siphonFury, m.siphonRange, m.siphonSpPct, m.siphonBasePerLevel, float(m.siphonHealPct), m.siphonCdMs,
                        25.0f, 25.0f, true, true, 20, 18000, 3000, 5, 2.0f };
        std::lock_guard<std::mutex> l(g_lock);
        auto get = [](char const* k, float& v) { auto it = g_siphonDb.find(k); if (it != g_siphonDb.end()) v = it->second; };
        float f = float(t.fury), sp = float(t.spPct), bl = float(t.basePerLevel), cd = float(t.cdMs), cc = 1.0f, db = 1.0f;
        get("fury_cost", f); get("range", t.range); get("spell_power_pct", sp); get("base_per_level", bl); get("heal_pct", t.healPct);
        get("cooldown_ms", cd); get("harvest_damage_pct", t.harvestDamagePct); get("harvest_heal_pct", t.harvestHealPct);
        get("can_crit", cc); get("done_bonuses", db);
        float up = float(t.upfrontPct), dms = float(t.dotMs), dtick = float(t.dotTickMs), dmax = float(t.dotMaxStacks);
        get("upfront_pct", up); get("dot_ms", dms); get("dot_tick_ms", dtick); get("dot_max_stacks", dmax);
        get("single_target_mult", t.singleMult);
        t.singleMult = std::clamp(t.singleMult, 1.0f, 10.0f);
        t.upfrontPct = std::clamp(int(up), 0, 100); t.dotMs = uint32(std::clamp(dms, 0.0f, 120000.0f));
        t.dotTickMs = uint32(std::clamp(dtick, 250.0f, 30000.0f)); t.dotMaxStacks = std::clamp(int(dmax), 0, 50);
        t.fury = std::max(0, int(f)); t.spPct = std::max(0, int(sp)); t.basePerLevel = std::max(0, int(bl));
        t.cdMs = uint32(std::max(0.0f, cd)); t.range = std::clamp(t.range, 1.0f, 40.0f); t.canCrit = cc != 0.0f; t.doneBonuses = db != 0.0f;
        return t;
    }

    void Rec(Unit* u, std::string const& text)
    {
        Arpg::TestEvents::Record(u->GetGUID().GetCounter(), text);
    }

    void PetTaunts(Player* p, bool stanceOn)
    {
        Pet* pet = p->GetPet();
        uint64 const key = p->GetGUID().GetRawValue();
        std::vector<uint32> changed;
        if (stanceOn)
        {
            if (pet)
                for (uint32 id : std::vector<uint32>(pet->m_autospells))
                    if (SpellInfo const* si = sSpellMgr->GetSpellInfo(id))
                        if (si->HasEffect(SPELL_EFFECT_ATTACK_ME))
                        {
                            pet->ToggleAutocast(si, false);
                            changed.push_back(id);
                        }
            std::lock_guard<std::mutex> l(g_lock);
            g_petTaunts[key] = changed;
        }
        else
        {
            {
                std::lock_guard<std::mutex> l(g_lock);
                auto it = g_petTaunts.find(key);
                if (it != g_petTaunts.end())
                {
                    changed = it->second;
                    g_petTaunts.erase(it);
                }
            }
            if (pet)
                for (uint32 id : changed)
                    if (SpellInfo const* si = sSpellMgr->GetSpellInfo(id))
                        if (pet->HasSpell(id))
                            pet->ToggleAutocast(si, true);
        }
        if (pet && !changed.empty())
            p->PetSpellInitialize();
        if (!changed.empty())
            Rec(p, std::string("warlock tank pet_taunt=") + (stanceOn ? "off" : "on") + " spells=" + std::to_string(changed.size()));
    }

    bool InStanceVictim(Unit* attacker, Unit* victim)
    {
        return attacker && victim && victim->GetTypeId() == TYPEID_PLAYER && attacker != victim &&
            !attacker->GetCharmerOrOwnerPlayerOrPlayerItself() && victim->IsAlive() && victim->HasAura(DarkApotheosis);
    }

    // ArpgHooks::HitTaken: a landed hit before armor / absorbs -> spell-power Vengeance (owner 2026-12-05: from the
    // unmitigated hit like the other tanks, so hits soaked by Fury Ward count too).
    void HitTakenHook(Unit* attacker, Unit* victim, uint32 unmitigated, SpellInfo const* spell)
    {
        if (!unmitigated || !InStanceVictim(attacker, victim))
            return;
        Arpg::M9Settings const m = M();
        if (m.warlockVengeanceSpPct <= 0 || !sSpellMgr->GetSpellInfo(DemonicVengeance))
            return;
        float old = 0.0f;
        uint32 remain = 0, full = 20000;
        if (Aura* v = victim->GetAura(DemonicVengeance))
        {
            if (AuraEffect* e = v->GetEffect(0))
                old = e->GetFloatAmount();
            remain = uint32(std::max(0, v->GetDuration()));
            full = uint32(std::max(1, v->GetMaxDuration()));
        }
        float const amount = Arpg::Core::VengeanceSpAfterHit(old, remain, full, unmitigated, spell != nullptr,
            attacker->GetFloatValue(UNIT_FIELD_ATTACK_ROUND_BASE_TIME), sWorld->getFloatConfig(CONFIG_VENGEANCE_MULTIPLIER),
            m.warlockVengeanceSpPct, victim->GetMaxHealth());
        Aura* v = victim->GetAura(DemonicVengeance);
        if (!v)
            v = victim->AddAura(DemonicVengeance, victim);
        if (!v)
            return;
        // The float amount is kept (small hits add fractions; the aura shows the whole part).
        if (AuraEffect* e = v->GetEffect(0))
            e->ChangeAmount(amount);
        if (AuraEffect* e = v->GetEffect(1))
            e->ChangeAmount(amount);
        v->RefreshDuration();
        if (Arpg::TestEvents::Enabled())
            Rec(victim, "warlock tank unmitigated=" + std::to_string(unmitigated) + " vengeance=" + std::to_string(amount));   // with decimals: tiny hits count
    }

    // Wild Imps (owner 2026-12-15): while the warlock is in Dark Apotheosis every point of threat an imp makes goes to the
    // warlock (core threat redirect, keyed on Dark Apotheosis), so mobs stay on the tank. Checked on each imp hit, before
    // the hit's threat is added (no periodic scan - owner: not worth the cost); out of the stance the redirect is dropped
    // (stock: the imp holds its own threat). A creature script that adds threat in DamageTaken (training dummies) sees the
    // first hit's threat on the imp - far below the 130% a ranged unit needs to take the mob.
    void ImpThreat(Unit* imp)
    {
        Unit* owner = imp->GetOwner();
        Player* p = owner ? owner->ToPlayer() : nullptr;
        if (!p)
            return;
        bool const want = M().warlockImpThreatToOwner && p->HasAura(DarkApotheosis);
        if (want)
            imp->GetThreatManager().RegisterRedirectThreat(DarkApotheosis, p->GetGUID(), 100);
        else
            imp->GetThreatManager().UnregisterRedirectThreat(DarkApotheosis);
        if (Arpg::TestEvents::Enabled())
            Rec(p, std::string("warlock tank imp_threat to_owner=") + (want ? "1" : "0"));
    }

    class ArpgWarlockTankScript : public UnitScript
    {
    public:
        ArpgWarlockTankScript() : UnitScript("arpg_warlock_tank") { }

        void OnAuraApply(Unit* unit, Aura* aura) override
        {
            if (!unit || !aura || aura->GetId() != DarkApotheosis || unit->GetTypeId() != TYPEID_PLAYER)
                return;
            Arpg::M9Settings const m = M();
            if (sSpellMgr->GetSpellInfo(DemonicHide))
            {
                unit->RemoveAurasDueToSpell(DemonicHide);
                if (Aura* hide = unit->AddAura(DemonicHide, unit))
                {
                    if (AuraEffect* e = hide->GetEffect(0))
                        e->ChangeAmount(float(-m.warlockTankCritPct));
                    if (AuraEffect* e = hide->GetEffect(1))
                        e->ChangeAmount(float(m.warlockStaminaPct));
                    if (AuraEffect* e = hide->GetEffect(2))
                        e->ChangeAmount(float(m.warlockArmorPct));
                    Rec(unit, "warlock tank hide=" + std::to_string(m.warlockTankCritPct) + " stamina=" +
                        std::to_string(m.warlockStaminaPct) + " armor=" + std::to_string(m.warlockArmorPct));
                }
            }
            Player* p = unit->ToPlayer();
            if (sSpellMgr->GetSpellInfo(DemonicBulwark))
            {
                bool const known = p->HasSpell(DemonicBulwark);
                if (!known)
                    p->LearnSpell(DemonicBulwark, false);
                Rec(p, std::string("warlock tank bulwark ") + (known ? "known" : "learned"));
            }
            PetTaunts(p, true);
        }

        void OnAuraRemove(Unit* unit, AuraApplication* aurApp, AuraRemoveMode /*mode*/) override
        {
            if (!unit || !aurApp || aurApp->GetBase()->GetId() != DarkApotheosis || unit->GetTypeId() != TYPEID_PLAYER)
                return;
            bool const had = unit->HasAura(DemonicHide) || unit->HasAura(DemonicVengeance);
            unit->RemoveAurasDueToSpell(DemonicHide);
            unit->RemoveAurasDueToSpell(DemonicVengeance);
            if (had)
                Rec(unit, "warlock tank hide=0 vengeance=0");
            PetTaunts(unit->ToPlayer(), false);
        }

        // Health lost by a warlock in the stance: Demonic Fury.
        void OnDamage(Unit* attacker, Unit* victim, uint32& damage) override
        {
            if (attacker && attacker->GetEntry() == WildImp && attacker->GetTypeId() == TYPEID_UNIT)
                ImpThreat(attacker);
            if (!damage || !InStanceVictim(attacker, victim))
                return;
            Arpg::M9Settings const m = M();
            uint32 const maxHealth = victim->GetMaxHealth();
            int32 const fury = Arpg::Core::FuryFromHit(damage, maxHealth, m.warlockFuryPerPct);
            if (fury > 0)
                victim->ModifyPower(POWER_DEMONIC_FURY, fury);
            if (Arpg::TestEvents::Enabled())
                Rec(victim, "warlock tank hit=" + std::to_string(damage) + " fury=" + std::to_string(fury) +
                    " armor=" + std::to_string(victim->GetArmor()) + " max_hp=" + std::to_string(maxHealth));
        }

        // Demonic Slash heals the warlock for a share of its damage.
        void ModifySpellDamageTaken(Unit* target, Unit* attacker, int32& damage, SpellInfo const* spellInfo) override
        {
            if (!spellInfo || spellInfo->Id != DemonicSlash || !attacker || attacker == target || damage <= 0 ||
                attacker->GetTypeId() != TYPEID_PLAYER || !attacker->HasAura(DarkApotheosis) || !attacker->IsAlive())
                return;
            uint32 const heal = Arpg::Core::SlashHeal(uint32(damage), M().warlockSlashHealPct);
            if (!heal)
                return;
            attacker->HealBySpell(attacker, spellInfo, heal);
            Rec(attacker, "warlock tank slash=" + std::to_string(damage) + " heal=" + std::to_string(heal));
        }
    };

    // Demonic Bulwark 910172: only in the stance, costs Arpg.Warlock.GuardFuryCost Demonic Fury (checked and taken here; the
    // spell data has no power cost), Arpg.Warlock.GuardPct % less physical damage taken for Arpg.Warlock.GuardMs.
    class spell_arpg_warlock_bulwark : public SpellScript
    {
        PrepareSpellScript(spell_arpg_warlock_bulwark);

        SpellCastResult CheckStance()
        {
            Unit* c = GetCaster();
            if (!c || !c->HasAura(DarkApotheosis))
                return SPELL_FAILED_ONLY_SHAPESHIFT;
            if (c->GetPower(POWER_DEMONIC_FURY) < M().warlockGuardFury)
                return SPELL_FAILED_NO_POWER;
            return SPELL_CAST_OK;
        }

        void HandleAfterCast()
        {
            Unit* c = GetCaster();
            if (!c)
                return;
            Arpg::M9Settings const m = M();
            c->ModifyPower(POWER_DEMONIC_FURY, -m.warlockGuardFury);
            if (Aura* a = c->GetAura(DemonicBulwark))
            {
                if (AuraEffect* e = a->GetEffect(0))
                    e->ChangeAmount(float(-m.warlockGuardPct));
                a->SetMaxDuration(int32(m.warlockGuardMs));
                a->SetDuration(int32(m.warlockGuardMs));
            }
            Rec(c, "warlock tank bulwark pct=" + std::to_string(m.warlockGuardPct) + " fury_left=" +
                std::to_string(c->GetPower(POWER_DEMONIC_FURY)));
        }

        void Register() override
        {
            OnCheckCast += SpellCheckCastFn(spell_arpg_warlock_bulwark::CheckStance);
            AfterCast += SpellCastFn(spell_arpg_warlock_bulwark::HandleAfterCast);
        }
    };

    // Demonic Siphon 910173: Drain Life's button in the stance. Fury and stance checked here; the drain is DoSiphon.
    class spell_arpg_warlock_siphon : public SpellScript
    {
        PrepareSpellScript(spell_arpg_warlock_siphon);

        SpellCastResult CheckStance()
        {
            Unit* c = GetCaster();
            if (!c || !c->HasAura(DarkApotheosis))
                return SPELL_FAILED_ONLY_SHAPESHIFT;
            if (c->GetPower(POWER_DEMONIC_FURY) < Siphon().fury)
                return SPELL_FAILED_NO_POWER;
            return SPELL_CAST_OK;
        }

        void HandleAfterCast()
        {
            Player* p = GetCaster() ? GetCaster()->ToPlayer() : nullptr;
            if (!p)
                return;
            std::string out;
            Arpg::Character::DoSiphon(p, false, out);
        }

        void Register() override
        {
            OnCheckCast += SpellCheckCastFn(spell_arpg_warlock_siphon::CheckStance);
            AfterCast += SpellCastFn(spell_arpg_warlock_siphon::HandleAfterCast);
        }
    };

    // Hellfire in the stance taunts every enemy around (Provocation on each; owner: AoE taunt on an existing warlock AoE).
    void HellfireTaunt(Player* p)
    {
        Arpg::M9Settings const m = M();
        if (!m.warlockAoeTauntCdMs || m.warlockAoeTauntRange <= 0.0f)
            return;
        uint32 const now = getMSTime();
        uint64 const key = p->GetGUID().GetRawValue();
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto it = g_aoeTauntAt.find(key);
            if (it != g_aoeTauntAt.end() && getMSTimeDiff(it->second, now) < m.warlockAoeTauntCdMs)
                return;
            g_aoeTauntAt[key] = now;
        }
        std::list<Unit*> units;
        p->GetAttackableUnitListInRange(units, m.warlockAoeTauntRange);
        int n = 0;
        for (Unit* u : units)
            if (u->GetTypeId() == TYPEID_UNIT && u->IsAlive() && p->IsValidAttackTarget(u) && !u->IsCharmedOwnedByPlayerOrPlayer())
            {
                p->CastSpell(u, Provocation, true);
                ++n;
            }
        Rec(p, "warlock tank aoe_taunt targets=" + std::to_string(n));
    }

    // Demonic Siphon damage over time: every stack ticks on its own (snapshot damage, can crit), the warlock heals its share.
    void SiphonDotTick(Player* p)
    {
        uint64 const key = p->GetGUID().GetRawValue();
        uint32 const now = getMSTime();
        std::map<uint64, std::vector<Arpg::Core::SiphonStack>> dots;
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto it = g_siphonDots.find(key);
            if (it == g_siphonDots.end())
                return;
            bool due = false;
            for (auto const& kv : it->second)
                for (auto const& st : kv.second)
                    due = due || int32(now - st.nextAtMs) >= 0;
            if (!due)
                return;
            dots = it->second;
        }
        SpellInfo const* info = sSpellMgr->GetSpellInfo(SiphonDot);
        if (!info)
            info = sSpellMgr->GetSpellInfo(DemonicSiphon);
        uint32 const tickMs = Siphon().dotTickMs;
        uint32 healTotal = 0;
        for (auto& kv : dots)
        {
            Unit* t = ObjectAccessor::GetUnit(*p, ObjectGuid(kv.first));
            for (auto& st : kv.second)
            {
                if (!t || !t->IsAlive() || !p->IsInWorld() || t->GetMapId() != p->GetMapId())
                {
                    st.ticksLeft = 0;
                    continue;
                }
                while (st.ticksLeft > 0 && int32(now - st.nextAtMs) >= 0 && t->IsAlive())
                {
                    bool const crit = info && p->isSpellCrit(t, info, SPELL_SCHOOL_MASK_SHADOW);
                    SpellNonMeleeDamage dmg(p, t, SiphonDot, SPELL_SCHOOL_MASK_SHADOW);
                    p->CalculateSpellDamageTaken(&dmg, int32(st.perTick), info, BASE_ATTACK, crit);
                    p->DealDamageMods(dmg.target, dmg.damage, &dmg.absorb);
                    p->SendSpellNonMeleeDamageLog(&dmg);
                    uint32 const done = dmg.damage + dmg.absorb;
                    p->DealSpellDamage(&dmg, true);
                    healTotal += uint32(double(done) * st.healPct / 100.0);
                    // m20c: the ticks roll the warlock's DoT-tick procs like any DoT (they are not an aura's ticks).
                    if (t->IsAlive())
                        Arpg::Loot::FireOurDotProcs(p, t);
                    --st.ticksLeft;
                    st.nextAtMs += tickMs;
                }
            }
            kv.second.erase(std::remove_if(kv.second.begin(), kv.second.end(),
                [](Arpg::Core::SiphonStack const& x) { return x.ticksLeft <= 0; }), kv.second.end());
            if (t)
            {
                if (kv.second.empty())
                    t->RemoveAurasDueToSpell(SiphonDot, p->GetGUID());
                else if (Aura* a = t->GetAura(SiphonDot, p->GetGUID()))
                    a->SetStackAmount(uint8(kv.second.size()));
            }
        }
        if (healTotal && p->IsAlive())
            p->HealBySpell(p, info ? info : sSpellMgr->GetSpellInfo(DemonicSiphon), healTotal);
        {
            std::lock_guard<std::mutex> l(g_lock);
            // The Siphon and its ticks both run in the warlock's own map update: write the ticked copy back.
            for (auto it = dots.begin(); it != dots.end();)
                it = it->second.empty() ? dots.erase(it) : std::next(it);
            if (dots.empty())
                g_siphonDots.erase(key);
            else
                g_siphonDots[key] = dots;
        }
        if (healTotal)
            Rec(p, "warlock tank siphon dot heal=" + std::to_string(healTotal));
    }

    // Unending Resolve: shorter cooldown while in the stance.
    class ArpgWarlockResolveScript : public PlayerScript
    {
    public:
        ArpgWarlockResolveScript() : PlayerScript("arpg_warlock_resolve") { }

        void OnUpdate(Player* p, uint32 /*diff*/) override
        {
            SiphonDotTick(p);
        }

        void OnSpellCast(Player* p, Spell* spell, bool /*skipCheck*/) override
        {
            if (!p || !spell || !p->HasAura(DarkApotheosis))
                return;
            if (spell->GetSpellInfo()->Id == Hellfire)
            {
                HellfireTaunt(p);
                return;
            }
            if (spell->GetSpellInfo()->Id != UnendingResolve)
                return;
            int const secs = M().warlockResolveCdSec;
            if (secs <= 0)
                return;
            uint32 const category = spell->GetSpellInfo()->GetCategory();
            p->Schedule(Milliseconds(500), [secs, category](Unit* u)
            {
                Player* pl = u ? u->ToPlayer() : nullptr;
                if (!pl)
                    return;
                SpellHistory* h = pl->GetSpellHistory();
                h->RemoveCooldown(UnendingResolve, true);
                h->AddCooldown(UnendingResolve, 0, int64(secs) * IN_MILLISECONDS, category, int64(secs) * IN_MILLISECONDS);
                h->SendCooldown(UnendingResolve, secs * IN_MILLISECONDS);
                Rec(pl, "warlock tank resolve_cooldown=" + std::to_string(secs) + " delay=" +
                    std::to_string(h->GetCooldownDelay(UnendingResolve, 0)));
            });
        }
    };
}

namespace
{
    // m20c: Demonic Slash's charge refill and Molten Core's Soul Fire cast-time cut, set from arpg.conf on startup and
    // .arpg reload (the stock values are kept, so 0 in the config puts them back). The client patch carries the same refill
    // (build-client-patch.py SpellCategory row) so its charge display agrees.
    uint32 g_stockSlashRegen = 0;
    std::map<SpellInfo const*, int32> g_stockMoltenCore;   // effect 0 (cast time %) per loaded SpellInfo

    std::string ApplyWarlockSpellData()
    {
        Arpg::M9Settings const m = M();
        std::string out;
        if (SpellCategoryEntry const* cat = sSpellCategoryStore.LookupEntry(SlashChargeCategory))
        {
            if (!g_stockSlashRegen)
                g_stockSlashRegen = cat->ChargeRegenTime;
            const_cast<SpellCategoryEntry*>(cat)->ChargeRegenTime =
                m.warlockSlashRechargeMs ? m.warlockSlashRechargeMs : g_stockSlashRegen;
            out += "slash_recharge_ms=" + std::to_string(cat->ChargeRegenTime);
        }
        int n = 0;
        for (uint32 id : { MoltenCore, MoltenCoreXerrath })
            for (uint32 d = 0; d < MAX_DIFFICULTY; ++d)
                if (SpellInfo const* info = sSpellMgr->GetSpellInfo(id, Difficulty(d)))
                {
                    auto it = g_stockMoltenCore.find(info);
                    if (it == g_stockMoltenCore.end())
                        it = g_stockMoltenCore.emplace(info, info->Effects[EFFECT_0].BasePoints).first;
                    const_cast<SpellInfo*>(info)->Effects[EFFECT_0].BasePoints =
                        m.warlockMoltenCoreCastPct ? -m.warlockMoltenCoreCastPct : it->second;
                    ++n;
                }
        out += " molten_core_cast_pct=" + std::to_string(m.warlockMoltenCoreCastPct ? m.warlockMoltenCoreCastPct : 50) +
            " (" + std::to_string(n) + " spells)";
        return out;
    }

    // An instant Soul Fire (Molten Core at 100%) crits like any spell instead of always (owner 2026-12-15: "to balance"). Off by
    // default since 2026-12-29 (owner: the spell lost its spice): Arpg.Warlock.MoltenCoreNormalCrit.
    void SpellCritRollHook(Unit* caster, Unit* target, SpellInfo const* spell, int32 castTimeMs, bool& crit)
    {
        if (!spell || (spell->Id != SoulFire && spell->Id != SoulFireMeta) || castTimeMs > 0 || !caster || !target)
            return;
        Player* p = caster->ToPlayer();
        Arpg::M9Settings const m = M();
        if (!p || m.warlockMoltenCoreCastPct < 100)
            return;
        if (!m.warlockMoltenCoreNormalCrit)     // owner 2026-12-29: always crits again (the core's rule)
        {
            Rec(p, crit ? "warlock tank soulfire instant stock crit=1" : "warlock tank soulfire instant stock crit=0");
            return;
        }
        float chance = p->GetFloatValue(PLAYER_FIELD_SPELL_CRIT_PERCENTAGE + GetFirstSchoolInMask(spell->GetSchoolMask()));
        chance += target->GetTotalAuraModifierByMiscMask(SPELL_AURA_MOD_ATTACKER_SPELL_CRIT_CHANCE, spell->SchoolMask);
        chance += target->GetTotalAuraModifier(SPELL_AURA_MOD_ATTACKER_SPELL_AND_WEAPON_CRIT_CHANCE);
        chance = std::clamp(chance, 0.0f, 100.0f);
        crit = roll_chance_f(chance);
        char b[96];
        std::snprintf(b, sizeof(b), "warlock tank soulfire instant crit_chance=%.1f crit=%d", chance, crit ? 1 : 0);
        Rec(p, b);
    }
}

namespace Arpg::Character
{
    std::string WarlockInfo(Player* p)
    {
        int32 cast = -1;
        if (SpellInfo const* sf = sSpellMgr->GetSpellInfo(SoulFire))
        {
            cast = sf->CalcCastTime(p->GetLevel());
            p->ApplySpellMod(SoulFire, SPELLMOD_CASTING_TIME, cast);
        }
        SpellCategoryEntry const* cat = sSpellCategoryStore.LookupEntry(SlashChargeCategory);
        return "slash_charges=" + std::to_string(cat ? cat->MaxCharges : 0) + " slash_recharge_ms=" +
            std::to_string(cat ? cat->ChargeRegenTime : 0) + " soulfire_cast_ms=" + std::to_string(cast) +
            " molten_core=" + (p->HasAura(MoltenCore) || p->HasAura(MoltenCoreXerrath) ? "1" : "0");
    }

    bool SummonTestImp(Player* p, std::string& out)
    {
        std::list<Unit*> units;
        p->GetAttackableUnitListInRange(units, 30.0f);
        for (Unit* u : units)
            if (u->IsAlive() && u != p && p->IsValidAttackTarget(u) && !u->IsCharmedOwnedByPlayerOrPlayer())
            {
                p->CastSpell(u, WildImpSummon, TRIGGERED_FULL_MASK);
                out = "target=" + std::to_string(u->GetEntry());
                return true;
            }
        out = "no enemy within 30 yd";
        return false;
    }

    std::string ImpThreatLine(Player* p)
    {
        std::list<Unit*> units;
        p->GetAttackableUnitListInRange(units, 40.0f);
        Unit* mob = nullptr;
        for (Unit* u : units)
            if (u->IsAlive() && u->GetTypeId() == TYPEID_UNIT && u->CanHaveThreatList() && u->GetThreatManager().GetThreatListSize())
                if (!mob || p->GetDistance(u) < p->GetDistance(mob))
                    mob = u;
        if (!mob)
            return "no enemy with a threat list within 40 yd";
        float imps = 0.0f;
        uint32 n = 0;
        for (ThreatReference const* ref : mob->GetThreatManager().GetUnsortedThreatList())
            if (Unit* v = ref->GetVictim())
                if (v->GetEntry() == WildImp && v->GetOwnerGUID() == p->GetGUID())
                {
                    imps += ref->GetThreat();
                    ++n;
                }
        float const own = mob->GetThreatManager().GetThreat(p);
        char b[200];
        // owner_ahead: the warlock is past the 130% a ranged unit needs to pull the mob, so the imps never take it.
        std::snprintf(b, sizeof(b), "mob=%u owner_threat=%.0f imps=%u imp_threat=%.0f owner_ahead=%d", mob->GetEntry(), own, n, imps,
            own > imps * 1.3f ? 1 : 0);
        return b;
    }

    bool CastTestSoulFire(Player* p, std::string& out)
    {
        std::list<Unit*> units;
        p->GetAttackableUnitListInRange(units, 30.0f);
        // The nearest one that can be hit (2026-12-18: the first of an unordered list could be out of sight or evading, so
        // the spell never rolled a crit and 79 found no "soulfire instant" event in full runs).
        Unit* best = nullptr;
        for (Unit* u : units)
            if (u->IsAlive() && u != p && p->IsValidAttackTarget(u) && !u->IsCharmedOwnedByPlayerOrPlayer() &&
                !(u->ToCreature() && u->ToCreature()->IsInEvadeMode()) && p->IsWithinLOSInMap(u) &&
                (!best || p->GetExactDist(u) < p->GetExactDist(best)))
                best = u;
        if (!best)
        {
            out = "no enemy within 30 yd";
            return false;
        }
        // Never misses here (2026-12-24: a miss rolls no crit - 13 of 162 casts - and failed 79 in full runs now and then).
        p->m_modSpellHitChance += 100.0f;
        p->CastSpell(best, SoulFire, TRIGGERED_FULL_MASK);   // triggered = no cast time, like a Molten Core one
        p->m_modSpellHitChance -= 100.0f;
        out = "target=" + std::to_string(best->GetEntry());
        return true;
    }

    void InstallWarlockTank()
    {
        ArpgHooks::SpellCritRoll = &SpellCritRollHook;
        new ArpgWarlockTankScript();
        new ArpgWarlockResolveScript();
        ArpgHooks::HitTaken = &HitTakenHook;
        RegisterSpellScript(spell_arpg_warlock_bulwark);
        RegisterSpellScript(spell_arpg_warlock_siphon);
    }
}

namespace Arpg::Character
{
    bool DoSiphon(Player* p, bool free, std::string& out)
    {
        Arpg::M9Settings const m = M();
        SiphonTuning const t = Siphon();
        SpellInfo const* info = sSpellMgr->GetSpellInfo(DemonicSiphon);
        if (!p || !info || !p->IsAlive())
        {
            out = "no siphon spell";
            return false;
        }
        if (!free)
        {
            p->ModifyPower(POWER_DEMONIC_FURY, -t.fury);
            if (t.cdMs)
            {
                p->GetSpellHistory()->AddCooldown(DemonicSiphon, 0, t.cdMs, 0, 0);
                p->GetSpellHistory()->SendCooldown(DemonicSiphon, t.cdMs);
            }
        }
        // Cast animation on the warlock (owner 2026-12-10: "the character currently does nothing"): the spell borrows Drain
        // Life's look, a channel, so the instant cast plays no animation of its own.
        if (m.siphonEmote && sEmotesStore.LookupEntry(m.siphonEmote))
            p->HandleEmoteCommand(m.siphonEmote);
        // Ground circle around the warlock for a moment.
        if (m.siphonArt)
            if (SpellInfo const* art = sSpellMgr->GetSpellInfo(m.siphonArt))
            {
                AreaTrigger* at = new AreaTrigger;
                at->SetArpgOverrides(t.range / m.siphonArtRadius, int32(m.siphonArtMs));
                if (!at->CreateAreaTrigger(p->GetMap()->GenerateLowGuid<HighGuid::AreaTrigger>(), 0, p, art, p->GetPosition()))
                    delete at;
            }
        // Harvest Life talent: more Siphon damage and healing (owner 2026-12-06: +25% each, arpg_warlock_siphon).
        bool const harvest = p->HasAura(HarvestLife);
        float const dmgMult = harvest ? 1.0f + t.harvestDamagePct / 100.0f : 1.0f;
        float healPct = t.healPct * (harvest ? 1.0f + t.harvestHealPct / 100.0f : 1.0f);
        // Glyph of Drain Life (owner 2026-12-17: "make it apply at 50% efficiency"): +amount x DrainGlyphPct % healing.
        if (AuraEffect const* glyph = p->GetAuraEffect(GlyphOfDrainLife, EFFECT_0))
            healPct *= 1.0f + float(glyph->GetAmount()) * float(m.siphonDrainGlyphPct) / 10000.0f;
        std::list<Unit*> units;
        p->GetAttackableUnitListInRange(units, t.range);
        int32 const perTarget = int32(float(t.basePerLevel * int32(p->GetLevel()) +
            p->SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_SHADOW) * t.spPct / 100) * dmgMult);
        units.remove_if([p](Unit* u) { return !u->IsAlive() || u == p || !p->IsValidAttackTarget(u) ||
                                                  u->IsCharmedOwnedByPlayerOrPlayer(); });
        // m20c (owner 2026-12-15): one enemy alone takes single_target_mult x the damage; the heal stays what x1 would give.
        float const stMult = Arpg::Core::SiphonTargetMult(int(units.size()), t.singleMult);
        float const stHealPct = healPct / stMult;
        uint32 total = 0;
        int n = 0, crits = 0;
        for (Unit* u : units)
        {
            // Like any spell (owner 2026-12-06): the warlock's damage-done bonuses, then a crit roll, then the target's side.
            int32 hit = std::max(1, int32(float(perTarget) * stMult));
            if (t.doneBonuses)
                hit = std::max(1, p->SpellDamageBonusDone(u, info, 0, hit, SPELL_DIRECT_DAMAGE));
            bool const crit = t.canCrit && p->isSpellCrit(u, info, SPELL_SCHOOL_MASK_SHADOW);
            if (crit)
                ++crits;
            // Owner 2026-12-06: upfront_pct % now (this hit, can crit), the rest as stacking damage over time (snapshot).
            uint32 upfront = 0, perTick = 0;
            int const ticks = t.dotTickMs ? int(t.dotMs / t.dotTickMs) : 0;
            Arpg::Core::SplitSiphon(uint32(hit), t.upfrontPct, ticks, upfront, perTick);
            if (perTick && ticks > 0 && t.dotMaxStacks > 0)
            {
                Arpg::Core::SiphonStack st;
                st.perTick = perTick;
                st.ticksLeft = ticks;
                st.nextAtMs = getMSTime() + t.dotTickMs;
                st.healPct = stHealPct;
                size_t stacks;
                {
                    std::lock_guard<std::mutex> l(g_lock);
                    st.order = ++g_siphonOrder;
                    auto& v = g_siphonDots[p->GetGUID().GetRawValue()][u->GetGUID().GetRawValue()];
                    Arpg::Core::AddSiphonStack(v, st, size_t(t.dotMaxStacks));
                    stacks = v.size();
                }
                if (sSpellMgr->GetSpellInfo(SiphonDot))
                {
                    Aura* a = u->GetAura(SiphonDot, p->GetGUID());
                    if (!a)
                        a = p->AddAura(SiphonDot, u);
                    if (a)
                    {
                        a->SetMaxDuration(int32(t.dotMs));
                        a->SetDuration(int32(t.dotMs));
                        a->SetStackAmount(uint8(stacks));
                    }
                }
            }
            SpellNonMeleeDamage dmg(p, u, DemonicSiphon, SPELL_SCHOOL_MASK_SHADOW);
            p->CalculateSpellDamageTaken(&dmg, int32(std::max<uint32>(1, upfront)), info, BASE_ATTACK, crit);
            p->DealDamageMods(dmg.target, dmg.damage, &dmg.absorb);
            p->SendSpellNonMeleeDamageLog(&dmg);
            total += dmg.damage + dmg.absorb;
            p->DealSpellDamage(&dmg, true);
            ++n;
        // A ray from the enemy to the warlock: an invisible helper on the enemy throws it (not triggered, so it shows).
            if (m.siphonRay && sSpellMgr->GetSpellInfo(m.siphonRay))
                if (TempSummon* h = p->SummonCreature(WORLD_TRIGGER, u->GetPositionX(), u->GetPositionY(), u->GetPositionZ() + 1.0f,
                        0.0f, TEMPSUMMON_TIMED_DESPAWN, Milliseconds(2000)))
                {
                    h->SetFaction(35);
                    h->CastSpell(p, m.siphonRay, TRIGGERED_NONE);
                }
        }
        uint32 const heal = uint32(double(total) * stHealPct / 100.0);
        if (heal)
            p->HealBySpell(p, info, heal);
        out = "targets=" + std::to_string(n) + " damage=" + std::to_string(total) + " heal=" + std::to_string(heal) +
            " per_target=" + std::to_string(perTarget) + " crits=" + std::to_string(crits) + " harvest=" + (harvest ? "1" : "0") +
            " emote=" + std::to_string(m.siphonEmote) + " single_mult=" + std::to_string(int(std::lround(stMult * 100.0f)));
        Rec(p, "warlock tank siphon " + out);
        return true;
    }
}

namespace Arpg::Character
{
    std::string SiphonDataLine()
    {
        SiphonTuning const t = Siphon();
        auto f = [](float v) { char b[32]; std::snprintf(b, sizeof(b), "%g", v); return std::string(b); };
        return "ARPGW|siphon|" + std::to_string(t.basePerLevel) + "|" + std::to_string(t.spPct) + "|" + std::to_string(t.upfrontPct) +
            "|" + std::to_string(t.dotMs) + "|" + std::to_string(t.dotMaxStacks) + "|" + f(t.healPct) + "|" + f(t.harvestDamagePct) +
            "|" + f(t.harvestHealPct) + "|" + std::to_string(t.fury) + "|" + f(t.range) + "|" + f(t.singleMult);
    }

    std::string LoadWarlockData()
    {
        std::map<std::string, float> rows;
        if (QueryResult r = WorldDatabase.Query("SELECT name, value FROM arpg_warlock_siphon"))
            do
            {
                Field* f = r->Fetch();
                rows[f[0].GetString()] = f[1].GetFloat();
            } while (r->NextRow());
        size_t const n = rows.size();
        {
            std::lock_guard<std::mutex> l(g_lock);
            g_siphonDb.swap(rows);
        }
        return std::to_string(n) + " siphon values, " + ApplyWarlockSpellData();
    }
}
