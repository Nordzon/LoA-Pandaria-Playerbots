#include "Loot/Workbench.h"

#include "ArpgConfig.h"
#include "Core/Workbench.h"
#include "Loot/AffixRoller.h"
#include "Loot/Blanks.h"
#include "Loot/Exotic.h"
#include "Loot/GiveItem.h"
#include "Test/TestEvents.h"

#include "DatabaseEnv.h"
#include "DBCStores.h"
#include "Item.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "World.h"

#include <algorithm>
#include <map>
#include <mutex>

namespace
{
    struct Option { uint32 idx; uint32 inv, cls, sub; std::string label; };
    std::mutex g_lock;
    std::map<uint32, std::vector<Option>> g_options;           // skill -> options
    std::map<uint32, std::string> g_family;                    // skill -> material family
    std::map<std::pair<std::string, int>, uint32> g_mats;      // (family, bracket) -> material item

    uint32 const CatalystItems[] = { 0, 700001, 700002, 700003 };   // band -> Lesser / Greater / Grand Catalyst
    uint32 const SalvagedEssence = 700010;
    uint32 const SkillJewelcrafting = 755, SkillEnchanting = 333;

    // m24: gold of an exotic craft (bracket x CopperPerLevel x ExoticCopperMult).
    uint32 ExoticCopper(int bracket)
    {
        Arpg::M9Settings const& m = sArpgConfig.Get().m9;
        return uint32(std::max(1, bracket)) * m.wbCopperPerLevel * uint32(std::max(0, m.wbExoticCopperMult));
    }

    Arpg::Core::WorkbenchRules Rules()
    {
        Arpg::M9Settings const& m = sArpgConfig.Get().m9;
        Arpg::Core::WorkbenchRules r;
        r.baseMaterials = m.wbBaseMaterials;
        r.blueMult = m.wbBlueMult;
        r.epicMultAt60 = m.wbEpicMultAt60;
        r.epicMultAt90 = m.wbEpicMultAt90;
        r.epicFromBracket = m.wbEpicFromBracket;
        r.copperPerLevel = m.wbCopperPerLevel;
        r.blueCatalysts = m.wbBlueCatalysts;
        r.epicCatalysts = m.wbEpicCatalysts;
        r.essenceGreen = m.wbEssenceGreen;
        r.essenceBlue = m.wbEssenceBlue;
        r.essenceEpic = m.wbEssenceEpic;
        return r;
    }

    std::string SkillName(uint32 skill)
    {
        SkillLineEntry const* line = sSkillLineStore.LookupEntry(skill);
        return line ? std::string(line->DisplayName) : std::to_string(skill);
    }

    // The blank this option makes at `quality` in `bracket` (0 = none). Any bracket (m11c, owner: "any bracket"): one
    // above the character's level makes an item it cannot wear yet (alts, auction house, disenchanting).
    uint32 BlankOf(Player* p, Option const& o, uint32 quality, int bracket)
    {
        // The bracket's own blanks, never the next bracket's: blank bracket b is worn from b-9, so level = bracket picks b =
        // bracket (2026-12-13: PickBlankBracket now takes the highest wearable bracket; bracket + 9 would reach the next one).
        int const level = bracket >= 90 ? 90 : std::max(1, bracket);
        uint32 const blank = Arpg::Loot::BlankFor(o.inv, o.cls, o.sub, quality, level, Arpg::Loot::SpecMainStat(p));
        ItemTemplate const* bp = blank ? sObjectMgr->GetItemTemplate(blank) : nullptr;
        // Never a higher bracket's item (owner 2026-12-03: a Level 10 leather helm came out at item level 35 because the
        // lowest real helm was used): a blank of bracket B+10 requires B+1 or more. Nothing here -> "not in this bracket".
        if (bp && int(bp->RequiredLevel) > std::max(1, bracket))
            return 0;
        return bp && bp->Quality == quality ? blank : 0;
    }

