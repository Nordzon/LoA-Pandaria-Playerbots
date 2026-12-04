#include "Loot/QuestChainRewards.h"

#include "ArpgConfig.h"
#include "Core/Blanks.h"
#include "Core/QuestChain.h"
#include "Loot/AffixRoller.h"
#include "Loot/Blanks.h"
#include "Loot/GiveItem.h"
#include "Loot/ZoneLevels.h"
#include "Scaling/WorldScaling.h"
#include "Test/TestEvents.h"

#include "Chat.h"
#include "DatabaseEnv.h"
#include "Item.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptMgr.h"

#include <algorithm>
#include <mutex>
#include <unordered_map>

namespace
{
    struct ChainRow
    {
        uint32 zone = 0;
        uint32 quality = 3;
        uint32 length = 0;
        std::string title;
    };

    std::mutex g_lock;
    std::unordered_map<uint32, ChainRow> g_rows;

    bool RowFor(uint32 questId, ChainRow& out)
    {
        std::lock_guard<std::mutex> l(g_lock);
        auto it = g_rows.find(questId);
        if (it == g_rows.end())
            return false;
        out = it->second;
        return true;
    }

    // The blank kind for a slot: (inventory type, item class, subclass). False = nothing to give for it.
    struct Kind { uint32 invType; uint32 itemClass; uint32 subclass; };

    Item* Worn(Player* player, uint8 slot)
    {
        return player->GetItemByPos(INVENTORY_SLOT_BAG_0, slot);
    }

    uint32 TryKinds(std::vector<Kind> const& kinds, uint32 quality, int level, uint32 stat)
    {
        for (Kind const& k : kinds)
            if (uint32 b = Arpg::Loot::BlankFor(k.invType, k.itemClass, k.subclass, quality, level, stat))
                return b;
        return 0;
    }

    // A random weapon of the companion shop's list (no main hand worn, or no blank of the worn kind).
    std::vector<Kind> ShopWeapons()
    {
        std::vector<Kind> out;
        for (auto const& s : Arpg::Loot::BlankShopSlots())
            if (s.itemClass == ITEM_CLASS_WEAPON)
                out.push_back({ s.inventoryType, s.itemClass, uint32(s.subclass) });
        if (!out.empty())
            std::rotate(out.begin(), out.begin() + urand(0, uint32(out.size()) - 1), out.end());
        return out;
    }

    uint32 BlankForSlot(Player* player, Arpg::Core::ChainSlot slot, uint32 quality, int level, uint32 stat)
    {
        using S = Arpg::Core::ChainSlot;
        uint32 const armour = uint32(Arpg::Core::ArmorSubclassForClass(player->GetClass(), int(player->GetLevel())));
        auto armor = [&](uint32 inv) { return TryKinds({ { inv, ITEM_CLASS_ARMOR, armour } }, quality, level, stat); };
        auto misc = [&](uint32 inv) { return TryKinds({ { inv, ITEM_CLASS_ARMOR, ITEM_SUBCLASS_ARMOR_MISCELLANEOUS } }, quality, level, stat); };
        switch (slot)
        {
            case S::Head: return armor(INVTYPE_HEAD);
            case S::Shoulders: return armor(INVTYPE_SHOULDERS);
            case S::Chest: return armor(INVTYPE_CHEST);   // robes share the chest blanks
            case S::Wrists: return armor(INVTYPE_WRISTS);
            case S::Hands: return armor(INVTYPE_HANDS);
            case S::Waist: return armor(INVTYPE_WAIST);
            case S::Legs: return armor(INVTYPE_LEGS);
            case S::Feet: return armor(INVTYPE_FEET);
            case S::Neck: return misc(INVTYPE_NECK);
            case S::Finger: return misc(INVTYPE_FINGER);
            case S::Back: return TryKinds({ { INVTYPE_CLOAK, ITEM_CLASS_ARMOR, ITEM_SUBCLASS_ARMOR_CLOTH } }, quality, level, stat);
            case S::MainHand:
            case S::OffHand:
            {
                // The kind the player already uses in that hand (the worn item's type), else a random weapon.
                std::vector<Kind> kinds;
                if (Item* w = Worn(player, slot == S::MainHand ? EQUIPMENT_SLOT_MAINHAND : EQUIPMENT_SLOT_OFFHAND))
                {
                    ItemTemplate const* p = w->GetTemplate();
                    kinds.push_back({ p->InventoryType, p->Class, p->SubClass });
                    if (p->InventoryType == INVTYPE_WEAPONMAINHAND || p->InventoryType == INVTYPE_WEAPONOFFHAND)
                        kinds.push_back({ INVTYPE_WEAPON, p->Class, p->SubClass });
                }
                if (slot == S::MainHand)
                    for (Kind const& k : ShopWeapons())
                        kinds.push_back(k);
                return TryKinds(kinds, quality, level, stat);
            }
        }
        return 0;
    }

    class ArpgQuestChainPlayerScript : public PlayerScript
    {
    public:
        ArpgQuestChainPlayerScript() : PlayerScript("arpg_quest_chain_rewards") { }

