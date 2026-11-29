#include "Items/Binding.h"

#include "ArpgConfig.h"
#include "Scaling/WorldScaling.h"

#include "Bag.h"
#include "Item.h"
#include "Log.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "ScriptMgr.h"

#include <unordered_map>

namespace Arpg::Items
{
    namespace
    {
        std::unordered_map<uint32, uint32> g_stock;   // entry -> stock Bonding, for every item we changed

        void Unbind(Player* player, Item* item, int& n)
        {
            if (!item || !item->IsSoulBound())
                return;
            ItemTemplate const* p = item->GetTemplate();
            if (!p || p->Bonding != BIND_NONE || (p->Flags & ITEM_PROTO_FLAG_BIND_TO_ACCOUNT))
                return;
            item->SetBinding(false);
            item->SetState(ITEM_CHANGED, player);
            ++n;
        }

        class ArpgNoBindingPlayerScript : public PlayerScript
        {
        public:
            ArpgNoBindingPlayerScript() : PlayerScript("arpg_no_binding") { }

            void OnLogin(Player* player) override
            {
                if (!sArpgConfig.Get().m9.noBinding || !Arpg::Scaling::IsRealPlayer(player))
                    return;
                if (int n = UnbindItems(player))
                    TC_LOG_INFO("server.worldserver", "[ARPG] %s: %d soulbound items freed", player->GetName().c_str(), n);
            }
        };
    }

    std::string ApplyNoBinding()
    {
        bool const on = sArpgConfig.Get().m9.noBinding;
        uint32 off = 0, kept = 0;
        // ObjectMgr's own map; only Bonding changes, and only at startup / ".arpg reload".
        ItemTemplateContainer& store = const_cast<ItemTemplateContainer&>(*sObjectMgr->GetItemTemplateStore());
        for (auto& kv : store)
        {
            ItemTemplate& proto = kv.second;
            auto it = g_stock.find(kv.first);
            uint32 const stock = it != g_stock.end() ? it->second : proto.Bonding;
            bool const binds = stock == BIND_ON_ACQUIRE || stock == BIND_ON_EQUIP || stock == BIND_ON_USE;
            if (on && binds && !(proto.Flags & ITEM_PROTO_FLAG_BIND_TO_ACCOUNT))
            {
                g_stock.emplace(kv.first, stock);
                proto.Bonding = BIND_NONE;
                ++off;
            }
            else
            {
                if (it != g_stock.end())
                    proto.Bonding = stock;
                if (binds)
                    ++kept;
            }
        }
        return "binding off=" + std::to_string(off) + " kept=" + std::to_string(kept);
    }

    int UnbindItems(Player* player)
    {
        int n = 0;
        for (uint8 slot = EQUIPMENT_SLOT_START; slot < BANK_SLOT_BAG_END; ++slot)
        {
            Item* item = player->GetItemByPos(INVENTORY_SLOT_BAG_0, slot);
            Unbind(player, item, n);
            if (Bag* bag = item ? item->ToBag() : nullptr)
                for (uint32 i = 0; i < bag->GetBagSize(); ++i)
                    Unbind(player, bag->GetItemByPos(uint8(i)), n);
        }
        return n;
    }

    std::string DescribeBonding(uint32 itemId)
    {
        ItemTemplate const* proto = sObjectMgr->GetItemTemplate(itemId);
        if (!proto)
            return "bonding item=" + std::to_string(itemId) + " unknown";
        auto it = g_stock.find(itemId);
        return "bonding item=" + std::to_string(itemId) + " now=" + std::to_string(proto->Bonding) + " stock=" +
            std::to_string(it != g_stock.end() ? it->second : proto->Bonding);
    }

    void InstallNoBinding()
    {
        new ArpgNoBindingPlayerScript();
    }
}
