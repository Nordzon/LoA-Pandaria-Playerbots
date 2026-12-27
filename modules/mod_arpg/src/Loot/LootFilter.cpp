#include "Loot/LootFilter.h"

#include "ArpgConfig.h"
#include "Core/AffixValue.h"
#include "Core/LootFilter.h"
#include "Loot/GiveItem.h"
#include "Loot/Salvage.h"
#include "Scaling/WorldScaling.h"
#include "Test/TestEvents.h"

#include "DatabaseEnv.h"
#include "Item.h"
#include "LootMgr.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "WorldSession.h"

#include <algorithm>
#include <mutex>
#include <unordered_map>
#include <vector>

namespace
{
    std::mutex g_lock;
    std::unordered_map<uint32, std::vector<std::string>> g_rules;   // player guid -> rule texts in order

    uint32 const SalvagedEssence = 700010;

    char const* const DefaultRule = "quality<=0 -> sell";

    // Presets (owner 2026-11-30: "make some of these rules be pre-existing and disabled so I can just enable rules"), added
    // switched off after the default; order matters (first match wins): highlights before sells.
    char const* const Presets[] =
    {
        "off gear=1 vs=1 -> highlight",                 // upgrades
        "off tier>=5 -> highlight",                     // a T5 affix
        "off quality>=3 gear=1 -> highlight",           // blue and better gear
        "off quality<=3 usable=0 gear=1 -> sell",       // gear my class can't use (up to blue)
        "off quality=1 gear=1 -> sell",                 // white gear
        "off quality=2 gear=1 affixes<=1 -> sell",      // weak greens
        "off quality=2 gear=1 vs=0 -> sell",            // greens worse than what I wear
        "off usable=0 -> leave",                        // anything my class can't use
    };

    // Canonical text of a rule regardless of on/off ("" = not parseable).
    std::string Key(std::string const& text)
    {
        Arpg::Core::FilterRule r;
        if (!Arpg::Core::RuleFromText(text, r))
            return "";
        r.enabled = true;
        return Arpg::Core::RuleToText(r);
    }

    std::vector<std::string> WithPresets(std::vector<std::string> rules)
    {
        for (char const* p : Presets)
        {
            std::string const k = Key(p);
            bool have = false;
            for (std::string const& r : rules)
                have = have || Key(r) == k;
            if (!have && rules.size() < 50)
            {
                Arpg::Core::FilterRule fr;
                Arpg::Core::RuleFromText(p, fr);
                rules.push_back(Arpg::Core::RuleToText(fr));
            }
        }
        return rules;
    }

