#include "Loot/Imbue.h"

#include "ArpgConfig.h"
#include "Core/AffixRoll.h"
#include "Loot/AffixRoller.h"
#include "Loot/Uniques.h"
#include "Test/TestEvents.h"

#include "Bag.h"
#include "Item.h"
#include "Player.h"
#include "Random.h"

#include <algorithm>

namespace
{
    uint32 const LesserCatalyst = 700001, GreaterCatalyst = 700002, GrandCatalyst = 700003, Essence = 700010;

    // Affixed, not a Unique, in the bags (not equipped).
    std::vector<Item*> Candidates(Player* p)
    {
        std::vector<Item*> out;
        auto consider = [&](Item* it)
        {
            if (it && !it->IsEquipped() && !Arpg::Loot::StoredAffixes(it->GetGUID().GetCounter()).empty() &&
                !Arpg::Loot::UniqueOf(it->GetGUID().GetCounter()).uniqueId)
                out.push_back(it);
        };
        for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < INVENTORY_SLOT_ITEM_END; ++slot)
            consider(p->GetItemByPos(INVENTORY_SLOT_BAG_0, slot));
        for (uint8 bagSlot = INVENTORY_SLOT_BAG_START; bagSlot < INVENTORY_SLOT_BAG_END; ++bagSlot)
            if (Bag* bag = p->GetBagByPos(bagSlot))
                for (uint32 i = 0; i < bag->GetBagSize(); ++i)
                    consider(bag->GetItemByPos(uint8(i)));
        return out;
    }

    Item* FindCandidate(Player* p, uint32 guid)
    {
        for (Item* it : Candidates(p))
            if (it->GetGUID().GetCounter() == guid)
                return it;
        return nullptr;
    }

    int MaxLines(Item const* it)
    {
        int lo = 0, hi = 0;
        Arpg::Core::CountRange(int(it->GetTemplate()->Quality), lo, hi);
        return std::min(hi, 5);
    }

    int Enchanting(Player* p)
    {
        return p->HasSkill(SKILL_ENCHANTING) ? int(p->GetSkillValue(SKILL_ENCHANTING)) : 0;
    }
}

namespace Arpg::Loot
{
    std::vector<std::string> ImbueData(Player* p)
    {
        M9Settings const& m = sArpgConfig.Get().m9;
        std::vector<std::string> out;
        out.push_back("ARPGI|head|" + std::to_string(Enchanting(p)) + "|" + std::to_string(p->GetItemCount(Essence)) + "|" +
            std::to_string(p->GetItemCount(LesserCatalyst)) + "|" + std::to_string(p->GetItemCount(GreaterCatalyst)) + "|" +
            std::to_string(p->GetItemCount(GrandCatalyst)) + "|" + std::to_string(m.imbueRerollSkill) + "|" +
            std::to_string(m.imbueRaiseSkill) + "|" + std::to_string(m.imbueAddSkill) + "|" + std::to_string(m.imbueRerollEssences) +
            "|" + std::to_string(MaxAffixTierAtLevel(int(p->GetLevel()))));
        for (Item* it : Candidates(p))
        {
            uint32 const guid = it->GetGUID().GetCounter();
            std::vector<StoredAffix> lines = StoredAffixes(guid);
            out.push_back("ARPGI|item|" + std::to_string(guid) + "|" + std::to_string(it->GetEntry()) + "|" +
                std::to_string(lines.size()) + "|" + std::to_string(MaxLines(it)));
            for (StoredAffix const& l : lines)
                out.push_back("ARPGI|line|" + std::to_string(guid) + "|" + std::to_string(l.position) + "|" + std::to_string(l.affixId) +
                    "|" + l.name + "|" + std::to_string(l.tier) + "|" + std::to_string(l.value) + "|" + l.unit + "|" + (l.prefix ? "P" : "S") + "|" +
                    AffixLineCode(l.affixId, l.value) + "|" + std::to_string(l.value2));
        }
        out.push_back("ARPGI|end");
        return out;
    }

    std::vector<std::string> ImbueOptions(Player* p, uint32 guid)
    {
        std::vector<std::string> out;
        Item* it = FindCandidate(p, guid);
        if (it)
        {
            std::vector<StoredAffix> have = StoredAffixes(guid);
            for (StoredAffix const& a : AllowedAffixes(it))
            {
                bool clash = false;
                for (StoredAffix const& h : have)
                    clash = clash || h.affixId == a.affixId || (a.exclusiveGroup && h.exclusiveGroup == a.exclusiveGroup);
                if (!clash)
                    out.push_back("ARPGI|opt|" + std::to_string(guid) + "|" + std::to_string(a.affixId) + "|" + a.name + "|" +
                        (a.prefix ? "P" : "S") + "|" + AffixLineCode(a.affixId, 0));
            }
        }
        out.push_back("ARPGI|optend|" + std::to_string(guid));
        return out;
    }

