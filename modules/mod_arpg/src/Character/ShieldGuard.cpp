#include "Character/ShieldGuard.h"

#include "ArpgConfig.h"
#include "Core/ShieldGuard.h"
#include "Scaling/WorldScaling.h"

#include "ArpgHooks.h"
#include "Creature.h"
#include "Item.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "Timer.h"

#include <cmath>
#include <cstdio>

namespace
{
    uint32 const DarkApotheosis = 114168;

    bool HasShield(Player const* p)
    {
        Item const* item = p->GetUseableItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND);
        return item && !item->IsBroken() && item->GetTemplate()->Class == ITEM_CLASS_ARMOR &&
            item->GetTemplate()->SubClass == ITEM_SUBCLASS_ARMOR_SHIELD;
    }

    // These run for every swing in the world: the cheap checks come first, the settings (a copy) last.
    Arpg::Core::ShieldGuardParts Guard(Player const* p, Arpg::Settings& s)
    {
        if (!p)
            return {};
        uint32 const spec = uint32(p->GetTalentSpecialization());
        bool const shield = HasShield(p);
        bool const stance = p->HasAura(DarkApotheosis);
        if (!shield && !stance && !Arpg::Core::IsShieldlessTank(spec))
            return {};
        bool const real = Arpg::Scaling::IsRealPlayer(const_cast<Player*>(p));
        s = sArpgConfig.Get();
        if (!real && !s.shieldBots)
            return {};
        return Arpg::Core::ShieldGuardFor(s.shieldEnabled, s.shieldTanks, shield, spec, stance);
    }

    bool IsMonster(Unit const* u)
    {
        return u && u->GetTypeId() == TYPEID_UNIT && !u->GetCharmerOrOwnerPlayerOrPlayerItself();
    }

    bool BlockChanceHook(Player const* p, float& chance)
    {
        Arpg::Settings s;
        if (!Guard(p, s).block)
            return false;
        chance = Arpg::Core::ShieldGuardBlock(s.shieldBlockChance, float(p->GetTotalAuraModifier(SPELL_AURA_MOD_BLOCK_PERCENT)),
            p->GetRatingBonusValue(CR_BLOCK));
        return true;
    }

    void CritTakenHook(Unit const* attacker, Unit const* victim, float& crit)
    {
        if (crit <= 0.0f || !victim || victim->GetTypeId() != TYPEID_PLAYER || !IsMonster(attacker))
            return;
        Arpg::Settings s;
        if (Guard(victim->ToPlayer(), s).protect && s.shieldCritImmune)
            crit = 0.0f;
    }

    void ReduceMagic(Unit* target, Unit* attacker, int32& damage, SpellInfo const* spell)
    {
        // Heal-over-time ticks come through the periodic hook too: only harmful spells of monsters count.
        if (damage <= 0 || !spell || spell->IsPositive() || !target || target->GetTypeId() != TYPEID_PLAYER || !IsMonster(attacker))
            return;
        Arpg::Settings s;
        if (Guard(target->ToPlayer(), s).protect)
            damage = Arpg::Core::ShieldGuardMagic(damage, (spell->GetSchoolMask() & SPELL_SCHOOL_MASK_NORMAL) != 0, s.shieldMagicReductionPct);
    }

    class ArpgShieldGuardUnitScript : public UnitScript
    {
    public:
        ArpgShieldGuardUnitScript() : UnitScript("arpg_shield_guard_unit") { }

        void ModifySpellDamageTaken(Unit* target, Unit* attacker, int32& damage, SpellInfo const* spell) override
        {
            ReduceMagic(target, attacker, damage, spell);
        }

        void ModifyPeriodicDamageAurasTick(Unit* target, Unit* attacker, int32& damage, SpellInfo const* spell) override
        {
            ReduceMagic(target, attacker, damage, spell);
        }
    };

    // The sheet's block chance: the core refreshes it on stat changes only, not when a shield, spec or setting changes.
    class ArpgShieldGuardPlayerScript : public PlayerScript
    {
    public:
        ArpgShieldGuardPlayerScript() : PlayerScript("arpg_shield_guard_player") { }

        void OnUpdate(Player* player, uint32 diff) override
        {
            uint32 const now = getMSTime();
            if (now / 1000 == (now - diff) / 1000 || !player->IsInWorld())
                return;
            float const shown = player->GetFloatValue(PLAYER_FIELD_BLOCK_PERCENTAGE);
            float want = 0.0f;
            bool const guard = BlockChanceHook(player, want);
            // Without the guard only a leftover of ours needs a refresh: a class that cannot block shows 0.
            if (guard ? std::fabs(shown - want) > 0.01f : (shown > 0.0f && Arpg::Scaling::IsRealPlayer(player)))
                player->UpdateBlockPercentage();
        }
    };
}

namespace Arpg::Character
{
    void InstallShieldGuard()
    {
        ArpgHooks::BlockChance = &BlockChanceHook;
        ArpgHooks::CritTaken = &CritTakenHook;
        new ArpgShieldGuardUnitScript();
        new ArpgShieldGuardPlayerScript();
    }

    std::string DescribeShieldGuard(Player* p, Creature* c, int rolls)
    {
        Arpg::Settings s;
        Core::ShieldGuardParts const guard = Guard(p, s);
        char buf[300];
        std::snprintf(buf, sizeof(buf), "guard=%d shield=%d spec=%u ownblock=%d block=%.1f sheet=%.1f casting=%d", guard.protect ? 1 : 0, HasShield(p) ? 1 : 0,
            uint32(p->GetTalentSpecialization()), guard.block ? 1 : 0, p->GetUnitBlockChance(), p->GetFloatValue(PLAYER_FIELD_BLOCK_PERCENTAGE),
            p->IsNonMeleeSpellCasted(false) ? 1 : 0);
        std::string out = buf;
        if (!c)
            return out;
        int crits = 0, blocks = 0;
        for (int i = 0; i < rolls; ++i)
        {
            if (c->RollMeleeOutcomeAgainst(p, BASE_ATTACK) == MELEE_HIT_CRIT)
                ++crits;
            if (roll_chance_f(p->GetBlockChangeAgainst(c, BASE_ATTACK)))
                ++blocks;
        }
        int32 fire = 1000, phys = 1000;
        ReduceMagic(p, c, fire, sSpellMgr->GetSpellInfo(133));     // Fireball
        ReduceMagic(p, c, phys, sSpellMgr->GetSpellInfo(78));      // Heroic Strike
        std::snprintf(buf, sizeof(buf), " attacker=%u crit_taken=%.1f rolls=%d crits=%d blocks=%d fire1000=%d phys1000=%d", c->GetEntry(),
            c->GetUnitCriticalChance(BASE_ATTACK, p), rolls, crits, blocks, fire, phys);
        return out + buf;
    }
}
