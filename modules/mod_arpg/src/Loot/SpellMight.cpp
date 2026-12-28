#include "Loot/SpellMight.h"

#include "Loot/AffixEffects.h"
#include "Loot/AffixRoller.h"

#include "Player.h"
#include "ScriptMgr.h"
#include "SpellInfo.h"
#include "SpellMgr.h"

#include <cstdio>

namespace
{
    int32 MightOf(Player* p)   // hundredths of a percent
    {
        return p ? Arpg::Loot::EffectTotal(p, Arpg::Core::Effect::SpellDmgPct) : 0;
    }

    uint32 Raise(uint32 amount, Player* p)
    {
        return amount + Arpg::Core::PctOf(amount, MightOf(p));
    }

    bool IsWeaponStrike(SpellInfo const* spell)
    {
        for (uint8 i = 0; i < MAX_SPELL_EFFECTS; ++i)
            switch (spell->Effects[i].Effect)
            {
                case SPELL_EFFECT_WEAPON_DAMAGE: case SPELL_EFFECT_WEAPON_DAMAGE_NOSCHOOL:
                case SPELL_EFFECT_WEAPON_PERCENT_DAMAGE: case SPELL_EFFECT_NORMALIZED_WEAPON_DMG:
                    return true;
                default:
                    break;
            }
        return false;
    }

    // The player whose Malefic raises this damage. A pet's physical attacks count only for an Intellect build: demons grow with
    // spell power, a hunter's pet with attack power (Cruel's side).
    Player* MightOwner(Unit* attacker, Unit* target, bool physical, SpellInfo const* spell)
    {
        if (!attacker || !target || attacker == target || Arpg::Loot::InOurDamage())
            return nullptr;
        Player* owner = attacker->GetCharmerOrOwnerPlayerOrPlayerItself();
        if (!owner)
            return nullptr;
        if (attacker == owner)
            return physical || !spell || IsWeaponStrike(spell) ? nullptr : owner;
        return !physical || Arpg::Loot::IsIntellectBuild(owner) ? owner : nullptr;
    }

    void MightSpell(Unit* target, Unit* attacker, int32& damage, SpellInfo const* spell)
    {
        // Heal ticks come through the periodic hook too; they are raised once, in the heal hook.
        if (damage <= 0 || !spell || spell->IsPositive())
            return;
        if (Player* p = MightOwner(attacker, target, (spell->GetSchoolMask() & SPELL_SCHOOL_MASK_NORMAL) != 0, spell))
            damage = int32(Raise(uint32(damage), p));
    }

    void MightMelee(Unit* target, Unit* attacker, uint32& damage)
    {
        if (attacker && attacker->GetTypeId() != TYPEID_PLAYER)
            if (Player* p = MightOwner(attacker, target, (attacker->GetMeleeDamageSchoolMask() & SPELL_SCHOOL_MASK_NORMAL) != 0, nullptr))
                damage = Raise(damage, p);
    }

    void MightHeal(Unit* healer, uint32& heal, SpellInfo const* spell)
    {
        // Class spells only: potions, food and our own leech / heal lines keep their amount.
        if (!heal || !healer || !spell || Arpg::Loot::InOurDamage() || spell->SpellFamilyName == SPELLFAMILY_GENERIC ||
            spell->SpellFamilyName == SPELLFAMILY_POTION)
            return;
        heal = Raise(heal, healer->GetCharmerOrOwnerPlayerOrPlayerItself());
    }

    class ArpgSpellMightScript : public UnitScript
    {
    public:
        ArpgSpellMightScript() : UnitScript("arpg_spell_might") { }

        void ModifyMeleeDamage(Unit* target, Unit* attacker, uint32& damage) override { MightMelee(target, attacker, damage); }
        void ModifySpellDamageTaken(Unit* target, Unit* attacker, int32& damage, SpellInfo const* spell) override
        {
            MightSpell(target, attacker, damage, spell);
        }
        void ModifyPeriodicDamageAurasTick(Unit* target, Unit* attacker, int32& damage, SpellInfo const* spell) override
        {
            MightSpell(target, attacker, damage, spell);
        }
        void ModifyHealReceived(Unit* /*target*/, Unit* healer, uint32& heal, SpellInfo const* spell) override
        {
            MightHeal(healer, heal, spell);
        }
    };
}

namespace Arpg::Loot
{
    void InstallSpellMight()
    {
        new ArpgSpellMightScript();
    }

    void UpdateSpellMightFields(Player* player)
    {
        float const want = 1.0f + float(MightOf(player)) / 10000.0f;
        if (player->GetFloatValue(PLAYER_FIELD_MOD_HEALING_DONE_PERCENT) == want &&
            player->GetFloatValue(PLAYER_FIELD_MOD_DAMAGE_DONE_PERCENT + SPELL_SCHOOL_FIRE) == want)
            return;
        // The core reads neither field for its own numbers; school 0 (physical) belongs to HandleModDamagePercentDone.
        for (uint8 i = SPELL_SCHOOL_HOLY; i < MAX_SPELL_SCHOOL; ++i)
            player->SetFloatValue(PLAYER_FIELD_MOD_DAMAGE_DONE_PERCENT + i, want);
        player->SetFloatValue(PLAYER_FIELD_MOD_HEALING_DONE_PERCENT, want);
    }

    std::string DescribeSpellMight(Player* p, Unit* target)
    {
        Unit* pet = nullptr;
        for (Unit* u : p->m_Controlled)
            if (u && u->IsAlive())
                pet = u;
        auto spell = [&](Unit* from, uint32 id) { int32 d = 1000; MightSpell(target, from, d, sSpellMgr->GetSpellInfo(id)); return d; };
        auto heal = [&](uint32 id) { uint32 h = 1000; MightHeal(p, h, sSpellMgr->GetSpellInfo(id)); return h; };
        uint32 own = 1000, petMelee = 1000;
        MightMelee(target, p, own);
        if (pet)
            MightMelee(target, pet, petMelee);
        char buf[400];
        std::snprintf(buf, sizeof(buf), "malefic pct=%d intbuild=%u weight=%u fire1000=%d dot1000=%d phys1000=%d strike1000=%d melee1000=%u "
            "heal1000=%u potion1000=%u pet=%u petfire1000=%d petmelee1000=%u field=%.2f", MightOf(p), IsIntellectBuild(p) ? 1u : 0u,
            MaleficWeight(p),
            spell(p, 133),       // Fireball
            spell(p, 172),       // Corruption
            spell(p, 78),        // Heroic Strike
            spell(p, 49143),     // Frost Strike: a weapon strike, Cruel's side
            own, heal(2061),     // Flash Heal
            heal(439),           // Healing Potion
            pet ? 1u : 0u, pet ? spell(pet, 3110) : 0, pet ? petMelee : 0,   // Firebolt
            p->GetFloatValue(PLAYER_FIELD_MOD_DAMAGE_DONE_PERCENT + SPELL_SCHOOL_FIRE));
        return buf;
    }
}