    // Skill-up chance (per mille) of the server's recipe colours for a Workbench colour (Core::WorkbenchSkillColour).
    int32 SkillUpChance(int colour)
    {
        switch (colour)
        {
            case 4: return int32(sWorld->getIntConfig(CONFIG_SKILL_CHANCE_ORANGE)) * 10;
            case 3: return int32(sWorld->getIntConfig(CONFIG_SKILL_CHANCE_YELLOW)) * 10;
            case 2: return int32(sWorld->getIntConfig(CONFIG_SKILL_CHANCE_GREEN)) * 10;
            case 1: return int32(sWorld->getIntConfig(CONFIG_SKILL_CHANCE_GREY)) * 10;
            default: return 0;
        }
    }

    bool OptionOf(uint32 skill, uint32 idx, Option& out, std::string& family)
    {
        std::lock_guard<std::mutex> l(g_lock);
        auto it = g_options.find(skill);
        auto f = g_family.find(skill);
        if (it == g_options.end() || f == g_family.end())
            return false;
        family = f->second;
        for (Option const& o : it->second)
            if (o.idx == idx)
            {
                out = o;
                return true;
            }
        return false;
    }

    uint32 MaterialFor(std::string const& family, int bracket)
    {
        std::lock_guard<std::mutex> l(g_lock);
        auto it = g_mats.find({ family, bracket });
        return it == g_mats.end() ? 0 : it->second;
    }
}

namespace Arpg::Loot
{
    std::string LoadWorkbench()
    {
        std::map<uint32, std::vector<Option>> options;
        std::map<uint32, std::string> family;
        std::map<std::pair<std::string, int>, uint32> mats;
        if (QueryResult r = WorldDatabase.Query("SELECT skill, idx, inventory_type, item_class, subclass, label FROM arpg_workbench ORDER BY skill, idx"))
            do
            {
                Field* f = r->Fetch();
                options[f[0].GetUInt16()].push_back({ f[1].GetUInt8(), f[2].GetUInt8(), f[3].GetUInt8(), f[4].GetUInt8(), f[5].GetString() });
            } while (r->NextRow());
        if (QueryResult r = WorldDatabase.Query("SELECT skill, family FROM arpg_workbench_family"))
            do
            {
                Field* f = r->Fetch();
                family[f[0].GetUInt16()] = f[1].GetString();
            } while (r->NextRow());
        if (QueryResult r = WorldDatabase.Query("SELECT family, bracket, item_id FROM arpg_workbench_mat"))
            do
            {
                Field* f = r->Fetch();
                mats[{ f[0].GetString(), int(f[1].GetUInt8()) }] = f[2].GetUInt32();
            } while (r->NextRow());
        size_t n = 0;
        for (auto const& kv : options)
            n += kv.second.size();
        std::lock_guard<std::mutex> l(g_lock);
        g_options = options;
        g_family = family;
        g_mats = mats;
        return std::to_string(n) + " workbench options in " + std::to_string(options.size()) + " professions";
    }

    bool HasWorkbench(uint32 skill)
    {
        std::lock_guard<std::mutex> l(g_lock);
        return g_options.count(skill) != 0;
    }

