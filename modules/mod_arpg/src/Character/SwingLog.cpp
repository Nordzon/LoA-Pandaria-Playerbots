#include "Character/SwingLog.h"

#include "ArpgConfig.h"
#include "Scaling/WorldScaling.h"

#include "Creature.h"
#include "Item.h"
#include "ObjectAccessor.h"
#include "Log.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "Spell.h"
#include "Timer.h"
#include "WorldPacket.h"
#include "WorldSession.h"

#include <mutex>
#include <unordered_map>

namespace Arpg::Character
{
    namespace
    {
        uint32 const AnswerWindowMs = 3000;   // log the server's attack answers this long after a logged client packet

        // Player GUID (low) -> getMSTime() until which sends are logged. Receives run in the session update, sends can come
        // from any map thread: guarded.
        std::mutex Lock;
        std::unordered_map<uint64, uint32> Window;

        bool Watched(uint32 opcode)
        {
            switch (opcode)
            {
                case CMSG_ATTACKSWING: case CMSG_ATTACKSTOP: case CMSG_AUTOEQUIP_ITEM: case CMSG_AUTOEQUIP_ITEM_SLOT:
                case CMSG_SWAP_INV_ITEM: case CMSG_SWAP_ITEM: case CMSG_SELL_ITEM: case CMSG_AUTOSTORE_BAG_ITEM:
                    return true;
                default:
                    return false;
            }
        }

        bool Answer(uint32 opcode)
        {
            return opcode == SMSG_ATTACKSTART || opcode == SMSG_ATTACKSTOP || opcode == SMSG_ATTACK_SWING_ERROR
                || opcode == SMSG_CANCEL_AUTO_REPEAT;
        }

        std::string ItemText(Player* p, uint8 slot)
        {
            Item* it = p->GetItemByPos(INVENTORY_SLOT_BAG_0, slot);
            return it ? std::to_string(it->GetEntry()) : std::string("none");
        }

        // The checks WorldSession::HandleAttackSwingOpcode and Unit::Attack make before a swing starts; each failing one ends in
        // a silent SMSG_ATTACKSTOP (owner 2026-12-02: no error text, /startattack does nothing, Death Grip works).
        std::string SwingChecks(Player* p, WorldPacket packet)
        {
            ObjectGuid guid;   // same bit order as HandleAttackSwingOpcode
            guid[6] = packet.ReadBit(); guid[5] = packet.ReadBit(); guid[7] = packet.ReadBit(); guid[0] = packet.ReadBit();
            guid[3] = packet.ReadBit(); guid[1] = packet.ReadBit(); guid[4] = packet.ReadBit(); guid[2] = packet.ReadBit();
            packet.ReadByteSeq(guid[6]); packet.ReadByteSeq(guid[7]); packet.ReadByteSeq(guid[1]); packet.ReadByteSeq(guid[3]);
            packet.ReadByteSeq(guid[2]); packet.ReadByteSeq(guid[0]); packet.ReadByteSeq(guid[4]); packet.ReadByteSeq(guid[5]);
            Unit* t = ObjectAccessor::GetUnit(*p, guid);
            if (!t)
                return " target=NOT_FOUND(" + std::to_string(guid.GetCounter()) + ")";
            AttackSwingResult err = ATTACKSWING_DONT_REPORT;
            bool valid = p->IsValidAttackTarget(t, nullptr, nullptr, false, &err);
            Creature* c = t->ToCreature();
            return " target=" + t->GetName() + "(" + std::to_string(t->GetEntry()) + ")" +
                " valid=" + std::to_string(valid ? 1 : 0) + " err=" + std::to_string(int32(err)) +
                " sees=" + std::to_string(p->CanSeeOrDetect(t) ? 1 : 0) +
                " t_flags=0x" + [](uint32 v) { char b[16]; snprintf(b, sizeof(b), "%X", v); return std::string(b); }(t->GetUInt32Value(UNIT_FIELD_FLAGS)) +
                " t_unattackable=" + std::to_string(t->HasUnitState(UNIT_STATE_UNATTACKABLE) ? 1 : 0) +
                " t_evade=" + std::to_string(c && c->IsInEvadeMode() ? 1 : 0) +
                " t_alive=" + std::to_string(t->IsAlive() ? 1 : 0) +
                " mounted=" + std::to_string(p->IsMounted() ? 1 : 0) + "(" + std::to_string(p->GetUInt32Value(UNIT_FIELD_MOUNT_DISPLAY_ID)) + ")" +
                " pacified=" + std::to_string(p->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PACIFIED) ? 1 : 0) +
                " vehicle=" + std::to_string(p->GetVehicle() ? 1 : 0) +
                " phase_ok=" + std::to_string(p->InSamePhase(t) ? 1 : 0) +
                " attacking=" + (p->GetVictim() ? p->GetVictim()->GetName() : std::string("none"));
        }

