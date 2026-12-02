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

namespace Arpg::Character
{
    namespace
    {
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
                if (!sArpgConfig.Get().abilityStartsAttack)
                    return;
                Unit* target = ObjectAccessor::GetUnit(*player, spell->m_targets.GetUnitTargetGUID());
                if (!target || target == player || !target->IsAlive())
                    return;
                if (player->GetVictim() == target && player->HasUnitState(UNIT_STATE_MELEE_ATTACKING))
                    return;   // already swinging at it (the normal case: the client started it)
                if (!player->IsValidAttackTarget(target))
                    return;
                if (player->Attack(target, true))
                {
                    Arpg::TestEvents::Record(player->GetGUID().GetCounter(), "ability starts attack spell=" +
                        std::to_string(info->Id) + " target=" + std::to_string(target->GetEntry()));
                    TC_LOG_INFO("server.worldserver", "[ARPG] swing %s ability-attack spell=%u target=%s(%u) dist=%.1f",
                        player->GetName().c_str(), info->Id, target->GetName().c_str(), target->GetEntry(),
                        player->GetDistance(target));
                    // The client did not start this swing itself: the moment to look back at (flight recorder, 1 per 10 min).
                    Arpg::Character::FlightDump(player, "ability-attack spell=" + std::to_string(info->Id), true);
                }
            }
        };
    }

    void InstallAbilityAttack()
    {
        new AbilityAttackPlayerScript();
    }
}