    std::vector<std::string> WorkbenchData(Player* p, uint32 skill, int wantBracket)
    {
        std::vector<std::string> out;
        std::vector<Option> opts;
        std::string family;
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto it = g_options.find(skill);
            auto f = g_family.find(skill);
            if (it == g_options.end() || f == g_family.end())
                return { "ARPGW|none|" + std::to_string(skill) };
            opts = it->second;
            family = f->second;
        }
        Core::WorkbenchRules const r = Rules();
        int const bracket = Core::WorkbenchPickBracket(wantBracket, int(p->GetLevel()));
        int const have = p->HasSkill(skill) ? int(p->GetSkillValue(skill)) : 0;
        // head: ...|money|ownBracket|skillColour (4 orange .. 1 grey, 0 = skill too low)|essenceHave
        out.push_back("ARPGW|head|" + std::to_string(skill) + "|" + SkillName(skill) + "|" + std::to_string(have) + "|" +
            std::to_string(bracket) + "|" + std::to_string(Core::WorkbenchSkill(bracket)) + "|" + std::to_string(p->GetMoney()) + "|" +
            std::to_string(Core::WorkbenchBracket(int(p->GetLevel()))) + "|" + std::to_string(Core::WorkbenchSkillColour(have, bracket)) +
            "|" + std::to_string(p->GetItemCount(SalvagedEssence)));
        for (Option const& o : opts)
            out.push_back("ARPGW|opt|" + std::to_string(o.idx) + "|" + o.label + "|" + (BlankOf(p, o, 2, bracket) ? "1" : "0") + "|" +
                (BlankOf(p, o, 3, bracket) ? "1" : "0") + "|" + (Core::WorkbenchMaterials(r, 4, bracket) && BlankOf(p, o, 4, bracket) ? "1" : "0"));
        uint32 const mat = MaterialFor(family, bracket);
        for (uint32 q = 2; q <= 4; ++q)
        {
            int const count = Core::WorkbenchMaterials(r, int(q), bracket);
            uint32 const cat = CatalystItems[Core::WorkbenchCatalyst(int(q), bracket)];
            // cost: ...|copper|catalystCount|essence
            out.push_back("ARPGW|cost|" + std::to_string(q) + "|" + std::to_string(mat) + "|" + std::to_string(count) + "|" +
                std::to_string(mat ? p->GetItemCount(mat) : 0) + "|" + std::to_string(cat) + "|" +
                std::to_string(cat ? p->GetItemCount(cat) : 0) + "|" + std::to_string(Core::WorkbenchCopper(r, int(q), bracket)) + "|" +
                std::to_string(cat ? Core::WorkbenchCatalystCount(r, int(q)) : 0) + "|" + std::to_string(Core::WorkbenchEssence(r, int(q), bracket)));
        }
        // m24: exotic gems (Jewelcrafting) / enchants (Enchanting)
        if (skill == SkillJewelcrafting || skill == SkillEnchanting)
        {
            Arpg::M9Settings const& m = sArpgConfig.Get().m9;
            int shownRank = 0;
            std::vector<std::string> exo;
            for (Arpg::Loot::ExoticDef const& d : Arpg::Loot::ExoticDefs())
            {
                Arpg::Loot::ExoticWindow const w = Arpg::Loot::ExoticWindowFor(d.effectIdx, bracket);
                shownRank = w.rank;
                exo.push_back("ARPGW|exo|" + std::to_string(d.effectIdx) + "|" + d.name + "|" + d.label + "|" + std::to_string(w.valueMin) +
                    "|" + std::to_string(w.valueMax) + "|" + std::to_string(w.damageMin) + "|" + std::to_string(w.damageMax) + "|" +
                    std::to_string(d.enchantSlots));
            }
            out.insert(out.end() - 1, "ARPGW|exocost|" + std::to_string(mat) + "|" + std::to_string(m.wbExoticMaterials) + "|" +
                std::to_string(mat ? p->GetItemCount(mat) : 0) + "|" + std::to_string(ExoticCopper(bracket)) + "|" + std::to_string(shownRank));
            out.insert(out.end() - 1, exo.begin(), exo.end());
            if (skill == SkillEnchanting)
                for (uint8 slot = EQUIPMENT_SLOT_START; slot < EQUIPMENT_SLOT_END; ++slot)
                    if (Item* it = p->GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
                        out.insert(out.end() - 1, "ARPGW|worn|" + std::to_string(slot) + "|" + std::to_string(it->GetGUID().GetCounter()) + "|" +
                            std::to_string(it->GetEntry()) + "|" + std::to_string(Arpg::Loot::AffixSlotGroup(it->GetTemplate())));
        }
        out.push_back("ARPGW|end");
        return out;
    }

