#include "Character/Enhancement.h"

#include "ArpgConfig.h"
#include "Character/DeathKnight.h"
#include "Core/AffixEffects.h"
#include "Core/WeaponScaling.h"
#include "Loot/AffixEffects.h"

#include "Item.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "SpellAuraEffects.h"
#include "SpellInfo.h"

#include <algorithm>
#include <cstdio>
#include <mutex>
#include <unordered_map>

namespace
{
    uint32 const MentalQuickness = 30814;
    uint32 const CheckEveryMs = 1000;

    std::mutex g_lock;
    std::unordered_map<uint32, uint32> g_wait;   // player guid -> ms until the next check (only with the passive)

    // Settings snapshot per thread, refreshed each second (the config copy is heavy).
    struct Cfg { bool on = true; uint32 strengthPct = 100, floorPct = 100, capPct = 200; uint32 stamp = 0; bool init = false; };
    Cfg const& C()
    {
        thread_local Cfg c;
        uint32 const now = getMSTime();
        if (!c.init || getMSTimeDiff(c.stamp, now) > 1000)
        {
            auto const s = sArpgConfig.Get();
            c.on = s.m9.shamanWeaponScaling;
            c.strengthPct = s.m9.shamanWeaponStrengthPct;
            c.floorPct = s.m9.shamanWeaponFloorPct;
            c.capPct = s.m9.shamanWeaponCapPct;
            c.stamp = now;
            c.init = true;
        }
        return c;
    }

    struct Parts { double mainDps = 0, offDps = -1, refDps = 0, ap = 0, weaponPct = 1.0, base = 1.0, factor = 1.0; int stock = 0, pct = 0; };

    Parts Compute(Player* p, SpellInfo const* passive)
    {
        Parts r;
        bool twoHand = false;
        if (Item* mh = p->GetWeaponForAttack(BASE_ATTACK, true))
        {
            r.mainDps = mh->GetTemplate()->DPS;
            twoHand = mh->GetTemplate()->InventoryType == INVTYPE_2HWEAPON;
        }
        if (Item* oh = p->GetWeaponForAttack(OFF_ATTACK, true))
            r.offDps = oh->GetTemplate()->DPS;
        r.ap = p->GetTotalAttackPowerValue(BASE_ATTACK);
        r.refDps = Arpg::Character::WeaponReferenceDps(p->GetLevel(), twoHand);
        r.weaponPct = 1.0 + double(Arpg::Loot::EffectTotal(p, Arpg::Core::Effect::WeaponDmgPct)) / 10000.0;
        double const dps = Arpg::Core::DualWieldDps(r.mainDps, r.offDps);
        r.base = Arpg::Core::WeaponFactor(dps, twoHand, r.ap, r.refDps, 1.0, 0, 1000);
        r.stock = passive ? int(passive->Effects[EFFECT_0].CalcValue(p)) : 0;
        Cfg const& c = C();
        r.factor = std::max(r.base, c.floorPct / 100.0) * r.weaponPct;
        r.pct = c.on ? Arpg::Core::WeaponSpellPowerPct(r.stock, r.base, r.weaponPct, c.strengthPct, c.floorPct, c.capPct) : r.stock;
        return r;
    }

    class ArpgEnhancementPlayerScript : public PlayerScript
    {
    public:
        ArpgEnhancementPlayerScript() : PlayerScript("arpg_enhancement") { }

        void OnUpdate(Player* p, uint32 diff) override
        {
            AuraEffect* eff = p->IsInWorld() ? p->GetAuraEffect(MentalQuickness, EFFECT_0) : nullptr;
            if (!eff)
                return;
            {
                std::lock_guard<std::mutex> l(g_lock);
                uint32& wait = g_wait[p->GetGUID().GetCounter()];
                if (wait > diff)
                {
                    wait -= diff;
                    return;
                }
                wait = CheckEveryMs;
            }
            int const pct = Compute(p, eff->GetSpellInfo()).pct;
            if (pct != eff->GetAmount())
                eff->ChangeAmount(float(pct));
        }

        void OnLogout(Player* p) override
        {
            std::lock_guard<std::mutex> l(g_lock);
            g_wait.erase(p->GetGUID().GetCounter());
        }
    };
}

namespace Arpg::Character
{
    void InstallEnhancement()
    {
        new ArpgEnhancementPlayerScript();
    }

    std::string DescribeEnhancementWeapon(Player* player)
    {
        AuraEffect* eff = player->GetAuraEffect(MentalQuickness, EFFECT_0);
        Parts const r = Compute(player, eff ? eff->GetSpellInfo() : nullptr);
        char buf[320];
        std::snprintf(buf, sizeof(buf), "shamanweapon on=%u passive=%u level=%u main=%.1f off=%.1f ap=%.0f ref=%.1f base=%.3f "
            "weaponpct=%.2f factor=%.3f stock=%d want=%d now=%d sp=%d sheet=%d", C().on ? 1u : 0u, eff ? 1u : 0u, uint32(player->GetLevel()),
            r.mainDps, r.offDps < 0 ? 0.0 : r.offDps, r.ap, r.refDps, r.base, r.weaponPct, r.factor, r.stock, r.pct,
            eff ? eff->GetAmount() : 0, player->SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_NATURE),
            int(player->GetFloatValue(PLAYER_FIELD_OVERRIDE_SPELL_POWER_BY_AP_PERCENT)));
        return buf;
    }
}
