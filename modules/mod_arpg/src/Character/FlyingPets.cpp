#include "Character/FlyingPets.h"

#include "ArpgConfig.h"
#include "Test/TestEvents.h"

#include "Creature.h"
#include "CreatureAI.h"
#include "DBCStores.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "SpellAuraEffects.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "TemporarySummon.h"

#include <mutex>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

namespace
{
    uint32 const WildImp = 55659;
    uint32 const WildImpSummon = 104317;
    uint32 const ImpDataCastsLeft = 1;   // npc_wild_imp GetData / SetData: Fel Firebolts left before it leaves

    struct HiddenImp
    {
        uint32 castsLeft = 0;
        uint32 msLeft = 0;   // 0 = its summon has no plain timer
    };

    // The summon lands a moment after the cast: imps that appear until `msLeft` runs out get the saved casts one by one.
    struct Returning
    {
        std::set<ObjectGuid> known;     // imps that were out before the casts
        std::vector<HiddenImp> open;
        uint32 msLeft = 3000;
        uint32 n = 0;
        uint32 casts = 0;
    };

    std::mutex g_lock;
    std::unordered_map<uint32, std::vector<HiddenImp>> g_hidden;   // player guid -> imps put away
    std::unordered_map<uint32, Returning> g_returning;             // player guid -> imps on their way back

    std::vector<TempSummon*> Imps(Player* p)
    {
        std::vector<TempSummon*> out;
        for (Unit* u : p->m_Controlled)
            if (u && u->GetEntry() == WildImp && u->GetTypeId() == TYPEID_UNIT && u->IsAlive() && u->IsInWorld())
                if (TempSummon* t = u->ToCreature()->ToTempSummon())
                    out.push_back(t);
        return out;
    }

    void Hide(Player* p)
    {
        std::vector<HiddenImp> put;
        for (TempSummon* imp : Imps(p))
        {
            uint32 const casts = imp->AI() ? imp->AI()->GetData(ImpDataCastsLeft) : 0;
            if (casts)   // 0 = already leaving
                put.push_back({ casts, imp->GetSummonType() == TEMPSUMMON_TIMED_DESPAWN ? imp->GetTimer() : 0 });
            imp->DespawnOrUnsummon();
        }
        if (put.empty())
            return;
        uint32 casts = 0;
        for (HiddenImp const& h : put)
            casts += h.castsLeft;
        Arpg::TestEvents::Record(p->GetGUID().GetCounter(), "imps away n=" + std::to_string(put.size()) + " casts=" + std::to_string(casts));
        std::lock_guard<std::mutex> l(g_lock);
        std::vector<HiddenImp>& all = g_hidden[p->GetGUID().GetCounter()];
        all.insert(all.end(), put.begin(), put.end());
    }

    void Return(Player* p, std::vector<HiddenImp> const& imps)
    {
        Returning back;
        for (TempSummon* t : Imps(p))
            back.known.insert(t->GetGUID());
        back.open = imps;
        {
            std::lock_guard<std::mutex> l(g_lock);
            g_returning[p->GetGUID().GetCounter()] = std::move(back);
        }
        for (size_t i = 0; i < imps.size(); ++i)
            p->CastSpell(p, WildImpSummon, true);
    }

    // Gives the imps that have arrived their saved casts; done when all are back, the time is up or the player flies again.
    void Settle(Player* p, uint32 diff, bool stop)
    {
        uint32 const guid = p->GetGUID().GetCounter();
        std::lock_guard<std::mutex> l(g_lock);
        auto it = g_returning.find(guid);
        if (it == g_returning.end())
            return;
        Returning& r = it->second;
        for (TempSummon* t : Imps(p))
        {
            if (r.open.empty())
                break;
            if (!t->AI() || !r.known.insert(t->GetGUID()).second)
                continue;
            HiddenImp const h = r.open.back();
            r.open.pop_back();
            t->AI()->SetData(ImpDataCastsLeft, h.castsLeft);
            if (h.msLeft)
                t->DespawnOrUnsummon(h.msLeft);
            ++r.n;
            r.casts += t->AI()->GetData(ImpDataCastsLeft);
        }
        r.msLeft = r.msLeft > diff ? r.msLeft - diff : 0;
        if (!r.open.empty() && r.msLeft && !stop)
            return;
        Arpg::TestEvents::Record(guid, "imps back n=" + std::to_string(r.n) + " casts=" + std::to_string(r.casts));
        g_returning.erase(it);
    }

    class ArpgFlyingPetsPlayerScript : public PlayerScript
    {
    public:
        ArpgFlyingPetsPlayerScript() : PlayerScript("arpg_flying_pets") { }

        void OnUpdate(Player* p, uint32 diff) override
        {
            if (p->GetClass() != CLASS_WARLOCK && !Arpg::TestEvents::Enabled())
                return;
            if (!p->IsInWorld())
                return;
            bool const away = sArpgConfig.Get().m9.warlockImpsHideFlying && Arpg::Character::IsFlyingAway(p);
            Settle(p, diff, away || !p->IsAlive());
            if (away)
            {
                Hide(p);
                return;
            }
            std::vector<HiddenImp> back;
            {
                std::lock_guard<std::mutex> l(g_lock);
                auto it = g_hidden.find(p->GetGUID().GetCounter());
                if (it == g_hidden.end())
                    return;
                back = std::move(it->second);
                g_hidden.erase(it);
            }
            if (p->IsAlive())   // fell to its death: the imps are gone, as after any death
                Return(p, back);
        }

        void OnLogout(Player* p) override
        {
            std::lock_guard<std::mutex> l(g_lock);
            g_hidden.erase(p->GetGUID().GetCounter());
            g_returning.erase(p->GetGUID().GetCounter());
        }
    };
}

namespace Arpg::Character
{
    bool IsFlyingAway(Player const* p)
    {
        if (p->IsInFlight())
            return true;
        ShapeshiftForm const form = p->GetShapeshiftForm();
        if (form == FORM_FLIGHT || form == FORM_FLIGHT_EPIC)
            return true;
        if (!p->IsMounted() || !p->HasAuraType(SPELL_AURA_MOUNTED))
            return false;
        MountCapabilityEntry const* cap = sMountCapabilityStore.LookupEntry(p->GetAuraEffectsByType(SPELL_AURA_MOUNTED).front()->GetAmount());
        SpellInfo const* speed = cap ? sSpellMgr->GetSpellInfo(cap->SpeedModSpell) : nullptr;
        return speed && speed->HasAura(SPELL_AURA_MOD_INCREASE_MOUNTED_FLIGHT_SPEED);
    }

    void InstallFlyingPets()
    {
        new ArpgFlyingPetsPlayerScript();
    }
}