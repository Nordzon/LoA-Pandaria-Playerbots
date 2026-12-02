#include "Character/SwingLog.h"

#include "ArpgConfig.h"
#include "Core/ConfigFile.h"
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

#include <atomic>
#include <chrono>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <vector>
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

        // Arpg.Test.SwingLog, re-read at most once a second (sArpgConfig.Get() copies every setting: not per packet).
        std::atomic<bool> On{ false };
        std::atomic<uint32> NextCheck{ 0 };
        bool Enabled()
        {
            uint32 now = getMSTime();
            if (int32(now - NextCheck.load()) >= 0)
            {
                NextCheck = now + 1000;
                On = sArpgConfig.Get().swingLog;
            }
            return On;
        }

        // Flight recorder (owner 2026-12-02: "I find the bug after a while when questing"): the last RingSize packets of each
        // real client session, both directions, kept in memory and written to <LogsDir>/flight/ on demand or on the first
        // server-started attack (AbilityAttack: the client did not start the swing itself). ~24 bytes an entry.
        size_t const RingSize = 200000;
        struct FlightEntry { int64 ms; uint32 size; uint16 opcode; uint8 out; };
        struct FlightRing { std::vector<FlightEntry> buf; size_t next = 0; bool full = false; std::string name; };
        std::unordered_map<uint64, FlightRing> Rings;   // guarded by Lock
        std::unordered_map<uint64, time_t> LastAutoDump;

        int64 WallMs()
        {
            return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
        }

        void Fly(WorldSession* session, uint32 opcode, size_t size, bool out)
        {
            Player* p = session ? session->GetPlayer() : nullptr;
            if (!p)
                return;
            std::lock_guard<std::mutex> g(Lock);
            FlightRing& r = Rings[p->GetGUID().GetCounter()];
            if (r.buf.empty())
            {
                r.buf.resize(RingSize);
                r.name = p->GetName();
            }
            r.buf[r.next] = { WallMs(), uint32(size), uint16(opcode), uint8(out ? 1 : 0) };
            if (++r.next == RingSize)
            {
                r.next = 0;
                r.full = true;
            }
        }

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

        std::string PhaseText(WorldObject const* o)
        {
            char b[24];
            snprintf(b, sizeof(b), "mask=0x%X", o->GetPhaseMask());
            std::string r = b;
            r += " ids=";
            bool first = true;
            for (uint32 id : o->GetPhases())
            {
                r += (first ? "" : ",") + std::to_string(id);
                first = false;
            }
            if (first)
                r += "-";
            return r;
        }

        // Owner 2026-12-02 23:30: after a quest step (SMSG_SET_PHASE_SHIFT) every attack request got SMSG_ATTACK_SWING_ERROR
        // until a relog. Log why: the error code, distance / facing to the victim, and both sides' phases; and each phase
        // update the client gets (raw bytes + the player's phases after it).
        void LogSwingError(Player* p, WorldPacket const& packet)
        {
            static char const* const names[] = { "NOT_IN_RANGE", "BAD_FACING", "DEAD_TARGET", "CANNOT_ATTACK" };
            uint32 err = packet.size() ? (packet.contents()[0] >> 6) : 99;
            Unit* v = p->GetVictim();
            std::string vs = "victim=none";
            if (v)
            {
                char b[200];
                snprintf(b, sizeof(b), "victim=%s(%u) dist=%.1f melee_range=%d in_arc=%d same_phase=%d phased=%d",
                    v->GetName().c_str(), v->GetEntry(), p->GetDistance(v), p->IsWithinMeleeRange(v) ? 1 : 0,
                    p->HasInArc(2 * float(M_PI) / 3, v) ? 1 : 0, p->InSamePhase(v) ? 1 : 0, p->IsPhased(v) ? 1 : 0);
                vs = std::string(b) + " victim_phase " + PhaseText(v);
            }
            TC_LOG_INFO("server.worldserver", "[ARPG] swing %s swing_error=%s %s player_phase %s", p->GetName().c_str(),
                err < 4 ? names[err] : "?", vs.c_str(), PhaseText(p).c_str());
        }

        void LogPhaseShift(Player* p, WorldPacket const& packet)
        {
            std::string hex;
            char b[4];
            for (size_t i = 0; i < packet.size() && i < 64; ++i)
            {
                snprintf(b, sizeof(b), "%02X", packet.contents()[i]);
                hex += b;
            }
            TC_LOG_INFO("server.worldserver", "[ARPG] swing %s phase_shift bytes=%s player_phase %s area=%u zone=%u",
                p->GetName().c_str(), hex.c_str(), PhaseText(p).c_str(), p->GetAreaId(), p->GetZoneId());
        }

        class SwingLogServerScript : public ServerScript
        {
        public:
            SwingLogServerScript() : ServerScript("arpg_swing_log") { }

            void OnPacketReceive(WorldSession* session, WorldPacket& packet) override
            {
                if (Enabled())
                    Fly(session, packet.GetOpcode(), packet.size(), false);
                if (!Watched(packet.GetOpcode()) || !Enabled())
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
                if (Enabled())
                {
                    Fly(session, packet.GetOpcode(), packet.size(), true);
                    uint32 const op = packet.GetOpcode();
                    if (op == SMSG_ATTACK_SWING_ERROR || op == SMSG_SET_PHASE_SHIFT)
                        if (Player* p = session ? session->GetPlayer() : nullptr)
                            if (p->IsInWorld())
                            {
                                if (op == SMSG_ATTACK_SWING_ERROR)
                                    LogSwingError(p, packet);
                                else
                                    LogPhaseShift(p, packet);
                            }
                }
                if (!Answer(packet.GetOpcode()) || !Enabled())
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

    std::string FlightDump(Player* player, std::string const& reason, bool automatic)
    {
        if (!player)
            return "no player";
        uint64 key = player->GetGUID().GetCounter();
        std::vector<FlightEntry> copy;
        {
            std::lock_guard<std::mutex> g(Lock);
            auto it = Rings.find(key);
            if (it == Rings.end() || it->second.buf.empty())
                return "nothing recorded (logger off at startup, or no packets yet)";
            if (automatic)
            {
                time_t now = time(nullptr);
                auto last = LastAutoDump.find(key);
                if (last != LastAutoDump.end() && now - last->second < 600)
                    return "auto dump skipped (one per 10 min)";
                LastAutoDump[key] = now;
            }
            FlightRing const& r = it->second;
            size_t const n = r.full ? RingSize : r.next;
            copy.reserve(n);
            size_t const start = r.full ? r.next : 0;   // oldest entry
            for (size_t i = 0; i < n; ++i)
                copy.push_back(r.buf[(start + i) % RingSize]);
        }
        std::filesystem::path dir = std::filesystem::path(sLog->GetLogsDir()) / "flight";
        std::error_code ec;
        std::filesystem::create_directories(dir, ec);
        time_t t = time(nullptr);
        tm lt;
        localtime_s(&lt, &t);
        char stamp[32];
        strftime(stamp, sizeof(stamp), "%Y%m%d-%H%M%S", &lt);
        std::filesystem::path file = dir / (player->GetName() + "-" + stamp + ".txt");
        FILE* f = fopen(file.string().c_str(), "w");
        if (!f)
            return "cannot write " + file.string();
        fprintf(f, "# flight recorder %s reason=%s packets=%u (newest last)\n", player->GetName().c_str(), reason.c_str(), uint32(copy.size()));
        for (FlightEntry const& e : copy)
        {
            time_t sec = time_t(e.ms / 1000);
            tm et;
            localtime_s(&et, &sec);
            char hms[16];
            strftime(hms, sizeof(hms), "%H:%M:%S", &et);
            std::string name = e.out ? GetOpcodeNameForLogging(OpcodeServer(e.opcode)) : GetOpcodeNameForLogging(OpcodeClient(e.opcode));
            fprintf(f, "%s.%03d %s %s %u\n", hms, int(e.ms % 1000), e.out ? "S>C" : "C>S", name.c_str(), e.size);
        }
        fclose(f);
        TC_LOG_INFO("server.worldserver", "[ARPG] swing %s flight dump (%s): %s, %u packets", player->GetName().c_str(), reason.c_str(),
            file.string().c_str(), uint32(copy.size()));
        return "ok flight dump " + file.string() + " packets=" + std::to_string(copy.size());
    }

    void InstallSwingLog()
    {
        // Registered only when arpg.conf has Arpg.Test.SwingLog = 1 at startup (owner 2026-12-02: custom items turned into
        // question marks after the build that added this; off = the packet hooks don't exist at all). When registered,
        // ".arpg config set Arpg.Test.SwingLog 0|1" switches the logging live.
        Arpg::Core::ConfigFile file;
        std::string error;
        if (!file.LoadFile(sArpgConfig.Path(), error) || !file.GetBool("Arpg.Test.SwingLog", false))
            return;
        new SwingLogServerScript();
    }
}
