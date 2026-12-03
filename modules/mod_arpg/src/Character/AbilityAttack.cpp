#include "Character/AbilityAttack.h"
#include "Character/SwingLog.h"

#include "ArpgConfig.h"
#include "Scaling/WorldScaling.h"
#include "Test/TestEvents.h"

#include "Player.h"
#include "Log.h"
#include "ObjectAccessor.h"
#include "ScriptMgr.h"
#include "Spell.h"
#include "SpellInfo.h"
#include "Timer.h"

#include <atomic>
#include <mutex>
#include <unordered_map>

namespace Arpg::Character
{
    namespace
    {
        // The client sends its own attack request a moment AFTER the strike (owner session 23:13-23:14: every server-started
        // swing was followed by the client's CMSG_ATTACKSWING). So the strike is only noted; if the player still is not
        // swinging at that target GraceMs later, the client did not start it: then the server does (and dumps the recorder).
        uint32 const GraceMs = 600;
        struct Pending { ObjectGuid target; uint32 spell = 0; uint32 at = 0; bool melee = true; };

        // Owner 2026-12-03: spells with a damage component start the swing too (Arpg.Combat.SpellStartsAttack), except
        // crowd control that damage breaks (Sap, Polymorph, Sleep, Fear...): the player keeps full control of those.
        uint32 const BreakableMechanics = (1u << MECHANIC_CHARM) | (1u << MECHANIC_DISORIENTED) | (1u << MECHANIC_FEAR) |
            (1u << MECHANIC_SLEEP) | (1u << MECHANIC_KNOCKOUT) | (1u << MECHANIC_POLYMORPH) | (1u << MECHANIC_BANISH) |
            (1u << MECHANIC_SHACKLE) | (1u << MECHANIC_HORROR) | (1u << MECHANIC_SAPPED);

        bool DealsDamage(SpellInfo const* info)
        {
            for (uint8 i = 0; i < MAX_SPELL_EFFECTS; ++i)
            {
                SpellEffectInfo const& e = info->Effects[i];
                switch (e.Effect)
                {
                    case SPELL_EFFECT_SCHOOL_DAMAGE: case SPELL_EFFECT_WEAPON_DAMAGE: case SPELL_EFFECT_WEAPON_DAMAGE_NOSCHOOL:
                    case SPELL_EFFECT_NORMALIZED_WEAPON_DMG: case SPELL_EFFECT_WEAPON_PERCENT_DAMAGE: case SPELL_EFFECT_HEALTH_LEECH:
                        return true;
                    case SPELL_EFFECT_APPLY_AURA:
                        if (e.ApplyAuraName == SPELL_AURA_PERIODIC_DAMAGE || e.ApplyAuraName == SPELL_AURA_PERIODIC_LEECH ||
                            e.ApplyAuraName == SPELL_AURA_PERIODIC_DAMAGE_PERCENT)
                            return true;
                        break;
                    default:
                        break;
                }
            }
            return false;
        }

        bool BreakableControl(SpellInfo const* info)
        {
            if (info->HasAuraInterruptFlag(AURA_INTERRUPT_FLAG_TAKE_DAMAGE))
                return true;
            if (info->Mechanic < 32 && (BreakableMechanics & (1u << info->Mechanic)))
                return true;
            for (uint8 i = 0; i < MAX_SPELL_EFFECTS; ++i)
            {
                SpellEffectInfo const& e = info->Effects[i];
                if (e.Effect && e.Mechanic < 32 && (BreakableMechanics & (1u << e.Mechanic)))
                    return true;
                if (e.Effect == SPELL_EFFECT_APPLY_AURA && (e.ApplyAuraName == SPELL_AURA_MOD_CONFUSE ||
                    e.ApplyAuraName == SPELL_AURA_MOD_FEAR || e.ApplyAuraName == SPELL_AURA_MOD_CHARM))
                    return true;
            }
            return false;
        }
        std::mutex g_lock;
        std::unordered_map<uint64, Pending> g_pending;   // player guid -> last strike
        std::atomic<uint32> g_pendingCount{ 0 };          // lock-free early exit in OnUpdate (runs for every bot too)

