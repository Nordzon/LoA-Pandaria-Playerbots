#include "Loot/ItemLocks.h"

#include "ArpgConfig.h"
#include "Test/TestEvents.h"

#include "ArpgHooks.h"
#include "Bag.h"
#include "DatabaseEnv.h"
#include "Item.h"
#include "Log.h"
#include "Player.h"

#include <mutex>
#include <unordered_set>

namespace
{
    std::mutex g_lock;
    std::unordered_set<uint32> g_locked;   // item low guids

    bool Locked(Item const* item)
    {
        return item && sArpgConfig.Get().m9.itemLockEnabled && Arpg::Loot::IsItemLocked(item->GetGUID().GetCounter());
    }
}

namespace Arpg::Loot
{
    void InstallItemLocks()
    {
        ArpgHooks::ItemLocked = &Locked;
    }

    std::string LoadItemLocks()
    {
        CharacterDatabase.DirectExecute("DELETE l FROM item_instance_arpg_lock l LEFT JOIN item_instance i ON i.guid = l.item_guid "
            "WHERE i.guid IS NULL");
        std::unordered_set<uint32> fresh;
        if (QueryResult r = CharacterDatabase.Query("SELECT item_guid FROM item_instance_arpg_lock"))
            do
                fresh.insert(r->Fetch()[0].GetUInt32());
            while (r->NextRow());
        std::lock_guard<std::mutex> l(g_lock);
        g_locked.swap(fresh);
        return "item locks " + std::to_string(g_locked.size());
    }

    bool IsItemLocked(uint32 itemLow)
    {
        std::lock_guard<std::mutex> l(g_lock);
        return g_locked.count(itemLow) != 0;
    }

    bool SetItemLocked(Player* player, Item* item, bool locked)
    {
        if (!player || !item || item->GetOwnerGUID() != player->GetGUID())
            return false;
        uint32 const guid = item->GetGUID().GetCounter();
        {
            std::lock_guard<std::mutex> l(g_lock);
            if (locked)
                g_locked.insert(guid);
            else
                g_locked.erase(guid);
        }
        if (locked)
            CharacterDatabase.PExecute("REPLACE INTO item_instance_arpg_lock (item_guid, owner_guid) VALUES (%u, %u)", guid,
                player->GetGUID().GetCounter());
        else
            CharacterDatabase.PExecute("DELETE FROM item_instance_arpg_lock WHERE item_guid = %u", guid);
        Arpg::TestEvents::Record(player->GetGUID().GetCounter(), std::string("item lock ") + (locked ? "on" : "off") +
            " item=" + std::to_string(item->GetEntry()));
        return true;
    }

    std::string LockListLine(Player* player)
    {
        std::string out = "ARPGL|list|";
        bool first = true;
        auto add = [&](uint8 bag, uint8 slot)
        {
            Item* it = player->GetItemByPos(bag, slot);
            if (it && IsItemLocked(it->GetGUID().GetCounter()))
            {
                out += (first ? "" : ",") + std::to_string(bag) + ":" + std::to_string(slot);
                first = false;
            }
        };
        for (uint8 s = EQUIPMENT_SLOT_START; s < EQUIPMENT_SLOT_END; ++s)
            add(INVENTORY_SLOT_BAG_0, s);
        for (uint8 s = INVENTORY_SLOT_ITEM_START; s < INVENTORY_SLOT_ITEM_END; ++s)
            add(INVENTORY_SLOT_BAG_0, s);
        for (uint8 b = INVENTORY_SLOT_BAG_START; b < INVENTORY_SLOT_BAG_END; ++b)
            if (Bag* bag = player->GetBagByPos(b))
                for (uint32 j = 0; j < bag->GetBagSize(); ++j)
                    add(b, uint8(j));
        return out;
    }
}
