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
        struct Pending { ObjectGuid target; uint32 spell = 0; uint32 at = 0; };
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
                if (info->DmgClass != SPELL_DAMAGE_CLASS_MELEE || info->IsPositive() || info->IsPassive())
                    return;
                // Only the player's own strikes in melee reach: triggered spells (Frost Fever / Blood Plague from Icy Touch /
                // Plague Strike, procs) are flagged melee too and fired from 15-25 yd (owner session 2026-12-02 23:15).
                if (spell->IsTriggered() || !sArpgConfig.Get().abilityStartsAttack)
                    return;
                Unit* target = ObjectAccessor::GetUnit(*player, spell->m_targets.GetUnitTargetGUID());
                if (!target || target == player || !target->IsAlive() || !player->IsWithinMeleeRange(target))
                    return;
                std::lock_guard<std::mutex> l(g_lock);
                g_pending[player->GetGUID().GetCounter()] = { target->GetGUID(), info->Id, getMSTime() };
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
                if (!player->IsWithinMeleeRange(target) || !player->IsValidAttackTarget(target))
                    return;
                if (player->Attack(target, true))
                {
                    Arpg::TestEvents::Record(player->GetGUID().GetCounter(), "ability starts attack spell=" +
                        std::to_string(pend.spell) + " target=" + std::to_string(target->GetEntry()));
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