        void OnQuestRewarded(Player* player, Quest const* quest) override
        {
            if (!quest || !player || !sArpgConfig.Get().m9.questChainRewards || !Arpg::Scaling::IsRealPlayer(player))
                return;
            std::string out;
            Arpg::Loot::GiveQuestChainReward(player, quest->GetQuestId(), out);
        }
    };
}

namespace Arpg::Loot
{
    std::string LoadQuestChainRewards()
    {
        std::unordered_map<uint32, ChainRow> rows;
        if (QueryResult r = WorldDatabase.Query("SELECT quest_id, zone_id, quality, chain_length, title FROM arpg_quest_chain_reward"))
            do
            {
                Field* f = r->Fetch();
                ChainRow row;
                row.zone = f[1].GetUInt32();
                row.quality = std::clamp<uint32>(f[2].GetUInt8(), ITEM_QUALITY_UNCOMMON, ITEM_QUALITY_EPIC);
                row.length = f[3].GetUInt16();
                row.title = f[4].GetString();
                rows[f[0].GetUInt32()] = std::move(row);
            } while (r->NextRow());
        size_t epic = 0;
        for (auto const& kv : rows)
            epic += kv.second.quality == ITEM_QUALITY_EPIC;
        std::string summary = "quest chain ends=" + std::to_string(rows.size()) + " (epic " + std::to_string(epic) + ")";
        std::lock_guard<std::mutex> l(g_lock);
        g_rows = std::move(rows);
        return summary;
    }

    void InstallQuestChainRewards()
    {
        new ArpgQuestChainPlayerScript();
    }

    std::string DescribeQuestChain(uint32 questId)
    {
        ChainRow row;
        if (!RowFor(questId, row))
            return "quest=" + std::to_string(questId) + " not a chain end";
        Core::ZoneLevels z = ZoneLevelsFor(row.zone);
        return "quest=" + std::to_string(questId) + " zone=" + std::to_string(row.zone) + " zone_max=" + std::to_string(z.maxLevel) +
            " quality=" + std::to_string(row.quality) + " chain=" + std::to_string(row.length) + " title=" + row.title;
    }

    bool GiveQuestChainReward(Player* player, uint32 questId, std::string& out)
    {
        ChainRow row;
        if (!player || !RowFor(questId, row))
        {
            out = "quest=" + std::to_string(questId) + " not a chain end";
            return false;
        }
        int const level = Core::QuestChainRewardLevel(int(player->GetLevel()), ZoneLevelsFor(row.zone).maxLevel);
        // m18 (owner 2026-12-04): chains give greens early, blues from Arpg.Quest.ChainBlueLevel (epic chains unchanged).
        if (row.quality == ITEM_QUALITY_RARE && int(player->GetLevel()) < sArpgConfig.Get().m9.questChainBlueLevel)
            row.quality = ITEM_QUALITY_UNCOMMON;
        uint32 const stat = SpecMainStat(player);
        bool const offHand = Worn(player, EQUIPMENT_SLOT_OFFHAND) != nullptr;
        uint32 blank = 0;
        for (Core::ChainSlot s : Core::ChainSlotOrder(urand(0, 12), offHand))
        {
            blank = BlankForSlot(player, s, row.quality, level, stat);
            ItemTemplate const* bp = blank ? sObjectMgr->GetItemTemplate(blank) : nullptr;
            if (bp && int(bp->RequiredLevel) <= int(player->GetLevel()))
                break;
            blank = 0;
        }
        if (!blank)
        {
            out = "no blank of quality " + std::to_string(row.quality) + " at level " + std::to_string(level);
            return false;
        }
        bool mailed = false;
        Item* item = nullptr;
        {
            QuestRollScope quest;   // m18: normal affix count below Arpg.Quest.FullAffixLevel
            item = GiveItem(player, blank, 1, 0, "Quest chain reward", mailed);
        }
        if (!item)
        {
            out = "could not give item " + std::to_string(blank);
            return false;
        }
        ItemTemplate const* bp = item->GetTemplate();
        char const* colour = row.quality == ITEM_QUALITY_EPIC ? "ffa335ee" : row.quality == ITEM_QUALITY_RARE ? "ff0070dd" : "ff1eff00";
        ChatHandler(player->GetSession()).PSendSysMessage("Chain complete! Your reward: |c%s[%s]|r%s", colour, bp->Name1.c_str(),
            mailed ? " (bags full - sent by mail)" : "");
        out = "quest chain reward quest=" + std::to_string(questId) + " zone=" + std::to_string(row.zone) + " quality=" +
            std::to_string(row.quality) + " level=" + std::to_string(level) + " item=" + std::to_string(blank) + " inv=" +
            std::to_string(bp->InventoryType) + " req=" + std::to_string(bp->RequiredLevel) + (mailed ? " mailed=1" : "");
        Arpg::TestEvents::Record(player->GetGUID().GetCounter(), out);
        return true;
    }
}