    bool WorkbenchExotic(Player* p, uint32 skill, int effectIdx, uint32 targetGuid, int wantBracket, std::string& out)
    {
        std::string family;
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto f = g_family.find(skill);
            if (f != g_family.end())
                family = f->second;
        }
        Arpg::Loot::ExoticDef def;
        auto refuse = [&](std::string const& why)
        {
            out = why;
            Arpg::TestEvents::Record(p->GetGUID().GetCounter(), "workbench exotic refused skill=" + std::to_string(skill) + " effect=" +
                std::to_string(effectIdx) + " (" + why + ")");
            return false;
        };
        if ((skill != SkillJewelcrafting && skill != SkillEnchanting) || family.empty())
            return refuse("Only Jewelcrafting and Enchanting make exotics.");
        if (!Arpg::Loot::ExoticByIdx(effectIdx, def))
            return refuse("No such exotic.");
        int const bracket = Core::WorkbenchPickBracket(wantBracket, int(p->GetLevel()));
        int const need = Core::WorkbenchSkill(bracket);
        int const have = p->HasSkill(skill) ? int(p->GetSkillValue(skill)) : 0;
        Arpg::M9Settings const& m = sArpgConfig.Get().m9;
        uint32 const mat = MaterialFor(family, bracket);
        uint32 const count = uint32(m.wbExoticMaterials);
        uint32 const copper = ExoticCopper(bracket);
        Item* target = nullptr;
        if (skill == SkillEnchanting)
        {
            target = p->GetItemByGuid(ObjectGuid(HighGuid::Item, targetGuid));
            if (!target)
                return refuse("Pick an item to enchant.");
            if (!Arpg::Loot::ExoticEnchantFits(effectIdx, target))
                return refuse("Not on this slot.");
        }
        if (have < need)
            return refuse(SkillName(skill) + " " + std::to_string(need) + " needed (you have " + std::to_string(have) + ").");
        if (!mat)
            return refuse("Not in this bracket.");
        if (!p->HasItemCount(mat, count))
            return refuse("Not enough materials.");
        if (!p->HasEnoughMoney(uint64(copper)))
            return refuse("Not enough gold.");
        Arpg::Loot::ExoticRoll roll;
        if (!Arpg::Loot::RollExotic(effectIdx, bracket, roll))
            return refuse("Nothing to roll for that exotic.");
        bool mailed = false;
        if (skill == SkillJewelcrafting)
        {
            if (!Arpg::Loot::MakeExoticGem(p, roll, mailed))
                return refuse("Could not make the gem.");
        }
        else if (!Arpg::Loot::ApplyExoticEnchant(p, target, roll, out))
            return refuse(out);
        p->DestroyItemCount(mat, count, true);
        p->ModifyMoney(-int64(copper));
        int const colour = Core::WorkbenchSkillColour(have, bracket);
        bool const skillUp = p->UpdateSkillPro(uint16(skill), SkillUpChance(colour), sWorld->getIntConfig(CONFIG_SKILL_GAIN_CRAFTING));
        out = skill == SkillJewelcrafting ? "Gem cut." : "Enchanted.";
        Arpg::TestEvents::Record(p->GetGUID().GetCounter(), "workbench exotic skill=" + std::to_string(skill) + " effect=" + def.effect +
            " bracket=" + std::to_string(bracket) + " rank=" + std::to_string(roll.rank) + " value=" + std::to_string(roll.value) +
            " damage=" + std::to_string(roll.damage) + " materials=" + std::to_string(count) + "x" + std::to_string(mat) + " copper=" +
            std::to_string(copper) + (target ? " target=" + std::to_string(targetGuid) : std::string()) + (skillUp ? " skillup" : "") +
            (mailed ? " mailed" : ""));
        return true;
    }

    bool WorkbenchCraft(Player* p, uint32 skill, uint32 idx, uint32 quality, int wantBracket, std::string& out)
    {
        Option o;
        std::string family;
        if (!OptionOf(skill, idx, o, family))
        {
            out = "Nothing to make there.";
            return false;
        }
        Core::WorkbenchRules const r = Rules();
        int const bracket = Core::WorkbenchPickBracket(wantBracket, int(p->GetLevel()));
        int const need = Core::WorkbenchSkill(bracket);
        int const have = p->HasSkill(skill) ? int(p->GetSkillValue(skill)) : 0;
        int const count = Core::WorkbenchMaterials(r, int(quality), bracket);
        uint32 const mat = MaterialFor(family, bracket);
        uint32 const cat = CatalystItems[Core::WorkbenchCatalyst(int(quality), bracket)];
        uint32 const copper = Core::WorkbenchCopper(r, int(quality), bracket);
        uint32 const catCount = cat ? uint32(Core::WorkbenchCatalystCount(r, int(quality))) : 0;
        uint32 const essence = uint32(Core::WorkbenchEssence(r, int(quality), bracket));
        uint32 const blank = quality >= 2 && quality <= 4 ? BlankOf(p, o, quality, bracket) : 0;
        auto refuse = [&](std::string const& why)
        {
            out = why;
            Arpg::TestEvents::Record(p->GetGUID().GetCounter(), "workbench refused skill=" + std::to_string(skill) + " option=" +
                std::to_string(idx) + " quality=" + std::to_string(quality) + " (" + why + ")");
            return false;
        };
        if (have < need)
            return refuse(SkillName(skill) + " " + std::to_string(need) + " needed (you have " + std::to_string(have) + ").");
        if (!count || !blank || !mat)
            return refuse("Not in this bracket" + std::string(quality == 4 ? " (epics from level 60)" : "") + ".");
        if (!p->HasItemCount(mat, uint32(count)))
            return refuse("Not enough materials.");
        if (cat && !p->HasItemCount(cat, catCount))
            return refuse(std::to_string(catCount) + " catalysts are needed.");
        if (essence && !p->HasItemCount(SalvagedEssence, essence))
            return refuse(std::to_string(essence) + " Salvaged Essence needed.");
        if (!p->HasEnoughMoney(uint64(copper)))
            return refuse("Not enough gold.");
        p->DestroyItemCount(mat, uint32(count), true);
        if (cat)
            p->DestroyItemCount(cat, catCount, true);
        if (essence)
            p->DestroyItemCount(SalvagedEssence, essence, true);
        p->ModifyMoney(-int64(copper));
        // Skill-up like a recipe of the bracket's colour (m11c, owner: "craft in different brackets for skill exp").
        int const colour = Core::WorkbenchSkillColour(have, bracket);
        bool const skillUp = p->UpdateSkillPro(uint16(skill), SkillUpChance(colour), sWorld->getIntConfig(CONFIG_SKILL_GAIN_CRAFTING));
        int const after = p->HasSkill(skill) ? int(p->GetSkillValue(skill)) : 0;
        bool mailed = false;
        Item* item = Arpg::Loot::GiveItem(p, blank, 1, 0, "Workbench", mailed, true);
        out = item ? "Crafted." : "Could not make the item.";
        Arpg::TestEvents::Record(p->GetGUID().GetCounter(), "workbench crafted skill=" + std::to_string(skill) + " option=" +
            std::to_string(idx) + " quality=" + std::to_string(quality) + " bracket=" + std::to_string(bracket) + " item=" +
            std::to_string(blank) + " materials=" + std::to_string(count) + "x" + std::to_string(mat) + " catalyst=" +
            std::to_string(cat) + "x" + std::to_string(catCount) + " essence=" + std::to_string(essence) + " copper=" +
            std::to_string(copper) + " colour=" + std::to_string(colour) + " skill=" + std::to_string(have) + "->" +
            std::to_string(after) + (skillUp ? " skillup" : "") + (mailed ? " mailed" : ""));
        return item != nullptr;
    }
}