        class AbilityAttackPlayerScript : public PlayerScript
        {
        public:
            AbilityAttackPlayerScript() : PlayerScript("arpg_ability_attack") { }

            void OnSpellCast(Player* player, Spell* spell, bool /*skipCheck*/) override
            {
                if (!player || !spell || !spell->GetSpellInfo() || !Arpg::Scaling::IsRealPlayer(player))
                    return;
                SpellInfo const* info = spell->GetSpellInfo();
                if (info->IsPositive() || info->IsPassive())
                    return;
                // Only spells the player casts: triggered ones (Frost Fever / Blood Plague from Icy Touch / Plague Strike,
                // procs) are skipped - the cast that triggered them already counted (owner session 2026-12-02 23:15).
                if (spell->IsTriggered())
                    return;
                bool const melee = info->DmgClass == SPELL_DAMAGE_CLASS_MELEE;
                if (melee ? !sArpgConfig.Get().abilityStartsAttack
                          : (!sArpgConfig.Get().spellStartsAttack || !DealsDamage(info) || BreakableControl(info)))
                    return;
                Unit* target = ObjectAccessor::GetUnit(*player, spell->m_targets.GetUnitTargetGUID());
                if (!target || target == player || !target->IsAlive() || (melee && !player->IsWithinMeleeRange(target)))
                    return;
                std::lock_guard<std::mutex> l(g_lock);
                g_pending[player->GetGUID().GetCounter()] = { target->GetGUID(), info->Id, getMSTime(), melee };
                g_pendingCount = uint32(g_pending.size());
            }

            void OnUpdate(Player* player, uint32 /*diff*/) override
            {
                if (!g_pendingCount.load())
                    return;
                Pending pend;
                {
                    std::lock_guard<std::mutex> l(g_lock);
                    auto it = g_pending.find(player->GetGUID().GetCounter());
                    if (it == g_pending.end() || getMSTimeDiff(it->second.at, getMSTime()) < GraceMs)
                        return;
                    pend = it->second;
                    g_pending.erase(it);
                    g_pendingCount = uint32(g_pending.size());
                }
                Unit* target = ObjectAccessor::GetUnit(*player, pend.target);
                if (!target || !target->IsAlive() || !player->IsInWorld() || !player->IsAlive())
                    return;
                if (player->GetVictim() == target && player->HasUnitState(UNIT_STATE_MELEE_ATTACKING))
                    return;   // the client started it itself: healthy
                // Melee strikes: only in reach (as before). Spells: from any range, like a right-click - the swing starts
                // once the player is in reach. Never on a target held by damage-breakable crowd control.
                if ((pend.melee && !player->IsWithinMeleeRange(target)) || !player->IsValidAttackTarget(target) ||
                    target->HasBreakableByDamageCrowdControlAura())
                    return;
                if (player->Attack(target, true))
                {
                    Arpg::TestEvents::Record(player->GetGUID().GetCounter(), std::string(pend.melee ? "ability" : "spell") + " starts attack spell=" +
                        std::to_string(pend.spell) + " target=" + std::to_string(target->GetEntry()));
                    // Spells: the client never starts the swing on a cast, so this is the normal path - no log, no dump.
                    if (!pend.melee)
                        return;
                    TC_LOG_INFO("server.worldserver", "[ARPG] swing %s ability-attack spell=%u target=%s(%u) dist=%.1f (client did not start it in %u ms)",
                        player->GetName().c_str(), pend.spell, target->GetName().c_str(), target->GetEntry(),
                        player->GetDistance(target), GraceMs);
                    // The client did not start this swing itself: the moment to look back at (flight recorder, 1 per 10 min).
                    Arpg::Character::FlightDump(player, "ability-attack spell=" + std::to_string(pend.spell), true);
                }
            }
        };
    }

    void InstallAbilityAttack()
    {
        new AbilityAttackPlayerScript();
    }
}