        class SwingLogServerScript : public ServerScript
        {
        public:
            SwingLogServerScript() : ServerScript("arpg_swing_log") { }

            void OnPacketReceive(WorldSession* session, WorldPacket& packet) override
            {
                if (!sArpgConfig.Get().swingLog || !Watched(packet.GetOpcode()))
                    return;
                Player* p = session ? session->GetPlayer() : nullptr;
                if (!p || !p->IsInWorld() || !Arpg::Scaling::IsRealPlayer(p))
                    return;
                {
                    std::lock_guard<std::mutex> g(Lock);
                    Window[p->GetGUID().GetCounter()] = getMSTime() + AnswerWindowMs;
                }
                Unit* victim = p->GetVictim();
                std::string cur;
                if (packet.GetOpcode() == CMSG_ATTACKSWING)
                    cur += SwingChecks(p, packet);
                for (uint8 i = 0; i < CURRENT_MAX_SPELL; ++i)
                    if (Spell* sp = p->GetCurrentSpell(CurrentSpellTypes(i)))
                        cur += " cur" + std::to_string(i) + "=" + std::to_string(sp->GetSpellInfo()->Id);
                // State BEFORE the handler runs (the hook is called first); the next line shows the result.
                TC_LOG_INFO("server.worldserver", "[ARPG] swing %s recv %s victim=%s melee_state=%d casting=%d swing_mh=%u "
                    "swing_oh=%u mh=%s oh=%s dualwield=%d incombat=%d%s", p->GetName().c_str(),
                    GetOpcodeNameForLogging(OpcodeClient(packet.GetOpcode())).c_str(),
                    victim ? victim->GetName().c_str() : "none", p->HasUnitState(UNIT_STATE_MELEE_ATTACKING) ? 1 : 0,
                    p->HasUnitState(UNIT_STATE_CASTING) ? 1 : 0, p->getAttackTimer(BASE_ATTACK), p->getAttackTimer(OFF_ATTACK),
                    ItemText(p, EQUIPMENT_SLOT_MAINHAND).c_str(), ItemText(p, EQUIPMENT_SLOT_OFFHAND).c_str(),
                    p->CanDualWield() ? 1 : 0, p->IsInCombat() ? 1 : 0, cur.c_str());
            }

            void OnPacketSend(WorldSession* session, WorldPacket& packet) override
            {
                if (!sArpgConfig.Get().swingLog || !Answer(packet.GetOpcode()))
                    return;
                Player* p = session ? session->GetPlayer() : nullptr;
                if (!p)
                    return;
                {
                    std::lock_guard<std::mutex> g(Lock);
                    auto it = Window.find(p->GetGUID().GetCounter());
                    if (it == Window.end() || int32(it->second - getMSTime()) < 0)
                        return;
                }
                // Also seen: attack packets of units near the player (the server broadcasts them); only the opcode is logged.
                TC_LOG_INFO("server.worldserver", "[ARPG] swing %s send %s size=%u", p->GetName().c_str(),
                    GetOpcodeNameForLogging(OpcodeServer(packet.GetOpcode())).c_str(), uint32(packet.size()));
            }
        };
    }

    void InstallSwingLog()
    {
        new SwingLogServerScript();
    }
}