    bool Imbue(Player* p, ImbueOp op, uint32 guid, uint32 arg, std::string& out)
    {
        M9Settings const& m = sArpgConfig.Get().m9;
        char const* const opName[] = { "reroll", "raise", "add" };
        auto refuse = [&](std::string const& why)
        {
            out = why;
            Arpg::TestEvents::Record(p->GetGUID().GetCounter(), std::string("imbue refused op=") + opName[int(op)] + " (" + why + ")");
            return false;
        };
        int const need = op == ImbueOp::Reroll ? m.imbueRerollSkill : op == ImbueOp::Raise ? m.imbueRaiseSkill : m.imbueAddSkill;
        if (Enchanting(p) < need)
            return refuse("Enchanting " + std::to_string(need) + " needed.");
        Item* it = FindCandidate(p, guid);
        if (!it)
            return refuse("Pick an affixed item from your bags (not equipped, not a Unique).");
        uint32 const catalyst = op == ImbueOp::Reroll ? LesserCatalyst : op == ImbueOp::Raise ? GreaterCatalyst : GrandCatalyst;
        uint32 const essences = op == ImbueOp::Reroll ? uint32(m.imbueRerollEssences) : 0u;
        if (!p->HasItemCount(catalyst, 1))
            return refuse("A catalyst is needed.");
        if (essences && !p->HasItemCount(Essence, essences))
            return refuse("Not enough essences.");
        std::vector<StoredAffix> have = StoredAffixes(guid);
        std::vector<Core::RolledAffix> lines;
        for (StoredAffix const& h : have)
            lines.push_back({ h.affixId, h.tier, -1.0, h.value, h.value2 });   // every line kept exactly ...
        int const maxTier = MaxAffixTierAtLevel(int(p->GetLevel()));
        std::string what;
        if (op == ImbueOp::Add)
        {
            if (int(lines.size()) >= MaxLines(it))
                return refuse("No free affix line on this item.");
            bool allowed = false;
            for (std::string const& o : ImbueOptions(p, guid))
                allowed = allowed || o.find("|" + std::to_string(guid) + "|" + std::to_string(arg) + "|") != std::string::npos;
            if (!allowed)
                return refuse("That affix can't go on this item.");
            lines.push_back({ arg, std::max(1, maxTier), -1.0 });   // ... the new one rolls
            what = "added affix=" + std::to_string(arg) + " tier=" + std::to_string(std::max(1, maxTier));
        }
        else
        {
            auto line = std::find_if(have.begin(), have.end(), [&](StoredAffix const& h) { return h.position == arg; });
            if (line == have.end())
                return refuse("No such line.");
            size_t const i = size_t(line - have.begin());
            if (op == ImbueOp::Raise)
            {
                if (lines[i].tier >= maxTier)
                    return refuse("Already at the highest tier for your level (T" + std::to_string(maxTier) + ").");
                ++lines[i].tier;
                lines[i].fixedValue = INT32_MIN;   // rolls in the new tier
                lines[i].fixedDamage = 0;
                what = "raised affix=" + std::to_string(lines[i].affixId) + " tier=" + std::to_string(lines[i].tier);
            }
            else
            {
                // Another affix of the same kind (prefix / suffix), same tier, not clashing with the item's other lines.
                std::vector<uint32> pick;
                for (StoredAffix const& a : AllowedAffixes(it))
                {
                    if (a.prefix != line->prefix || a.affixId == line->affixId)
                        continue;
                    bool clash = false;
                    for (StoredAffix const& h : have)
                        if (h.position != line->position)
                            clash = clash || h.affixId == a.affixId || (a.exclusiveGroup && h.exclusiveGroup == a.exclusiveGroup);
                    if (!clash)
                        pick.push_back(a.affixId);
                }
                if (pick.empty())
                    return refuse("Nothing else can roll on that line.");
                lines[i].affixId = pick[urand(0, uint32(pick.size() - 1))];
                lines[i].fixedValue = INT32_MIN;
                lines[i].fixedDamage = 0;
                what = "rerolled line=" + std::to_string(arg) + " affix=" + std::to_string(lines[i].affixId) + " tier=" +
                    std::to_string(lines[i].tier);
            }
        }
        std::string why;
        if (!RewriteAffixes(p, it, lines, why))
            return refuse("Could not imbue (" + why + ").");
        p->DestroyItemCount(catalyst, 1, true);
        if (essences)
            p->DestroyItemCount(Essence, essences, true);
        out = "Imbued.";
        Arpg::TestEvents::Record(p->GetGUID().GetCounter(), std::string("imbue ") + opName[int(op)] + " item=" + std::to_string(guid) +
            " " + what + " catalyst=" + std::to_string(catalyst) + " essences=" + std::to_string(essences));
        return true;
    }
}