    std::vector<std::string> Load(uint32 guid)
    {
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto it = g_rules.find(guid);
            if (it != g_rules.end())
                return it->second;
        }
        std::vector<std::string> rules;
        bool any = false;
        if (QueryResult r = CharacterDatabase.PQuery("SELECT rule FROM character_arpg_lootfilter WHERE guid = %u ORDER BY position", guid))
        {
            any = true;
            do
            {
                std::string rule = r->Fetch()[0].GetString();
                if (!rule.empty())   // "" = the player deleted every rule on purpose (no default then)
                    rules.push_back(rule);
            } while (r->NextRow());
        }
        if (!any)
        {
            rules.push_back(DefaultRule);
            rules = WithPresets(rules);   // a new character: the presets, switched off
        }
        std::lock_guard<std::mutex> l(g_lock);
        g_rules[guid] = rules;
        return rules;
    }

    void Save(uint32 guid, std::vector<std::string> const& rules)
    {
        {
            std::lock_guard<std::mutex> l(g_lock);
            g_rules[guid] = rules;
        }
        CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
        trans->PAppend("DELETE FROM character_arpg_lootfilter WHERE guid = %u", guid);
        // No rules at all: one empty row, so the next load doesn't hand out the default rule again (owner 2026-11-27: after
        // deleting every rule, a restart brought back "Grey and below: sell" and low-level corpses came up empty).
        if (rules.empty())
            trans->PAppend("INSERT INTO character_arpg_lootfilter (guid, position, rule) VALUES (%u, 0, '')", guid);
        for (size_t i = 0; i < rules.size(); ++i)
        {
            std::string esc = rules[i];
            CharacterDatabase.EscapeString(esc);
            trans->PAppend("INSERT INTO character_arpg_lootfilter (guid, position, rule) VALUES (%u, %u, '%s')", guid, uint32(i), esc.c_str());
        }
        CharacterDatabase.CommitTransaction(trans);
    }

    // Equipment slots an item of this InventoryType can go to. Our own table: Player::FindEquipSlot must NOT be used here -
    // asked about a ranged weapon or a staff it unequips the off-hand as a side effect (owner 2026-11-30: a paladin's
    // shield came off while Champions / Uniques dropped bows and staves and the filter checked them for upgrades).
    std::vector<uint8> SlotsFor(ItemTemplate const* p)
    {
        switch (p->InventoryType)
        {
            case INVTYPE_HEAD:           return { EQUIPMENT_SLOT_HEAD };
            case INVTYPE_NECK:           return { EQUIPMENT_SLOT_NECK };
            case INVTYPE_SHOULDERS:      return { EQUIPMENT_SLOT_SHOULDERS };
            case INVTYPE_BODY:           return { EQUIPMENT_SLOT_BODY };
            case INVTYPE_CHEST:
            case INVTYPE_ROBE:           return { EQUIPMENT_SLOT_CHEST };
            case INVTYPE_WAIST:          return { EQUIPMENT_SLOT_WAIST };
            case INVTYPE_LEGS:           return { EQUIPMENT_SLOT_LEGS };
            case INVTYPE_FEET:           return { EQUIPMENT_SLOT_FEET };
            case INVTYPE_WRISTS:         return { EQUIPMENT_SLOT_WRISTS };
            case INVTYPE_HANDS:          return { EQUIPMENT_SLOT_HANDS };
            case INVTYPE_FINGER:         return { EQUIPMENT_SLOT_FINGER1, EQUIPMENT_SLOT_FINGER2 };
            case INVTYPE_TRINKET:        return { EQUIPMENT_SLOT_TRINKET1, EQUIPMENT_SLOT_TRINKET2 };
            case INVTYPE_CLOAK:          return { EQUIPMENT_SLOT_BACK };
            case INVTYPE_WEAPON:         return { EQUIPMENT_SLOT_MAINHAND, EQUIPMENT_SLOT_OFFHAND };
            case INVTYPE_SHIELD:
            case INVTYPE_WEAPONOFFHAND:
            case INVTYPE_HOLDABLE:       return { EQUIPMENT_SLOT_OFFHAND };
            case INVTYPE_2HWEAPON:
            case INVTYPE_WEAPONMAINHAND:
            case INVTYPE_RANGED:
            case INVTYPE_RANGEDRIGHT:
            case INVTYPE_THROWN:         return { EQUIPMENT_SLOT_MAINHAND };
            case INVTYPE_TABARD:         return { EQUIPMENT_SLOT_TABARD };
            default:                     return {};
        }
    }

    // Item level of what the character wears where this item would go (-1 = an empty slot / not gear). Two possible slots
    // (rings, trinkets, one-handers): an empty one wins, else the weaker of the two - what an upgrade would replace.
    int EquippedItemLevel(Player* p, ItemTemplate const* proto)
    {
        if (!proto || (proto->Class != ITEM_CLASS_ARMOR && proto->Class != ITEM_CLASS_WEAPON))
            return -1;
        int worst = -1;
        bool any = false;
        for (uint8 slot : SlotsFor(proto))
        {
            Item* it = p->GetItemByPos(INVENTORY_SLOT_BAG_0, slot);
            if (!it)
                return -1;
            int const lvl = int(it->GetTemplate()->ItemLevel);
            worst = any ? std::min(worst, lvl) : lvl;
            any = true;
        }
        return any ? worst : -1;
    }
}

namespace Arpg::Loot
{
    int EquippedItemLevelFor(Player* player, uint32 itemId)
    {
        return EquippedItemLevel(player, sObjectMgr->GetItemTemplate(itemId));
    }

