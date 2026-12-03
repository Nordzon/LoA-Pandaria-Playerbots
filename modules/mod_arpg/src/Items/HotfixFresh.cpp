#include "Items/HotfixFresh.h"

#include "ArpgConfig.h"
#include "Test/TestEvents.h"

#include "Player.h"
#include "ObjectMgr.h"
#include "ScriptMgr.h"
#include "WorldSession.h"
#include "WorldPacket.h"
#include "Opcodes.h"
#include "Log.h"
#include "ArpgHooks.h"

#include <ctime>
#include <unordered_set>

namespace
{
    uint32 HotfixTimestamp(uint32 stored)
    {
        return sArpgConfig.Get().m9.hotfixFreshOnLogin ? uint32(time(nullptr)) : stored;
    }

    // Owner 2026-12-03 21:45: re-dating every row at login was not enough - the client fetches hotfix records slowly
    // (~13 a second, lowest item id first, ours start at 700001) and saves its cache with the time of the save, so a session
    // shorter than the whole queue never reaches our items. Instead the server sends the Item / Item-sparse records of our
    // own items right after login, unasked, as the answers the client would get (SMSG_DB_REPLY).
    class ArpgHotfixPushPlayerScript : public PlayerScript
    {
    public:
        ArpgHotfixPushPlayerScript() : PlayerScript("arpg_hotfix_push") { }

        void OnLogin(Player* player) override
        {
            if (!player || !player->GetSession() || !sArpgConfig.Get().m9.hotfixPushOnLogin)
                return;
            uint32 const from = sArpgConfig.Get().m9.hotfixPushFromEntry;
            WorldSession* s = player->GetSession();
            uint32 sent = 0;
            std::unordered_set<uint64> seen;
            for (HotfixNotify const& h : sObjectMgr->GetHotfixData())
            {
                if (h.Entry < from || (h.TableHash != DB2_REPLY_ITEM && h.TableHash != DB2_REPLY_SPARSE))
                    continue;
                if (!seen.insert((uint64(h.TableHash) << 32) | h.Entry).second)
                    continue;
                ByteBuffer buf;
                if (h.TableHash == DB2_REPLY_ITEM)
                    s->SendItemDb2Reply(h.Entry, buf);
                else
                    s->SendItemSparseDb2Reply(h.Entry, buf);
                if (!buf.size())
                    continue;
                WorldPacket data(SMSG_DB_REPLY, 16 + buf.size());
                data << uint32(h.Entry);
                data << uint32(time(nullptr));
                data << uint32(h.TableHash);
                data << uint32(buf.size());
                data.append(buf);
                s->SendPacket(&data);
                ++sent;
            }
            TC_LOG_INFO("server.worldserver", "[ARPG] hotfix push %s records=%u (items from %u)", player->GetName().c_str(), sent, from);
            Arpg::TestEvents::Record(player->GetGUID().GetCounter(), "hotfix push records=" + std::to_string(sent));
        }
    };
}

namespace Arpg::Items
{
    void InstallHotfixFresh()
    {
        ArpgHooks::HotfixTimestamp = &HotfixTimestamp;
        new ArpgHotfixPushPlayerScript();
    }
}