    std::vector<std::string> FilterRules(Player* player)
    {
        return Load(player->GetGUID().GetCounter());
    }

    bool AddFilterRule(Player* player, std::string const& text, std::string& error)
    {
        Core::FilterRule r;
        if (!Core::RuleFromText(text, r))
        {
            error = "bad rule: " + text + " (e.g. quality<=0 -> sell; keys quality class sub usable affixes tier vs ids; actions pickup leave sell dismantle highlight)";
            return false;
        }
        auto rules = Load(player->GetGUID().GetCounter());
        if (rules.size() >= 50)
        {
            error = "at most 50 rules";
            return false;
        }
        rules.push_back(Core::RuleToText(r));
        Save(player->GetGUID().GetCounter(), rules);
        return true;
    }

    bool RemoveFilterRule(Player* player, int position, std::string& error)
    {
        auto rules = Load(player->GetGUID().GetCounter());
        if (position < 1 || position > int(rules.size()))
        {
            error = "no rule " + std::to_string(position);
            return false;
        }
        rules.erase(rules.begin() + (position - 1));
        Save(player->GetGUID().GetCounter(), rules);
        return true;
    }

    bool MoveFilterRule(Player* player, int from, int to, std::string& error)
    {
        auto rules = Load(player->GetGUID().GetCounter());
        int n = int(rules.size());
        if (from < 1 || from > n || to < 1 || to > n)
        {
            error = "positions must be 1-" + std::to_string(n);
            return false;
        }
        std::string r = rules[from - 1];
        rules.erase(rules.begin() + (from - 1));
        rules.insert(rules.begin() + (to - 1), r);
        Save(player->GetGUID().GetCounter(), rules);
        return true;
    }

    void ResetFilter(Player* player)
    {
        Save(player->GetGUID().GetCounter(), { DefaultRule });   // presets: "Add presets" (new characters get them)
    }

    int AddFilterPresets(Player* player)
    {
        auto rules = Load(player->GetGUID().GetCounter());
        auto withP = WithPresets(rules);
        int const added = int(withP.size() - rules.size());
        if (added)
            Save(player->GetGUID().GetCounter(), withP);
        return added;
    }

    bool ToggleFilterRule(Player* player, int position, std::string& error)
    {
        auto rules = Load(player->GetGUID().GetCounter());
        if (position < 1 || position > int(rules.size()))
        {
            error = "no rule " + std::to_string(position);
            return false;
        }
        Core::FilterRule r;
        if (!Core::RuleFromText(rules[position - 1], r))
        {
            error = "rule " + std::to_string(position) + " is not valid";
            return false;
        }
        r.enabled = !r.enabled;
        rules[position - 1] = Core::RuleToText(r);
        Save(player->GetGUID().GetCounter(), rules);
        return true;
    }

    std::vector<FilterSource> FilterSources(Player* player)
    {
        std::vector<FilterSource> out;
        QueryResult q = CharacterDatabase.PQuery("SELECT c.guid, c.name, c.class FROM characters c WHERE c.account = %u AND c.guid <> %u "
            "AND EXISTS (SELECT 1 FROM character_arpg_lootfilter f WHERE f.guid = c.guid) ORDER BY c.level DESC, c.name LIMIT 24",
            player->GetSession()->GetAccountId(), uint32(player->GetGUID().GetCounter()));
        if (!q)
            return out;
        do
        {
            Field* f = q->Fetch();
            FilterSource s;
            s.name = f[1].GetString();
            s.classId = int(f[2].GetUInt8());
            for (std::string const& text : Load(f[0].GetUInt32()))
            {
                Core::FilterRule r;
                ++s.rules;
                if (Core::RuleFromText(text, r) && r.enabled)
                    ++s.enabled;
            }
            out.push_back(s);
        } while (q->NextRow());
        return out;
    }

    int CopyFilter(Player* player, std::string const& fromName, std::string& error)
    {
        std::string esc = fromName;
        CharacterDatabase.EscapeString(esc);
        // Only characters with saved rules: bots and characters that never touched their filter have nothing to copy.
        QueryResult q = CharacterDatabase.PQuery("SELECT c.guid FROM characters c WHERE c.name = '%s' "
            "AND EXISTS (SELECT 1 FROM character_arpg_lootfilter f WHERE f.guid = c.guid)", esc.c_str());
        if (!q)
        {
            error = "No character called " + fromName + " with its own loot filter.";
            return -1;
        }
        uint32 const from = q->Fetch()[0].GetUInt32();
        uint32 const to = uint32(player->GetGUID().GetCounter());
        if (from == to)
        {
            error = "That is this character's own loot filter.";
            return -1;
        }
        std::vector<std::string> const rules = Load(from);
        Save(to, rules);
        return int(rules.size());
    }

    bool ApplyFilter(Player* player, ::Loot& loot, LootItem& li, int affixCount, int bestTier, bool unique)
    {
        if (!player || li.currency || li.is_looted)
            return true;
        if (!Arpg::Scaling::IsRealPlayer(player))
            return true;
        ItemTemplate const* proto = sObjectMgr->GetItemTemplate(li.itemid);
        if (!proto)
            return true;
        std::vector<Core::FilterRule> rules;
        for (std::string const& text : Load(player->GetGUID().GetCounter()))
        {
            Core::FilterRule r;
            if (Core::RuleFromText(text, r))
                rules.push_back(r);
        }
        Core::ItemFacts f;
        f.itemId = proto->ItemId;
        f.quality = int(proto->Quality);
        f.usable = player->CanUseItem(proto) == EQUIP_ERR_OK;
        f.itemClass = int(proto->Class);
        f.itemSubClass = int(proto->SubClass);
        f.gear = (proto->Class == ITEM_CLASS_WEAPON || proto->Class == ITEM_CLASS_ARMOR) && proto->InventoryType != INVTYPE_NON_EQUIP;
        f.affixCount = affixCount;
        f.bestTier = bestTier;
        f.itemLevel = int(proto->ItemLevel);
        // Only when an enabled rule compares with the equipped item (owner 2026-11-30: "Why do we need the upgrade check?").
        f.equippedItemLevel = Core::NeedsEquippedLevel(rules) ? EquippedItemLevel(player, proto) : -1;
        f.quest = li.needs_quest || proto->StartQuest || proto->Class == ITEM_CLASS_QUEST;
        f.unique = unique;
        f.essences = EssencesForLoot(f.quality, affixCount, bestTier, unique);
        int matched = -1;
        Core::FilterAction a = Core::EvaluateFilter(rules, f, matched);
        if (a == Core::FilterAction::Pickup || a == Core::FilterAction::Highlight)
        {
            if (a == Core::FilterAction::Highlight)
                Arpg::TestEvents::Record(player->GetGUID().GetCounter(), "filter item=" + std::to_string(li.itemid) + " action=highlight rule=" + std::to_string(matched + 1));
            return true;
        }
        uint32 count = std::max<uint32>(1, li.count);
        uint64 gold = 0;
        if (a == Core::FilterAction::AutoSell)
        {
            gold = Core::SellValue(uint64(proto->SellPrice) * count, affixCount, int(proto->RequiredLevel),
                sArpgConfig.Get().sellCopperPerAffixLevel);
            if (gold)
                player->ModifyMoney(int64(gold));
        }
        bool mailed = false;
        if (a == Core::FilterAction::Dismantle && !GiveItem(player, SalvagedEssence, uint32(f.essences), 0, "Salvaged Essence", mailed, false))
            return true;   // no essences given: keep the item
        li.is_looted = true;
        if (loot.unlootedCount)
            --loot.unlootedCount;
        Arpg::TestEvents::Record(player->GetGUID().GetCounter(), "filter item=" + std::to_string(li.itemid) + " action=" +
            (a == Core::FilterAction::AutoSell ? "sell gold=" + std::to_string(gold) :
             a == Core::FilterAction::Dismantle ? "dismantle essences=" + std::to_string(f.essences) + (mailed ? " mailed" : "") :
             std::string("leave")) + " rule=" + std::to_string(matched + 1));
        return false;
    }
}
