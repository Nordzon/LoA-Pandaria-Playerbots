// .arpg commands. Every command takes an explicit character name (works over SOAP, which has no selected target).
#include "Character/Difficulty.h"
#include "Core/Difficulty.h"
#include "Items/Stacks.h"
#include "Items/Binding.h"
#include "Character/AccountProfessions.h"
#include "Character/AltCatchUp.h"
#include "Character/Bodyguard.h"
#include "Loot/Workbench.h"
#include "Loot/Exotic.h"
#include "Loot/ItemLocks.h"
#include "Loot/Stations.h"
#include "Character/Vows.h"
#include "Character/WarlockTank.h"
#include "Character/ShieldGuard.h"
#include "Loot/DamageWards.h"
#include "Loot/SpellMight.h"
#include "Loot/Imbue.h"
#include "Character/ProfessionGuard.h"
#include "Character/ProfessionShop.h"
#include "Character/Gathering.h"
#include "Character/LevelNodes.h"
#include "Loot/LootPet.h"
#include "Opcodes.h"
#include "Vehicle.h"
#include "ArpgConfig.h"
#include "ArpgHooks.h"
#include "Scaling/WorldScaling.h"
#include "Test/TestEvents.h"
#include "Loot/Budget.h"
#include "Loot/NativeEnchants.h"
#include "Loot/AffixRoller.h"
#include "Loot/AffixStats.h"
#include "Loot/AffixEffects.h"
#include "Loot/ZoneLevels.h"
#include "Loot/Substitution.h"
#include "Loot/BossPity.h"
#include "Loot/Crafting.h"
#include "Loot/LootFilter.h"
#include "Loot/LootPet.h"
#include "Loot/Uniques.h"
#include "Loot/UniqueEffects.h"
#include "Monsters/Champions.h"
#include "Monsters/Superuniques.h"
#include "Monsters/Mechanics.h"
#include "Monsters/Lob.h"
#include "Loot/Potions.h"
#include "Paragon/Paragon.h"
#include "Dungeons/InstanceScaling.h"
#include "Dungeons/LfgSolo.h"
#include "Dungeons/BossSkills.h"
#include "World/Farm.h"
#include "World/QuestCredit.h"
#include "World/EscortPace.h"
#include "ScriptedCreature.h"
#include "ScriptedEscortAI.h"
#include "SmartAI.h"
#include "World/QuestBreadcrumbs.h"
#include "World/FlightCatchUp.h"
#include "Loot/ZoneLevels.h"

#include "Bag.h"
#include "Item.h"

#include "ObjectMgr.h"
#include "QuestDef.h"
#include "SpellHistory.h"
#include "TemporarySummon.h"
#include "Character/AnyWeapon.h"
#include "Character/SwingLog.h"
#include "Character/AnyWeaponSkills.h"
#include "Character/IndoorMounts.h"
#include "Character/StartQuests.h"
#include "Character/StartReputation.h"
#include "Loot/Salvage.h"
#include "Loot/MountShop.h"
#include "Bots/BotItemScore.h"
#include "Loot/AuctionRolls.h"
#include "Loot/LootBeam.h"
#include "Loot/Blanks.h"
#include "Loot/QuestChainRewards.h"
#include "Loot/QuestEssence.h"
#include "Character/DeathKnight.h"
#include "Character/Enhancement.h"
#include "Character/ShieldRogue.h"
#include "Commands/M9Commands.h"
#include "Charms/Charms.h"
#include "World/Shrines.h"
#include "Dungeons/Rifts.h"
#include "Dungeons/Gauntlet.h"
#include "Group.h"
#include "GroupMgr.h"
#include "StatsWeightCalculator.h"
#include <map>

#include "CellImpl.h"
#include "CinematicMgr.h"
#include "GameObject.h"
#include "LootMgr.h"
#include "Map.h"
#include "MapManager.h"
#include <algorithm>
#include "Chat.h"
#include "Creature.h"
#include "DatabaseEnv.h"
#include "DBCStores.h"
#include "Spell.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "ObjectAccessor.h"
#include "Formulas.h"
#include "Player.h"
#include "ReputationMgr.h"
#include "GossipDef.h"
#include "ScriptMgr.h"
#include "Log.h"
#include "World.h"
#include "WorldSession.h"
#include "WorldPacket.h"
#include "Opcodes.h"

#include <cctype>
#include <chrono>
#include <cstdlib>
#include <array>
#include <cmath>
#include <list>
#include <sstream>
#include <vector>
#include "AuctionHouseMgr.h"
#include "DynamicObject.h"
#include "AreaTrigger.h"
#include "SpellMgr.h"
#include "Core/GroundShapes.h"
#include "Monsters/GroundArt.h"

namespace
{
    std::vector<std::string> Tokens(char const* args)
    {
        std::vector<std::string> out;
        if (!args)
            return out;
        std::istringstream in(args);
        std::string t;
        while (in >> t)
            out.push_back(t);
        return out;
    }

    bool IsNameLike(std::string const& s)
    {
        if (s.empty() || s.size() > 12)
            return false;
        for (char ch : s)
            if (!std::isalpha(static_cast<unsigned char>(ch)))
                return false;
        return true;
    }

    bool IsSpotLike(std::string const& s)
    {
        if (s.empty() || s.size() > 48)
            return false;
        for (char ch : s)
            if (!(std::islower(static_cast<unsigned char>(ch)) || std::isdigit(static_cast<unsigned char>(ch)) || ch == '-'))
                return false;
        return true;
    }

    std::string NormalizeName(std::string s)
    {
        for (size_t i = 0; i < s.size(); ++i)
            s[i] = char(i == 0 ? std::toupper(static_cast<unsigned char>(s[i])) : std::tolower(static_cast<unsigned char>(s[i])));
        return s;
    }

    // ---- stat probe for .arpg test equip/unequip (m2 4.1d) ----
    // Order: str agi int spi sta crit haste hit exp mastery dodge parry
    constexpr size_t kProbeStats = 12;
    using StatVec = std::array<int64, kProbeStats>;
    char const* const kProbeNames[kProbeStats] = { "str", "agi", "int", "spi", "sta", "crit", "haste", "hit", "exp", "mastery", "dodge", "parry" };

    int ProbeIndex(uint32 itemMod)
    {
        switch (itemMod)
        {
            case ITEM_MOD_STRENGTH: return 0; case ITEM_MOD_AGILITY: return 1; case ITEM_MOD_INTELLECT: return 2;
            case ITEM_MOD_SPIRIT: return 3; case ITEM_MOD_STAMINA: return 4;
            case ITEM_MOD_CRIT_RATING: case ITEM_MOD_CRIT_MELEE_RATING: return 5;
            case ITEM_MOD_HASTE_RATING: case ITEM_MOD_HASTE_MELEE_RATING: return 6;
            case ITEM_MOD_HIT_RATING: case ITEM_MOD_HIT_MELEE_RATING: return 7;
            case ITEM_MOD_EXPERTISE_RATING: return 8; case ITEM_MOD_MASTERY_RATING: return 9;
            case ITEM_MOD_DODGE_RATING: return 10; case ITEM_MOD_PARRY_RATING: return 11;
            default: return -1;
        }
    }

    // What the character has now: flat main stats (item stats are BASE_VALUE, enchants TOTAL_VALUE), rating fields.
    StatVec Snapshot(Player* p)
    {
        StatVec v{};
        UnitMods const mods[5] = { UNIT_MOD_STAT_STRENGTH, UNIT_MOD_STAT_AGILITY, UNIT_MOD_STAT_INTELLECT, UNIT_MOD_STAT_SPIRIT, UNIT_MOD_STAT_STAMINA };
        for (int i = 0; i < 5; ++i)
            v[i] = int64(std::lround(p->GetModifierValue(mods[i], BASE_VALUE) + p->GetModifierValue(mods[i], TOTAL_VALUE)));
        CombatRating const crs[7] = { CR_CRIT_MELEE, CR_HASTE_MELEE, CR_HIT_MELEE, CR_EXPERTISE, CR_MASTERY, CR_DODGE, CR_PARRY };
        for (int i = 0; i < 7; ++i)
            v[5 + i] = int64(p->GetUInt32Value(PLAYER_FIELD_COMBAT_RATINGS + crs[i]));
        return v;
    }

    // What the item should add: its own template stats + all its affix stat lines (native ones included).
    StatVec ItemTotals(Item const* item)
    {
        StatVec v{};
        if (!item)
            return v;
        ItemTemplate const* proto = item->GetTemplate();
        for (uint8 i = 0; i < MAX_ITEM_PROTO_STATS; ++i)
        {
            int idx = ProbeIndex(proto->ItemStat[i].ItemStatType);
            if (idx >= 0)
                v[idx] += item->GetStatValue(i);
        }
        for (Arpg::Loot::StatLine const& sl : Arpg::Loot::ItemStatLines(item->GetGUID().GetCounter(), true))
        {
            int idx = ProbeIndex(sl.stat);
            if (idx >= 0)
                v[idx] += sl.value;
        }
        return v;
    }

    // " | str d=+12 e=+12 ... | match=yes": measured change vs expected change, for every stat that moved or should have.
    std::string CompareStats(StatVec const& before, StatVec const& after, StatVec const& expected)
    {
        std::string out;
        bool match = true;
        for (size_t i = 0; i < kProbeStats; ++i)
        {
            int64 d = after[i] - before[i];
            if (!d && !expected[i])
                continue;
            if (d - expected[i] > 1 || expected[i] - d > 1)
                match = false;
            out += " | " + std::string(kProbeNames[i]) + " d=" + (d >= 0 ? "+" : "") + std::to_string(d) +
                " e=" + (expected[i] >= 0 ? "+" : "") + std::to_string(expected[i]);
        }
        return out + (match ? " | match=yes" : " | match=NO");
    }

    bool Fail(ChatHandler* handler, std::string const& msg)
    {
        handler->PSendSysMessage("error: %s", msg.c_str());
        handler->SetSentErrorMessage(true);
        return false;
    }
}

class arpg_commandscript : public CommandScript
{
public:
    arpg_commandscript() : CommandScript("arpg_commandscript") { }

    std::vector<ChatCommand> GetCommands() const override
    {
        using Trinity::ChatCommands::Console;
        static std::vector<ChatCommand> configTable =
        {
            { "set",   &HandleConfigSet,  rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "reset", &HandleConfigReset, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
        };
        static std::vector<ChatCommand> nodesTable =
        {
            { "list",     &HandleNodesList,     rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "loot",     &HandleNodesLoot,     rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "material", &HandleNodesMaterial, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
        };
        static std::vector<ChatCommand> testTable =
        {
            { "setup",    &HandleTestSetup,    rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "learnall", &HandleTestLearnAll, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "professions", &HandleTestProfessions, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "unlearnskill", &HandleTestUnlearnSkill, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "abandon", &HandleTestAbandon, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "gonear",  &HandleTestGoNear,  rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "escort",  &HandleTestEscort,  rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "usego",   &HandleTestUseGo,   rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "npcnear", &HandleTestNpcNear, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "click",   &HandleTestClick,   rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "gossip",  &HandleTestGossip,  rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "startrep", &HandleTestStartRep, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "taxi",    &HandleTestTaxi,    rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "sheet",   &HandleTestSheet,   rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "turnin",  &HandleTestTurnIn,  rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "questcredit", &HandleTestQuestCredit, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "height",   &HandleTestHeight,   rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "profshop", &HandleTestProfShop, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "glyphshop", &HandleTestGlyphShop, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "mountcast", &HandleTestMountCast, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "indoormount", &HandleTestIndoorMount, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "spell", &HandleTestSpell, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "setskill", &HandleTestSetSkill, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "ahpreview", &HandleTestAhPreview, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "heal",     &HandleTestHeal,     rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "hurt",     &HandleTestHurt,     rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "casttime", &HandleTestCastTime, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "follower", &HandleTestFollower, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "aura",     &HandleTestAura,     rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "step",     &HandleTestStep,     rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "gather",   &HandleTestGather,   rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "materials", &HandleTestMaterials, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "nexttier", &HandleTestNextTier, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "craftrange", &HandleTestCraftRange, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "disenchant", &HandleTestDisenchant, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "catchup",  &HandleTestCatchUp,  rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "weapons",  &HandleTestWeapons,  rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "malefic",  &HandleTestMalefic,  rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "ward",     &HandleTestWard,     rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "purples",  &HandleTestPurples,  rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "bolt",     &HandleTestBolt,     rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "shield",   &HandleTestShield,   rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "unitstate", &HandleTestUnitState, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "flightdump", &HandleTestFlightDump, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "swingreset", &HandleTestSwingReset, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "questreward", &HandleTestQuestReward, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "rarescan", &HandleTestRareScan, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "accountprof", &HandleTestAccountProf, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "altlevel",    &HandleTestAltLevel,    rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "alttaxi",     &HandleTestAltTaxi,     rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "spellreq", &HandleTestSpellReq, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "questproxy", &HandleTestQuestProxy, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "cantake",  &HandleTestCanTake,  rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "visual",   &HandleTestVisual,   rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "entries",  &HandleTestEntries,  rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "beams",    &HandleTestBeams,    rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "lootpreview", &HandleTestLootPreview, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "count",    &HandleTestCount,    rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "salvage",  &HandleTestSalvage,  rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "mount",    &HandleTestMount,    rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "botscore", &HandleTestBotScore, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "planscore", &HandleTestPlanScore, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "ah",       &HandleTestAh,       rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "money",    &HandleTestMoney,    rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "sell",     &HandleTestSell,     rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "relog",    &HandleTestRelog,    rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "bot",      &HandleTestBot,      rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "party",    &HandleTestParty,    rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "events",   &HandleTestEvents,   rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "marker",   &HandleTestMarker,   rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "shape",    &HandleTestShape,    rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "pack",     &HandleTestPack,     rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "give",     &HandleTestGive,     rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "clearbags", &HandleTestClearBags, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "fillbags", &HandleTestFillBags, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "debuff",   &HandleTestDebuff,   rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "equip",    &HandleTestEquip,    rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "unequip",  &HandleTestUnequip,  rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "probeitem", &HandleTestProbeItem, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "strike",   &HandleTestStrike,   rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "struck",   &HandleTestStruck,   rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "corpse",   &HandleTestCorpse,   rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "opencorpse", &HandleTestOpenCorpse, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "questlog", &HandleTestQuestLog, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "questessence", &HandleTestQuestEssence, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "charge",   &HandleTestCharge,   rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "petattack", &HandleTestPetAttack, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "killxp",   &HandleTestKillXp,   rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "respawn",  &HandleTestRespawn,  rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "effect",   &HandleTestEffect,   rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "procline", &HandleTestProcLine, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "xp",       &HandleTestXp,       rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "suffixprobe", &HandleTestSuffixProbe, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "unique",   &HandleTestUnique,   rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "craft",    &HandleTestCraft,    rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "uniquepower", &HandleTestUniquePower, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "uniquedrop", &HandleTestUniqueDrop, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "potion",   &HandleTestPotion,   rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
        };
        static std::vector<ChatCommand> scaleTable =
        {
            { "probe", &HandleScaleProbe, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "combat", &HandleScaleCombat, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
        };
        static std::vector<ChatCommand> lootTable =
        {
            { "budget",   &HandleLootBudget,   rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "enchants", &HandleLootEnchants, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "last",     &HandleLootLast,     rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "applied",  &HandleLootApplied,  rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "effects",  &HandleLootEffects,  rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "substitute", &HandleLootSubstitute, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "isboss",   &HandleLootIsBoss,   rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
        };
        static std::vector<ChatCommand> pityTable =
        {
            { "info", &HandlePityInfo, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "set",  &HandlePitySet,  rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
        };
        static std::vector<ChatCommand> championTable =
        {
            { "make", &HandleChampionMake, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "camp", &HandleChampionCamp, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "eligible", &HandleChampionEligible, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "info", &HandleChampionInfo, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "clear",  &HandleChampionClear,  rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "kill", &HandleChampionKill, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "loot", &HandleChampionLoot, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "strike", &HandleChampionStrike, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
        };
        static std::vector<ChatCommand> superuniqueTable =
        {
            { "spawn", &HandleSuperuniqueSpawn, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "mechanic",  &HandleSuperuniqueMechanic,  rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "interrupt", &HandleSuperuniqueInterrupt, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "cc", &HandleSuperuniqueCc, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "next",  &HandleSuperuniqueNext,  rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "info",  &HandleSuperuniqueInfo,  rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "dry",   &HandleSuperuniqueDry,   rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "kill",  &HandleSuperuniqueKill,  rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "loot",  &HandleSuperuniqueLoot,  rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "fight", &HandleSuperuniqueFight, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
        };
        static std::vector<ChatCommand> lobTable =
        {
            { "preview", &HandleLobPreview, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "throw",   &HandleLobThrow,   rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "info",    &HandleLobInfo,    rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
        };
        static std::vector<ChatCommand> warlockTable =
        {
            { "siphon", &HandleWarlockSiphon, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "info",     &HandleWarlockInfo,     rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "soulfire", &HandleWarlockSoulFire, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "imp",      &HandleWarlockImp,      rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "threat",   &HandleWarlockThreat,   rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
        };
        static std::vector<ChatCommand> paragonTable =
        {
            { "info", &HandleParagonInfo, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "set",  &HandleParagonSet,  rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "xp",   &HandleParagonXp,   rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "spend",  &HandleParagonSpend,  rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "respec", &HandleParagonRespec, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "data",   &HandleParagonData,   rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
        };
        // .paragon - the player's own Paragon (ArpgUI addon talks through these); every account has the help permission.
        static std::vector<ChatCommand> playerParagonTable =
        {
            { "data",   &HandleMyParagonData,   rbac::RBAC_PERM_COMMAND_HELP, Console::No },
            { "info",   &HandleMyParagonInfo,   rbac::RBAC_PERM_COMMAND_HELP, Console::No },
            { "spend",  &HandleMyParagonSpend,  rbac::RBAC_PERM_COMMAND_HELP, Console::No },
            { "respec", &HandleMyParagonRespec, rbac::RBAC_PERM_COMMAND_HELP, Console::No },
        };
        static std::vector<ChatCommand> dungeonTable =
        {
            { "info",  &HandleDungeonInfo,  rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "level", &HandleDungeonLevel, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "reset", &HandleDungeonReset, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "boss",  &HandleDungeonBoss,  rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
        };
        static std::vector<ChatCommand> filterTable =
        {
            { "list",   &HandleFilterList,   rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "add",    &HandleFilterAdd,    rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "remove", &HandleFilterRemove, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "move",   &HandleFilterMove,   rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "reset",  &HandleFilterReset,  rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "data",   &HandleFilterData,   rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "upgradecheck", &HandleFilterUpgradeCheck, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "toggle", &HandleFilterToggle, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "presets", &HandleFilterPresets, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "sources", &HandleFilterSources, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "copy",   &HandleFilterCopy,   rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
        };
        static std::vector<ChatCommand> lootpetTable =
        {
            { "on",   &HandleLootPetOn,   rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "off",  &HandleLootPetOff,  rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "info", &HandleLootPetInfo, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "model", &HandleLootPetModel, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
        };
        // .lootpet / .lootfilter - the player's own (ArpgUI talks through these); every account has the help permission.
        static std::vector<ChatCommand> playerLootPetTable =
        {
            { "on",   &HandleMyLootPetOn,   rbac::RBAC_PERM_COMMAND_HELP, Console::No },
            { "off",  &HandleMyLootPetOff,  rbac::RBAC_PERM_COMMAND_HELP, Console::No },
            { "data", &HandleMyLootPetData, rbac::RBAC_PERM_COMMAND_HELP, Console::No },
        };
        static std::vector<ChatCommand> playerFilterTable =
        {
            { "data",   &HandleMyFilterData,   rbac::RBAC_PERM_COMMAND_HELP, Console::No },
            { "add",    &HandleMyFilterAdd,    rbac::RBAC_PERM_COMMAND_HELP, Console::No },
            { "remove", &HandleMyFilterRemove, rbac::RBAC_PERM_COMMAND_HELP, Console::No },
            { "move",   &HandleMyFilterMove,   rbac::RBAC_PERM_COMMAND_HELP, Console::No },
            { "reset",  &HandleMyFilterReset,  rbac::RBAC_PERM_COMMAND_HELP, Console::No },
            { "toggle", &HandleMyFilterToggle, rbac::RBAC_PERM_COMMAND_HELP, Console::No },
            { "presets", &HandleMyFilterPresets, rbac::RBAC_PERM_COMMAND_HELP, Console::No },
            { "sources", &HandleMyFilterSources, rbac::RBAC_PERM_COMMAND_HELP, Console::No },
            { "copy",   &HandleMyFilterCopy,   rbac::RBAC_PERM_COMMAND_HELP, Console::No },
        };
        static std::vector<ChatCommand> blankTable =
        {
            { "for",  &HandleBlankFor,  rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "stats",  &HandleBlankStats,  rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "buy",  &HandleBlankBuy,  rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
        };
        static std::vector<ChatCommand> dkTable =
        {
            { "info", &HandleDkInfo, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "skip", &HandleDkSkip, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "weapon", &HandleDkWeapon, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
        };
        static std::vector<ChatCommand> shamanTable =
        {
            { "weapon", &HandleShamanWeapon, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "shield", &HandleShamanShield, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "lavalash", &HandleShamanLavaLash, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "flametongue", &HandleShamanFlametongue, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
        };
        static std::vector<ChatCommand> rogueTable =
        {
            { "shield", &HandleRogueShield, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "cast",   &HandleRogueCast,   rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
        };
        static std::vector<ChatCommand> questChainTable =
        {
            { "info",   &HandleQuestChainInfo,   rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "reward", &HandleQuestChainReward, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "skip",   &HandleQuestChainSkip,   rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "forget", &HandleQuestChainForget, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
        };
        static std::vector<ChatCommand> imbueTable =
        {
            { "data",    &HandleImbueData,    rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "options", &HandleImbueOptions, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "reroll",  &HandleImbueReroll,  rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "raise",   &HandleImbueRaise,   rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "add",     &HandleImbueAdd,     rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
        };
        static std::vector<ChatCommand> workbenchTable =
        {
            { "data",  &HandleWorkbenchData,  rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "craft", &HandleWorkbenchCraft, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "disenchant", &HandleWorkbenchDisenchant, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "exotic", &HandleWorkbenchExotic, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "exoticinfo", &HandleWorkbenchExoticInfo, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "socket", &HandleWorkbenchSocket, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "procinfo", &HandleWorkbenchProcInfo, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
        };
        static std::vector<ChatCommand> arpgTable =
        {
            { "blank",   blankTable,      rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "lfgsolo", &HandleArpgLfgSolo, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "difficulty", &HandleArpgDifficulty, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "lfgtank", &HandleArpgLfgTank, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "questchain", questChainTable, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "dk",      dkTable,         rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "rogue",   rogueTable,      rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "shaman",  shamanTable,     rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "charm",   Arpg::Commands::CharmTable(),  rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "shrine",  Arpg::Commands::ShrineTable(), rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "station", Arpg::Commands::StationTable(), rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "vow",     Arpg::Commands::VowTable(), rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "stacks",  Arpg::Commands::StackTable(), rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "goblin",  Arpg::Commands::GoblinTable(), rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "gauntlet", Arpg::Commands::GauntletTable(), rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "rift",    Arpg::Commands::RiftTable(),   rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "lootpet", lootpetTable,   rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "filter",  filterTable,    rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "dungeon", dungeonTable,   rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "paragon", paragonTable,   rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "nodes", nodesTable, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "superunique", superuniqueTable, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "lob", lobTable, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "warlock", warlockTable, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "workbench", workbenchTable, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "imbue", imbueTable, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "champion", championTable,  rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "loot",    lootTable,       rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "pity",    pityTable,       rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "version", &HandleVersion,  rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "progress", &HandleProgress, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "lock", &HandleArpgLock, rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "reload",  &HandleReload,   rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "farm",    &HandleFarm,     rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "config",  configTable,     rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "test",    testTable,       rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "scale",   scaleTable,      rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
        };
        // .ahinfo data <itemId> <suffixId> <buyout> - affix lines of an auction house item (ArpgUI auction tooltip)
        static std::vector<ChatCommand> playerAhInfoTable =
        {
            { "data", &HandleMyAhInfoData, rbac::RBAC_PERM_COMMAND_HELP, Console::No },
        };
        // .lootinfo data - affix lines of the open loot window's items (ArpgUI shows them on the loot tooltip)
        static std::vector<ChatCommand> playerLootInfoTable =
        {
            { "data", &HandleMyLootInfoData, rbac::RBAC_PERM_COMMAND_HELP, Console::No },
        };
        // .cdr data (.cooldown is a core GM command) - the character's cooldown reduction for ArpgUI's spell tooltips (m66)
        static std::vector<ChatCommand> playerCooldownTable =
        {
            { "data", &HandleMyCooldownData, rbac::RBAC_PERM_COMMAND_HELP, Console::No },
        };
        // .siphon data - Demonic Siphon numbers for ArpgUI's tooltip (m20b, owner 2026-12-08)
        static std::vector<ChatCommand> playerSiphonTable =
        {
            { "data", &HandleMySiphonData, rbac::RBAC_PERM_COMMAND_HELP, Console::No },
        };
        static std::vector<ChatCommand> playerProfessionsTable =
        {
            { "data", &HandleMyProfessionsData, rbac::RBAC_PERM_COMMAND_HELP, Console::No },
            { "abandon", &HandleMyProfessionsAbandon, rbac::RBAC_PERM_COMMAND_HELP, Console::No },
        };
        // .workbench data <skill> / craft <skill> <option> <quality> - ArpgUI Workbench window (m11-crafting)
        // .imbue data | options <item> | reroll <item> <line> | raise <item> <line> | add <item> <affix> - ArpgUI Imbue window
        static std::vector<ChatCommand> playerImbueTable =
        {
            { "data",    &HandleMyImbueData,    rbac::RBAC_PERM_COMMAND_HELP, Console::No },
            { "options", &HandleMyImbueOptions, rbac::RBAC_PERM_COMMAND_HELP, Console::No },
            { "reroll",  &HandleMyImbueReroll,  rbac::RBAC_PERM_COMMAND_HELP, Console::No },
            { "raise",   &HandleMyImbueRaise,   rbac::RBAC_PERM_COMMAND_HELP, Console::No },
            { "add",     &HandleMyImbueAdd,     rbac::RBAC_PERM_COMMAND_HELP, Console::No },
        };
        // .vow data / swear <slot 1|2> <vowId|0> - ArpgUI Vow window (m17b-vows-more)
        static std::vector<ChatCommand> playerVowTable =
        {
            { "data",  &HandleMyVowData,  rbac::RBAC_PERM_COMMAND_HELP, Console::No },
            { "swear", &HandleMyVowSwear, rbac::RBAC_PERM_COMMAND_HELP, Console::No },
        };
        static std::vector<ChatCommand> playerWorkbenchTable =
        {
            { "data",  &HandleMyWorkbenchData,  rbac::RBAC_PERM_COMMAND_HELP, Console::No },
            { "craft", &HandleMyWorkbenchCraft, rbac::RBAC_PERM_COMMAND_HELP, Console::No },
            { "exotic", &HandleMyWorkbenchExotic, rbac::RBAC_PERM_COMMAND_HELP, Console::No },
        };
        // .alertrange set <alert> <leave> - ArpgUI alert distances for this character (m10-unique-alert)
        static std::vector<ChatCommand> playerAlertRangeTable =
        {
            { "set", &HandleMyAlertRange, rbac::RBAC_PERM_COMMAND_HELP, Console::No },
        };
        static std::vector<ChatCommand> commandTable =
        {
            { "arpg",    arpgTable,       rbac::RBAC_PERM_COMMAND_DEBUG, Console::Yes },
            { "alertrange", playerAlertRangeTable, rbac::RBAC_PERM_COMMAND_HELP, Console::No },
            { "workbench", playerWorkbenchTable, rbac::RBAC_PERM_COMMAND_HELP, Console::No },
            { "vow", playerVowTable, rbac::RBAC_PERM_COMMAND_HELP, Console::No },
            { "imbue", playerImbueTable, rbac::RBAC_PERM_COMMAND_HELP, Console::No },
            { "paragon", playerParagonTable, rbac::RBAC_PERM_COMMAND_HELP, Console::No },
            { "lootpet", playerLootPetTable, rbac::RBAC_PERM_COMMAND_HELP, Console::No },
            { "lootfilter", playerFilterTable, rbac::RBAC_PERM_COMMAND_HELP, Console::No },
            { "professions", playerProfessionsTable, rbac::RBAC_PERM_COMMAND_HELP, Console::No },
            { "lootinfo", playerLootInfoTable, rbac::RBAC_PERM_COMMAND_HELP, Console::No },
            { "siphon", playerSiphonTable, rbac::RBAC_PERM_COMMAND_HELP, Console::No },
            { "cdr", playerCooldownTable, rbac::RBAC_PERM_COMMAND_HELP, Console::No },
            { "lfgsolo", &HandleMyLfgSolo, rbac::RBAC_PERM_COMMAND_HELP, Console::No },
            { "difficulty", &HandleMyDifficulty, rbac::RBAC_PERM_COMMAND_HELP, Console::No },
            { "lfgtank", &HandleMyLfgTank, rbac::RBAC_PERM_COMMAND_HELP, Console::No },
            { "ahinfo", playerAhInfoTable, rbac::RBAC_PERM_COMMAND_HELP, Console::No },
            { "procinfo", &HandleMyProcInfo, rbac::RBAC_PERM_COMMAND_HELP, Console::No },
            { "lock", &HandleMyLock, rbac::RBAC_PERM_COMMAND_HELP, Console::No },
        };
        return commandTable;
    }

    // .arpg progress <text>   (owner 2026-11-26) prints "[ARPG] <text>" in the worldserver console and Server.log: the test
    // runner reports each GM test file there, so the owner can follow a run in the server window.
    static bool HandleProgress(ChatHandler* handler, char const* args)
    {
        std::string text = args ? args : "";
        TC_LOG_INFO("server.worldserver", "[ARPG] %s", text.c_str());
        handler->SendSysMessage("ok");
        return true;
    }

    // .arpg version
    static bool HandleVersion(ChatHandler* handler, char const* /*args*/)
    {
        handler->PSendSysMessage("mod_arpg %s (%s) scaled creatures=%u config=%s", ARPG_VERSION, ARPG_MILESTONE,
            uint32(Arpg::Scaling::ScaledCount()), sArpgConfig.Path().c_str());
        return true;
    }

    // .arpg reload
    static bool HandleReload(ChatHandler* handler, char const* /*args*/)
    {
        std::string msg;
        bool ok = sArpgConfig.Load(msg);
        std::string loot = Arpg::Loot::LoadAffixData();
        std::string fx = Arpg::Loot::LoadEffectData();
        std::string zones = Arpg::Loot::LoadZoneLevels();
        std::string subst = Arpg::Loot::LoadSubstitutionIndex();
        std::string uniq = Arpg::Loot::LoadUniques();
        std::string champ = Arpg::Monsters::LoadChampionData();
        std::string su = Arpg::Monsters::LoadSuperuniqueData() + ", " + Arpg::Monsters::LoadMechanicData() + ", " + Arpg::Character::LoadWarlockData();
        std::string pot = Arpg::Loot::LoadPotionData();
        std::string dun = Arpg::Dungeons::LoadInstanceData();
        std::string comp = Arpg::Loot::LoadCompanionModels();
        std::string mounts = Arpg::Loot::LoadMountShop();
        std::string blanks = Arpg::Loot::LoadBlanks() + ", " + Arpg::Loot::LoadQuestChainRewards() + ", " + Arpg::Character::LoadDeathKnight() + ", " + Arpg::Scaling::LoadNamedQuestMobs();
        std::string wskills = Arpg::Character::ApplyAnyWeaponSkills() + ", " + Arpg::Character::ApplyIndoorMounts();
        std::string squests = Arpg::Character::LoadStartQuests() + ", " + Arpg::World::LoadQuestBreadcrumbs();
        std::string m9 = Arpg::Charms::LoadCharmData() + ", " + Arpg::Charms::LoadBagTiers() + ", " + Arpg::World::LoadShrineData() + ", " + Arpg::Dungeons::LoadRiftData() + ", " + Arpg::Dungeons::LoadGauntletData() + ", " +
            Arpg::Items::ApplyStacks() + ", " + Arpg::Items::ApplyNoBinding() + ", " + Arpg::Loot::LoadWorkbench() + ", " + Arpg::Loot::LoadExotic() + ", " + Arpg::Loot::LoadStations() + ", " + Arpg::Character::LoadVows() + ", " + Arpg::Character::LoadProfessionShop() +
            ", " + Arpg::Character::LoadGatherNodes() + ", " + Arpg::Character::LoadLevelNodes() + ", " + Arpg::World::LoadQuestCredit() + ", " + Arpg::World::LoadEscortPace() + ", " + Arpg::World::LoadFarmData();
        handler->PSendSysMessage("%s %s; %s; %s; %s; %s; %s; %s; %s; %s; %s; %s; %s; %s; %s; %s; %s", ok ? "ok" : "error:", msg.c_str(), loot.c_str(), fx.c_str(), zones.c_str(),
            subst.c_str(), uniq.c_str(), champ.c_str(), su.c_str(), pot.c_str(), dun.c_str(), comp.c_str(), mounts.c_str(), blanks.c_str(), wskills.c_str(), squests.c_str(), m9.c_str());
        return ok;
    }

    // .arpg config reset   drops every ".arpg config set" override and reloads arpg.conf (end of a test run: the live
    // server must not keep the tests' values - 2026-11-28 Champion camps stayed off after a run).
    static bool HandleConfigReset(ChatHandler* handler, char const* /*args*/)
    {
        std::string msg;
        bool ok = sArpgConfig.ClearOverrides(msg);
        handler->PSendSysMessage("%s %s", ok ? "ok" : "error:", msg.c_str());
        return ok;
    }

    // .arpg config set <key> <value>
    static bool HandleConfigSet(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 2)
            return Fail(handler, "usage: .arpg config set <key> <value>");
        std::string msg;
        if (!sArpgConfig.SetOverride(t[0], t[1], msg))
            return Fail(handler, msg);
        handler->PSendSysMessage("ok %s", msg.c_str());
        return true;
    }

    // .arpg test setup <char> <level> <spot>   (spot = arpg_test_spot.name)
    static bool HandleTestSetup(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 3)
            return Fail(handler, "usage: .arpg test setup <char> <level> <spot>");
        if (!IsNameLike(t[0]))
            return Fail(handler, "bad character name");
        if (!IsSpotLike(t[2]))
            return Fail(handler, "bad spot name (a-z, 0-9, -)");
        std::string name = NormalizeName(t[0]);
        int level = std::atoi(t[1].c_str());
        int maxLevel = int(sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL));
        if (level < 1 || level > maxLevel)
            return Fail(handler, "level must be 1-" + std::to_string(maxLevel));

        QueryResult spot = WorldDatabase.PQuery("SELECT map, x, y, z, o FROM arpg_test_spot WHERE name = '%s'", t[2].c_str());
        if (!spot)
            return Fail(handler, "unknown spot " + t[2] + " (see table arpg_test_spot)");
        Field* f = spot->Fetch();
        uint32 map = f[0].GetUInt32();
        float x = f[1].GetFloat(), y = f[2].GetFloat(), z = f[3].GetFloat(), o = f[4].GetFloat();

        // Connected lookup: a character in a far teleport is connected but not "in world" - never treat it as offline.
        if (Player* p = ObjectAccessor::FindConnectedPlayerByName(name))
        {
            if (!p->IsInWorld())
                return Fail(handler, "character in transfer (teleporting), retry");
            // A test character always starts alive (an earlier test may have got it killed: a ghost sees no creatures).
            if (!p->IsAlive())
            {
                p->ResurrectPlayer(1.0f);
                p->SpawnCorpseBones();
            }
            if (int(p->GetLevel()) != level)
                p->GiveLevel(uint8(level));
            // GiveLevel keeps the XP: what earlier tests left made one kill jump several levels (2026-12-23, test 31).
            p->SetUInt32Value(PLAYER_FIELD_XP, 0);
            p->SetFullHealth();
            p->TeleportTo(map, x, y, z, o);
            handler->PSendSysMessage("ok %s level=%d spot=%s (online)", name.c_str(), level, t[2].c_str());
            return true;
        }

        QueryResult exists = CharacterDatabase.PQuery("SELECT guid FROM characters WHERE name = '%s'", name.c_str());
        if (!exists)
            return Fail(handler, "character " + name + " not found (create it, e.g. with the headless client)");
        CharacterDatabase.DirectPExecute("UPDATE characters SET level = %d, xp = 0, map = %u, position_x = %f, position_y = %f, "
            "position_z = %f, orientation = %f, zone = 0 WHERE name = '%s'", level, map, x, y, z, o, name.c_str());
        handler->PSendSysMessage("ok %s level=%d spot=%s (offline: saved, applies at next login)", name.c_str(), level, t[2].c_str());
        return true;
    }

    // .arpg test learnall <char>   (m1b) learns all 11 primary professions (every ability of each skill line, like the
    // core's ".learn all crafts", but by name over SOAP and including the gathering professions it skips)
    static bool HandleTestLearnAll(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 1 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test learnall <char>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");

        // Alchemy, Blacksmithing, Enchanting, Engineering, Herbalism, Inscription, Jewelcrafting, Leatherworking,
        // Mining, Skinning, Tailoring
        static uint32 const primarySkills[] = { 171, 164, 333, 202, 182, 773, 755, 165, 186, 393, 197 };
        uint32 classMask = p->GetClassMask();
        for (uint32 skillId : primarySkills)
        {
            for (uint32 j = 0; j < sSkillLineAbilityStore.GetNumRows(); ++j)
            {
                SkillLineAbilityEntry const* sla = sSkillLineAbilityStore.LookupEntry(j);
                if (!sla || sla->SkillLine != skillId || sla->SupercededBySpell || sla->RaceMask != 0)
                    continue;
                if (sla->ClassMask && (sla->ClassMask & classMask) == 0)
                    continue;
                SpellInfo const* info = sSpellMgr->GetSpellInfo(sla->Spell);
                if (!info || !SpellMgr::IsSpellValid(info, p, false))
                    continue;
                p->LearnSpell(sla->Spell, false);
            }
        }
        uint32 have = 0;
        for (uint32 skillId : primarySkills)
            if (p->HasSkill(skillId))
                ++have;
        handler->PSendSysMessage("ok %s professions=%u of 11", p->GetName().c_str(), have);
        return true;
    }

    // Professions panel data (m1b 2.1): "ARPGT|skill:value:max:spell;..." for every primary profession the character has, in
    // the order below. spell = a known spell of that skill line that opens its window (trade skill effect), 0 if none
    // (Herbalism, Skinning). The client can't list more than two primaries itself, so ArpgUI reads this line.
    static std::string ProfessionsDataLine(Player* p)
    {
        static uint32 const primarySkills[] = { 171, 164, 333, 202, 182, 773, 755, 165, 186, 393, 197 };
        std::string line = "ARPGT|";
        bool first = true;
        for (uint32 skillId : primarySkills)
        {
            if (!p->HasSkill(skillId))
                continue;
            uint32 openSpell = 0;
            for (uint32 j = 0; j < sSkillLineAbilityStore.GetNumRows() && !openSpell; ++j)
            {
                SkillLineAbilityEntry const* sla = sSkillLineAbilityStore.LookupEntry(j);
                if (!sla || sla->SkillLine != skillId || !p->HasSpell(sla->Spell))
                    continue;
                SpellInfo const* info = sSpellMgr->GetSpellInfo(sla->Spell);
                if (info && info->HasEffect(SPELL_EFFECT_TRADE_SKILL))
                    openSpell = sla->Spell;
            }
            line += (first ? "" : ";") + std::to_string(skillId) + ":" + std::to_string(p->GetSkillValue(skillId)) + ":"
                + std::to_string(p->GetMaxSkillValue(skillId)) + ":" + std::to_string(openSpell);
            first = false;
        }
        return line;
    }

    // .arpg test ah <itemId>   (m7 living auction house) what the hook does to one new AuctionHouseBot listing of that item,
    // with the share forced: an ownerless item rolled at its required level, buyout before/after. The item is thrown away.
    static bool HandleTestAh(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 1)
            return Fail(handler, "usage: .arpg test ah <itemId>");
        uint32 itemId = uint32(std::strtoul(t[0].c_str(), nullptr, 10));
        ItemTemplate const* proto = sObjectMgr->GetItemTemplate(itemId);
        if (!proto)
            return Fail(handler, "unknown item " + t[0]);
        Item* item = Item::CreateItem(itemId, 1);
        if (!item)
            return Fail(handler, "could not create item");
        uint32 base = std::max<uint32>(1, proto->SellPrice * 4);   // a stand-in for the seller's own price
        uint32 buyout = base, bid = base * 3 / 4;
        std::string why;
        int n = Arpg::Loot::RollAuctionListing(item, buyout, bid, true, why);
        uint32 guid = item->GetGUID().GetCounter();
        CharacterDatabase.DirectPExecute("DELETE FROM item_instance_arpg_affix WHERE item_guid = %u", guid);
        delete item;
        handler->PSendSysMessage("ok ah item=%u level=%u affixes=%d base=%u buyout=%u bid=%u (%s)", itemId,
            uint32(proto->RequiredLevel), n, base, buyout, bid, why.c_str());
        return true;
    }

    // .arpg test planscore <char> <bot>|any <itemId>   (m7 3b.3) plans the item as corpse loot for the character (a loot list of
    // one, the same planner a kill uses), then reports the planned affix stats a party bot sees for it before anyone loots.
    static bool HandleTestPlanScore(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 3 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test planscore <char> <bot>|any <itemId>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        Player* bot = nullptr;
        if (t[1] == "any")
        {
            if (Group* g = p->GetGroup())
                for (GroupReference* ref = g->GetFirstMember(); ref && !bot; ref = ref->next())
                    if (Player* m = ref->GetSource())
                        if (m != p && !Arpg::Scaling::IsRealPlayer(m))
                            bot = m;
        }
        else
            bot = ObjectAccessor::FindPlayerByName(NormalizeName(t[1]));
        if (!bot)
            return Fail(handler, "no party bot (group one first: .arpg test botscore <char> any <item>)");
        uint32 itemId = uint32(std::strtoul(t[2].c_str(), nullptr, 10));
        ::Loot loot;
        LootItem li;
        li.itemid = itemId;
        li.count = 1;
        loot.items.push_back(li);
        loot.unlootedCount = 1;
        Arpg::Loot::PlanLoot(p, loot, ItemPickupSourceType::CreatureLoot, 0, false);
        int32 rp = loot.items[0].randomPropertyId;
        std::string why;
        int sum = Arpg::Bots::AffixScoreInput(bot, itemId, rp, why);
        handler->PSendSysMessage("ok planscore bot=%s item=%u rp=%d planned_sum=%d (%s)", bot->GetName().c_str(), itemId, rp, sum,
            why.c_str());
        return true;
    }

    // .arpg test botscore <char> <bot> <itemId> [ungroup]   (m7) puts the bot in the character's group, gives the bot the item
    // rolled with affixes at the character's level, and reports the bot's own item score (playerbots StatsWeightCalculator)
    // with and without mod_arpg's affix hook. "ungroup" takes the bot out of the group again.
    static bool HandleTestBotScore(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        char const* usage = "usage: .arpg test botscore <char> <bot>|any <itemId>|ungroup";
        if (t.size() != 3 || !IsNameLike(t[0]) || !IsNameLike(t[1]))
            return Fail(handler, usage);
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        Player* bot = nullptr;
        if (t[1] == "any")   // the first online random bot that isn't grouped with someone else
        {
            // Bot sessions live with playerbots, not in the world's session list: look through every online player. The bot
            // must wear a green-epic item without stock random stats (low-level bots in white gear have nothing to roll).
            auto wearsGreen = [](Player* b) -> bool
            {
                for (uint8 slot = EQUIPMENT_SLOT_START; slot < EQUIPMENT_SLOT_END; ++slot)
                    if (Item* it = b->GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
                    {
                        ItemTemplate const* t = it->GetTemplate();   // stock random-stat items ("of the Bear") never roll
                        if (t->Quality >= ITEM_QUALITY_UNCOMMON && t->Quality <= ITEM_QUALITY_EPIC && !t->RandomProperty && !t->RandomSuffix)
                            return true;
                    }
                return false;
            };
            for (auto const& [guid, b] : ObjectAccessor::GetPlayers())
                if (b && b != p && !Arpg::Scaling::IsRealPlayer(b) && b->IsInWorld() && b->IsAlive() &&
                    (!b->GetGroup() || (p && b->GetGroup() == p->GetGroup())) && wearsGreen(b))
                {
                    bot = b;
                    break;
                }
        }
        else
            bot = ObjectAccessor::FindPlayerByName(NormalizeName(t[1]));
        if (p && p->IsInWorld() && t[2] == "ungroup")
            bot = p;   // not used
        if (!p || !p->IsInWorld() || !bot || !bot->IsInWorld())
            return Fail(handler, "character or bot not online");
        if (t[2] == "ungroup")   // disbands the character's group (the test bot leaves it)
        {
            if (Group* g = p->GetGroup())
                g->Disband();
            handler->SendSysMessage("ok ungrouped");
            return true;
        }
        if (bot->GetGroup() != p->GetGroup() || !p->GetGroup())
        {
            if (bot->GetGroup())
                bot->GetGroup()->RemoveMember(bot->GetGUID());
            Group* g = p->GetGroup();
            if (!g)
            {
                g = new Group();
                g->Create(p);
                sGroupMgr->AddGroup(g);
            }
            g->AddMember(bot);
        }
        uint32 itemId = uint32(std::strtoul(t[2].c_str(), nullptr, 10));
        ItemPosCountVec dest;
        if (bot->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, itemId, 1) != EQUIP_ERR_OK)
            return Fail(handler, "bot's bags full");
        Item* item = bot->StoreNewItem(dest, itemId, true);
        if (!item)
            return Fail(handler, "could not create item");
        std::string why;
        int n = Arpg::Loot::RollForItem(p, item, ItemPickupSourceType::CreatureLoot, why);
        int32 rp = item->GetItemRandomPropertyId();
        StatsWeightCalculator calc(bot);
        float with = calc.CalculateItem(itemId, rp);
        auto hook = StatsWeightCalculator::ExtraItemStats;
        StatsWeightCalculator::ExtraItemStats = nullptr;
        StatsWeightCalculator plain(bot);
        float without = plain.CalculateItem(itemId, rp);
        StatsWeightCalculator::ExtraItemStats = hook;
        std::string input;
        int sum = Arpg::Bots::AffixScoreInput(bot, itemId, rp, input);
        handler->PSendSysMessage("ok botscore bot=%s item=%u affixes=%d affix_sum=%d (%s) with=%.1f without=%.1f gain=%.1f equipped_affixed=%d",
            bot->GetName().c_str(), itemId, n, sum, input.c_str(), with, without, with - without, Arpg::Bots::AffixedEquipped(bot));
        return true;
    }

    // .arpg test mount <char> list|buy <spellId>   the companion's mount shop over SOAP
    static bool HandleTestMount(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        char const* usage = "usage: .arpg test mount <char> list|buy <spellId>|forget <spellId>";
        if (t.size() < 2 || !IsNameLike(t[0]))
            return Fail(handler, usage);
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        if (t[1] == "list" && t.size() == 2)
        {
            std::vector<Arpg::Loot::ShopMount> m = Arpg::Loot::MountsForSale(p);
            std::string first = m.empty() ? "" : (" first=" + std::to_string(m[0].spellId) + " (" + m[0].name + ") price=" +
                std::to_string(m[0].priceGold));
            handler->PSendSysMessage("ok mountshop for_sale=%u%s", uint32(m.size()), first.c_str());
            return true;
        }
        if (t[1] == "buy" && t.size() == 3)
        {
            std::string out;
            if (!Arpg::Loot::BuyMount(p, uint32(std::strtoul(t[2].c_str(), nullptr, 10)), out))
                return Fail(handler, out);
            handler->PSendSysMessage("ok %s", out.c_str());
            return true;
        }
        if (t[1] == "vendor" && t.size() == 2)   // the vendor window's list (Mount Merchant, entry 1000002)
        {
            VendorItemData const* v = sObjectMgr->GetNpcVendorItemList(1000002);
            handler->PSendSysMessage("ok mount vendor items=%u", v ? uint32(v->GetItemCount()) : 0u);
            return true;
        }
        if (t[1] == "forget" && t.size() == 3)
        {
            p->RemoveSpell(uint32(std::strtoul(t[2].c_str(), nullptr, 10)));
            handler->SendSysMessage("ok forgot");
            return true;
        }
        return Fail(handler, usage);
    }

    // .arpg test money <char> <gold>   sets the character's money (tests)
    static bool HandleTestMoney(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 2 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test money <char> <gold>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        uint64 copper = uint64(std::strtoull(t[1].c_str(), nullptr, 10)) * 10000;
        p->SetMoney(copper);
        handler->PSendSysMessage("ok money gold=%u", uint32(copper / 10000));
        return true;
    }

    // .arpg test sell <char> <vendorEntry>   (m2 5.4) sells the last item rolled for the character through the real
    // CMSG_SELL_ITEM handler (a vendor of that entry is summoned next to it for 30 s): money delta vs the affix sell formula.
    static bool HandleTestSell(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 2 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test sell <char> <vendorEntry>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        uint32 low = Arpg::Loot::LastItemGuid(p);
        Item* item = low ? p->GetItemByGuid(ObjectGuid(HighGuid::Item, low)) : nullptr;
        if (!item)
            return Fail(handler, "no rolled item in the bags (use .arpg test give first)");
        uint32 entry = uint32(std::strtoul(t[1].c_str(), nullptr, 10));
        CreatureTemplate const* ct = sObjectMgr->GetCreatureTemplate(entry);
        if (!ct || !(ct->npcflag & UNIT_NPC_FLAG_VENDOR))
            return Fail(handler, "creature " + t[1] + " is not a vendor");
        Position pos = p->GetNearPosition(2.0f, 0.0f);
        TempSummon* vendor = p->SummonCreature(entry, pos, TEMPSUMMON_TIMED_DESPAWN, Milliseconds(30000));
        if (!vendor)
            return Fail(handler, "vendor not summoned");
        uint64 expected = Arpg::Loot::AffixSellPrice(item, uint64(item->GetTemplate()->SellPrice) * item->GetCount());
        int affixes = int(Arpg::Loot::ItemStatLines(low, true).size() + Arpg::Loot::ItemEffectLines(low).size());
        uint64 before = p->GetMoney();

        // The client's packet: uint32 count (0 = the whole stack), then the two guids as masked bits + byte sequence.
        ObjectGuid itemGuid = item->GetGUID(), vendorGuid = vendor->GetGUID();
        WorldPacket pkt(CMSG_SELL_ITEM, 4 + 2 + 16);
        pkt << uint32(0);
        pkt.WriteBit(itemGuid[4]); pkt.WriteBit(itemGuid[3]); pkt.WriteBit(itemGuid[7]); pkt.WriteBit(vendorGuid[6]);
        pkt.WriteBit(vendorGuid[5]); pkt.WriteBit(vendorGuid[1]); pkt.WriteBit(itemGuid[5]); pkt.WriteBit(itemGuid[2]);
        pkt.WriteBit(itemGuid[1]); pkt.WriteBit(vendorGuid[2]); pkt.WriteBit(itemGuid[6]); pkt.WriteBit(vendorGuid[4]);
        pkt.WriteBit(vendorGuid[0]); pkt.WriteBit(vendorGuid[7]); pkt.WriteBit(vendorGuid[3]); pkt.WriteBit(itemGuid[0]);
        pkt.FlushBits();
        pkt.WriteByteSeq(vendorGuid[6]); pkt.WriteByteSeq(vendorGuid[3]); pkt.WriteByteSeq(vendorGuid[1]); pkt.WriteByteSeq(itemGuid[1]);
        pkt.WriteByteSeq(vendorGuid[2]); pkt.WriteByteSeq(itemGuid[7]); pkt.WriteByteSeq(itemGuid[5]); pkt.WriteByteSeq(vendorGuid[7]);
        pkt.WriteByteSeq(itemGuid[2]); pkt.WriteByteSeq(vendorGuid[0]); pkt.WriteByteSeq(vendorGuid[5]); pkt.WriteByteSeq(itemGuid[3]);
        pkt.WriteByteSeq(itemGuid[6]); pkt.WriteByteSeq(vendorGuid[4]); pkt.WriteByteSeq(itemGuid[4]); pkt.WriteByteSeq(itemGuid[0]);
        p->GetSession()->HandleSellItemOpcode(pkt);

        bool gone = p->GetItemByGuid(itemGuid) == nullptr;
        vendor->DespawnOrUnsummon();
        handler->PSendSysMessage("ok sold=%u item=%u affixes=%d delta=%llu expected=%llu", gone ? 1u : 0u, low, affixes,
            (unsigned long long)(p->GetMoney() - before), (unsigned long long)expected);
        return true;
    }

    // .arpg test relog <char>   (m2 5.2) what a relog does to affixed gear, without logging out: all item mods off, the
    // affix cache re-read from the database (as at server start), all item mods on again (the login path). Stats must match.
    static bool HandleTestRelog(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 1 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test relog <char>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        int affixed = 0;
        for (uint8 slot = EQUIPMENT_SLOT_START; slot < EQUIPMENT_SLOT_END; ++slot)
            if (Item* it = p->GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
                if (!Arpg::Loot::ItemStatLines(it->GetGUID().GetCounter(), true).empty())
                    ++affixed;
        StatVec before = Snapshot(p);
        p->_RemoveAllItemMods();
        StatVec off = Snapshot(p);
        Arpg::Loot::LoadStatCache();
        p->_ApplyAllItemMods();
        StatVec after = Snapshot(p);
        int64 removed = 0;
        std::string diff;
        for (size_t i = 0; i < kProbeStats; ++i)
        {
            removed += before[i] - off[i];
            if (before[i] != after[i])
                diff += std::string(" ") + kProbeNames[i] + "=" + std::to_string(before[i]) + "->" + std::to_string(after[i]);
        }
        handler->PSendSysMessage("ok relog affixed_equipped=%d removed=%lld match=%s%s", affixed, (long long)removed,
            diff.empty() ? "yes" : "no", diff.c_str());
        return true;
    }

    // .arpg test bot <char> join [minLevel] | bring | item <itemId> | leave   (m7 2.x) a real random bot for tests: join groups
    // an online random bot with the character, bring teleports it next to the character (same map / instance), item gives
    // the bot an item through the roller (bots' own items get no affixes), leave disbands the group.
    static Player* TestBotOf(Player* p)
    {
        if (Group* g = p->GetGroup())
            for (GroupReference* ref = g->GetFirstMember(); ref; ref = ref->next())
                if (Player* m = ref->GetSource())
                    if (m != p && !Arpg::Scaling::IsRealPlayer(m))
                        return m;
        return nullptr;
    }

    static bool HandleTestBot(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        char const* usage = "usage: .arpg test bot <char> join [minLevel]|bring|item <itemId>|leave";
        if (t.size() < 2 || !IsNameLike(t[0]))
            return Fail(handler, usage);
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        if (t[1] == "join")
        {
            if (Player* b = TestBotOf(p))
            {
                handler->PSendSysMessage("ok bot=%s level=%u real=%d (already grouped)", b->GetName().c_str(), b->GetLevel(),
                    Arpg::Scaling::IsRealPlayer(b) ? 1 : 0);
                return true;
            }
            uint32 minLevel = t.size() > 2 ? uint32(std::strtoul(t[2].c_str(), nullptr, 10)) : 1;
            Player* bot = nullptr;
            for (auto const& [guid, b] : ObjectAccessor::GetPlayers())
                if (b && b != p && !Arpg::Scaling::IsRealPlayer(b) && b->IsInWorld() && b->IsAlive() && !b->GetGroup() &&
                    b->GetLevel() >= minLevel && !b->IsInCombat() && !b->GetMap()->Instanceable())
                {
                    bot = b;
                    break;
                }
            if (!bot)
                return Fail(handler, "no free online random bot");
            Group* g = p->GetGroup();
            if (!g)
            {
                g = new Group();
                g->Create(p);
                sGroupMgr->AddGroup(g);
            }
            g->AddMember(bot);
            handler->PSendSysMessage("ok bot=%s level=%u real=%d", bot->GetName().c_str(), bot->GetLevel(),
                Arpg::Scaling::IsRealPlayer(bot) ? 1 : 0);
            return true;
        }
        if (t[1] == "leave")
        {
            if (Group* g = p->GetGroup())
                g->Disband();
            handler->SendSysMessage("ok bot left");
            return true;
        }
        Player* bot = TestBotOf(p);
        if (!bot || !bot->IsInWorld())
            return Fail(handler, "no bot in the character's group (join first)");
        if (t[1] == "bring")
        {
            Position pos = p->GetNearPosition(2.0f, float(M_PI));
            bot->TeleportTo(p->GetMapId(), pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ(), p->GetOrientation());
            handler->PSendSysMessage("ok bot=%s brought map=%u", bot->GetName().c_str(), p->GetMapId());
            return true;
        }
        if (t[1] == "item" && t.size() == 3)
        {
            uint32 itemId = uint32(std::strtoul(t[2].c_str(), nullptr, 10));
            ItemPosCountVec dest;
            if (!sObjectMgr->GetItemTemplate(itemId))
                return Fail(handler, "unknown item " + t[2]);
            if (bot->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, itemId, 1) != EQUIP_ERR_OK)
                return Fail(handler, "bot's bags full");
            Item* item = bot->StoreNewItem(dest, itemId, true);
            if (!item)
                return Fail(handler, "could not create item");
            std::string why;
            int n = Arpg::Loot::RollForItem(bot, item, ItemPickupSourceType::CreatureLoot, why);
            handler->PSendSysMessage("ok bot=%s item=%u affixes=%d (%s)", bot->GetName().c_str(), itemId, n, why.c_str());
            bot->DestroyItem(item->GetBagSlot(), item->GetSlot(), true);
            return true;
        }
        return Fail(handler, usage);
    }

    // .arpg test party <char> <other>|status|leave   (m8) groups two characters (both real test characters, the first leads),
    // shows the group (members, real players, loot method: 1 = round robin), or disbands it.
    static bool HandleTestParty(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 2 || !IsNameLike(t[0]) || !IsNameLike(t[1]))
            return Fail(handler, "usage: .arpg test party <char> <other>|status|leave");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        if (t[1] == "leave")
        {
            if (Group* g = p->GetGroup())
                g->Disband();
            handler->SendSysMessage("ok party left");
            return true;
        }
        if (t[1] != "status")
        {
            Player* o = ObjectAccessor::FindPlayerByName(NormalizeName(t[1]));
            if (!o || !o->IsInWorld() || o == p)
                return Fail(handler, "other character not online");
            if (o->GetGroup() && o->GetGroup() != p->GetGroup())
                o->GetGroup()->RemoveMember(o->GetGUID());
            Group* g = p->GetGroup();
            if (!g)
            {
                g = new Group();
                g->Create(p);
                sGroupMgr->AddGroup(g);
            }
            if (o->GetGroup() != g)
                g->AddMember(o);
        }
        Group* g = p->GetGroup();
        if (!g)
        {
            handler->SendSysMessage("ok party none");
            return true;
        }
        int members = 0, real = 0;
        for (GroupReference* ref = g->GetFirstMember(); ref; ref = ref->next())
            if (Player* m = ref->GetSource())
            {
                ++members;
                real += Arpg::Scaling::IsRealPlayer(m) ? 1 : 0;
            }
        handler->PSendSysMessage("ok party members=%d real=%d loot_method=%u", members, real, uint32(g->GetLootMethod()));
        return true;
    }

    // .arpg test salvage <char> preview|do|buy <band>|break <band> <count>   the companion's Salvage / Buy / Break down
    // catalysts, by name over SOAP
    static bool HandleTestSalvage(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        char const* usage = "usage: .arpg test salvage <char> preview|do|buy <band>|break <band> <count>";
        if (t.size() < 2 || !IsNameLike(t[0]))
            return Fail(handler, usage);
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        std::string out;
        if (t[1] == "preview" && t.size() == 2)
        {
            Arpg::Loot::SalvagePreview sp = Arpg::Loot::PreviewSalvage(p);
            out = "salvage preview items=" + std::to_string(sp.items) + " essences=" + std::to_string(sp.essences);
        }
        else if (t[1] == "do" && t.size() == 2)
            Arpg::Loot::DoSalvage(p, out);
        else if (t[1] == "buy" && t.size() == 3)
        {
            if (!Arpg::Loot::BuyCatalyst(p, std::atoi(t[2].c_str()), out))
                return Fail(handler, out);
        }
        else if (t[1] == "break" && t.size() == 4)
        {
            if (!Arpg::Loot::BreakCatalyst(p, std::atoi(t[2].c_str()), std::atoi(t[3].c_str()), out))
                return Fail(handler, out);
        }
        else
            return Fail(handler, usage);
        handler->PSendSysMessage("ok %s", out.c_str());
        return true;
    }

    // .arpg test count <char> <itemId>   how many of that item the character carries (bags + bank)
    static bool HandleTestCount(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 2 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test count <char> <itemId>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        uint32 itemId = uint32(std::strtoul(t[1].c_str(), nullptr, 10));
        handler->PSendSysMessage("ok item=%u count=%u", itemId, p->GetItemCount(itemId, true));
        return true;
    }

    // Sorted ";"-parts without the Unique marker, so a preview and an item compare regardless of line order.
    static std::string CanonPreview(std::string const& s)
    {
        std::vector<std::string> parts;
        std::stringstream ss(s);
        std::string part;
        while (std::getline(ss, part, ';'))
            if (!part.empty() && part[0] != 'u')
                parts.push_back(part);
        std::sort(parts.begin(), parts.end());
        std::string out;
        for (std::string const& p : parts)
            out += (out.empty() ? "" : ";") + p;
        return out;
    }

    // .arpg test lootpreview <char>   the character's last dead Champion: previews each planned item (what the loot window
    // shows), loots it, and compares with the item it got. "ok previewed=N match=N" when every preview was exact.
    static bool HandleTestLootPreview(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 1 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test lootpreview <char>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        Creature* c = Arpg::Monsters::LastChampionOf(p);
        if (!c || c->IsAlive())
            return Fail(handler, "no dead champion");
        uint32 previewed = 0, match = 0;
        p->SetLootGUID(c->GetGUID());
        for (uint8 i = 0; i < uint8(c->loot.items.size()); ++i)
        {
            LootItem const& li = c->loot.items[i];
            if (li.is_looted || li.currency || li.randomPropertyId >= 0)
                continue;
            std::string preview = Arpg::Loot::PlanPreview(p, li.itemid, li.randomPropertyId);
            if (preview.empty())
                continue;
            ++previewed;
            p->StoreLootItem(i, &c->loot, c);
            std::string got = Arpg::Loot::LastItemPreview(p);
            if (CanonPreview(preview) == CanonPreview(got))
                ++match;
            else
                handler->PSendSysMessage("mismatch item=%u preview=%s got=%s", li.itemid, preview.c_str(), got.c_str());
        }
        p->SetLootGUID(ObjectGuid::Empty);
        handler->PSendSysMessage("ok previewed=%u match=%u", previewed, match);
        return true;
    }

    // .ahinfo data <itemId> <suffixId> <buyout>   "ARPGA|<item>|<suffix>|<buyout>|<lines>" for the first auction of that item,
    // suffix and buyout (copper) in any auction house; nothing when it has no affix lines. The auction list packet only
    // carries enchant slots 0-7 (client format), our affix lines live in slots 8-12, so the tooltip asks for them.
    // .workbench data <skill> [bracket]   (player, ArpgUI) the window's hidden ARPGW lines (bracket 0/none = own)
    static bool HandleMyWorkbenchData(ChatHandler* handler, char const* args)
    {
        Player* p = Me(handler);
        if (!p)
            return false;
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 1 && t.size() != 2)
            return true;
        int const bracket = t.size() == 2 ? std::atoi(t[1].c_str()) : 0;
        for (std::string const& line : Arpg::Loot::WorkbenchData(p, uint32(std::atoi(t[0].c_str())), bracket))
            handler->SendSysMessage(line.c_str());
        return true;
    }

    // .workbench craft <skill> <option> <quality> [bracket]   (player, ArpgUI) then the data again so the window updates
    static bool HandleMyWorkbenchCraft(ChatHandler* handler, char const* args)
    {
        Player* p = Me(handler);
        if (!p)
            return false;
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 3 && t.size() != 4)
            return true;
        uint32 const skill = uint32(std::atoi(t[0].c_str()));
        int const bracket = t.size() == 4 ? std::atoi(t[3].c_str()) : 0;
        std::string out;
        bool ok = Arpg::Loot::WorkbenchCraft(p, skill, uint32(std::atoi(t[1].c_str())), uint32(std::atoi(t[2].c_str())), bracket, out);
        handler->PSendSysMessage("ARPGW|result|%u|%s", ok ? 1u : 0u, out.c_str());
        for (std::string const& line : Arpg::Loot::WorkbenchData(p, skill, bracket))
            handler->SendSysMessage(line.c_str());
        return true;
    }

    // .workbench exotic <skill> <effectIdx> <bracket> [targetItemGuid]   (player, ArpgUI, m24) cut an exotic gem (755) or put an
    // exotic enchant on one of the player's items (333); then the data again so the window updates
    static bool HandleMyWorkbenchExotic(ChatHandler* handler, char const* args)
    {
        Player* p = Me(handler);
        if (!p)
            return false;
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 3 && t.size() != 4)
            return true;
        uint32 const skill = uint32(std::atoi(t[0].c_str()));
        int const bracket = std::atoi(t[2].c_str());
        std::string out;
        bool ok = Arpg::Loot::WorkbenchExotic(p, skill, std::atoi(t[1].c_str()), t.size() == 4 ? uint32(std::strtoul(t[3].c_str(), nullptr, 10)) : 0,
            bracket, out);
        handler->PSendSysMessage("ARPGW|result|%u|%s", ok ? 1u : 0u, out.c_str());
        for (std::string const& line : Arpg::Loot::WorkbenchData(p, skill, bracket))
            handler->SendSysMessage(line.c_str());
        return true;
    }

    // .vow data   (player, ArpgUI Vow window) the hidden ARPGO lines: slots and every Vow (allowed or why not)
    static bool HandleMyVowData(ChatHandler* handler, char const* /*args*/)
    {
        Player* p = Me(handler);
        if (!p)
            return false;
        for (std::string const& line : Arpg::Character::VowWindowData(p))
            handler->SendSysMessage(line.c_str());
        return true;
    }

    // .vow swear <slot 1|2> <vowId|0>   (player, ArpgUI) swears (0 = gives up), then the data again so the window updates
    static bool HandleMyVowSwear(ChatHandler* handler, char const* args)
    {
        Player* p = Me(handler);
        if (!p)
            return false;
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 2)
            return true;
        std::string out;
        bool const ok = Arpg::Character::SetVow(p, std::atoi(t[0].c_str()) - 1, uint32(std::atoi(t[1].c_str())), false, out);
        std::string text = ok ? "" : out;
        if (ok)
            for (std::string const& line : Arpg::Character::VowSummary(p))
                text += (text.empty() ? "" : "  ") + line;
        for (char& ch : text)
            if (ch == '|')
                ch = '/';
        handler->PSendSysMessage("ARPGO|result|%u|%s", ok ? 1u : 0u, text.c_str());
        for (std::string const& line : Arpg::Character::VowWindowData(p))
            handler->SendSysMessage(line.c_str());
        return true;
    }

    // --- Imbue (m11-crafting): player commands answer with hidden ARPGI lines (ArpgUI Imbue.lua) ---
    static void SendLines(ChatHandler* handler, std::vector<std::string> const& lines)
    {
        for (std::string const& line : lines)
            handler->SendSysMessage(line.c_str());
    }

    static bool HandleMyImbueData(ChatHandler* handler, char const* /*args*/)
    {
        Player* p = Me(handler);
        if (!p)
            return false;
        SendLines(handler, Arpg::Loot::ImbueData(p));
        return true;
    }

    static bool HandleMyImbueOptions(ChatHandler* handler, char const* args)
    {
        Player* p = Me(handler);
        if (!p)
            return false;
        std::vector<std::string> t = Tokens(args);
        if (t.size() == 1)
            SendLines(handler, Arpg::Loot::ImbueOptions(p, uint32(std::strtoul(t[0].c_str(), nullptr, 10))));
        return true;
    }

    static bool MyImbue(ChatHandler* handler, char const* args, Arpg::Loot::ImbueOp op)
    {
        Player* p = Me(handler);
        if (!p)
            return false;
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 2)
            return true;
        std::string out;
        bool ok = Arpg::Loot::Imbue(p, op, uint32(std::strtoul(t[0].c_str(), nullptr, 10)), uint32(std::strtoul(t[1].c_str(), nullptr, 10)), out);
        handler->PSendSysMessage("ARPGI|result|%u|%s", ok ? 1u : 0u, out.c_str());
        SendLines(handler, Arpg::Loot::ImbueData(p));
        return true;
    }
    static bool HandleMyImbueReroll(ChatHandler* handler, char const* args) { return MyImbue(handler, args, Arpg::Loot::ImbueOp::Reroll); }
    static bool HandleMyImbueRaise(ChatHandler* handler, char const* args) { return MyImbue(handler, args, Arpg::Loot::ImbueOp::Raise); }
    static bool HandleMyImbueAdd(ChatHandler* handler, char const* args) { return MyImbue(handler, args, Arpg::Loot::ImbueOp::Add); }

    // .arpg imbue data <char> | options <char> <item|last> | reroll|raise <char> <item|last> <line> | add <char> <item|last> <affix>
    // (tests; "last" = the last item rolled for the character)
    static Player* ImbueChar(ChatHandler* handler, std::vector<std::string> const& t, size_t n, char const* usage)
    {
        if (t.size() != n || !IsNameLike(t[0]))
        {
            Fail(handler, usage);
            return nullptr;
        }
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
        {
            Fail(handler, "character not online");
            return nullptr;
        }
        return p;
    }

    static uint32 ImbueItemArg(Player* p, std::string const& s)
    {
        return s == "last" ? Arpg::Loot::LastItemGuid(p) : uint32(std::strtoul(s.c_str(), nullptr, 10));
    }

    static bool HandleImbueData(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = ImbueChar(handler, t, 1, "usage: .arpg imbue data <char>");
        if (!p)
            return false;
        std::string all;
        for (std::string const& line : Arpg::Loot::ImbueData(p))
            all += line + " ";
        handler->SendSysMessage(all.c_str());
        return true;
    }

    static bool HandleImbueOptions(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = ImbueChar(handler, t, 2, "usage: .arpg imbue options <char> <item|last>");
        if (!p)
            return false;
        auto lines = Arpg::Loot::ImbueOptions(p, ImbueItemArg(p, t[1]));
        std::string ids;   // the affix ids on offer (field 4 of "ARPGI|opt|guid|id|...")
        for (std::string const& l : lines)
            if (l.compare(0, 10, "ARPGI|opt|") == 0)
            {
                size_t const at = l.find('|', 10) + 1;
                ids += (ids.empty() ? "" : ",") + l.substr(at, l.find('|', at) - at);
            }
        handler->PSendSysMessage("ok imbue options=%u first=%s ids=%s", uint32(lines.size() - 1), lines.size() > 1 ? lines[0].c_str() : "none", ids.c_str());
        return true;
    }

    static bool GmImbue(ChatHandler* handler, char const* args, Arpg::Loot::ImbueOp op)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = ImbueChar(handler, t, 3, "usage: .arpg imbue reroll|raise <char> <item|last> <line> / add <char> <item|last> <affix>");
        if (!p)
            return false;
        uint32 const item = ImbueItemArg(p, t[1]);
        uint32 arg = uint32(std::strtoul(t[2].c_str(), nullptr, 10));
        if (t[2] == "first")   // add: the first affix the item allows ("ARPGI|opt|guid|affixId|...")
        {
            std::vector<std::string> opts = Arpg::Loot::ImbueOptions(p, item);
            arg = 0;
            if (opts.size() > 1)
            {
                std::string const& o = opts[0];   // field 3 = after the third '|'
                size_t at = 0;
                for (int i = 0; i < 3 && at != std::string::npos; ++i)
                    at = o.find('|', at == 0 && i == 0 ? 0 : at + 1);
                if (at != std::string::npos)
                    arg = uint32(std::strtoul(o.c_str() + at + 1, nullptr, 10));
            }
        }
        std::string out;
        bool ok = Arpg::Loot::Imbue(p, op, item, arg, out);
        handler->PSendSysMessage("%s imbue %s", ok ? "ok" : "refused", out.c_str());
        return true;
    }
    static bool HandleImbueReroll(ChatHandler* handler, char const* args) { return GmImbue(handler, args, Arpg::Loot::ImbueOp::Reroll); }
    static bool HandleImbueRaise(ChatHandler* handler, char const* args) { return GmImbue(handler, args, Arpg::Loot::ImbueOp::Raise); }
    static bool HandleImbueAdd(ChatHandler* handler, char const* args) { return GmImbue(handler, args, Arpg::Loot::ImbueOp::Add); }

    // .arpg workbench data <char> <skill> [bracket] / craft <char> <skill> <option> <quality> [bracket]   (tests)
    static bool HandleWorkbenchData(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if ((t.size() != 2 && t.size() != 3) || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg workbench data <char> <skill> [bracket]");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        std::string all;
        for (std::string const& line : Arpg::Loot::WorkbenchData(p, uint32(std::atoi(t[1].c_str())), t.size() == 3 ? std::atoi(t[2].c_str()) : 0))
            all += line + " ";
        handler->SendSysMessage(all.c_str());
        return true;
    }

    static bool HandleWorkbenchCraft(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if ((t.size() != 4 && t.size() != 5) || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg workbench craft <char> <skill> <option> <quality> [bracket]");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        std::string out;
        bool ok = Arpg::Loot::WorkbenchCraft(p, uint32(std::atoi(t[1].c_str())), uint32(std::atoi(t[2].c_str())),
            uint32(std::atoi(t[3].c_str())), t.size() == 5 ? std::atoi(t[4].c_str()) : 0, out);
        handler->PSendSysMessage("%s workbench %s", ok ? "ok" : "refused", out.c_str());
        return true;
    }

    // m24 tests: an item of the character by "slot<N>" (equipment slot), "lastgem" (last exotic gem made) or a low guid.
    static Item* ExoticTarget(Player* p, std::string const& s)
    {
        if (s.rfind("slot", 0) == 0)
            return p->GetItemByPos(INVENTORY_SLOT_BAG_0, uint8(std::atoi(s.c_str() + 4)));
        uint32 const guid = s == "lastgem" ? Arpg::Loot::LastExoticGem(p) : uint32(std::strtoul(s.c_str(), nullptr, 10));
        return guid ? p->GetItemByGuid(ObjectGuid(HighGuid::Item, guid)) : nullptr;
    }

    // .arpg workbench exotic <char> <skill> <effect name> <bracket> [target]   exotic gem (755) / enchant on target (333)
    static bool HandleWorkbenchExotic(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if ((t.size() != 4 && t.size() != 5) || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg workbench exotic <char> <skill> <effect> <bracket> [slot<N>|guid]");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        Item* target = t.size() == 5 ? ExoticTarget(p, t[4]) : nullptr;
        std::string out;
        bool ok = Arpg::Loot::WorkbenchExotic(p, uint32(std::atoi(t[1].c_str())), int(Arpg::Core::EffectFromName(t[2])),
            target ? target->GetGUID().GetCounter() : 0, std::atoi(t[3].c_str()), out);
        handler->PSendSysMessage("%s workbench %s", ok ? "ok" : "refused", out.c_str());
        return true;
    }

    // .arpg workbench exoticinfo <char> <slot<N>|lastgem|guid>   "ok exotic <gem=... socket0=... enchant=...|none>"
    static bool HandleWorkbenchExoticInfo(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 2 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg workbench exoticinfo <char> <slot<N>|lastgem|guid>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        Item* it = ExoticTarget(p, t[1]);
        if (!it)
            return Fail(handler, "no such item");
        handler->PSendSysMessage("ok exotic item=%u %s", it->GetEntry(), Arpg::Loot::DescribeExotic(it).c_str());
        return true;
    }

    // .arpg workbench socket <char> <slot<N>> <socket 0-2> <lastgem|guid>   puts the gem into that socket the way the core's
    // socket handler does (its own checks skipped: tests need no socketed item), with the m24 hooks around it
    static bool HandleWorkbenchSocket(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 4 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg workbench socket <char> <slot<N>> <socket> <lastgem|guid>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        Item* target = ExoticTarget(p, t[1]);
        Item* gem = ExoticTarget(p, t[3]);
        int const sock = std::atoi(t[2].c_str());
        if (!target || !gem || sock < 0 || sock > 2)
            return Fail(handler, "no such item / gem / socket");
        Item* gems[3] = { nullptr, nullptr, nullptr };
        gems[sock] = gem;
        if (ArpgHooks::SocketGems && !ArpgHooks::SocketGems(p, target, gems))
        {
            handler->SendSysMessage("refused socket unique-equipped");
            return true;
        }
        GemPropertiesEntry const* gp = sGemPropertiesStore.LookupEntry(gem->GetTemplate()->GemProperties);
        target->SetEnchantment(EnchantmentSlot(SOCK_ENCHANTMENT_SLOT + sock), gp ? gp->spellitemenchantement : 0, 0, 0, p->GetGUID());
        uint32 one = 1;
        p->DestroyItemCount(gem, one, true);
        if (ArpgHooks::SocketGemsDone)
            ArpgHooks::SocketGemsDone(p, target);
        handler->PSendSysMessage("ok socket item=%u %s", target->GetEntry(), Arpg::Loot::DescribeExotic(target).c_str());
        return true;
    }

    // m24: "ARPGD|<bag>|<slot>|<effect>:<damage>;..." the rolled damage % (hundredths of max(attack power, spell power)) of
    // every proc line on the item at bag/slot (affixes, socketed gems, exotic enchant); ArpgUI adds it to the item tooltip.
    static std::string ProcInfoLine(Player* p, uint8 bag, uint8 slot)
    {
        std::string out = "ARPGD|" + std::to_string(bag) + "|" + std::to_string(slot) + "|";
        if (Item* it = p->GetItemByPos(bag, slot))
            for (Arpg::Loot::EffectLine const& l : Arpg::Loot::ItemEffectLines(it->GetGUID().GetCounter()))
                if (l.damage > 0)
                    out += std::to_string(l.effect) + ":" + std::to_string(l.damage) + ";";
        return out;
    }

    // .arpg workbench procinfo <char> <bag> <slot>   the ARPGP line ArpgUI gets (bag 255 = worn / backpack)
    static bool HandleWorkbenchProcInfo(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 3 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg workbench procinfo <char> <bag> <slot>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        handler->SendSysMessage(ProcInfoLine(p, uint8(std::atoi(t[1].c_str())), uint8(std::atoi(t[2].c_str()))).c_str());
        return true;
    }

    // .procinfo <bag> <slot>   (player, ArpgUI tooltip) same line for the player's own item
    static bool HandleMyProcInfo(ChatHandler* handler, char const* args)
    {
        Player* p = Me(handler);
        if (!p)
            return false;
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 2)
            return true;
        handler->SendSysMessage(ProcInfoLine(p, uint8(std::atoi(t[0].c_str())), uint8(std::atoi(t[1].c_str()))).c_str());
        return true;
    }

    // m26 item locks, shared by ".lock" (ArpgLock addon) and ".arpg lock <char> ..." (tests):
    //   list                      -> ARPGK|list|<bag>:<slot>,...
    //   <bag> <slot> [on|off]     -> toggles (or sets) the lock: ARPGK|set|<bag>|<slot>|<0/1>|<item id>, then the list
    //   check <bag> <slot>        -> "ok lock item=<id> locked=<0/1> trade=<0/1>" (trade = Item::CanBeTraded: mail, AH, trade)
    static std::vector<std::string> LockCommand(Player* p, std::vector<std::string> const& t)
    {
        std::vector<std::string> out;
        if (t.size() == 1 && t[0] == "list")
        {
            out.push_back(Arpg::Loot::LockListLine(p));
            return out;
        }
        bool const check = !t.empty() && t[0] == "check";
        size_t const at = check ? 1 : 0;
        if (t.size() < at + 2)
        {
            out.push_back("ARPGK|err|usage: .lock list | <bag> <slot> [on|off]");
            return out;
        }
        uint8 const bag = uint8(std::atoi(t[at].c_str())), slot = uint8(std::atoi(t[at + 1].c_str()));
        Item* it = p->GetItemByPos(bag, slot);
        if (!it)
        {
            out.push_back("ARPGK|err|no item there");
            return out;
        }
        bool const now = Arpg::Loot::IsItemLocked(it->GetGUID().GetCounter());
        if (check)
        {
            out.push_back("ok lock item=" + std::to_string(it->GetEntry()) + " locked=" + (now ? "1" : "0") + " trade=" +
                (it->CanBeTraded(true, true) ? "1" : "0"));
            return out;
        }
        bool const want = t.size() > 2 ? (t[2] == "on") : !now;
        Arpg::Loot::SetItemLocked(p, it, want);
        out.push_back("ARPGK|set|" + std::to_string(bag) + "|" + std::to_string(slot) + "|" + (want ? "1" : "0") + "|" +
            std::to_string(it->GetEntry()));
        out.push_back(Arpg::Loot::LockListLine(p));
        return out;
    }

    // .arpg lock <char> list | <bag> <slot> [on|off] | check <bag> <slot>
    static bool HandleArpgLock(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() < 2 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg lock <char> list | <bag> <slot> [on|off] | check <bag> <slot>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        for (std::string const& l : LockCommand(p, std::vector<std::string>(t.begin() + 1, t.end())))
            handler->SendSysMessage(l.c_str());
        return true;
    }

    // .lock list | <bag> <slot> [on|off]   (player, ArpgLock addon)
    static bool HandleMyLock(ChatHandler* handler, char const* args)
    {
        Player* p = Me(handler);
        if (!p)
            return false;
        for (std::string const& l : LockCommand(p, Tokens(args)))
            handler->SendSysMessage(l.c_str());
        return true;
    }

    // .arpg workbench disenchant <itemId>   can the item be disenchanted (the core fills DisenchantID from the client data
    // by quality / item level at startup) and with which skill (m11c: crafted blanks feed higher-level crafting)
    static bool HandleWorkbenchDisenchant(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        ItemTemplate const* it = t.size() == 1 ? sObjectMgr->GetItemTemplate(uint32(std::atoi(t[0].c_str()))) : nullptr;
        if (!it)
            return Fail(handler, "usage: .arpg workbench disenchant <itemId>");
        handler->PSendSysMessage("ok item=%u q=%u ilvl=%u disenchant_id=%u skill=%d loot=%u", it->ItemId, it->Quality, it->ItemLevel,
            it->DisenchantID, int32(it->RequiredDisenchantSkill), LootTemplates_Disenchant.HaveLootFor(it->DisenchantID) ? 1u : 0u);
        return true;
    }

    // .alertrange set <alert> <leave>   (player, ArpgUI) the character's alert / leave distances; 0 0 = the server defaults.
    // Answers with a hidden "ARPGA|<alert>|<leave>" line.
    static bool HandleMyAlertRange(ChatHandler* handler, char const* args)
    {
        Player* p = Me(handler);
        if (!p)
            return false;
        std::vector<std::string> t = Tokens(args);
        if (t.size() == 2)
            Arpg::Monsters::SetAlertRanges(p, float(std::atof(t[0].c_str())), float(std::atof(t[1].c_str())));
        float alert = 0.0f, leave = 0.0f;
        Arpg::Monsters::GetAlertRanges(p, alert, leave);
        handler->PSendSysMessage("ARPGA|%d|%d", int(alert), int(leave));
        return true;
    }

    static bool HandleMyAhInfoData(ChatHandler* handler, char const* args)
    {
        Player* p = Me(handler);
        if (!p)
            return false;
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 3)
            return true;
        uint32 const itemId = uint32(std::strtoul(t[0].c_str(), nullptr, 10));
        int32 const suffix = int32(std::strtol(t[1].c_str(), nullptr, 10));
        uint64 const buyout = std::strtoull(t[2].c_str(), nullptr, 10);
        for (uint8 house : { uint8(AUCTIONHOUSE_ALLIANCE), uint8(AUCTIONHOUSE_HORDE), uint8(AUCTIONHOUSE_NEUTRAL) })
        {
            AuctionHouseObject* ah = sAuctionMgr->GetAuctionsMapByHouseId(house);
            for (auto it = ah->GetAuctionsBegin(); it != ah->GetAuctionsEnd(); ++it)
            {
                AuctionEntry const* a = it->second;
                if (a->itemEntry != itemId || a->buyout != buyout)
                    continue;
                Item* item = sAuctionMgr->GetAItem(a->itemGUIDLow);
                if (!item || item->GetItemRandomPropertyId() != suffix)
                    continue;
                std::string lines = Arpg::Loot::StoredItemPreview(uint32(a->itemGUIDLow));
                if (!lines.empty())
                    handler->PSendSysMessage("ARPGA|%u|%d|%llu|%s", itemId, suffix, (unsigned long long)buyout, lines.c_str());
                return true;
            }
        }
        return true;
    }

    // .lootinfo data   one "ARPGV|<item>|<suffix id>|<lines>" per planned item of the loot window the player has open
    static bool HandleMyLootInfoData(ChatHandler* handler, char const* /*args*/)
    {
        Player* p = Me(handler);
        if (!p)
            return false;
        ObjectGuid g = p->GetLootGUID();
        ::Loot* loot = nullptr;
        if (g.IsCreatureOrVehicle())
        {
            if (Creature* c = p->GetMap()->GetCreature(g))
                loot = &c->loot;
        }
        else if (g.IsGameObject())
        {
            if (GameObject* go = p->GetMap()->GetGameObject(g))
                loot = &go->loot;
        }
        if (!loot)
            return true;
        for (LootItem const& li : loot->items)
        {
            if (li.is_looted || li.currency || li.randomPropertyId >= 0)
                continue;
            std::string preview = Arpg::Loot::PlanPreview(p, li.itemid, li.randomPropertyId);
            if (!preview.empty())
                handler->PSendSysMessage("ARPGV|%u|%d|%s", li.itemid, li.randomPropertyId, preview.c_str());
        }
        return true;
    }

    // .arpg blank for <char> <itemId>   the blank that character would get for this item (its loot level and spec)
    // .arpg dk info <char>   m15 Death Knight state (level, zone, plate, kit spells known / due / too early, skipped quests)
    static bool HandleDkInfo(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = OnlineChar(handler, t, "usage: .arpg dk info <char>");
        if (!p)
            return false;
        handler->PSendSysMessage("ok %s", Arpg::Character::DescribeDeathKnight(p).c_str());
        return true;
    }

    // .arpg dk weapon <char> [spellId]   m32: weapon factor and its parts; with a spell id also whether it is scaled
    static bool HandleDkWeapon(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() == 2)
        {
            uint32 const spell = uint32(std::strtoul(t[1].c_str(), nullptr, 10));
            t.pop_back();
            Player* p = OnlineChar(handler, t, "usage: .arpg dk weapon <char> [spellId]");
            if (!p)
                return false;
            handler->PSendSysMessage("ok %s spell=%u scaled=%u", Arpg::Character::DescribeDkWeapon(p).c_str(), spell,
                Arpg::Character::DkWeaponScales(spell) ? 1u : 0u);
            return true;
        }
        Player* p = OnlineChar(handler, t, "usage: .arpg dk weapon <char> [spellId]");
        if (!p)
            return false;
        handler->PSendSysMessage("ok %s", Arpg::Character::DescribeDkWeapon(p).c_str());
        return true;
    }

    // .arpg rogue shield <char>   m78: what the main weapon stands in for now
    static bool HandleRogueShield(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = OnlineChar(handler, t, "usage: .arpg rogue shield <char>");
        if (!p)
            return false;
        handler->PSendSysMessage("ok %s", Arpg::Character::DescribeShieldRogue(p).c_str());
        return true;
    }

    // .arpg rogue cast <char> <spell>|swing [n]   m78 test: the spell (triggered, item checks on) or auto attacks at the nearest enemy
    static bool HandleRogueCast(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        std::string const what = t.size() > 1 ? t[1] : "";
        int const n = t.size() > 2 ? std::clamp(atoi(t[2].c_str()), 1, 100) : 1;
        if (t.size() > 1)
            t.resize(1);
        Player* p = OnlineChar(handler, t, "usage: .arpg rogue cast <char> <spell>|swing [n]");
        if (!p)
            return false;
        handler->PSendSysMessage("ok %s", Arpg::Character::ShieldRogueCastTest(p, what == "swing" ? 0 : uint32(atoi(what.c_str())), n).c_str());
        return true;
    }

    // .arpg shaman weapon <char>   m49: Enhancement's weapon factor, its parts and the spell power percentage in force
    static bool HandleShamanWeapon(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = OnlineChar(handler, t, "usage: .arpg shaman weapon <char>");
        if (!p)
            return false;
        handler->PSendSysMessage("ok %s", Arpg::Character::DescribeEnhancementWeapon(p).c_str());
        return true;
    }

    // .arpg shaman shield <char>   m50: what the shield gives an Enhancement shaman now
    static bool HandleShamanShield(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = OnlineChar(handler, t, "usage: .arpg shaman shield <char>");
        if (!p)
            return false;
        handler->PSendSysMessage("ok %s", Arpg::Character::DescribeShieldShaman(p).c_str());
        return true;
    }

    // .arpg shaman flametongue <char>   m50 test: Flametongue Weapon on the main hand
    static bool HandleShamanFlametongue(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = OnlineChar(handler, t, "usage: .arpg shaman flametongue <char>");
        if (!p)
            return false;
        handler->PSendSysMessage("ok %s", Arpg::Character::FlametongueCastTest(p).c_str());
        return true;
    }

    // .arpg shaman lavalash <char> [count]   m50 test: Flame Shock + Lava Lash on the nearest enemy; count = who burns now
    static bool HandleShamanLavaLash(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        bool const count = t.size() == 2 && t[1] == "count";
        if (count)
            t.pop_back();
        Player* p = OnlineChar(handler, t, "usage: .arpg shaman lavalash <char> [count]");
        if (!p)
            return false;
        handler->PSendSysMessage("ok %s", Arpg::Character::LavaLashTest(p, !count).c_str());
        return true;
    }

    // .arpg dk skip <char>   runs the class-step skip now (it also runs at login and on every quest reward)
    static bool HandleDkSkip(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = OnlineChar(handler, t, "usage: .arpg dk skip <char>");
        if (!p)
            return false;
        handler->PSendSysMessage("ok dk skip changes=%d", Arpg::Character::RunDeathKnightQuestSkip(p));
        return true;
    }

    // .arpg questchain info <questId>   is it a chain end (m14), its zone, quality, chain length
    // .arpg questchain skip <char> <questId>: which skipped breadcrumbs accepting the quest would credit (quest pass 27)
    static bool HandleQuestChainSkip(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = OnlineChar(handler, t, "usage: .arpg questchain skip <char> <questId>");
        if (!p || t.size() != 2)
            return p ? Fail(handler, "usage: .arpg questchain skip <char> <questId>") : false;
        uint32 id = uint32(atoi(t[1].c_str()));
        Quest const* quest = sObjectMgr->GetQuestTemplate(id);
        if (!quest)
            return Fail(handler, "no such quest");
        handler->PSendSysMessage("ok skip %s cantake=%u status=%u", Arpg::World::DescribeBreadcrumbSkip(p, id).c_str(),
            p->CanTakeQuest(quest, false) ? 1u : 0u, uint32(p->GetQuestStatus(id)));
        return true;
    }

    // .arpg questchain forget <char> <questId> [questId...]: drop the quests from the log and from the done list (tests)
    static bool HandleQuestChainForget(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = OnlineChar(handler, t, "usage: .arpg questchain forget <char> <questId> [questId...]");
        if (!p || t.size() < 2)
            return p ? Fail(handler, "usage: .arpg questchain forget <char> <questId> [questId...]") : false;
        std::string out;
        for (size_t i = 1; i < t.size(); ++i)
        {
            uint32 id = uint32(atoi(t[i].c_str()));
            if (!sObjectMgr->GetQuestTemplate(id))
                return Fail(handler, "no such quest");
            for (uint8 slot = 0; slot < MAX_QUEST_LOG_SIZE; ++slot)   // RemoveActiveQuest leaves the log slot
                if (p->GetQuestSlotQuestId(slot) == id)
                    p->SetQuestSlot(slot, 0);
            if (p->GetQuestStatus(id) != QUEST_STATUS_NONE)
                p->RemoveActiveQuest(id, true, true);
            p->RemoveRewardedQuest(id);
            out += " " + std::to_string(id) + ":" + std::to_string(uint32(p->GetQuestStatus(id)));
        }
        handler->PSendSysMessage("ok forget%s", out.c_str());
        return true;
    }

    static bool HandleQuestChainInfo(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 1)
            return Fail(handler, "usage: .arpg questchain info <questId>");
        handler->PSendSysMessage("ok %s", Arpg::Loot::DescribeQuestChain(uint32(atoi(t[0].c_str()))).c_str());
        return true;
    }

    // .arpg questchain reward <char> <questId>   completes and hands in the quest for real (Player::RewardQuest, like
    // .quest reward; any earlier completion is forgotten first, so tests can repeat it) -> the OnQuestRewarded path.
    static bool HandleQuestChainReward(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = OnlineChar(handler, t, "usage: .arpg questchain reward <char> <questId>");
        if (!p || t.size() != 2)
            return p ? Fail(handler, "usage: .arpg questchain reward <char> <questId>") : false;
        uint32 id = uint32(atoi(t[1].c_str()));
        Quest const* quest = sObjectMgr->GetQuestTemplate(id);
        if (!quest)
            return Fail(handler, "no such quest");
        // Clear the quest's log slot first: RemoveActiveQuest alone leaves it, and AddQuest then shows a second copy.
        for (uint8 slot = 0; slot < MAX_QUEST_LOG_SIZE; ++slot)
            if (p->GetQuestSlotQuestId(slot) == id)
                p->SetQuestSlot(slot, 0);
        p->RemoveActiveQuest(id, false);
        p->RemoveRewardedQuest(id);
        p->AddQuest(quest, nullptr);
        p->CompleteQuest(id);
        if (p->GetQuestStatus(id) != QUEST_STATUS_COMPLETE)
            return Fail(handler, "could not complete the quest");
        p->RewardQuest(quest, 0, p);
        handler->PSendSysMessage("ok rewarded quest=%u status=%u", id, uint32(p->GetQuestStatus(id)));
        return true;
    }

    static bool HandleBlankFor(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = OnlineChar(handler, t, "usage: .arpg blank for <char> <itemId>");
        if (!p || t.size() != 2)
            return p ? Fail(handler, "usage: .arpg blank for <char> <itemId>") : false;
        uint32 item = uint32(atoi(t[1].c_str()));
        uint32 blank = Arpg::Loot::BlankForItem(p, item);
        ItemTemplate const* bp = blank ? sObjectMgr->GetItemTemplate(blank) : nullptr;
        if (!bp)
            return Fail(handler, "no blank for that item");
        handler->PSendSysMessage("ok item=%u blank=%u name=%s q=%u req=%u stat1=%u:%d stat2=%u:%d blank_check=%d", item, blank,
            bp->Name1.c_str(), bp->Quality, bp->RequiredLevel, bp->ItemStat[0].ItemStatType, bp->ItemStat[0].ItemStatValue,
            bp->ItemStat[1].ItemStatType, bp->ItemStat[1].ItemStatValue, Arpg::Loot::IsBlank(blank) ? 1 : 0);
        return true;
    }

    // .arpg blank stats <blankId>   a blank's stat lines as type:value (m79)
    static bool HandleBlankStats(ChatHandler* handler, char const* args)
    {
        uint32 id = uint32(atoi(args));
        ItemTemplate const* p = Arpg::Loot::IsBlank(id) ? sObjectMgr->GetItemTemplate(id) : nullptr;
        if (!p)
            return Fail(handler, "usage: .arpg blank stats <blankId>");
        std::string s;
        for (uint8 i = 0; i < MAX_ITEM_PROTO_STATS; ++i)
            if (p->ItemStat[i].ItemStatValue)
                s += " " + std::to_string(p->ItemStat[i].ItemStatType) + ":" + std::to_string(p->ItemStat[i].ItemStatValue);
        handler->PSendSysMessage("ok blank=%u ilvl=%u q=%u%s", id, p->ItemLevel, p->Quality, s.c_str());
        return true;
    }

    // .arpg blank buy <char> <slot index> <quality 2-4>   the companion's "Blank bases" purchase (slot index as in the menu)
    static bool HandleBlankBuy(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = OnlineChar(handler, t, "usage: .arpg blank buy <char> <slot> <quality>");
        if (!p || t.size() != 3)
            return p ? Fail(handler, "usage: .arpg blank buy <char> <slot> <quality>") : false;
        std::string out;
        bool ok = Arpg::Loot::BuyBlank(p, atoi(t[1].c_str()), uint32(atoi(t[2].c_str())), out);
        handler->PSendSysMessage("%s %s", ok ? "ok" : "fail", out.c_str());
        return true;
    }

    // .arpg test beams <char>   loot beams currently up over that character's kills
    static bool HandleTestBeams(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 1 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test beams <char>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        handler->PSendSysMessage("ok beams=%d", Arpg::Loot::ActiveBeams(p));
        return true;
    }

    // .arpg test entries   the highest creature template entry the server loaded: a MoP creature GUID carries only 20 bits of
    // the entry, so anything above 1,048,575 reaches the client cut and shows as nothing (2026-11-26 invisible companion).
    static bool HandleTestEntries(ChatHandler* handler, char const* /*args*/)
    {
        uint32 maxEntry = 0, over = 0;
        for (auto const& [entry, tmpl] : *sObjectMgr->GetCreatureTemplates())
        {
            maxEntry = std::max(maxEntry, entry);
            if (entry > 0xFFFFF)
                ++over;
        }
        handler->PSendSysMessage("ok creature max_entry=%u over_20bit=%u", maxEntry, over);
        return true;
    }

    // .arpg test visual <char> <spellId>|clear   (owner picks the loot beam / Champion glow) puts that spell's visual on the
    // creature nearest to the character for 60 s: as an aura if the spell is one, else cast on itself (triggered).
    // "clear" removes the last one shown.
    static bool HandleTestVisual(ChatHandler* handler, char const* args)
    {
        static std::map<uint64, std::pair<ObjectGuid, uint32>> shown;   // player guid -> (creature, spell)
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 2 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test visual <char> <spellId>|clear");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        uint64 key = p->GetGUID().GetRawValue();
        auto last = shown.find(key);
        if (last != shown.end())
        {
            if (Creature* old = ObjectAccessor::GetCreature(*p, last->second.first))
                old->RemoveAurasDueToSpell(last->second.second);
            shown.erase(last);
        }
        if (t[1] == "clear")
        {
            handler->SendSysMessage("ok visual cleared");
            return true;
        }
        uint32 spellId = uint32(std::strtoul(t[1].c_str(), nullptr, 10));
        SpellInfo const* si = sSpellMgr->GetSpellInfo(spellId);
        if (!si)
            return Fail(handler, "unknown spell " + t[1]);
        Creature* c = nullptr;
        float best = 30.0f;
        std::list<Unit*> units;
        Trinity::AnyUnitInObjectRangeCheck check(p, best);
        Trinity::UnitListSearcher<Trinity::AnyUnitInObjectRangeCheck> searcher(p, units, check);
        Cell::VisitAllObjects(p, searcher, best);
        for (Unit* u : units)
            if (Creature* cr = u->ToCreature())
                if (cr->IsAlive() && !cr->IsPet() && p->GetDistance(cr) < best)
                {
                    best = p->GetDistance(cr);
                    c = cr;
                }
        if (!c)
            return Fail(handler, "no creature within 30 yards");
        char const* how = "aura";
        if (Aura* a = c->AddAura(spellId, c))
        {
            a->SetMaxDuration(60000);
            a->SetDuration(60000);
        }
        else
        {
            c->CastSpell(c, spellId, true);
            how = "cast";
        }
        shown[key] = { c->GetGUID(), spellId };
        handler->PSendSysMessage("ok visual spell=%u on=%s (%u) as=%s", spellId, c->GetName().c_str(), c->GetEntry(), how);
        return true;
    }

    // .arpg test weapons <char> [itemId]   (m6-any-weapon) grants what's missing, then reports the proficiencies known and,
    // with an item id, whether the character could equip it (equip error code; 0 = yes)
    static bool HandleTestWeapons(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.empty() || t.size() > 2 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test weapons <char> [itemId]");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        int added = Arpg::Character::ApplyAnyWeapon(p);
        std::string line = "ok " + Arpg::Character::DescribeAnyWeapon(p) + " added=" + std::to_string(added);
        if (t.size() == 2)
        {
            uint32 itemId = uint32(std::strtoul(t[1].c_str(), nullptr, 10));
            ItemTemplate const* proto = sObjectMgr->GetItemTemplate(itemId);
            if (!proto)
                return Fail(handler, "unknown item " + t[1]);
            line += " item=" + std::to_string(itemId) + " canuse=" + std::to_string(uint32(p->CanUseItem(proto)));
        }
        handler->SendSysMessage(line.c_str());
        return true;
    }

    // .arpg test accountprof <char>   (2026-11-30) runs the login sync of account-wide professions now
    static bool HandleTestAccountProf(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 1 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test accountprof <char>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        handler->PSendSysMessage("ok %s", Arpg::Character::SyncAccountProfessions(p).c_str());
        return true;
    }

    // .arpg test altlevel <char> list|<level> [accountMax]   (m27-alt-catchup) the companion's level options / raise; accountMax
    // stands in for the account's highest level (the test account has no character between 1 and 90).
    static bool HandleTestAltLevel(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() < 2 || t.size() > 3 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test altlevel <char> list|<level> [accountMax]");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        int const accountMax = t.size() == 3 ? std::atoi(t[2].c_str()) : -1;
        if (t[1] == "list")
        {
            std::string list;
            for (int level : Arpg::Character::AltLevelOptions(p, accountMax))
                list += (list.empty() ? "" : ",") + std::to_string(level);
            std::string mates;
            for (Arpg::Character::AccountMate const& m : Arpg::Character::AccountMates(p))
                mates += (mates.empty() ? "" : "; ") + m.Label();
            handler->PSendSysMessage("ok altlevel %s level=%u accountmax=%d options=[%s] mates=[%s]", p->GetName().c_str(),
                uint32(p->GetLevel()), accountMax < 0 ? Arpg::Character::AccountMaxLevel(p) : accountMax, list.c_str(), mates.c_str());
            return true;
        }
        std::string why;
        if (!Arpg::Character::RaiseAlt(p, std::atoi(t[1].c_str()), why, accountMax))
            return Fail(handler, "refused: " + why);
        handler->PSendSysMessage("ok altlevel %s level=%u xp=%u", p->GetName().c_str(), uint32(p->GetLevel()),
            p->GetUInt32Value(PLAYER_FIELD_XP));
        return true;
    }

    // .arpg test alttaxi <char> <fromChar> [clear]   (m27-alt-catchup) copies an account mate's flight paths; clear = forget every
    // path first (all zero, not even the starting ones).
    static bool HandleTestAltTaxi(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() < 2 || t.size() > 3 || !IsNameLike(t[0]) || !IsNameLike(t[1]))
            return Fail(handler, "usage: .arpg test alttaxi <char> <fromChar> [clear]");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        if (t.size() == 3 && t[2] == "clear")
        {
            std::string zeros;
            for (int i = 0; i < TaxiMaskSize; ++i)
                zeros += "0 ";
            p->m_taxi.LoadTaxiMask(zeros);
        }
        std::string const from = NormalizeName(t[1]);
        uint32 fromGuid = 0;
        for (Arpg::Character::AccountMate const& m : Arpg::Character::AccountMates(p))
            if (m.name == from)
                fromGuid = m.guid;
        if (!fromGuid)
            return Fail(handler, from + " is not another character on this account");
        std::string why;
        int const added = Arpg::Character::CopyFlightPaths(p, fromGuid, why);
        if (added < 0)
            return Fail(handler, "refused: " + why);
        uint32 known = 0;
        for (uint32 node = 1; node <= TaxiMaskSize * 8; ++node)
            if (sTaxiNodesStore.LookupEntry(node) && p->m_taxi.IsTaximaskNodeKnown(node))
                ++known;
        handler->PSendSysMessage("ok alttaxi %s added=%d %s known=%u", p->GetName().c_str(), added, why.c_str(), known);
        return true;
    }

    // .arpg test rarescan <char> <entry>   (m10-unique-alert) summons creature <entry> 20 yd away for 20 s and runs the rare scan
    // the player tick runs every 2 s (a classic rare gets the ArpgUI alert, event "unique alert kind=rare").
    static bool HandleTestRareScan(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 2 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test rarescan <char> <entry>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        uint32 entry = uint32(std::strtoul(t[1].c_str(), nullptr, 10));
        if (!sObjectMgr->GetCreatureTemplate(entry))
            return Fail(handler, "unknown creature " + t[1]);
        Position pos = p->GetNearPosition(20.0f, 0.0f);
        Creature* c = p->SummonCreature(entry, pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ(), 0.0f,
            TEMPSUMMON_TIMED_DESPAWN, Milliseconds(20000));
        if (!c)
            return Fail(handler, "could not summon");
        Arpg::Monsters::ScanRaresNear(p);
        handler->PSendSysMessage("ok rarescan entry=%u rank=%u dist=%d", entry, c->GetCreatureTemplate()->rank, int(p->GetExactDist2d(c)));
        return true;
    }

    // .arpg test questreward <char> <itemId>   (m10-quest-loot) the item arrives as a quest reward would: stored, upgraded to
    // its blank at the character's level, affixes rolled. Prints what ended up in the bags.
    static bool HandleTestQuestReward(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 2 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test questreward <char> <itemId>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        uint32 itemId = uint32(std::strtoul(t[1].c_str(), nullptr, 10));
        ItemPosCountVec dest;
        if (!sObjectMgr->GetItemTemplate(itemId) || p->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, itemId, 1) != EQUIP_ERR_OK)
            return Fail(handler, "cannot store item " + t[1]);
        Item* item = p->StoreNewItem(dest, itemId, true);
        if (!item)
            return Fail(handler, "store failed");
        sScriptMgr->OnItemPickup(p, item, ItemPickupSourceType::QuestReward, 0);   // the same call Player::RewardQuest makes
        Arpg::Loot::ProcessQuestRewards(p);   // what the player's next update does
        Item* now = nullptr;
        for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < INVENTORY_SLOT_ITEM_END && !now; ++slot)
            if (Item* i = p->GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
                if (i->GetEntry() == itemId || Arpg::Loot::IsBlank(i->GetEntry()))
                    now = i;
        ItemTemplate const* np = now ? now->GetTemplate() : nullptr;
        handler->PSendSysMessage("ok questreward from=%u to=%u quality=%u req=%u level=%u", itemId, np ? np->ItemId : 0u,
            np ? np->Quality : 0u, np ? np->RequiredLevel : 0u, uint32(p->GetLevel()));
        return true;
    }

    // .arpg test swingreset <char> dead|cancel|stop|bad   (c2-swing-log) sends one candidate "reset" packet to a client that
    // stopped sending attack requests (owner 2026-12-03: breaks when the target dies while the last swing answer was
    // NOT_IN_RANGE): dead = SMSG_ATTACK_SWING_ERROR DEAD_TARGET, cancel = SMSG_CANCEL_COMBAT, stop = SMSG_ATTACKSTOP (no
    // victim), bad = SMSG_ATTACK_SWING_ERROR BAD_FACING. The owner tries /startattack after each.
    static bool HandleTestSwingReset(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 2 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test swingreset <char> dead|cancel|stop|bad");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        if (t[1] == "dead")
            p->SendAttackSwingResult(ATTACKSWING_DEAD_TARGET);
        else if (t[1] == "cancel")
            p->SendAttackSwingCancelAttack();
        else if (t[1] == "stop")
            p->SendMeleeAttackStop(nullptr);
        else if (t[1] == "bad")
            p->SendAttackSwingResult(ATTACKSWING_BAD_FACING);
        else
            return Fail(handler, "kind must be dead, cancel, stop or bad");
        TC_LOG_INFO("server.worldserver", "[ARPG] swing %s swingreset %s sent", p->GetName().c_str(), t[1].c_str());
        handler->PSendSysMessage("ok swingreset %s %s sent", p->GetName().c_str(), t[1].c_str());
        return true;
    }

    // .arpg test flightdump <char>   (c2-swing-log) writes the character's last packets to <LogsDir>/flight/ (logger on at startup)
    static bool HandleTestFlightDump(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 1 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test flightdump <char>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        handler->SendSysMessage(Arpg::Character::FlightDump(p, "manual", false).c_str());
        return true;
    }

    // .arpg test unitstate <char>   read-only: why a character might not auto-attack (owner 2026-11-29: auto-attack lost after
    // cutscenes / weapon swaps, a relog fixes it). Flags, unit states, victim, swing timers, weapon, who moves the character.
    static bool HandleTestUnitState(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.empty() || t.size() > 2 || !IsNameLike(t[0]) || (t.size() == 2 && t[1] != "fix"))
            return Fail(handler, "usage: .arpg test unitstate <char> [fix]");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        auto hex = [](uint32 v) { char b[16]; snprintf(b, sizeof(b), "0x%X", v); return std::string(b); };
        uint32 const f = p->GetUInt32Value(UNIT_FIELD_FLAGS), f2 = p->GetUInt32Value(UNIT_FIELD_FLAGS_2);
        Item* mh = p->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND);
        Item* oh = p->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND);
        Unit* victim = p->GetVictim();
        Unit* sel = ObjectAccessor::GetUnit(*p, p->GetTarget());
        uint32 states = 0;   // Unit::m_state is private: read it bit by bit
        for (uint32 b = 0; b < 32; ++b)
            if (p->HasUnitState(1u << b))
                states |= 1u << b;
        std::string line = "ok unitstate " + p->GetName() +
            " flags=" + hex(f) + " flags2=" + hex(f2) + " states=" + hex(states) +
            " disarmed=" + std::to_string((f & UNIT_FLAG_DISARMED) ? 1 : 0) +
            " pacified=" + std::to_string((f & UNIT_FLAG_PACIFIED) ? 1 : 0) +
            " stunned=" + std::to_string((f & UNIT_FLAG_STUNNED) ? 1 : 0) +
            " not_selectable=" + std::to_string((f & UNIT_FLAG_NOT_SELECTABLE) ? 1 : 0) +
            " immune_npc=" + std::to_string((f & UNIT_FLAG_IMMUNE_TO_NPC) ? 1 : 0) +
            " possessed=" + std::to_string(p->HasUnitState(UNIT_STATE_POSSESSED) ? 1 : 0) +
            " melee_state=" + std::to_string(p->HasUnitState(UNIT_STATE_MELEE_ATTACKING) ? 1 : 0) +
            " casting=" + std::to_string(p->HasUnitState(UNIT_STATE_CASTING) ? 1 : 0) +
            " controlled=" + std::to_string(p->HasUnitState(UNIT_STATE_CONTROLLED) ? 1 : 0) +
            " incombat=" + std::to_string(p->IsInCombat() ? 1 : 0) +
            " attackers=" + std::to_string(p->getAttackers().size()) +
            " victim=" + (victim ? victim->GetName() : std::string("none")) +
            " selected=" + (sel ? sel->GetName() + " valid=" + std::to_string(p->IsValidAttackTarget(sel) ? 1 : 0) : std::string("none")) +
            " swing_mh=" + std::to_string(p->getAttackTimer(BASE_ATTACK)) + " swing_oh=" + std::to_string(p->getAttackTimer(OFF_ATTACK)) +
            " use_mh=" + std::to_string(p->IsUseEquipedWeapon(true) ? 1 : 0) + " can_mh=" + std::to_string(p->CanUseAttackType(BASE_ATTACK) ? 1 : 0) +
            " mh=" + (mh ? std::to_string(mh->GetEntry()) + (mh->IsBroken() ? "(broken)" : "") : std::string("none")) +
            " oh=" + (oh ? std::to_string(oh->GetEntry()) + (oh->IsBroken() ? "(broken)" : "") : std::string("none")) +
            " form=" + std::to_string(uint32(p->GetShapeshiftForm())) +
            " mover=" + (p->m_mover == p ? std::string("self") : p->m_mover ? p->m_mover->GetName() : std::string("none")) +
            " charmed=" + std::to_string(p->IsCharmed() ? 1 : 0) +
            " on_cinematic=" + std::to_string(p->GetCinematicMgr()->IsOnCinematic() ? 1 : 0) +
            " viewpoint=" + (p->GetViewpoint() ? p->GetViewpoint()->GetName() + "(" + std::to_string(p->GetViewpoint()->GetEntry()) + ")" : std::string("self")) +
            " vehicle=" + std::to_string(p->GetVehicle() ? 1 : 0) +
            " override_aa=" + std::to_string(p->GetAutoAttackSpell(BASE_ATTACK));
        // Current spells: a stale one keeps UNIT_STATE_CASTING set, and Player::Update swings only without it.
        char const* const slotName[] = { "melee", "generic", "channel", "autorepeat" };
        for (uint8 i = 0; i < CURRENT_MAX_SPELL; ++i)
            if (Spell* sp = p->GetCurrentSpell(CurrentSpellTypes(i)))
                line += std::string(" ") + slotName[i] + "=" + std::to_string(sp->GetSpellInfo()->Id) + "/state" +
                    std::to_string(uint32(sp->getState()));
        line += " nonmelee_casting=" + std::to_string(p->IsNonMeleeSpellCasted(false, false, true) ? 1 : 0);
        handler->SendSysMessage(line.c_str());
        if (t.size() == 2)
        {
            // Recovery without a relog: stop what is cast, drop a stale "casting" / "charging" state, restart the swing timer.
            p->InterruptNonMeleeSpells(true);
            p->ClearUnitState(UNIT_STATE_CASTING | UNIT_STATE_CHARGING);
            p->resetAttackTimer(BASE_ATTACK);
            p->resetAttackTimer(OFF_ATTACK);
            // A cinematic the server still thinks runs (owner 2026-12-02: cutscene trouble) keeps its camera as viewpoint.
            p->GetCinematicMgr()->EndCinematic();
            TC_LOG_INFO("server.worldserver", "[ARPG] unitstate fix %s: %s", p->GetName().c_str(), line.c_str());
            handler->SendSysMessage("ok fixed: spells interrupted, casting/charging state cleared, swing timers reset, cinematic ended");
        }
        return true;
    }

    // .arpg test spellreq <spellId> [itemId]   (m6-any-weapon-skills) a spell's equipped-item requirement as the server
    // has it now, and whether the item would satisfy it in the main hand. No character needed (spell data is shared).
    static bool HandleTestSpellReq(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.empty() || t.size() > 2)
            return Fail(handler, "usage: .arpg test spellreq <spellId> [itemId]");
        uint32 spellId = uint32(std::strtoul(t[0].c_str(), nullptr, 10));
        uint32 itemId = t.size() == 2 ? uint32(std::strtoul(t[1].c_str(), nullptr, 10)) : 0;
        bool ok = false;
        std::string line = Arpg::Character::DescribeSpellRequirement(spellId, itemId, ok);
        if (!ok)
            return Fail(handler, line);
        handler->SendSysMessage(("ok " + line).c_str());
        return true;
    }

    // .arpg test questproxy <race> <class> <questId>   (m6-start-quests) may a new race/class pair take the quest?
    static bool HandleTestQuestProxy(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 3)
            return Fail(handler, "usage: .arpg test questproxy <race> <class> <questId>");
        uint8 race = uint8(std::strtoul(t[0].c_str(), nullptr, 10));
        uint8 cls = uint8(std::strtoul(t[1].c_str(), nullptr, 10));
        uint32 questId = uint32(std::strtoul(t[2].c_str(), nullptr, 10));
        handler->PSendSysMessage("ok race=%u class=%u quest=%u %s", race, cls, questId,
            Arpg::Character::DescribeQuestProxy(race, cls, questId).c_str());
        return true;
    }

    // .arpg test cantake <char> <questId>   class check and the full "can take" check of an online character for a quest
    static bool HandleTestCanTake(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 2 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test cantake <char> <questId>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        Quest const* quest = sObjectMgr->GetQuestTemplate(uint32(std::strtoul(t[1].c_str(), nullptr, 10)));
        if (!quest)
            return Fail(handler, "unknown quest " + t[1]);
        handler->PSendSysMessage("ok %s race=%u class=%u quest=%u class_ok=%u can_take=%u status=%u", p->GetName().c_str(),
            p->GetRace(), p->GetClass(), quest->GetQuestId(), uint32(p->SatisfyQuestClass(quest, false)),
            uint32(p->CanTakeQuest(quest, false)), uint32(p->GetQuestStatus(quest->GetQuestId())));
        return true;
    }

    // .arpg test professions <char>   the professions panel line of an online character
    static bool HandleTestProfessions(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 1 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test professions <char>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        handler->SendSysMessage(ProfessionsDataLine(p).c_str());
        return true;
    }

    // .professions data   (player) the panel line for ArpgUI
    // .professions abandon <name>   (m9-stacks-trainer) the deliberate way to drop a primary profession (the client's
    // abandon button is refused, see Character/ProfessionGuard).
    static bool HandleMyProfessionsAbandon(ChatHandler* handler, char const* args)
    {
        Player* p = Me(handler);
        if (!p)
            return false;
        std::string out;
        if (!Arpg::Character::AbandonProfession(p, Arpg::Character::ProfessionByName(args ? args : ""), out))
            return Fail(handler, out);
        handler->PSendSysMessage("ok %s", out.c_str());
        return true;
    }

    // .arpg test unlearnskill <char> <skillName>   the client's abandon (CMSG_UNLEARN_SKILL) through the real handler;
    // replies with the professions afterwards.
    static bool HandleTestUnlearnSkill(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 2 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test unlearnskill <char> <profession>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        uint32 skill = Arpg::Character::ProfessionByName(t[1]);
        if (!skill)
            return Fail(handler, "unknown profession");
        WorldPacket pkt(CMSG_UNLEARN_SKILL, 4);
        pkt << uint32(skill);
        p->GetSession()->HandleUnlearnSkillOpcode(pkt);
        handler->PSendSysMessage("ok %s", Arpg::Character::DescribeProfessions(p).c_str());
        return true;
    }

    // .arpg test profshop <skill>                       (m10) trainer spells / recipe pages of a profession
    // .arpg test profshop <char> buy <skill> <spellId> [checkSpellId]  buys from the companion's profession trainer through the real
    //                                                   CMSG_TRAINER_BUY_SPELL handler; replies "learned=0|1 served=..."
    static bool HandleTestProfShop(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() == 1)
        {
            handler->PSendSysMessage("ok %s", Arpg::Character::DescribeProfessionShop(uint32(std::strtoul(t[0].c_str(), nullptr, 10))).c_str());
            return true;
        }
        if ((t.size() != 4 && t.size() != 5) || t[1] != "buy" || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test profshop <skill> | <char> buy <skill> <spellId> [checkSpellId]");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        Creature* pet = Arpg::Loot::CompanionOf(p);
        if (!pet)
            return Fail(handler, "no companion (use .arpg lootpet on)");
        uint32 const skill = uint32(std::strtoul(t[2].c_str(), nullptr, 10));
        uint32 const spell = uint32(std::strtoul(t[3].c_str(), nullptr, 10));
        Arpg::Character::SelectTrainer(p, skill);
        ObjectGuid g = pet->GetGUID();
        WorldPacket pkt(CMSG_TRAINER_BUY_SPELL, 4 + 4 + 9);
        pkt << uint32(spell) << uint32(pet->GetEntry());
        pkt.WriteBit(g[1]); pkt.WriteBit(g[4]); pkt.WriteBit(g[0]); pkt.WriteBit(g[6]);
        pkt.WriteBit(g[3]); pkt.WriteBit(g[2]); pkt.WriteBit(g[5]); pkt.WriteBit(g[7]);
        pkt.FlushBits();
        pkt.WriteByteSeq(g[3]); pkt.WriteByteSeq(g[1]); pkt.WriteByteSeq(g[4]); pkt.WriteByteSeq(g[7]);
        pkt.WriteByteSeq(g[0]); pkt.WriteByteSeq(g[5]); pkt.WriteByteSeq(g[6]); pkt.WriteByteSeq(g[2]);
        p->GetSession()->HandleTrainerBuySpellOpcode(pkt);
        uint32 const check = t.size() == 5 ? uint32(std::strtoul(t[4].c_str(), nullptr, 10)) : spell;
        handler->PSendSysMessage("ok %s learned=%u %s", p->GetName().c_str(), p->HasSpell(check) ? 1u : 0u,
            Arpg::Character::DescribeServedTrainer(p).c_str());
        return true;
    }

    // .arpg test gather <char> <skillId> <have> <need>   what the gather check answers below the requirement (2026-11-28)
    static bool HandleTestGather(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 4 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test gather <char> <skillId> <have> <need>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        bool allowed = ArpgHooks::GatherUnderskilled && ArpgHooks::GatherUnderskilled(p, uint32(std::stoul(t[1])),
            std::stoi(t[2]), std::stoi(t[3]));
        handler->PSendSysMessage("ok gather allowed=%u", allowed ? 1u : 0u);
        return true;
    }

    // .arpg nodes list <char> [radius]   herb and ore spots near: how many are changed to the players' level (m63)
    static bool HandleNodesList(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        float const radius = t.size() > 1 ? std::clamp(float(std::atof(t[1].c_str())), 10.0f, 150.0f) : 150.0f;
        Player* p = OnlineChar(handler, t, "usage: .arpg nodes list <char> [radius]");
        if (!p)
            return false;
        handler->PSendSysMessage("ok %s", Arpg::Character::DescribeLevelNodes(p, radius).c_str());
        return true;
    }

    // .arpg nodes loot <char>   rolls the loot of the nearest changed node through the real loot path (nothing is given)
    static bool HandleNodesLoot(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = OnlineChar(handler, t, "usage: .arpg nodes loot <char>");
        if (!p)
            return false;
        handler->PSendSysMessage("ok %s", Arpg::Character::LevelNodeLoot(p).c_str());
        return true;
    }

    // .arpg nodes material <char> <itemId>   leather / cloth as the nearest scaled monster would drop it
    static bool HandleNodesMaterial(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = OnlineChar(handler, t, "usage: .arpg nodes material <char> <itemId>");
        if (!p)
            return false;
        if (t.size() != 2)
            return Fail(handler, "usage: .arpg nodes material <char> <itemId>");
        handler->PSendSysMessage("ok %s", Arpg::Character::LevelMaterialTest(p, uint32(std::strtoul(t[1].c_str(), nullptr, 10))).c_str());
        return true;
    }

    // .arpg test catchup <nodeEntry> <skill>   the loot id a character of that skill gets from the node (0 = its own / none)
    static bool HandleTestCatchUp(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 2)
            return Fail(handler, "usage: .arpg test catchup <nodeEntry> <skill>");
        uint32 node = uint32(std::stoul(t[0]));
        uint32 loot = Arpg::Character::CatchUpLootId(node, std::stoi(t[1]));
        GameObjectTemplate const* go = loot ? nullptr : sObjectMgr->GetGameObjectTemplate(node);
        handler->PSendSysMessage("ok catchup node=%u skill=%s loot=%u%s", node, t[1].c_str(), loot, go ? " (own)" : "");
        return true;
    }

    // .arpg test craftrange <yellow> <grey>   a recipe's thresholds after the widening
    static bool HandleTestCraftRange(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 2)
            return Fail(handler, "usage: .arpg test craftrange <yellow> <grey>");
        handler->PSendSysMessage("ok %s", Arpg::Character::DescribeCraftRange(uint32(std::stoul(t[0])), uint32(std::stoul(t[1]))).c_str());
        return true;
    }

    // .arpg test disenchant <char> <itemId>   m25: the first such item in the character's bags - its skill requirement, whether
    // the cast may go below it (ArpgHooks::GatherUnderskilled), the loot id it gets and the Disenchant skill-up range
    static bool HandleTestDisenchant(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 2 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test disenchant <char> <itemId>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        Item* it = p->GetItemByEntry(uint32(std::stoul(t[1])));
        if (!it)
            return Fail(handler, "item not in bags");
        ItemTemplate const* tp = it->GetTemplate();
        int32 const have = p->GetSkillValue(SKILL_ENCHANTING), need = int32(tp->RequiredDisenchantSkill);
        bool const allowed = (need <= have || (ArpgHooks::GatherUnderskilled &&
            ArpgHooks::GatherUnderskilled(p, SKILL_ENCHANTING, have, need))) &&
            !(ArpgHooks::ItemLocked && ArpgHooks::ItemLocked(it));   // m26: locked items can't be disenchanted
        uint32 const loot = Arpg::Character::DisenchantLootId(p, it, tp->DisenchantID);
        handler->PSendSysMessage("ok disenchant item=%u need=%d have=%d allowed=%u loot=%u->%u %s", tp->ItemId, need, have,
            allowed ? 1u : 0u, tp->DisenchantID, loot, Arpg::Character::DescribeCraftRange(1, 1, 13262).c_str());
        return true;
    }

    // .arpg test materials <char> <itemId> <count>   a loot with that one item through the materials multiplier
    static bool HandleTestMaterials(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 3 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test materials <char> <itemId> <count>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        ::Loot loot;
        LootItem li;
        li.itemid = uint32(std::stoul(t[1]));
        li.count = uint32(std::stoul(t[2]));
        loot.items.push_back(li);
        Arpg::Character::MultiplyMaterials(&loot, p);
        handler->PSendSysMessage("ok materials item=%u count=%u", loot.items[0].itemid, loot.items[0].count);
        return true;
    }

    // .arpg test nexttier <char> <itemId>   a gather loot of one stack of itemId through the next-tier bonus (m10b);
    // prints every item of the loot afterwards
    static bool HandleTestNextTier(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 2 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test nexttier <char> <itemId>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        ::Loot loot;
        LootItem li;
        li.itemid = uint32(std::stoul(t[1]));
        li.count = 2;
        loot.items.push_back(li);
        Arpg::Character::AddNextTier(&loot, p);
        std::string all;
        for (LootItem const& x : loot.items)
            all += " " + std::to_string(x.itemid) + "x" + std::to_string(x.count);
        handler->PSendSysMessage("ok nexttier items=%u%s", uint32(loot.items.size()), all.c_str());
        return true;
    }

    // .arpg test heal <char> <amount> [healer]   the character drops to half health, then is healed for <amount> through
    // the core's heal path (Unit::DealHeal -> OnHeal hooks: heal shield, heal procs, heal -> damage, Vows). healer = another
    // online character doing the heal (m17-vows: Bloodbound lowers heals from others); default: the character itself.
    // .arpg test aura <char> <spellId> [remove]: puts a spell's aura on the character (from itself), or removes it
    // (m19b: a -20% damage-taken cooldown before a ground skill).
    static bool HandleTestAura(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if ((t.size() != 2 && t.size() != 3) || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test aura <char> <spellId> [remove]");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        uint32 const spell = uint32(std::atoi(t[1].c_str()));
        if (!sSpellMgr->GetSpellInfo(spell))
            return Fail(handler, "unknown spell");
        if (t.size() == 3)
        {
            p->RemoveAurasDueToSpell(spell);
            handler->PSendSysMessage("ok aura removed spell=%u", spell);
            return true;
        }
        Aura* a = p->AddAura(spell, p);
        if (!a)
            return Fail(handler, "aura not applied");
        handler->PSendSysMessage("ok aura spell=%u duration=%d", spell, a->GetMaxDuration());
        return true;
    }

    // .arpg test spell <char> <spellId> learn|forget: teaches or removes one spell (m47: riding licences for a flying mount).
    static bool HandleTestSpell(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 3 || !IsNameLike(t[0]) || (t[2] != "learn" && t[2] != "forget"))
            return Fail(handler, "usage: .arpg test spell <char> <spellId> learn|forget");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        uint32 const spell = uint32(std::atoi(t[1].c_str()));
        if (!sSpellMgr->GetSpellInfo(spell))
            return Fail(handler, "unknown spell");
        if (t[2] == "learn")
            p->LearnSpell(spell, false);
        else
            p->RemoveSpell(spell);
        handler->PSendSysMessage("ok spell=%u known=%d", spell, p->HasSpell(spell) ? 1 : 0);
        return true;
    }

    // .arpg test step <char> <yards>: moves the character that far straight ahead (near teleport; m19 Lob: leave a pool).
    static bool HandleTestStep(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() < 2 || t.size() > 3 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test step <char> <yards> [yards up]");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        float const d = std::clamp(float(std::atof(t[1].c_str())), -100.0f, 100.0f);
        float const x = p->GetPositionX() + d * std::cos(p->GetOrientation());
        float const y = p->GetPositionY() + d * std::sin(p->GetOrientation());
        float z = p->GetMap()->GetHeight(p->GetPhaseMask(), x, y, p->GetPositionZ() + 5.0f);
        if (z < p->GetPositionZ() - 20.0f)
            z = p->GetPositionZ();
        float const up = t.size() > 2 ? std::clamp(float(std::atof(t[2].c_str())), 0.0f, 50.0f) : 0.0f;
        p->NearTeleportTo(x, y, z + 0.5f + up, p->GetOrientation());
        handler->PSendSysMessage("ok step %.1f", d);
        return true;
    }

    static bool HandleTestHeal(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if ((t.size() != 2 && t.size() != 3) || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test heal <char> <amount> [healer]");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        if (!p->IsAlive())
            p->ResurrectPlayer(0.5f);   // a test pack may have killed it
        p->SetHealth(std::max<uint32>(1, p->GetMaxHealth() / 2));
        Unit* healer = p;
        if (t.size() == 3)
        {
            Player* h = IsNameLike(t[2]) ? ObjectAccessor::FindPlayerByName(NormalizeName(t[2])) : nullptr;
            if (!h || !h->IsInWorld())
                return Fail(handler, "healer not online");
            healer = h;
        }
        int32 gain = healer->DealHeal(p, uint32(std::strtoul(t[1].c_str(), nullptr, 10)));
        handler->PSendSysMessage("ok healed=%d health=%u/%u", gain, p->GetHealth(), p->GetMaxHealth());
        return true;
    }

    // .arpg test hurt <char> <pct>   sets the character's health to pct % (at least 1) without a fight (Mender tests)
    static bool HandleTestHurt(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 2 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test hurt <char> <pct>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld() || !p->IsAlive())
            return Fail(handler, "character not online or dead");
        uint32 const pct = std::min<uint32>(100, uint32(std::strtoul(t[1].c_str(), nullptr, 10)));
        p->SetHealth(std::max<uint32>(1, uint32(uint64(p->GetMaxHealth()) * pct / 100u)));
        handler->PSendSysMessage("ok hurt health=%u/%u", p->GetHealth(), p->GetMaxHealth());
        return true;
    }

    // .arpg test mountcast <char> <spell> [combat] [hit]   (m82) casts a mount like a player: "combat" puts the character in
    // combat first (5 s), "hit" lets the nearest hostile creature deal 1 damage during the cast. Spell 0 = state only.
    static bool HandleTestMountCast(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() < 2 || t.size() > 4 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test mountcast <char> <spell|0> [combat] [hit]");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld() || !p->IsAlive())
            return Fail(handler, "character not online or dead");
        bool const combat = std::find(t.begin() + 2, t.end(), "combat") != t.end();
        bool const hit = std::find(t.begin() + 2, t.end(), "hit") != t.end();
        uint32 const id = uint32(std::strtoul(t[1].c_str(), nullptr, 10));
        int32 check = -1;
        if (id)
        {
            SpellInfo const* info = sSpellMgr->GetSpellInfo(id);
            if (!info)
                return Fail(handler, "unknown spell");
            if (combat)
                p->SetInCombatState(true);
            Spell* probe = new Spell(p, info, TRIGGERED_NONE);
            check = int32(probe->CheckCast(true));
            delete probe;
            p->CastSpell(p, id, false);
            if (hit)
            {
                Creature* c = NearestHostile(p);
                if (!c)
                    return Fail(handler, "no hostile creature within 30 yards");
                c->DealDamage(p, 1);
            }
        }
        std::string const result = check < 0 ? "-" : check == int32(SPELL_CAST_OK) ? "ok" :
            check == int32(SPELL_FAILED_AFFECTING_COMBAT) ? "in_combat" : std::to_string(check);
        handler->PSendSysMessage("ok mountcast spell=%u check=%s combat=%d casting=%d mounted=%d", id, result.c_str(),
            p->IsInCombat() ? 1 : 0, p->GetCurrentSpell(CURRENT_GENERIC_SPELL) ? 1 : 0, p->IsMounted() ? 1 : 0);
        return true;
    }

    // .arpg test casttime <char> <spell>   (m28) the spell's cast time for the character through every ARPG cast-time hook
    static bool HandleTestCastTime(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 2 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test casttime <char> <spell>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        uint32 const spell = uint32(std::strtoul(t[1].c_str(), nullptr, 10));
        int32 base = -1;
        int32 const ct = Arpg::Character::CraftTestCastTime(p, spell, base);
        if (base < 0)
            return Fail(handler, "unknown spell");
        handler->PSendSysMessage("ok casttime spell=%u base=%d final=%d", spell, base, ct);
        return true;
    }

    // .arpg test follower <char> bodyguard|mender [mana <n>]   the Vow follower's state (the Mender's mana set first)
    static bool HandleTestFollower(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if ((t.size() < 2 || t.size() > 4) || !IsNameLike(t[0]) || (t[1] != "bodyguard" && t[1] != "mender") ||
            (t.size() == 4 && t[2] != "mana") || (t.size() == 3 && t[2] != "kill"))
            return Fail(handler, "usage: .arpg test follower <char> bodyguard|mender [mana <n> | kill]");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        int const mana = t.size() == 4 ? std::atoi(t[3].c_str()) : (t.size() == 3 ? -2 : -1);
        handler->PSendSysMessage("ok follower %s %s", t[1].c_str(), Arpg::Character::DescribeFollower(p, t[1], mana).c_str());
        return true;
    }

    // .arpg test ahpreview   the first auction whose item has affix lines: what ".ahinfo data" answers for it
    static bool HandleTestAhPreview(ChatHandler* handler, char const* /*args*/)
    {
        for (uint8 house : { uint8(AUCTIONHOUSE_ALLIANCE), uint8(AUCTIONHOUSE_HORDE), uint8(AUCTIONHOUSE_NEUTRAL) })
        {
            AuctionHouseObject* ah = sAuctionMgr->GetAuctionsMapByHouseId(house);
            for (auto it = ah->GetAuctionsBegin(); it != ah->GetAuctionsEnd(); ++it)
            {
                Item* item = sAuctionMgr->GetAItem(it->second->itemGUIDLow);
                if (!item || item->GetItemRandomPropertyId() >= 0)
                    continue;
                std::string lines = Arpg::Loot::StoredItemPreview(uint32(it->second->itemGUIDLow));
                if (lines.empty())
                    continue;
                handler->PSendSysMessage("ok auction=%u item=%u suffix=%d buyout=%llu lines=%s", it->second->Id,
                    it->second->itemEntry, item->GetItemRandomPropertyId(), (unsigned long long)it->second->buyout, lines.c_str());
                return true;
            }
        }
        return Fail(handler, "no affixed auction");
    }

    // .arpg test setskill <char> <skillId> <value>   sets a skill the character has (max raised if needed)
    static bool HandleTestSetSkill(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 3 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test setskill <char> <skillId> <value>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        uint16 const skill = uint16(std::strtoul(t[1].c_str(), nullptr, 10));
        uint16 const value = uint16(std::strtoul(t[2].c_str(), nullptr, 10));
        if (!p->HasSkill(skill))
            return Fail(handler, "character lacks that skill");
        p->SetSkill(skill, p->GetSkillStep(skill), value, std::max<uint16>(value, p->GetPureMaxSkillValue(skill)));
        handler->PSendSysMessage("ok skill=%u value=%u", uint32(skill), uint32(p->GetPureSkillValue(skill)));
        return true;
    }

    // .arpg test turnin <char> <questId> [rewardChoice]   hands in a completed quest as at its quest ender (rewards included),
    // for quest enders that cannot be reached (owner 2026-12-08: Blades of the Anointed, Scarlet Monastery).
    static bool HandleTestTurnIn(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() < 2 || t.size() > 3 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test turnin <char> <questId> [rewardChoice]");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        Quest const* quest = sObjectMgr->GetQuestTemplate(uint32(std::strtoul(t[1].c_str(), nullptr, 10)));
        if (!quest)
            return Fail(handler, "no such quest");
        uint32 reward = t.size() == 3 ? uint32(std::strtoul(t[2].c_str(), nullptr, 10)) : 0;
        if (p->GetQuestStatus(quest->GetQuestId()) != QUEST_STATUS_COMPLETE)
            return Fail(handler, "quest not complete");
        if (!p->CanRewardQuest(quest, reward, true))
            return Fail(handler, "cannot reward (bags full or wrong choice)");
        p->RewardQuest(quest, reward, p);
        handler->PSendSysMessage("ok turnin %s quest=%u", p->GetName().c_str(), quest->GetQuestId());
        return true;
    }

    // .arpg test questcredit <char> <questId> <spellId>|drop   q4: takes the quest if the character lacks it, then runs what
    // spell_arpg_quest_credit does after the character cast spellId; prints the binding and the quest status (1 complete, 3 incomplete).
    // .arpg farm <char> <op> ...   Sunsong Ranch farm (q5): status | unlock <n> | reset | show | set <plot> <state> [crop] |
    // grow <plot> [ago_s] | cast <plot> <spell> | entry <plot>
    static bool HandleFarm(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.empty() || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg farm <char> status|unlock|reset|show|set|grow|cast|entry ...");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        std::string out;
        bool ok = Arpg::World::FarmCommand(p, std::vector<std::string>(t.begin() + 1, t.end()), out);
        handler->PSendSysMessage("%s %s", ok ? "ok" : "error:", out.c_str());
        return true;
    }

    static bool HandleTestQuestCredit(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 3 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test questcredit <char> <questId> <spellId>|area<areaId>|kill<entry>|talk<entry>|pass|drop|info");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        Quest const* quest = sObjectMgr->GetQuestTemplate(uint32(std::strtoul(t[1].c_str(), nullptr, 10)));
        if (!quest)
            return Fail(handler, "no such quest");
        if (t[2] == "drop")
        {
            // Like .quest remove (test cleanup): out of the log, not rewarded.
            for (uint8 slot = 0; slot < MAX_QUEST_LOG_SIZE; ++slot)
                if (p->GetQuestSlotQuestId(slot) == quest->GetQuestId())
                {
                    p->SetQuestSlot(slot, 0);
                    p->TakeQuestSourceItem(quest->GetQuestId(), false);
                }
            p->RemoveActiveQuest(quest->GetQuestId(), false);
            p->RemoveRewardedQuest(quest->GetQuestId());
            handler->PSendSysMessage("ok questcredit drop quest=%u status=%u", quest->GetQuestId(), uint32(p->GetQuestStatus(quest->GetQuestId())));
            return true;
        }
        if (t[2] == "info")
        {
            // Read-only: quest status and every objective's counter ("Spiders ridden 3/7").
            std::string objs;
            for (QuestObjective const& o : quest->GetObjectives())
                objs += " obj" + std::to_string(o.ID) + "=" + std::to_string(p->GetQuestObjectiveCounter(o.ID)) + "/" + std::to_string(o.Amount);
            handler->PSendSysMessage("ok questcredit info status=%u%s", uint32(p->GetQuestStatus(quest->GetQuestId())), objs.c_str());
            return true;
        }
        if (t[2] == "pass")
        {
            // One pass-by check right now (arpg_quest_pass_credit): spawns in range give their credit once.
            if (p->GetQuestStatus(quest->GetQuestId()) == QUEST_STATUS_NONE)
                p->AddQuestAndCheckCompletion(quest, nullptr);
            unsigned given = Arpg::World::CheckQuestPassCredit(p);
            handler->PSendSysMessage("ok questcredit pass given=%u status=%u", given, uint32(p->GetQuestStatus(quest->GetQuestId())));
            return true;
        }
        if (t[2].rfind("area", 0) == 0)
        {
            // "area<id>": as if the character had just entered that area (arpg_quest_area_credit).
            if (p->GetQuestStatus(quest->GetQuestId()) == QUEST_STATUS_NONE)
                p->AddQuestAndCheckCompletion(quest, nullptr);
            std::string out;
            bool ok = Arpg::World::ApplyAreaCredit(p, uint32(std::strtoul(t[2].c_str() + 4, nullptr, 10)), out);
            handler->PSendSysMessage("%s questcredit %s status=%u", ok ? "ok" : "error:", out.c_str(),
                uint32(p->GetQuestStatus(quest->GetQuestId())));
            return true;
        }
        if (t[2].rfind("kill", 0) == 0)
        {
            // "kill<entry>": as if the character had just killed that creature (arpg_quest_kill_credit).
            if (p->GetQuestStatus(quest->GetQuestId()) == QUEST_STATUS_NONE)
                p->AddQuestAndCheckCompletion(quest, nullptr);
            std::string out;
            bool ok = Arpg::World::ApplyKillCredit(p, uint32(std::strtoul(t[2].c_str() + 4, nullptr, 10)), out);
            handler->PSendSysMessage("%s questcredit %s status=%u", ok ? "ok" : "error:", out.c_str(),
                uint32(p->GetQuestStatus(quest->GetQuestId())));
            return true;
        }
        if (t[2].rfind("talk", 0) == 0)
        {
            // "talk<entry>": as if the character had opened that NPC (ArpgHooks::TalkOnHello -> "speak to" objectives).
            if (p->GetQuestStatus(quest->GetQuestId()) == QUEST_STATUS_NONE)
                p->AddQuestAndCheckCompletion(quest, nullptr);
            bool on = ArpgHooks::TalkOnHello && ArpgHooks::TalkOnHello(p, nullptr);
            if (on)
                p->TalkedToCreature(uint32(std::strtoul(t[2].c_str() + 4, nullptr, 10)), ObjectGuid::Empty);
            handler->PSendSysMessage("ok questcredit talk on=%d status=%u", on ? 1 : 0, uint32(p->GetQuestStatus(quest->GetQuestId())));
            return true;
        }
        uint32 spellId = uint32(std::strtoul(t[2].c_str(), nullptr, 10));
        bool bound = false;
        SpellScriptsBounds b = sObjectMgr->GetSpellScriptsBounds(spellId);
        for (auto it = b.first; it != b.second; ++it)
            if (sObjectMgr->GetScriptName(it->second) == "spell_arpg_quest_credit")
                bound = true;
        if (p->GetQuestStatus(quest->GetQuestId()) == QUEST_STATUS_NONE)
            p->AddQuestAndCheckCompletion(quest, nullptr);
        std::string out;
        bool ok = Arpg::World::ApplyQuestCredit(p, spellId, out);
        handler->PSendSysMessage("%s questcredit %s bound=%d status=%u", ok ? "ok" : "error:", out.c_str(), bound ? 1 : 0,
            uint32(p->GetQuestStatus(quest->GetQuestId())));
        return true;
    }

    // .arpg test height <map> <x> <y> [fromZ]   ground height (terrain + buildings) below fromZ (default 1000): z for spawns
    // placed from Wowhead pins (fix-quests). Loads the grid of the base map if needed.
    static bool HandleTestHeight(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() < 3 || t.size() > 4)
            return Fail(handler, "usage: .arpg test height <map> <x> <y> [fromZ]");
        uint32 mapId = uint32(std::strtoul(t[0].c_str(), nullptr, 10));
        float x = std::strtof(t[1].c_str(), nullptr), y = std::strtof(t[2].c_str(), nullptr);
        float from = t.size() == 4 ? std::strtof(t[3].c_str(), nullptr) : 1000.0f;
        Map* map = sMapMgr->CreateBaseMap(mapId);
        if (!map || map->Instanceable())
            return Fail(handler, "not a continent map");
        map->LoadGrid(x, y);
        float ground = map->GetHeight(x, y, from, true, from + 1000.0f);
        float terrain = map->GetHeight(x, y, from, false, from + 1000.0f);
        handler->PSendSysMessage("ok height map=%u x=%.2f y=%.2f z=%.2f terrain=%.2f area=%u", mapId, x, y, ground, terrain,
            map->GetAreaId(PHASEMASK_NORMAL, x, y, ground));
        return true;
    }

    // .arpg test sheet <char> [mark]   character-sheet numbers: shadow spell power, main-hand min damage, armour; "mark" keeps
    // them, later calls also print the % change since the mark (owner 2026-12-09: % weapon damage / % spell power on the sheet).
    static bool HandleTestSheet(ChatHandler* handler, char const* args)
    {
        static std::map<uint64, std::array<float, 3>> marks;
        std::vector<std::string> t = Tokens(args);
        if (t.empty() || t.size() > 2 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test sheet <char> [mark]");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        std::array<float, 3> now = { float(p->SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_SHADOW)),
                                     p->GetFloatValue(UNIT_FIELD_MIN_DAMAGE), float(p->GetArmor()) };
        uint64 key = p->GetGUID().GetCounter();
        if (t.size() == 2 && t[1] == "mark")
            marks[key] = now;
        std::string pct;
        auto it = marks.find(key);
        if (it != marks.end())
        {
            char const* names[3] = { "sp_pct", "mh_pct", "armor_pct" };
            for (int i = 0; i < 3; ++i)
            {
                float base = it->second[i];
                int change = base > 0.0f ? int(std::lround((now[i] - base) * 100.0f / base)) : 0;
                pct += std::string(" ") + names[i] + "=" + std::to_string(change);
            }
        }
        handler->PSendSysMessage("ok sheet sp=%.0f mh=%.1f armor=%.0f%s", now[0], now[1], now[2], pct.c_str());
        return true;
    }

    // .arpg test startrep <char> <faction> [<standing>|grant]   total standing (0 = Neutral) and rank (2 Unfriendly, 3 Neutral);
    // a number sets it first, "grant" runs the login step (m68).
    static bool HandleTestStartRep(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() < 2 || t.size() > 3 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test startrep <char> <faction> [<standing>|grant]");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        FactionEntry const* faction = sFactionStore.LookupEntry(uint32(std::strtoul(t[1].c_str(), nullptr, 10)));
        if (!faction || faction->reputationListID < 0)
            return Fail(handler, "no such reputation");
        ReputationMgr& rep = p->GetReputationMgr();
        uint32 raised = 0;
        if (t.size() == 3 && t[2] == "grant")
            raised = Arpg::Character::GrantStartReputation(p);
        else if (t.size() == 3)
        {
            rep.SetOneFactionReputation(faction, float(std::atoi(t[2].c_str())), false);
            rep.SendState(rep.GetState(faction));
        }
        handler->PSendSysMessage("ok startrep faction=%u standing=%d rank=%d raised=%u", faction->ID, rep.GetReputation(faction),
            int(rep.GetRank(faction)), raised);
        return true;
    }

    // .arpg test taxi <char> reset | learnat <level>   (m22-flight-catchup) forget the flight paths / learn the one of a zone
    // starting nearest <level> on the character's continent as a flight master would (catch-up included).
    static bool HandleTestTaxi(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() < 2 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test taxi <char> reset | learnat <level>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        std::string out;
        if (t[1] == "reset")
            out = Arpg::World::TestReset(p);
        else if (t[1] == "learnat" && t.size() == 3)
            out = Arpg::World::TestLearnAt(p, std::atoi(t[2].c_str()));
        else
            return Fail(handler, "usage: .arpg test taxi <char> reset | learnat <level>");
        handler->SendSysMessage(out.c_str());
        return true;
    }

    // .arpg test gonear <char> <entry> [range]   live state of the game objects of one entry around a character (owner
    // 2026-12-08 "no Bad Corn"): spawned, go state, loot state, respawn in s, can the character see it.
    static bool HandleTestGoNear(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() < 2 || t.size() > 3 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test gonear <char> <entry> [range]");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        uint32 entry = uint32(std::strtoul(t[1].c_str(), nullptr, 10));
        float range = t.size() == 3 ? float(std::atof(t[2].c_str())) : 100.0f;
        std::list<GameObject*> list;
        p->GetGameObjectListWithEntryInGrid(list, entry, range);
        time_t now = time(nullptr);
        uint32 spawned = 0, seen = 0;
        for (GameObject* go : list)
        {
            bool sp = go->isSpawned();
            bool vis = p->CanSeeOrDetect(go);
            spawned += sp ? 1 : 0;
            seen += vis ? 1 : 0;
            long respawnIn = go->GetRespawnTime() > now ? long(go->GetRespawnTime() - now) : 0;
            handler->PSendSysMessage("go spawn=%u dist=%.1f spawned=%d state=%u loot=%u respawnIn=%ld delay=%u seen=%d",
                go->GetDBTableGUIDLow(), p->GetDistance(go), sp ? 1 : 0, uint32(go->GetGoState()), uint32(go->getLootState()),
                respawnIn, go->GetRespawnDelay(), vis ? 1 : 0);
        }
        handler->PSendSysMessage("ok gonear entry=%u found=%u spawned=%u seen=%u", entry, uint32(list.size()), spawned, seen);
        return true;
    }

    // .arpg test escort <char> <entry> [questId]   the pace of the nearest living creature of that entry within 100 yd (m84). With a
    // quest the character first takes it from that creature, as the client does, which starts the escort.
    static bool HandleTestEscort(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() < 2 || t.size() > 3 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test escort <char> <entry> [questId]");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        Creature* c = p->FindNearestCreature(uint32(std::strtoul(t[1].c_str(), nullptr, 10)), 100.0f, true);
        if (!c)
            return Fail(handler, "no living " + t[1] + " within 100 yd");
        if (t.size() == 3)
        {
            Quest const* quest = sObjectMgr->GetQuestTemplate(uint32(std::strtoul(t[2].c_str(), nullptr, 10)));
            if (!quest)
                return Fail(handler, "no such quest");
            p->AddQuest(quest, c);
            if (c->AI())
                c->AI()->OnQuestAccept(p, quest);
        }
        bool paced = false;
        if (SmartAI* smart = dynamic_cast<SmartAI*>(c->AI()))
            paced = smart->IsArpgPaced();
        else if (npc_escortAI* escort = dynamic_cast<npc_escortAI*>(c->AI()))
            paced = escort->IsArpgPaced();
        handler->PSendSysMessage("ok escort entry=%u paced=%d walk=%d run=%.2f player=%.2f dist=%.1f combat=%d", c->GetEntry(), paced ? 1 : 0,
            c->IsWalking() ? 1 : 0, c->GetSpeed(MOVE_RUN), p->GetSpeed(MOVE_RUN), p->GetDistance(c), c->IsInCombat() ? 1 : 0);
        return true;
    }

    // .arpg test usego <char> <entry>   the character uses the nearest spawned object of that entry within 10 yd, as the client's
    // click does (quest pass 58). quest = the object lights up for a quest he has.
    static bool HandleTestUseGo(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 2 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test usego <char> <entry>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        uint32 const entry = uint32(std::strtoul(t[1].c_str(), nullptr, 10));
        GameObject* go = p->FindNearestGameObject(entry, 10.0f);
        if (!go)
            return Fail(handler, "no " + t[1] + " within 10 yd");
        bool const quest = go->ActivateToQuest(p);
        go->Use(p);
        handler->PSendSysMessage("ok usego entry=%u quest=%d state=%u", entry, quest ? 1 : 0, uint32(go->getLootState()));
        return true;
    }

    // .arpg test npcnear <char> <entry> [range] [hurt <pct>|killall|evade]   live state of the creatures of one entry around a
    // character (quest pass 31, Lunk's spiders): alive, health %, faction, immune flags, in combat, rider, owner. "hurt <pct>":
    // the character first damages the nearest living, attackable one above pct % down to pct % (a real hit: health events of its SmartAI
    // run). "killall": the character hits every living one in range for its full health (death events run, e.g. kill credit;
    // a SmartAI health floor still holds). "evade": every living one in combat or hurt drops the fight (EnterEvadeMode, as a leash).
    // .arpg test click <char> <entry>   the character spell-clicks the nearest living creature of that entry within 10 yd, as the
    // client does (2026-12-18, owner: Rockpool crates did nothing on click). seen = the click is offered to him (conditions).
    static bool HandleTestClick(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 2 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test click <char> <entry>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        uint32 const entry = uint32(std::strtoul(t[1].c_str(), nullptr, 10));
        Creature* c = p->FindNearestCreature(entry, 10.0f, true);
        if (!c)
            return Fail(handler, "no living " + t[1] + " within 10 yd");
        bool const flag = c->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
        bool const seen = p->CanSeeSpellClickOn(c);
        bool const handled = seen && c->HandleSpellClick(p);
        handler->PSendSysMessage("ok click entry=%u flag=%d seen=%d handled=%d", entry, flag ? 1 : 0, seen ? 1 : 0, handled ? 1 : 0);
        return true;
    }

    // .arpg test gossip <char> <entry> [option]   opens the nearest living creature of that entry within 10 yd as the
    // client's click does (hello scripts, then the menu with its conditions) and lists what he would see; with an option id
    // it then picks it (gossip select scripts, SmartAI event 62).
    static bool HandleTestGossip(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() < 2 || t.size() > 3 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test gossip <char> <entry> [option]");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        uint32 const entry = uint32(std::strtoul(t[1].c_str(), nullptr, 10));
        Creature* c = p->FindNearestCreature(entry, 10.0f, true);
        if (!c)
            return Fail(handler, "no living " + t[1] + " within 10 yd");
        bool const interact = p->GetNPCIfCanInteractWith(c->GetGUID(), UNIT_NPC_FLAG_GOSSIP) != nullptr;
        p->PlayerTalkClass->ClearMenus();
        bool const scripted = sScriptMgr->OnGossipHello(p, c) || c->AI()->OnGossipHello(p);
        if (!scripted)
            p->PrepareGossipMenu(c, c->GetGossipMenuId(), true);
        GossipMenu& menu = p->PlayerTalkClass->GetGossipMenu();
        std::string options;
        for (auto const& [id, item] : menu.GetMenuItems())
            options += (options.empty() ? "" : ",") + std::to_string(id);
        handler->PSendSysMessage("ok gossip entry=%u interact=%d scripted=%d menu=%u options=%s quests=%u", entry, interact ? 1 : 0,
            scripted ? 1 : 0, menu.GetMenuId(), options.empty() ? "-" : options.c_str(),
            uint32(p->PlayerTalkClass->GetQuestMenu().GetMenuItemCount()));
        if (t.size() == 3)
        {
            uint32 const opt = uint32(std::strtoul(t[2].c_str(), nullptr, 10));
            if (!menu.GetItem(opt))
                return Fail(handler, "option " + t[2] + " not shown");
            uint32 const menuId = menu.GetMenuId();
            if (!sScriptMgr->OnGossipSelect(p, c, menu.GetMenuItemSender(opt), menu.GetMenuItemAction(opt)) &&
                !c->AI()->OnGossipSelect(p, menuId, opt))
                p->OnGossipSelect(c, opt, menuId);
            handler->PSendSysMessage("ok gossip selected option=%u menu=%u", opt, menuId);
        }
        p->PlayerTalkClass->SendCloseGossip();
        return true;
    }

    static bool HandleTestNpcNear(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() < 2 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test npcnear <char> <entry> [range] [hurt <pct>|killall|evade|data <n>]");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        uint32 entry = uint32(std::strtoul(t[1].c_str(), nullptr, 10));
        float range = t.size() >= 3 && t[2] != "hurt" && t[2] != "killall" && t[2] != "evade" && t[2] != "data" ? float(std::atof(t[2].c_str())) : 60.0f;
        bool const killAll = t.back() == "killall";
        bool const evade = t.back() == "evade";
        int hurtPct = -1;
        for (size_t i = 2; i + 1 < t.size(); ++i)
            if (t[i] == "hurt")
                hurtPct = std::atoi(t[i + 1].c_str());
        std::list<Creature*> list;
        p->GetCreatureListWithEntryInGrid(list, entry, range);
        list.sort([p](Creature* a, Creature* b) { return p->GetDistance(a) < p->GetDistance(b); });
        if (hurtPct >= 0)
        {
            Creature* target = nullptr;
            for (Creature* c : list)
                if (c->IsAlive() && c->GetHealthPct() > float(std::max(1, hurtPct)) && !c->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC))
                {
                    target = c;
                    break;
                }
            if (!target)
                return Fail(handler, "no living, attackable creature of that entry above that health in range");
            uint64 want = target->CountPctFromMaxHealth(std::max(1, hurtPct));
            if (!target->IsInCombat() && target->AI())
                target->AI()->AttackStart(p);
            if (target->GetHealth() > want)
                p->DealDamage(target, uint32(target->GetHealth() - want));
            handler->PSendSysMessage("hurt spawn=%u hp_pct=%.0f", target->GetDBTableGUIDLow(), target->GetHealthPct());
        }
        // "data <n>": SetData(n, n) on the nearest one, as another NPC's script does (Gurgthock sends Mogor into the ring with 1 1).
        if (t.size() >= 4 && t[t.size() - 2] == "data" && !list.empty() && list.front()->AI())
            list.front()->AI()->SetData(uint32(std::atoi(t.back().c_str())), uint32(std::atoi(t.back().c_str())));
        if (evade)
        {
            uint32 n = 0;
            for (Creature* c : list)
                // pass 33: hurt ones too - a "hurt" target does not always enter combat (GM 84 line 44 saw combat=0, evaded 0)
                if (c->IsAlive() && (c->IsInCombat() || c->GetHealthPct() < 100.0f) && c->AI())
                {
                    c->AI()->EnterEvadeMode();
                    ++n;
                }
            handler->PSendSysMessage("evaded %u", n);
        }
        if (killAll)
        {
            uint32 killed = 0;
            for (Creature* c : list)
                if (c->IsAlive())
                {
                    p->DealDamage(c, uint32(c->GetHealth()));
                    ++killed;
                }
            handler->PSendSysMessage("killed %u", killed);
        }
        uint32 alive = 0;
        for (Creature* c : list)
        {
            alive += c->IsAlive() ? 1 : 0;
            Unit* rider = c->GetVehicleKit() ? c->GetVehicleKit()->GetPassenger(0) : nullptr;
            handler->PSendSysMessage("npc spawn=%u dist=%.1f alive=%d hp_pct=%.0f faction=%u immune=%d combat=%d rider=%u owner=%s feign=%d",
                c->GetDBTableGUIDLow(), p->GetDistance(c), c->IsAlive() ? 1 : 0, c->GetHealthPct(), c->GetFaction(),
                c->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC) ? 1 : 0, c->IsInCombat() ? 1 : 0, rider ? rider->GetEntry() : 0,
                c->GetOwnerGUID() == p->GetGUID() ? "me" : (c->GetOwnerGUID() ? "other" : "none"),
                c->HasFlag(UNIT_FIELD_FLAGS_2, UNIT_FLAG2_FEIGN_DEATH) ? 1 : 0);
        }
        handler->PSendSysMessage("ok npcnear entry=%u found=%u alive=%u", entry, uint32(list.size()), alive);
        return true;
    }

    // .arpg test abandon <char> <profession>   the ".professions abandon" path for a named character.
    static bool HandleTestAbandon(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 2 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test abandon <char> <profession>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        std::string out;
        if (!Arpg::Character::AbandonProfession(p, Arpg::Character::ProfessionByName(t[1]), out))
            return Fail(handler, out);
        handler->PSendSysMessage("ok %s %s", out.c_str(), Arpg::Character::DescribeProfessions(p).c_str());
        return true;
    }

    // .lfgsolo on|off - ArpgUI's "Solo" box on the Dungeon Finder (owner 2026-12-08). Answers "ARPGS|lfgsolo|0|1" (hidden).
    static bool HandleMyLfgSolo(ChatHandler* handler, char const* args)
    {
        Player* p = Me(handler);
        if (!p)
            return false;
        std::vector<std::string> t = Tokens(args);
        if (!t.empty())
            Arpg::Dungeons::SetLfgSolo(p, t[0] == "on" || t[0] == "1");
        handler->PSendSysMessage("ARPGS|lfgsolo|%d", Arpg::Dungeons::IsLfgSolo(p) ? 1 : 0);
        return true;
    }

    // .lfgtank on|off - ArpgUI's Tank box for a warlock (the client never sends Tank for one). Answers "ARPGS|lfgtank|0|1".
    static bool HandleMyLfgTank(ChatHandler* handler, char const* args)
    {
        Player* p = Me(handler);
        if (!p)
            return false;
        std::vector<std::string> t = Tokens(args);
        if (!t.empty())
            Arpg::Dungeons::SetLfgTank(p, t[0] == "on" || t[0] == "1");
        handler->PSendSysMessage("ARPGS|lfgtank|%d", Arpg::Dungeons::IsLfgTank(p) ? 1 : 0);
        return true;
    }

    // .arpg lfgsolo <char> [on|off]   the solo Dungeon Finder switch for a named character (tests, SOAP).
    static bool HandleArpgLfgSolo(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.empty() || t.size() > 2 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg lfgsolo <char> [on|off]");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        if (t.size() == 2)
            Arpg::Dungeons::SetLfgSolo(p, t[1] == "on" || t[1] == "1");
        handler->PSendSysMessage("ok lfgsolo=%d", Arpg::Dungeons::IsLfgSolo(p) ? 1 : 0);
        return true;
    }

    // .arpg test indoormount <spell> [map]   m37: is the mount spell outdoors-only now; does the instance map allow mounts.
    static bool HandleTestIndoorMount(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.empty() || t.size() > 2)
            return Fail(handler, "usage: .arpg test indoormount <spell> [map]");
        uint32 const spell = uint32(atoi(t[0].c_str()));
        if (!sSpellMgr->GetSpellInfo(spell))
            return Fail(handler, "no spell " + t[0]);
        int allow = -1;
        if (t.size() == 2)
            if (InstanceTemplate const* it = sObjectMgr->GetInstanceTemplate(uint32(atoi(t[1].c_str()))))
                allow = it->AllowMount ? 1 : 0;
        handler->PSendSysMessage("ok indoormount spell=%u outdoors_only=%d map_allow_mount=%d", spell,
            Arpg::Character::IsOutdoorsOnly(spell) ? 1 : 0, allow);
        return true;
    }

    // .arpg test glyphshop <char>   m36: the hidden glyph vendor of the character's class (what the companion's "Glyphs" opens).
    static bool HandleTestGlyphShop(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 1 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test glyphshop <char>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        uint32 const vendor = sArpgConfig.Get().glyphShopVendorBase + p->GetClass();
        VendorItemData const* items = sObjectMgr->GetNpcVendorItemList(vendor);
        uint32 n = 0, wrongClass = 0, first = 0;
        if (items)
            for (uint32 i = 0; i < items->GetItemCount(); ++i)
                if (VendorItem const* vi = items->GetItem(i))
                {
                    ++n;
                    first = first ? first : vi->item;
                    ItemTemplate const* proto = sObjectMgr->GetItemTemplate(vi->item);
                    if (!proto || proto->Class != ITEM_CLASS_GLYPH || !(proto->AllowableClass & p->GetClassMask()))
                        ++wrongClass;
                }
        handler->PSendSysMessage("ok glyphshop class=%u vendor=%u template=%d items=%u wrong=%u first=%u", uint32(p->GetClass()), vendor,
            sObjectMgr->GetCreatureTemplate(vendor) ? 1 : 0, n, wrongClass, first);
        return true;
    }

    // m35-difficulty: "level N" | "champions normal|fewer|duel" | "tier N" from t[from]; empty = just show.
    static bool ApplyDifficulty(Player* p, std::vector<std::string> const& t, size_t from, std::string& err)
    {
        if (t.size() == from)
            return true;
        if (t.size() != from + 2)
        {
            err = "usage: level <0-5> | champions normal|fewer|duel | tier <n> | dungeon <0-5> | dungeonlevel <level|0> | superunique <steps>";
            return false;
        }
        std::string const& what = t[from];
        std::string const& value = t[from + 1];
        if (what == "level" || what == "difficulty")
            return Arpg::Character::SetDifficulty(p, atoi(value.c_str()), err);
        if (what == "champions" || what == "champion")
            return Arpg::Character::SetChampionMode(p, Arpg::Core::ChampionModeFromName(value), err);
        if (what == "tier")
            return Arpg::Character::SetTier(p, atoi(value.c_str()), err);
        if (what == "dungeon" || what == "dungeons")
            return Arpg::Character::SetDungeonDifficulty(p, atoi(value.c_str()), err);
        if (what == "superunique" || what == "superuniques")   // m57: health steps above 100 %
            return Arpg::Character::SetSuperuniqueHealth(p, atoi(value.c_str()), err);
        if (what == "dungeonlevel")   // m39: every dungeon runs at this level (0 or >= own level = own level)
        {
            int const lv = atoi(value.c_str());
            if (lv < 0)
            {
                err = "dungeon level must be 0 (your level) or 1-" + std::to_string(p->GetLevel());
                return false;
            }
            Arpg::Dungeons::SetChosenLevel(p, 0, lv >= int(p->GetLevel()) ? 0 : lv);
            return true;
        }
        err = "usage: level <0-5> | champions normal|fewer|duel | tier <n> | dungeon <0-5> | dungeonlevel <level|0> | superunique <steps>";
        return false;
    }

    // .arpg difficulty <char> [level N | champions normal|fewer|duel | tier N]   (m35; tests, SOAP)
    static bool HandleArpgDifficulty(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.empty() || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg difficulty <char> [level <0-5> | champions normal|fewer|duel | tier <n> | dungeon <0-5> | dungeonlevel <level|0>]");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        std::string err;
        if (!ApplyDifficulty(p, t, 1, err))
            return Fail(handler, err);
        handler->PSendSysMessage("ok %s %s", p->GetName().c_str(), Arpg::Character::DescribeDifficulty(p).c_str());
        return true;
    }

    // Hidden data line for ArpgUI Difficulty.lua:
    // "ARPGY|difficulty|champions|tier|tierCap|maxDifficulty|tierHealthPct|tierDamagePct|tierXpPct|tierMfPct|xpPremiumPct|atMaxLevel
    //  |dungeon|dungeonMax|mfPerLevel|goldPerLevel|bonusItemPerLevel|qualityPerLevel|uniquePerLevel|bossItemPerLevel|uniquePtsPerLevel"
    //  |dungeonLevel"  (m39: fields 13-22; dungeonLevel 0 = own level)
    //  m57: |suStep|suMaxStep|suHealthPct|suXpPct|suItemPct|suQuality|suUniquePct|suEssencePct   (fields 23-30, all per step)
    static std::string DifficultyDataLine(Player* p)
    {
        Arpg::Settings const& s = sArpgConfig.Get();
        Arpg::Character::DifficultyPick const d = Arpg::Character::DifficultyOf(p);
        Arpg::Core::RewardRates const& r = s.difficultyRewards;
        Arpg::Core::SuHealthRates const h = s.superuniqueHealth;
        char buf[420];
        snprintf(buf, sizeof(buf), "ARPGY|%d|%d|%d|%d|%d|%g|%g|%g|%g|%g|%d|%d|%d|%g|%g|%g|%g|%g|%g|%g|%d|%d|%d|%d|%g|%g|%g|%g|%g", d.difficulty, d.champions, d.tier,
            Arpg::Character::TierCapOf(p), s.difficultyEnabled ? s.difficultyMaxLevel : 0, s.difficultyTierHealthPct,
            s.difficultyTierDamagePct, s.difficultyTierXpPct, s.difficultyTierMagicFindPct, s.difficultyXpPremiumPct,
            p->GetLevel() >= sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL) ? 1 : 0,
            d.dungeon, s.difficultyEnabled ? s.difficultyDungeonMax : 0, r.magicFindPct, r.goldFindPct, r.bonusItemPct,
            r.qualityShift, r.uniquePct, s.difficultyDungeonBossItemPct, s.difficultyDungeonUniquePts,
            Arpg::Dungeons::ChosenLevel(p, 0), d.superunique, s.difficultyEnabled ? Arpg::Core::SuHealthMaxStep(h) : 0, h.stepPct,
            h.xpPct, h.itemPct, h.qualityShift, h.uniquePct, h.essencePct);
        return buf;
    }

    // .difficulty [data | level N | champions normal|fewer|duel | tier N]   the player's own settings (m35); "data" answers
    // only the hidden ARPGY line, a change answers a readable line and the data line (the panel refreshes from it).
    static bool HandleMyDifficulty(ChatHandler* handler, char const* args)
    {
        Player* p = Me(handler);
        if (!p)
            return false;
        std::vector<std::string> t = Tokens(args);
        if (t.size() == 1 && t[0] == "data")
        {
            handler->SendSysMessage(DifficultyDataLine(p).c_str());
            return true;
        }
        std::string err;
        if (!ApplyDifficulty(p, t, 0, err))
        {
            handler->SendSysMessage(DifficultyDataLine(p).c_str());
            return Fail(handler, err);
        }
        handler->PSendSysMessage("Difficulty: %s", Arpg::Character::DescribeDifficulty(p).c_str());
        handler->SendSysMessage(DifficultyDataLine(p).c_str());
        return true;
    }

    // .arpg lfgtank <char> [on|off]   the warlock Tank switch for a named character (tests, SOAP).
    static bool HandleArpgLfgTank(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.empty() || t.size() > 2 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg lfgtank <char> [on|off]");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        if (t.size() == 2)
            Arpg::Dungeons::SetLfgTank(p, t[1] == "on" || t[1] == "1");
        handler->PSendSysMessage("ok lfgtank=%d", Arpg::Dungeons::IsLfgTank(p) ? 1 : 0);
        return true;
    }

    // .cdr data   "ARPGR|<hundredths of a percent>": cooldown reduction from affixes, capped (m66)
    static bool HandleMyCooldownData(ChatHandler* handler, char const* /*args*/)
    {
        Player* p = Me(handler);
        if (!p)
            return false;
        handler->PSendSysMessage("ARPGR|%d", std::max(0, int(Arpg::Loot::EffectTotal(p, Arpg::Core::Effect::CooldownRatePct))));
        return true;
    }

    static bool HandleMySiphonData(ChatHandler* handler, char const* /*args*/)
    {
        if (!Me(handler))
            return false;
        handler->SendSysMessage(Arpg::Character::SiphonDataLine().c_str());
        return true;
    }

    static bool HandleMyProfessionsData(ChatHandler* handler, char const* /*args*/)
    {
        Player* p = Me(handler);
        if (!p)
            return false;
        handler->SendSysMessage(ProfessionsDataLine(p).c_str());
        return true;
    }

    // .arpg loot budget <playerLevel> <itemId>   B for that item's slot at that level (no character needed)
    static bool HandleLootBudget(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 2)
            return Fail(handler, "usage: .arpg loot budget <playerLevel> <itemId>");
        int level = std::atoi(t[0].c_str());
        uint32 itemId = uint32(std::strtoul(t[1].c_str(), nullptr, 10));
        if (level < 1 || level > 255)
            return Fail(handler, "bad level");
        ItemTemplate const* proto = sObjectMgr->GetItemTemplate(itemId);
        if (!proto)
            return Fail(handler, "unknown item " + t[1]);
        Arpg::Loot::BudgetInfo b = Arpg::Loot::BudgetB(proto, uint8(level));
        handler->PSendSysMessage("item=%u invtype=%u level=%d ilvl=%u slot=%d B=%u", itemId, uint32(proto->InventoryType), level,
            b.itemLevel, b.slotOffset, b.budget);
        return true;
    }

    // .arpg loot enchants   native "+N stat" enchantments available per affix stat (count, min-max)
    static bool HandleLootEnchants(ChatHandler* handler, char const* /*args*/)
    {
        handler->PSendSysMessage("%s", Arpg::Loot::DescribeNativeEnchants().c_str());
        return true;
    }

    // .arpg loot last <char>   the last item rolled for the character, read back from item_instance_arpg_affix
    static bool HandleLootLast(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 1 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg loot last <char>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p)
            return Fail(handler, "character not online");
        handler->PSendSysMessage("%s", Arpg::Loot::DescribeLastItem(p).c_str());
        return true;
    }

    // .arpg test give <char> <itemId>   creates the item in the character's bags (real store path) and rolls affixes as
    // "Command" source - so tests can make items of a chosen quality without killing anything.
    static bool HandleTestGive(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        char const* usage = "usage: .arpg test give <char> <itemId> [boss <creatureEntry>] [raid <tier>]";
        if (t.size() < 2 || t.size() % 2 != 0 || !IsNameLike(t[0]))
            return Fail(handler, usage);
        uint32 bossEntry = 0;
        int raidTier = 0;
        for (size_t i = 2; i + 1 < t.size(); i += 2)
        {
            if (t[i] == "boss")
                bossEntry = uint32(std::strtoul(t[i + 1].c_str(), nullptr, 10));
            else if (t[i] == "raid")
                raidTier = atoi(t[i + 1].c_str());
            else
                return Fail(handler, usage);
        }
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        if (raidTier > 0)
            Arpg::Loot::SetTestRaidTier(p, raidTier);
        uint32 itemId = uint32(std::strtoul(t[1].c_str(), nullptr, 10));
        if (!sObjectMgr->GetItemTemplate(itemId))
            return Fail(handler, "unknown item " + t[1]);
        ItemPosCountVec dest;
        if (p->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, itemId, 1) != EQUIP_ERR_OK)
            return Fail(handler, "bags full");
        Item* item = p->StoreNewItem(dest, itemId, true);
        if (!item)
            return Fail(handler, "could not create item");
        p->SendNewItem(item, 1, true, false);
        std::string why;
        int n = bossEntry ? Arpg::Loot::RollForItem(p, item, ItemPickupSourceType::CreatureLoot, why, bossEntry)
                          : Arpg::Loot::RollForItem(p, item, ItemPickupSourceType::Command, why);
        handler->PSendSysMessage("ok %s item=%u guid=%u quality=%u affixes=%d%s", p->GetName().c_str(), itemId,
            item->GetGUID().GetCounter(), uint32(item->GetTemplate()->Quality), n, n ? "" : (" (" + why + ")").c_str());
        return true;
    }

    // .arpg test equip <char> <itemId>   creates the item (affixes roll as for loot), equips it in its slot (the old item
    // goes to the bags) and reports the measured stat change against the expected one (new item - old item). "last" = the item
    // of the last roll, as it is in the bags (m74: after an Imbue).
    static bool HandleTestEquip(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 2 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test equip <char> <itemId|last>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        Item* item = nullptr;
        int n = -1;
        if (t[1] == "last")
        {
            item = p->GetItemByGuid(ObjectGuid(HighGuid::Item, ImbueItemArg(p, t[1])));
            if (!item || item->IsEquipped())
                return Fail(handler, "last item not in the bags");
        }
        else
        {
            uint32 const newId = uint32(std::strtoul(t[1].c_str(), nullptr, 10));
            if (!sObjectMgr->GetItemTemplate(newId))
                return Fail(handler, "unknown item " + t[1]);
            ItemPosCountVec bagDest;
            if (p->CanStoreNewItem(NULL_BAG, NULL_SLOT, bagDest, newId, 1) != EQUIP_ERR_OK)
                return Fail(handler, "bags full");
            item = p->StoreNewItem(bagDest, newId, true);
            if (!item)
                return Fail(handler, "could not create item");
            std::string why;
            n = Arpg::Loot::RollForItem(p, item, ItemPickupSourceType::Command, why);
        }
        uint32 const itemId = item->GetEntry();
        // Test tool: armour can't be changed in combat (a previous test's monsters may still be on the character).
        if (p->IsInCombat())
            p->CombatStop(true);
        uint16 equipDest = 0;
        InventoryResult res = p->CanEquipItem(NULL_SLOT, equipDest, item, true);
        if (res != EQUIP_ERR_OK)
            return Fail(handler, "cannot equip (code " + std::to_string(uint32(res)) + ")");
        Item const* old = p->GetItemByPos(equipDest);
        StatVec expected = ItemTotals(item);
        StatVec oldTotals = ItemTotals(old);
        for (size_t i = 0; i < kProbeStats; ++i)
            expected[i] -= oldTotals[i];
        StatVec before = Snapshot(p);
        p->SwapItem(item->GetPos(), equipDest);
        StatVec after = Snapshot(p);
        handler->PSendSysMessage("ok equipped item=%u guid=%u slot=%u affixes=%d%s", itemId, item->GetGUID().GetCounter(),
            uint32(equipDest & 255), n, CompareStats(before, after, expected).c_str());
        return true;
    }

    // .arpg test unequip <char> <slot>   moves the equipped item (slot 0-18, e.g. 4 = chest) to the bags; reports the
    // measured stat change against minus the item's totals.
    static bool HandleTestUnequip(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 2 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test unequip <char> <slot 0-18>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        uint32 slot = uint32(std::strtoul(t[1].c_str(), nullptr, 10));
        if (slot >= EQUIPMENT_SLOT_END)
            return Fail(handler, "slot must be 0-18");
        Item* item = p->GetItemByPos(INVENTORY_SLOT_BAG_0, uint8(slot));
        if (!item)
            return Fail(handler, "slot empty");
        ItemPosCountVec dest;
        if (p->CanStoreItem(NULL_BAG, NULL_SLOT, dest, item, false) != EQUIP_ERR_OK)
            return Fail(handler, "bags full");
        StatVec expected = ItemTotals(item);
        for (int64& e : expected)
            e = -e;
        // Tooltip lines (enchant slots 8-12) before and after: unequipping a main-hand weapon used to wipe two (2026-11-27).
        auto lines = [](Item* it) { uint32 n = 0; for (uint32 s = PROP_ENCHANTMENT_SLOT_0; s <= PROP_ENCHANTMENT_SLOT_4; ++s)
                                        n += it->GetEnchantmentId(EnchantmentSlot(s)) ? 1 : 0; return n; };
        uint32 linesBefore = lines(item);
        StatVec before = Snapshot(p);
        p->RemoveItem(INVENTORY_SLOT_BAG_0, uint8(slot), true);
        p->StoreItem(dest, item, true);
        StatVec after = Snapshot(p);
        handler->PSendSysMessage("ok unequipped guid=%u slot=%u lines_before=%u lines_after=%u%s", item->GetGUID().GetCounter(), slot,
            linesBefore, lines(item), CompareStats(before, after, expected).c_str());
        return true;
    }

    // .arpg loot applied <char>   affix stats mod_arpg currently applies to the character
    static bool HandleLootApplied(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 1 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg loot applied <char>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        handler->PSendSysMessage("%s", Arpg::Loot::DescribeApplied(p).c_str());
        return true;
    }

    // .arpg test probeitem <char> <itemId> [enchantId]   client-patch spike (m2 4.6): a new item WITHOUT affixes whose first
    // random-property display slot (9) holds enchantId (default 60000 = the probe row of arpg/client-patch/build-probe-patch.py).
    // The tooltip shows the enchant's text only if the client loaded our patch MPQ.
    static bool HandleTestProbeItem(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() < 2 || t.size() > 3 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test probeitem <char> <itemId> [enchantId]");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        uint32 itemId = uint32(std::strtoul(t[1].c_str(), nullptr, 10));
        uint32 enchantId = t.size() == 3 ? uint32(std::strtoul(t[2].c_str(), nullptr, 10)) : 60000u;
        if (!sObjectMgr->GetItemTemplate(itemId))
            return Fail(handler, "unknown item " + t[1]);
        ItemPosCountVec dest;
        if (p->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, itemId, 1) != EQUIP_ERR_OK)
            return Fail(handler, "bags full");
        Item* item = p->StoreNewItem(dest, itemId, true);
        if (!item)
            return Fail(handler, "could not create item");
        item->SetEnchantment(PROP_ENCHANTMENT_SLOT_1, enchantId, 0, 0);   // slot 9: the client hides slot 8 (reforge)
        item->SetState(ITEM_CHANGED, p);
        p->SendNewItem(item, 1, true, false);
        handler->PSendSysMessage("ok %s item=%u guid=%u enchant=%u (server knows it: %s)", p->GetName().c_str(), itemId,
            item->GetGUID().GetCounter(), enchantId, sSpellItemEnchantmentStore.LookupEntry(enchantId) ? "yes" : "no");
        return true;
    }

    // Nearest living hostile creature within 30 yards of the character (test commands below).
    static Creature* NearestHostile(Player* p, bool critters = true)
    {
        std::list<Unit*> units;
        Trinity::AnyUnitInObjectRangeCheck check(p, 30.0f);
        Trinity::UnitListSearcher<Trinity::AnyUnitInObjectRangeCheck> searcher(p, units, check);
        Cell::VisitAllObjects(p, searcher, 30.0f);
        Creature* best = nullptr;
        for (Unit* u : units)
            if (Creature* c = u->ToCreature())
                if (c->IsAlive() && p->IsValidAttackTarget(c) && (critters || c->GetCreatureTemplate()->type != CREATURE_TYPE_CRITTER) &&
                    (!best || p->GetExactDist(c) < p->GetExactDist(best)))
                    best = c;
        return best;
    }

    // .arpg test strike <char> [n]   the character swings n times (real melee swings: affix on-hit hooks run) at the
    // nearest hostile creature. Reports the creature's health before/after.
    static bool HandleTestStrike(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.empty() || t.size() > 2 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test strike <char> [n]");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        int n = t.size() == 2 ? std::max(1, std::min(20, atoi(t[1].c_str()))) : 1;
        Creature* c = NearestHostile(p);
        if (!c)
            return Fail(handler, "no hostile creature within 30 yards");
        uint32 before = c->GetHealth();
        for (int i = 0; i < n && c->IsAlive(); ++i)
            p->AttackerStateUpdate(c, true);
        handler->PSendSysMessage("ok strike entry=%u hp %u -> %u alive=%s", c->GetEntry(), before, c->GetHealth(), c->IsAlive() ? "yes" : "no");
        return true;
    }

    // .arpg test killxp <playerLevel> <mobLevel> <mapId>   the base XP of an ordinary kill, from the core's formula with our hooks
    static bool HandleTestKillXp(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 3)
            return Fail(handler, "usage: .arpg test killxp <playerLevel> <mobLevel> <mapId>");
        uint32 v[3];
        for (int i = 0; i < 3; ++i)
            v[i] = uint32(std::strtoul(t[i].c_str(), nullptr, 10));
        handler->PSendSysMessage("ok killxp player=%u mob=%u map=%u base=%u", v[0], v[1], v[2],
            Trinity::XP::BaseGain(uint8(v[0]), uint8(v[1]), sDBCManager.GetContentLevelsForMapAndZone(v[2], 0)));
        return true;
    }

    // .arpg test charge <char> <spellId>   m66: spends one charge of the spell as a cast does (StartCooldown) and shows the time
    // until the next charge.
    static bool HandleTestCharge(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = OnlineChar(handler, t, "usage: .arpg test charge <char> <spellId>");
        if (!p || t.size() < 2)
            return p ? Fail(handler, "usage: .arpg test charge <char> <spellId>") : false;
        SpellInfo const* spell = sSpellMgr->GetSpellInfo(uint32(atoi(t[1].c_str())));
        if (!spell)
            return Fail(handler, "no such spell");
        p->GetSpellHistory()->StartCooldown(spell, 0, nullptr);
        handler->PSendSysMessage("ok charge spell=%u next_ms=%u", spell->Id, uint32(p->GetSpellHistory()->GetChargeCooldown(spell->Id).ToMilliseconds()));
        return true;
    }

    // .arpg test petattack <char> <petEntry> <targetEntry> [kill]   ("kill": the first of those pets lands the killing blow) tells the character's pets / guardians of that entry to attack the
    // nearest living creature of the target entry within 40 yd, as their AI does, and shows how many took it as victim.
    static bool HandleTestPetAttack(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = OnlineChar(handler, t, "usage: .arpg test petattack <char> <petEntry> <targetEntry> [kill]");
        if (!p || t.size() < 3)
            return p ? Fail(handler, "usage: .arpg test petattack <char> <petEntry> <targetEntry> [kill]") : false;
        Creature* target = p->FindNearestCreature(uint32(atoi(t[2].c_str())), 40.0f, true);
        if (!target)
            return Fail(handler, "no such target within 40 yd");
        std::vector<Creature*> pets;
        for (Unit* u : p->m_Controlled)
            if (u && u->GetTypeId() == TYPEID_UNIT && u->IsAlive() && u->GetEntry() == uint32(atoi(t[1].c_str())) && u->ToCreature()->IsAIEnabled)
                pets.push_back(u->ToCreature());
        uint32 on = 0;
        for (Creature* c : pets)
        {
            c->AttackStop();
            c->AI()->AttackStart(target);
            on += c->GetVictim() == target ? 1 : 0;
        }
        if (t.size() > 3 && t[3] == "kill")
        {
            if (pets.empty())
                return Fail(handler, "no such pet");
            pets.front()->Kill(target);
            handler->PSendSysMessage("ok petattack kill by=%s target=%s alive=%u", pets.front()->GetName().c_str(), target->GetName().c_str(),
                target->IsAlive() ? 1u : 0u);
            return true;
        }
        handler->PSendSysMessage("ok petattack pets=%u attacking=%u target=%s friendly=%u", uint32(pets.size()), on, target->GetName().c_str(),
            target->IsFriendlyTo(p) ? 1u : 0u);
        return true;
    }

    // .arpg test questessence <char> info|forget|backpay   m70: what quests paid; forget the bookkeeping (test characters only:
    // the next login pays again); run the login's back pay now.
    static bool HandleTestQuestEssence(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = OnlineChar(handler, t, "usage: .arpg test questessence <char> info|forget|backpay");
        if (!p || t.size() != 2 || (t[1] != "info" && t[1] != "forget" && t[1] != "backpay"))
            return p ? Fail(handler, "usage: .arpg test questessence <char> info|forget|backpay") : false;
        if (t[1] == "forget")
            Arpg::Loot::ForgetQuestEssence(p);
        uint32 const given = t[1] == "backpay" ? Arpg::Loot::QuestEssenceBackPay(p) : 0;
        handler->PSendSysMessage("ok questessence given=%u %s", given, Arpg::Loot::DescribeQuestEssence(p).c_str());
        return true;
    }

    // .arpg test questlog <char> <questId> [event]   the quest's log entry as the client gets it: state bits (1 complete, 2 failed,
    // 256 << n = event objective n done) and counters. "event" takes the quest if needed and reports its exploration / event.
    static bool HandleTestQuestLog(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = OnlineChar(handler, t, "usage: .arpg test questlog <char> <questId> [event]");
        if (!p || t.size() < 2)
            return p ? Fail(handler, "usage: .arpg test questlog <char> <questId> [event]") : false;
        uint32 const id = uint32(atoi(t[1].c_str()));
        Quest const* quest = sObjectMgr->GetQuestTemplate(id);
        if (!quest)
            return Fail(handler, "no such quest");
        if (t.size() > 2 && t[2] == "event")
        {
            if (p->GetQuestStatus(id) == QUEST_STATUS_NONE)
                p->AddQuest(quest, nullptr);
            p->AreaExploredOrEventHappens(id);
        }
        uint16 const slot = p->FindQuestSlot(id);
        if (slot >= MAX_QUEST_LOG_SIZE)
        {
            handler->PSendSysMessage("ok questlog quest=%u not in the log", id);
            return true;
        }
        std::string objectives;
        for (QuestObjective const& o : quest->Objectives)
            objectives += " objective" + std::to_string(uint32(o.StorageIndex)) + "=type" + std::to_string(uint32(o.Type)) + ",count"
                + std::to_string(uint32(p->GetQuestSlotCounter(slot, o.StorageIndex))) + ",done"
                + ((p->GetQuestSlotState(slot) & (256u << o.StorageIndex)) ? "1" : "0");
        handler->PSendSysMessage("ok questlog quest=%u status=%u state=%u%s", id, uint32(p->GetQuestStatus(id)), p->GetQuestSlotState(slot), objectives.c_str());
        return true;
    }

    // .arpg test opencorpse <char> [leave]   opens a dead creature within 10 yd (a lootable one first) as a click does, takes everything the
    // loot window shows (or leaves it) and closes the window: m64, corpses with only hidden drops must close.
    static bool HandleTestOpenCorpse(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = OnlineChar(handler, t, "usage: .arpg test opencorpse <char> [leave]");
        if (!p)
            return false;
        Creature* c = nullptr;
        std::list<Unit*> units;
        Trinity::AnyDeadUnitCheck check;
        Trinity::UnitListSearcher<Trinity::AnyDeadUnitCheck> searcher(p, units, check);
        Cell::VisitAllObjects(p, searcher, 10.0f);
        auto lootable = [](Creature* x) { return x->HasFlag(OBJECT_FIELD_DYNAMIC_FLAGS, UNIT_DYNFLAG_LOOTABLE); };
        for (Unit* u : units)   // a lootable one first, then the nearest
            if (Creature* cc = u->ToCreature())
                if (!c || (lootable(cc) != lootable(c) ? lootable(cc) : p->GetExactDist2d(cc) < p->GetExactDist2d(c)))
                    c = cc;
        if (!c)
            return Fail(handler, "no dead creature within 10 yd");
        ObjectGuid const guid = c->GetGUID();
        uint32 const before = c->loot.unlootedCount;
        p->SendLoot(guid, LOOT_CORPSE);
        bool const opened = p->GetLootGUID() == guid;
        uint32 shown = 0, taken = 0;
        if (opened)
        {
            for (uint8 i = 0; i < uint8(c->loot.items.size()); ++i)
            {
                LootItem const& li = c->loot.items[i];
                QuestItem* ffa = nullptr;
                QuestItem* cond = nullptr;
                QuestItem* personal = nullptr;
                if (li.currency || !c->loot.LootItemInSlot(i, p, nullptr, &ffa, &cond, nullptr, &personal))
                    continue;
                if (!ffa && !cond && !personal && (li.freeforall || !li.conditions.empty() || !li.AllowedForPlayer(p, c)))
                    continue;
                ++shown;
                if (t.size() > 1)
                    continue;
                uint32 const n = c->loot.unlootedCount;
                p->StoreLootItem(i, &c->loot, c);
                taken += c->loot.unlootedCount != n ? 1 : 0;
            }
            p->GetSession()->DoLootRelease(guid);
        }
        handler->PSendSysMessage("ok opencorpse entry=%u counted=%u opened=%u shown=%u taken=%u lootable_flag=%u may_loot=%u", c->GetEntry(), before,
            opened ? 1u : 0u, shown, taken, c->HasFlag(OBJECT_FIELD_DYNAMIC_FLAGS, UNIT_DYNFLAG_LOOTABLE) ? 1u : 0u, p->IsAllowedToLoot(c) ? 1u : 0u);
        return true;
    }

    // .arpg test corpse <char>   read-only (owner 2026-12-12: quest items on Scalding Whelps could not be looted): the
    // character's selected dead creature, else the nearest within 10 yd, and its loot as the server holds it - items and
    // quest items (L looted, Q needs quest, P personal, F free for all, rp random property), who may loot, the character's
    // quest slots on it and his loot state.
    static bool HandleTestCorpse(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = OnlineChar(handler, t, "usage: .arpg test corpse <char>");
        if (!p)
            return false;
        Creature* c = nullptr;
        if (Unit* sel = p->GetSelectedUnit())
            c = sel->ToCreature();
        if (!c || c->IsAlive())
        {
            c = nullptr;
            std::list<Unit*> units;
            Trinity::AnyDeadUnitCheck check;
            Trinity::UnitListSearcher<Trinity::AnyDeadUnitCheck> searcher(p, units, check);
            Cell::VisitAllObjects(p, searcher, 10.0f);
            for (Unit* u : units)
                if (Creature* cc = u->ToCreature())
                    if (!c || p->GetExactDist2d(cc) < p->GetExactDist2d(c))
                        c = cc;
        }
        if (!c)
            return Fail(handler, "no dead creature selected or within 10 yd");
        ::Loot& loot = c->loot;
        std::string items, quest;
        for (LootItem const& li : loot.items)
            items += " " + std::to_string(li.itemid) + "x" + std::to_string(li.count) + (li.is_looted ? "L" : "") +
                (li.needs_quest ? "Q" : "") + (li.personal ? "P" : "") + (li.freeforall ? "F" : "") + (li.is_blocked ? "B" : "") +
                (li.randomPropertyId ? "rp" + std::to_string(li.randomPropertyId) : "");
        for (LootItem const& li : loot.quest_items)
            quest += " " + std::to_string(li.itemid) + "x" + std::to_string(li.count) + (li.is_looted ? "L" : "") +
                (li.AllowedForPlayer(p, c) ? "" : "!allowed") + (p->HasQuestForItem(li.itemid) ? "" : "!quest");
        auto const& pq = loot.GetPlayerQuestItems();
        auto it = pq.find(p->GetGUID().GetCounter());
        std::string slots = "none";
        if (it != pq.end() && it->second)
        {
            slots.clear();
            for (QuestItem const& qi : *it->second)
                slots += std::to_string(qi.index) + (qi.is_looted ? "L" : "") + ",";
        }
        handler->PSendSysMessage("ok corpse entry=%u guid=%u dist=%.1f lootable_flag=%u may_loot=%u gold=%u unlooted=%u is_looted=%u"
            " | items:%s | quest_items:%s | my_quest_slots=%s | char_loot=%s looting_flag=%u looter=%u",
            c->GetEntry(), c->GetGUID().GetCounter(), p->GetExactDist2d(c), c->HasFlag(OBJECT_FIELD_DYNAMIC_FLAGS, UNIT_DYNFLAG_LOOTABLE) ? 1u : 0u,
            p->IsAllowedToLoot(c) ? 1u : 0u, loot.gold, uint32(loot.unlootedCount), loot.isLooted() ? 1u : 0u,
            items.empty() ? " -" : items.c_str(), quest.empty() ? " -" : quest.c_str(), slots.c_str(),
            p->GetLootGUID() == c->GetGUID() ? "this" : (p->GetLootGUID().IsEmpty() ? "none" : "other"),
            p->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_LOOTING) ? 1u : 0u, loot.HasLooter(p->GetGUID()) ? 1u : 0u);
        return true;
    }

    // .arpg test bolt <char> <spell> [scaled]   m59: 10000 points of that spell from the nearest hostile (scaled) creature, through the core's damage
    // calculation (nothing is dealt): what is left before absorbs, and the open-world factor.
    static bool HandleTestBolt(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        bool const scaled = t.size() == 3 && t[2] == "scaled";
        bool const good = t.size() == 2 || scaled;
        Player* p = good && IsNameLike(t[0]) ? ObjectAccessor::FindPlayerByName(NormalizeName(t[0])) : nullptr;
        SpellInfo const* si = good ? sSpellMgr->GetSpellInfo(uint32(std::strtoul(t[1].c_str(), nullptr, 10))) : nullptr;
        if (!p || !p->IsInWorld() || !si)
            return Fail(handler, "usage: .arpg test bolt <online char> <spell> [scaled]");
        Creature* c = scaled ? Arpg::Scaling::FindNearestScaled(p, sArpgConfig.Get().scaleRadius, false) : NearestHostile(p);
        if (!c)
            return Fail(handler, "no such creature near");
        SpellNonMeleeDamage dmg(c, p, si->Id, si->SchoolMask);
        c->CalculateSpellDamageTaken(&dmg, 10000, si, BASE_ATTACK, false);
        handler->PSendSysMessage("ok bolt spell=%u attacker=%u level=%u victim=%u factor=%.2f dmg10000=%u", si->Id, c->GetEntry(),
            uint32(c->GetLevel()), uint32(p->GetLevel()), Arpg::Scaling::SpellFactor(c, p, si), dmg.damage + dmg.absorb + dmg.resist);
        return true;
    }

    // .arpg test purples <char> [n]   m60: rolls n of our purples as a Superunique would (nothing is given) and counts them.
    static bool HandleTestPurples(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = !t.empty() && t.size() <= 2 && IsNameLike(t[0]) ? ObjectAccessor::FindPlayerByName(NormalizeName(t[0])) : nullptr;
        if (!p || !p->IsInWorld())
            return Fail(handler, "usage: .arpg test purples <online char> [n]");
        int const n = t.size() == 2 ? std::clamp(std::atoi(t[1].c_str()), 1, 1000) : 200;
        int const blue = Arpg::Loot::TypicalBlueItemLevel(Arpg::Loot::LootLevelFor(p));
        int purple = 0, weak = 0, blanks = 0, resist = 0, tooHigh = 0, lowest = 0;
        for (int i = 0; i < n; ++i)
        {
            uint32 const id = Arpg::Monsters::FloorItem(p, ITEM_QUALITY_EPIC);
            ItemTemplate const* it = id ? sObjectMgr->GetItemTemplate(id) : nullptr;
            if (!it || it->Quality != ITEM_QUALITY_EPIC)
                continue;
            ++purple;
            weak += int(it->ItemLevel) < blue;
            blanks += Arpg::Loot::IsBlank(id);
            tooHigh += it->RequiredLevel > int32(p->GetLevel());
            for (uint8 s = 0; s < MAX_ITEM_PROTO_STATS; ++s)
                if (it->ItemStat[s].ItemStatType >= ITEM_MOD_FIRE_RESISTANCE && it->ItemStat[s].ItemStatType <= ITEM_MOD_ARCANE_RESISTANCE)
                {
                    ++resist;
                    break;
                }
            if (!lowest || int(it->ItemLevel) < lowest)
                lowest = int(it->ItemLevel);
        }
        handler->PSendSysMessage("ok purples n=%d purple=%d blue_ilvl=%d lowest=%d weak=%d scaled=%d resist=%d too_high=%d", n, purple, blue,
            lowest, weak, blanks, resist, tooHigh);
        return true;
    }

    // .arpg test struck <char> [n]   the nearest hostile creature swings n times at the character (victim-side affixes).
    // Shield Guard state (m40). "cast" = also while casting (Hearthstone, interrupted at once); a number = that many swings of the
    // nearest hostile creature, rolled with the core's functions but not dealt. [spec] = as if the character had that
    // specialization id (put back before the command returns).
    static bool HandleTestShield(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.empty() || t.size() > 3 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test shield <char> [cast|rolls [spec]]");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        bool const cast = t.size() >= 2 && t[1] == "cast";
        Creature* c = nullptr;
        int rolls = 0;
        if (cast)
        {
            p->RemoveSpellCooldown(8690);
            p->CastSpell(p, 8690, false);
        }
        else if (t.size() >= 2)
        {
            rolls = std::max(1, std::min(10000, atoi(t[1].c_str())));
            c = NearestHostile(p);
            if (!c)
                return Fail(handler, "no hostile creature within 30 yards");
        }
        Specializations const spec = Specializations(p->GetTalentSpecialization());
        if (t.size() == 3)
            p->SetTalentSpecialization(p->GetActiveSpec(), Specializations(atoi(t[2].c_str())));
        std::string const line = "ok " + Arpg::Character::DescribeShieldGuard(p, c, rolls);
        p->SetTalentSpecialization(p->GetActiveSpec(), spec);
        if (cast)
            p->InterruptNonMeleeSpells(false);
        handler->SendSysMessage(line.c_str());
        return true;
    }
    // .arpg test ward <char>   m41 damage wards: the character's totals and what 1000 damage of each kind from the nearest
    // hostile creature becomes.
    static bool HandleTestWard(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 1 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test ward <char>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        Creature* c = NearestHostile(p);
        if (!c)
            return Fail(handler, "no hostile creature within 30 yards");
        handler->PSendSysMessage("ok %s", Arpg::Loot::DescribeWards(p, c).c_str());
        return true;
    }

    // .arpg test malefic <char>   m69: what the character's Malefic does to a 1000 point hit of each kind (own spell, DoT, physical,
    // weapon strike, heal, potion, pet) and its roll weight for this build. Needs a hostile creature near.
    static bool HandleTestMalefic(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = OnlineChar(handler, t, "usage: .arpg test malefic <char>");
        if (!p)
            return false;
        Creature* c = NearestHostile(p);
        if (!c)
            return Fail(handler, "no hostile creature within 30 yards");
        handler->PSendSysMessage("ok %s", Arpg::Loot::DescribeSpellMight(p, c).c_str());
        return true;
    }

    static bool HandleTestStruck(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.empty() || t.size() > 2 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test struck <char> [n]");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        int n = t.size() == 2 ? std::max(1, std::min(20, atoi(t[1].c_str()))) : 1;
        Creature* c = NearestHostile(p);
        if (!c)
            return Fail(handler, "no hostile creature within 30 yards");
        uint32 before = p->GetHealth();
        // Stops below 30% health: a test must never get its character killed.
        for (int i = 0; i < n && p->IsAlive() && c->IsAlive() && p->GetHealthPct() > 30.0f; ++i)
            c->AttackerStateUpdate(p, true);
        handler->PSendSysMessage("ok struck entry=%u char hp %u -> %u creature alive=%s", c->GetEntry(), before, p->GetHealth(), c->IsAlive() ? "yes" : "no");
        return true;
    }

    // .arpg test respawn <char> <spawnId>   brings that spawn on the character's map back alive and to its spawn point
    // (owner 2026-12-06: with the random bots on, test 10's probed Northshire worg was often just killed by a bot).
    static bool HandleTestRespawn(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 2 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test respawn <char> <spawnId>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        uint32 const spawnId = uint32(std::strtoul(t[1].c_str(), nullptr, 10));
        auto range = p->GetMap()->GetCreatureBySpawnIdStore().equal_range(spawnId);
        int n = 0, revived = 0;
        for (auto it = range.first; it != range.second; ++it)
        {
            Creature* c = it->second;
            ++n;
            if (!c->IsAlive())
            {
                c->Respawn(true);
                ++revived;
            }
            else if (c->IsInCombat())
                c->AI()->EnterEvadeMode();
        }
        if (!n)
            return Fail(handler, "spawn not loaded on this map");
        handler->PSendSysMessage("ok respawn spawn=%u found=%d revived=%d", spawnId, n, revived);
        return true;
    }

    // .arpg test effect <char> <effect> <value>   adds a test effect line (negative value removes it). Names = arpg_affix.effect.
    static bool HandleTestEffect(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if ((t.size() != 3 && t.size() != 4) || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test effect <char> <effect> <value> [proc damage hundredths]");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        std::string msg;
        if (!Arpg::Loot::AddTestEffect(p, t[1], atoi(t[2].c_str()), msg, t.size() == 4 ? atoi(t[3].c_str()) : 0))
            return Fail(handler, msg);
        handler->PSendSysMessage("ok %s", msg.c_str());
        return true;
    }

    // .arpg test procline <char> <affix id> <tier> <value>   m24 migration check: writes line 0 of the character's last rolled
    // item as that affix / tier / value with no damage roll (a pre-m24 line), reloads the affix cache (which migrates proc
    // lines) and reports the stored line: "ok procline affix=A tier=T value=V damage=D".
    static bool HandleTestProcLine(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 4 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test procline <char> <affix id> <tier> <value>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        uint32 const guid = Arpg::Loot::LastItemGuid(p);
        if (!guid)
            return Fail(handler, "no rolled item yet");
        uint32 const affix = uint32(atoi(t[1].c_str())), tier = uint32(atoi(t[2].c_str()));
        int32 const value = atoi(t[3].c_str());
        CharacterDatabase.DirectPExecute("REPLACE INTO item_instance_arpg_affix (item_guid, position, affix_id, tier, value, value2, enchant_id, display_id) "
            "VALUES (%u, 0, %u, %u, %d, 0, 0, 0)", guid, affix, tier, value);
        Arpg::Loot::LoadStatCache();
        QueryResult r = CharacterDatabase.PQuery("SELECT affix_id, tier, value, value2 FROM item_instance_arpg_affix WHERE item_guid = %u AND position = 0", guid);
        if (!r)
            return Fail(handler, "line not found");
        Field* f = r->Fetch();
        handler->PSendSysMessage("ok procline affix=%u tier=%u value=%d damage=%d", f[0].GetUInt32(), uint32(f[1].GetUInt8()), f[2].GetInt32(), f[3].GetInt32());
        return true;
    }

    // .arpg test xp <char> <amount>   gives XP through the core's GiveXP (same hooks as kills and quests: XP affixes).
    static bool HandleTestXp(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 2 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test xp <char> <amount>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        uint32 amount = uint32(std::max(1, atoi(t[1].c_str())));
        uint32 before = p->GetUInt32Value(PLAYER_FIELD_XP);
        p->GiveXP(amount, nullptr);
        handler->PSendSysMessage("ok xp given=%u xp %u -> %u level=%u", amount, before, p->GetUInt32Value(PLAYER_FIELD_XP), uint32(p->GetLevel()));
        return true;
    }

    // .arpg loot substitute <char> <itemId>   what a drop of itemId becomes for the character where it stands (task 4.8)
    static bool HandleLootSubstitute(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 2 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg loot substitute <char> <itemId>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        uint32 itemId = uint32(std::strtoul(t[1].c_str(), nullptr, 10));
        ItemTemplate const* from = sObjectMgr->GetItemTemplate(itemId);
        if (!from)
            return Fail(handler, "unknown item " + t[1]);
        std::string why;
        uint32 to = Arpg::Loot::SubstituteFor(p, itemId, why);
        ItemTemplate const* toProto = to ? sObjectMgr->GetItemTemplate(to) : nullptr;
        if (!toProto)
            handler->PSendSysMessage("kept item=%u req=%u zone=%u area=%u (%s)", itemId, uint32(from->RequiredLevel), p->GetZoneId(), p->GetAreaId(), why.c_str());
        else
            handler->PSendSysMessage("substitute item=%u req=%u -> item=%u req=%u quality=%u zone=%u area=%u (%s)", itemId, uint32(from->RequiredLevel),
                to, uint32(toProto->RequiredLevel), uint32(toProto->Quality), p->GetZoneId(), p->GetAreaId(), why.c_str());
        return true;
    }

    // .arpg pity info <char> | .arpg pity set <char> godroll <n>   (task 1.4)
    static bool HandlePityInfo(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 1 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg pity info <char>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        handler->PSendSysMessage("%s", Arpg::Loot::DescribePity(p).c_str());
        return true;
    }

    static bool HandlePitySet(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        bool godroll = t.size() == 3 && t[1] == "godroll", unique = t.size() == 4 && t[1] == "unique";
        bool craft = t.size() == 4 && t[1] == "craft";
        if ((!godroll && !unique && !craft) || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg pity set <char> godroll <n> | unique <bossEntry>|superunique <misses> | craft <skillLine> <misses>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        if (godroll)
            Arpg::Loot::SetGodRollKills(p, atoi(t[2].c_str()));
        else if (craft)
        {
            uint32 line = uint32(std::strtoul(t[2].c_str(), nullptr, 10));
            Arpg::Loot::SetCraftUniqueMisses(p, line, atoi(t[3].c_str()));
            handler->PSendSysMessage("ok craft_misses skill_line=%u = %d", line, Arpg::Loot::CraftUniqueMisses(p, line));
            return true;
        }
        else
        {
            // "superunique" = the shared Superunique counter
            uint32 boss = t[2] == "superunique" ? Arpg::Loot::SharedSuperuniquePityKey : uint32(std::strtoul(t[2].c_str(), nullptr, 10));
            Arpg::Loot::SetUniqueMisses(p, boss, atoi(t[3].c_str()));
            handler->PSendSysMessage("ok unique_misses boss=%u = %d", boss, Arpg::Loot::UniqueMisses(p, boss));
            return true;
        }
        handler->PSendSysMessage("ok %s", Arpg::Loot::DescribePity(p).c_str());
        return true;
    }

    // .arpg loot isboss <creatureEntry>
    static bool HandleLootIsBoss(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 1)
            return Fail(handler, "usage: .arpg loot isboss <creatureEntry>");
        uint32 entry = uint32(std::strtoul(t[0].c_str(), nullptr, 10));
        handler->PSendSysMessage("entry=%u boss=%s", entry, Arpg::Loot::IsBossEntry(entry) ? "yes" : "no");
        return true;
    }

    // .arpg test unique <char> <uniqueId> <tier>   creates the Unique on an epic base of its slot near the character's loot
    // level: up to 4 rolled affixes + the power (tier, rolled numbers) as the 5th line, named after the Unique.
    static bool HandleTestUnique(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if ((t.size() != 3 && !(t.size() == 4 && t[3] == "equip")) || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test unique <char> <uniqueId> <tier 1-8> [equip]");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        uint32 uniqueId = uint32(std::strtoul(t[1].c_str(), nullptr, 10));
        int tier = atoi(t[2].c_str());
        uint32 inv = 0, armor = 0;
        if (!Arpg::Loot::UniqueSlot(uniqueId, inv, armor))
            return Fail(handler, "unknown unique " + t[1]);
        uint32 base = Arpg::Loot::UniqueBase(p, uniqueId, ITEM_QUALITY_EPIC, Arpg::Loot::LootLevelFor(p));
        if (!base)
            base = Arpg::Loot::UniqueBase(p, uniqueId, ITEM_QUALITY_RARE, Arpg::Loot::LootLevelFor(p));
        if (!base)
            return Fail(handler, "no base item for that slot near your level");
        ItemPosCountVec dest;
        if (p->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, base, 1) != EQUIP_ERR_OK)
            return Fail(handler, "bags full");
        Item* item = p->StoreNewItem(dest, base, true);
        if (!item)
            return Fail(handler, "could not create item");
        std::string why, msg;
        int n = Arpg::Loot::RollForItem(p, item, ItemPickupSourceType::Command, why, 0, 4);
        if (!Arpg::Loot::MakeUnique(p, item, uniqueId, tier, msg))
            return Fail(handler, msg);
        p->SendNewItem(item, 1, true, false);
        std::string equipError;
        if (t.size() == 4)
        {
            // Test tool: armour can't be changed in combat (a previous test's monsters may still be on the character).
            if (p->IsInCombat())
                p->CombatStop(true);
            uint16 equipDest = 0;
            InventoryResult res = p->CanEquipItem(NULL_SLOT, equipDest, item, true);
            if (res == EQUIP_ERR_OK)
                p->SwapItem(item->GetPos(), equipDest);
            else
                equipError = " equip_error=" + std::to_string(uint32(res));
        }
        handler->PSendSysMessage("ok %s base=%u guid=%u affixes=%d%s%s %s", p->GetName().c_str(), base, item->GetGUID().GetCounter(), n,
            item->IsEquipped() ? " equipped" : "", equipError.c_str(), msg.c_str());
        return true;
    }

    // .arpg test uniquepower <char> <uniqueId> <tier>|off   switches a Unique's power on without the item (best roll), so one
    // test character covers wands and bows too. "cast" / "dodge" as third word = that event happens now.
    static bool HandleTestUniquePower(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 3 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test uniquepower <char> <uniqueId> <tier 1-8>|off  or  <char> 0 cast|dodge");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        if (t[2] == "dodge")
        {
            Arpg::Loot::UniqueDodge(p);
            handler->PSendSysMessage("ok uniquepower dodge %s", Arpg::Loot::DescribeUniqueBuffs(p).c_str());
            return true;
        }
        if (t[2] == "cast")
        {
            Creature* c = NearestHostile(p, false);
            Arpg::Loot::UniqueCast(p, c, true);
            handler->PSendSysMessage("ok uniquepower cast target=%u", c ? c->GetEntry() : 0);
            return true;
        }
        Arpg::Loot::ActivePower power;
        bool const off = t[2] == "off";
        if (!Arpg::Loot::TestPower(uint32(std::strtoul(t[1].c_str(), nullptr, 10)), off ? 5 : atoi(t[2].c_str()), power))
            return Fail(handler, "unknown unique or tier");
        Arpg::Loot::SetTestPower(p, power, !off);
        handler->PSendSysMessage("ok uniquepower %s \"%s\" trigger=%d magnitude=%d %s", off ? "off" : "on", power.name.c_str(), power.triggerValue,
            power.magnitude, Arpg::Loot::DescribeUniqueBuffs(p).c_str());
        return true;
    }

    // .arpg test uniquedrop <char> <n>   n picks of the monster drop: every Unique drawn must fit the character's class (the rule for
    // the other classes is unit-tested).
    static bool HandleTestUniqueDrop(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 2 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test uniquedrop <char> <n>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        int const n = std::clamp(atoi(t[1].c_str()), 1, 1000);
        std::map<uint32, int> seen;
        int bad = 0, none = 0;
        for (int i = 0; i < n; ++i)
        {
            uint32 id = 0, base = 0;
            if (!Arpg::Loot::PickUniqueDrop(p, 0, Arpg::Loot::LootLevelFor(p), id, base))
            {
                ++none;
                continue;
            }
            ++seen[id];
            ItemTemplate const* proto = sObjectMgr->GetItemTemplate(base);
            if (!proto || !Arpg::Loot::UniqueFitsBase(p, id, proto->InventoryType, proto->Class, proto->SubClass, proto->RequiredLevel))
                ++bad;
        }
        std::string ids;
        for (auto const& kv : seen)
            ids += (ids.empty() ? "" : ",") + std::to_string(kv.first);
        handler->PSendSysMessage("ok uniquedrop class=%u n=%d bad=%d none=%d ids=%s;", uint32(p->GetClass()), n, bad, none, ids.c_str());
        return true;
    }

    // .arpg loot effects <char>   effect totals (capped) the character has from equipped items (+ test effects)
    static bool HandleLootEffects(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 1 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg loot effects <char>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        handler->PSendSysMessage("%s", Arpg::Loot::DescribeEffects(p).c_str());
        return true;
    }

    // .arpg test suffixprobe <char> <itemId> <suffixId>   display probe (5th line + names): a new item without affixes whose
    // display slots 8-12 hold "+1".."+5 Strength" (our client rows) and whose random-suffix id is -suffixId (client patch row).
    static bool HandleTestSuffixProbe(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 3 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test suffixprobe <char> <itemId> <suffixId>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        uint32 itemId = uint32(std::strtoul(t[1].c_str(), nullptr, 10));
        int32 suffixId = atoi(t[2].c_str());
        if (!sObjectMgr->GetItemTemplate(itemId))
            return Fail(handler, "unknown item " + t[1]);
        ItemPosCountVec dest;
        if (p->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, itemId, 1) != EQUIP_ERR_OK)
            return Fail(handler, "bags full");
        Item* item = p->StoreNewItem(dest, itemId, true);
        if (!item)
            return Fail(handler, "could not create item");
        Arpg::Settings s = sArpgConfig.Get();
        for (uint32 i = 0; i < 5; ++i)   // "+1".."+5 Strength" rows
            item->SetEnchantment(EnchantmentSlot(PROP_ENCHANTMENT_SLOT_0 + i), s.displayBase + 1 + i, 0, 0);
        item->SetInt32Value(ITEM_FIELD_RANDOM_PROPERTIES_ID, -suffixId);   // field only: the server never applies it
        item->SetState(ITEM_CHANGED, p);
        p->SendNewItem(item, 1, true, false);
        handler->PSendSysMessage("ok suffixprobe item=%u guid=%u suffix=%d slots 8-12 = +1..+5 Strength", itemId,
            item->GetGUID().GetCounter(), suffixId);
        return true;
    }

    // .arpg test clearbags <char>   destroys everything in the backpack and bags (not equipped gear, not the bags).
    // Test characters only: GM tests give items and would otherwise fill the bags. Affix rows of destroyed items are
    // removed at the next start (CleanOrphanAffixes).
    // .arpg test craft <char> <spellId> [skill <n>] [catalyst]   creates a recipe's item for the character the way a real
    // craft does (Spell source = the recipe): the recipe colour comes from the skill (real, or the override), SPEC 4.8.
    static bool HandleTestCraft(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() < 2 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test craft <char> <spellId> [skill <n>] [catalyst]");
        int skill = -1;
        bool catalyst = false;
        for (size_t i = 2; i < t.size(); ++i)
        {
            if (t[i] == "catalyst")
                catalyst = true;
            else if (t[i] == "skill" && i + 1 < t.size())
                skill = atoi(t[++i].c_str());
            else
                return Fail(handler, "usage: .arpg test craft <char> <spellId> [skill <n>] [catalyst]");
        }
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        uint32 spellId = uint32(std::strtoul(t[1].c_str(), nullptr, 10));
        SpellInfo const* spell = sSpellMgr->GetSpellInfo(spellId);
        if (!spell)
            return Fail(handler, "unknown spell " + t[1]);
        uint32 itemId = 0;
        for (uint8 e = 0; e < MAX_SPELL_EFFECTS; ++e)
            if (spell->Effects[e].Effect == SPELL_EFFECT_CREATE_ITEM && spell->Effects[e].ItemType)
            {
                itemId = spell->Effects[e].ItemType;
                break;
            }
        if (!itemId || !sObjectMgr->GetItemTemplate(itemId))
            return Fail(handler, "spell " + t[1] + " creates no item");
        Arpg::Loot::SetCraftOverride(p, skill, catalyst);
        Arpg::Loot::CraftInfo info = Arpg::Loot::CraftFor(p, spellId);     // for the report (consumes the override)
        if (!info.isCraft)
            return Fail(handler, "spell " + t[1] + " is not a tradeskill recipe");
        std::string report = Arpg::Loot::DescribeCraft(p, info);
        Arpg::Loot::SetCraftOverride(p, skill, catalyst);                  // again, for the roll itself
        if (ArpgHooks::CraftedItem)                                       // as Spell::DoCreateItem: crafted gear -> its blank
            itemId = ArpgHooks::CraftedItem(p, spellId, itemId);
        ItemPosCountVec dest;
        if (p->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, itemId, 1) != EQUIP_ERR_OK)
            return Fail(handler, "bags full");
        Item* item = p->StoreNewItem(dest, itemId, true);
        if (!item)
            return Fail(handler, "could not create item");
        p->SendNewItem(item, 1, true, true);
        std::string why;
        int n = Arpg::Loot::RollForItem(p, item, ItemPickupSourceType::Spell, why, spellId);
        handler->PSendSysMessage("ok %s spell=%u item=%u guid=%u quality=%u affixes=%d %s%s", p->GetName().c_str(), spellId, itemId,
            item->GetGUID().GetCounter(), uint32(item->GetTemplate()->Quality), n, report.c_str(), n ? "" : (" (" + why + ")").c_str());
        return true;
    }

    // .arpg champion clear <char> <spawnId>   turns that spawn (near the character) back into its plain creature if it rolled
    // Champion (tests keep their probe creatures plain)
    static bool HandleChampionClear(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 2 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg champion clear <char> <spawnId>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        uint32 spawnId = uint32(std::strtoul(t[1].c_str(), nullptr, 10));
        float radius = sArpgConfig.Get().scaleRadius;
        Creature* c = nullptr;
        std::list<Unit*> units;
        Trinity::AnyUnitInObjectRangeCheck check(p, radius);
        Trinity::UnitListSearcher<Trinity::AnyUnitInObjectRangeCheck> searcher(p, units, check);
        Cell::VisitAllObjects(p, searcher, radius);
        for (Unit* u : units)
            if (Creature* cr = u->ToCreature())
                if (cr->GetDBTableGUIDLow() == spawnId)
                    c = cr;
        if (!c)
            return Fail(handler, "spawn " + t[1] + " not near " + p->GetName());
        std::string out;
        Arpg::Monsters::UnmakeChampion(c, out);
        handler->PSendSysMessage("ok %s", out.c_str());
        return true;
    }

    // .arpg champion make <char> <creatureEntry>   spawns the creature next to the character and makes it a Champion (band by
    // the character's level, minions, affixes) - the same code the first-sight roll uses.
    // .arpg champion camp <char> [reset]   (m9-champion-camps) the camp check at the character's spot; "reset" forgets all camps.
    static bool HandleChampionCamp(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.empty() || t.size() > 2 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg champion camp <char> [reset]");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        if (t.size() == 2 && t[1] == "reset")
        {
            Arpg::Monsters::ResetCamps();
            handler->SendSysMessage("ok camps reset");
            return true;
        }
        handler->PSendSysMessage("ok %s", Arpg::Monsters::CampProbe(p).c_str());
        return true;
    }

    // .arpg champion eligible <char> <entry>   whether the nearest creature of that entry may become a Champion.
    static bool HandleChampionEligible(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 2 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg champion eligible <char> <entry>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        handler->PSendSysMessage("ok %s", Arpg::Monsters::EligibleProbe(p, uint32(std::strtoul(t[1].c_str(), nullptr, 10))).c_str());
        return true;
    }

    static bool HandleChampionMake(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if ((t.size() != 2 && !(t.size() == 4 && t[2] == "affix")) || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg champion make <char> <creatureEntry> [affix <id,id,...>]");
        std::vector<uint32> forced;
        if (t.size() == 4)
        {
            std::string cur;
            for (char ch : t[3] + ",")
                if (ch >= '0' && ch <= '9')
                    cur += ch;
                else if (!cur.empty())
                {
                    forced.push_back(uint32(std::strtoul(cur.c_str(), nullptr, 10)));
                    cur.clear();
                }
        }
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        uint32 entry = uint32(std::strtoul(t[1].c_str(), nullptr, 10));
        if (!sObjectMgr->GetCreatureTemplate(entry))
            return Fail(handler, "unknown creature entry " + t[1]);
        Position pos = p->GetNearPosition(4.0f, 0.0f);   // inside the Fire Enchanted blast radius
        Creature* c = p->SummonCreature(entry, pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ(), pos.GetOrientation(),
            TEMPSUMMON_TIMED_OR_DEAD_DESPAWN, Milliseconds(300000));
        if (!c)
            return Fail(handler, "could not spawn");
        std::string out;
        if (!Arpg::Monsters::MakeChampion(c, p, out, forced))
            return Fail(handler, out);
        handler->PSendSysMessage("ok %s %s", p->GetName().c_str(), out.c_str());
        return true;
    }

    // .arpg champion strike <char> [n]   the last Champion attacks the character n times (real melee path, in combat);
    // stops below 30% health so a test never kills its character.
    static bool HandleChampionStrike(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.empty() || t.size() > 2 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg champion strike <char> [n]");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        Creature* c = Arpg::Monsters::LastChampionOf(p);
        if (!c || !c->IsAlive())
            return Fail(handler, "no live champion");
        int n = t.size() == 2 ? std::max(1, std::min(20, atoi(t[1].c_str()))) : 1;
        p->SetHealth(p->GetMaxHealth());
        if (c->IsAIEnabled)
            c->AI()->AttackStart(p);
        uint32 before = p->GetHealth();
        for (int i = 0; i < n && p->IsAlive() && c->IsAlive() && p->GetHealthPct() > 30.0f; ++i)
            c->AttackerStateUpdate(p, true);
        handler->PSendSysMessage("ok struck by champion entry=%u char hp %u -> %u in_combat=%d", Arpg::Monsters::BaseEntry(c->GetEntry()), before, p->GetHealth(),
            c->IsInCombat() ? 1 : 0);
        return true;
    }

    // .arpg champion info <char>   the last Champion made for the character
    static bool HandleChampionInfo(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 1 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg champion info <char>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        Creature* c = Arpg::Monsters::LastChampionOf(p);
        if (!c)
            return Fail(handler, "no champion");
        handler->PSendSysMessage("%s alive=%d pinned=%d", Arpg::Monsters::DescribeChampion(c).c_str(), c->IsAlive() ? 1 : 0,
            Arpg::Scaling::IsPinned(c) ? 1 : 0);
        return true;
    }

    // .arpg champion kill <char>   the character kills its last Champion (real kill path: loot, orb, kill scripts)
    static bool HandleChampionKill(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if ((t.size() != 1 && !(t.size() == 2 && t[1] == "all")) || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg champion kill <char> [all]");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        Creature* c = Arpg::Monsters::LastChampionOf(p);
        if (!c || !c->IsAlive())
            return Fail(handler, "no live champion");
        if (t.size() == 2)   // "all": its minions die too (tests that need the fight to be over)
            for (uint64 g : Arpg::Monsters::ChampionMinions(c))
                if (Creature* m = ObjectAccessor::GetCreature(*p, ObjectGuid(g)))
                    if (m->IsAlive())
                    {
                        m->SetLootRecipient(p);
                        m->LowerPlayerDamageReq(m->GetMaxHealth());
                        p->Kill(m);
                    }
        // Start from half health/power so the orb shows.
        p->SetHealth(std::max<uint32>(1, p->GetMaxHealth() / 2));
        p->SetPower(p->GetPowerType(), p->GetMaxPower(p->GetPowerType()) / 2);
        c->SetLootRecipient(p);
        c->LowerPlayerDamageReq(c->GetMaxHealth());   // m34: counts as the player's kill (XP, reputation), as in a real fight
        p->Kill(c);
        uint32 items = 0;
        for (LootItem const& li : c->loot.items)
            if (!li.is_looted)
                ++items;
        handler->PSendSysMessage("ok %s killed champion entry=%u health_pct=%u loot_items=%u", p->GetName().c_str(), Arpg::Monsters::BaseEntry(c->GetEntry()),
            uint32(p->GetHealthPct()), items);
        return true;
    }

    // .arpg champion loot <char>   the character loots every item from its last (dead) Champion into its bags
    static bool HandleChampionLoot(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 1 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg champion loot <char>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        Creature* c = Arpg::Monsters::LastChampionOf(p);
        if (!c || c->IsAlive())
            return Fail(handler, "no dead champion");
        p->SetLootGUID(c->GetGUID());
        uint32 n = 0;
        for (uint8 i = 0; i < uint8(c->loot.items.size()); ++i)
            if (!c->loot.items[i].is_looted && !c->loot.items[i].currency)
            {
                p->StoreLootItem(i, &c->loot, c);
                ++n;
            }
        p->SetLootGUID(ObjectGuid::Empty);
        handler->PSendSysMessage("ok %s looted=%u", p->GetName().c_str(), n);
        return true;
    }

    static Player* OnlineChar(ChatHandler* handler, std::vector<std::string> const& t, char const* usage)
    {
        if (t.empty() || !IsNameLike(t[0]))
        {
            Fail(handler, usage);
            return nullptr;
        }
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
        {
            Fail(handler, "character not online");
            return nullptr;
        }
        return p;
    }

    // .arpg superunique spawn <char> [id]   spawns a Superunique of the character's zone next to it (replaces the live one)
    static bool HandleSuperuniqueSpawn(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = OnlineChar(handler, t, "usage: .arpg superunique spawn <char> [id]");
        if (!p)
            return false;
        std::string out;
        if (!Arpg::Monsters::SpawnSuperuniqueNear(p, t.size() > 1 ? uint32(std::strtoul(t[1].c_str(), nullptr, 10)) : 0, out))
            return Fail(handler, out);
        handler->PSendSysMessage("ok %s %s", p->GetName().c_str(), out.c_str());
        return true;
    }

    // .arpg superunique next <char>   the zone's next spawn happens on the next tick (skips the respawn delay)
    static bool HandleSuperuniqueNext(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = OnlineChar(handler, t, "usage: .arpg superunique next <char>");
        if (!p)
            return false;
        Arpg::Monsters::SkipSuperuniqueDelay(p);
        handler->PSendSysMessage("ok %s next spawn now", p->GetName().c_str());
        return true;
    }

    // .arpg superunique info <char>   the character's zone: pool, live one, respawn timer
    static bool HandleSuperuniqueInfo(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = OnlineChar(handler, t, "usage: .arpg superunique info <char>");
        if (!p)
            return false;
        handler->PSendSysMessage("%s", Arpg::Monsters::DescribeSuperuniques(p).c_str());
        return true;
    }

    // .arpg superunique dry <char>   m61: does every Superunique of the zone find a spot away from water?
    static bool HandleSuperuniqueDry(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = OnlineChar(handler, t, "usage: .arpg superunique dry <char>");
        if (!p)
            return false;
        handler->PSendSysMessage("ok dry %s", Arpg::Monsters::DescribeDrySpots(p).c_str());
        return true;
    }

    // .arpg superunique kill <char>   the character kills its zone's live Superunique (real kill path)
    static bool HandleSuperuniqueKill(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = OnlineChar(handler, t, "usage: .arpg superunique kill <char>");
        if (!p)
            return false;
        Creature* c = Arpg::Monsters::ZoneSuperunique(p);
        if (!c || !c->IsAlive())
            return Fail(handler, "no live superunique in reach");
        p->SetHealth(std::max<uint32>(1, p->GetMaxHealth() / 2));
        c->SetLootRecipient(p);
        c->LowerPlayerDamageReq(c->GetMaxHealth());   // m34: counts as the player's kill (XP, reputation), as in a real fight
        p->Kill(c);
        uint32 items = 0;
        for (LootItem const& li : c->loot.items)
            if (!li.is_looted)
                ++items;
        handler->PSendSysMessage("ok %s killed superunique entry=%u health_pct=%u loot_items=%u", p->GetName().c_str(), Arpg::Monsters::BaseEntry(c->GetEntry()),
            uint32(p->GetHealthPct()), items);
        return true;
    }

    // .arpg superunique loot <char>   loots every item of the last Superunique the character killed
    static bool HandleSuperuniqueLoot(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = OnlineChar(handler, t, "usage: .arpg superunique loot <char>");
        if (!p)
            return false;
        Creature* c = Arpg::Monsters::LastKilledSuperunique(p);
        if (!c || c->IsAlive())
            return Fail(handler, "no dead superunique");
        p->SetLootGUID(c->GetGUID());
        uint32 n = 0, already = 0;
        for (uint8 i = 0; i < uint8(c->loot.items.size()); ++i)
            if (c->loot.items[i].is_looted)
                ++already;
            else if (!c->loot.items[i].currency)
            {
                p->StoreLootItem(i, &c->loot, c);
                ++n;
            }
        p->SetLootGUID(ObjectGuid::Empty);
        // items / already_looted / recipient: 94 saw looted=0 in full runs only (2026-12-18); this tells what emptied it.
        Player* recipient = c->GetLootRecipient();
        handler->PSendSysMessage("ok %s looted=%u items=%u already_looted=%u recipient=%s", p->GetName().c_str(), n,
            uint32(c->loot.items.size()), already, recipient ? recipient->GetName().c_str() : "-");
        return true;
    }

    // .arpg superunique fight <char>   the zone's Superunique attacks the character (abilities run on its tick)
    static bool HandleSuperuniqueFight(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = OnlineChar(handler, t, "usage: .arpg superunique fight <char> [entry]");
        if (!p)
            return false;
        // [entry]: only that one (2026-12-14: a world Superunique standing nearer than the test's own drew the fight).
        uint32 const want = t.size() >= 2 ? uint32(std::strtoul(t[1].c_str(), nullptr, 10)) : 0;
        // The nearest one, like .arpg lob throw / mechanic (2026-12-13: with several alive in the zone the "first" one was
        // another Superunique - 78-lob's throw then came from one that was not fighting: "not in combat").
        Creature* c = Arpg::Monsters::NearestSuperunique(p, 80.0f, want);
        if (!c && !want)
            c = Arpg::Monsters::ZoneSuperunique(p);
        if (!c || !c->IsAlive())
            return Fail(handler, "no live superunique in reach");
        // The core refuses combat with a dead character or a monster on its way home (2026-12-23, test 31: in_combat=0 now and
        // then): put both right, and say so.
        bool const wasDead = !p->IsAlive(), wasEvading = c->HasUnitState(UNIT_STATE_EVADE);
        if (wasDead)
        {
            p->ResurrectPlayer(1.0f);
            p->SpawnCorpseBones();
        }
        if (wasEvading)
        {
            c->GetMotionMaster()->Clear();
            c->ClearUnitState(UNIT_STATE_EVADE);
        }
        p->SetHealth(p->GetMaxHealth());
        // Test tool: the character holds aggro for sure (Goldshire guards would otherwise take it - and the kit would rightly
        // go at them, the aggro holder).
        c->GetThreatManager().AddThreat(p, 100000.0f, nullptr, true, true);
        c->GetThreatManager().FixateTarget(p);
        if (c->IsAIEnabled)
            c->AI()->AttackStart(p);
        handler->PSendSysMessage("ok %s fighting entry=%u in_combat=%d was_dead=%d was_evading=%d friendly=%d same_phase=%d", p->GetName().c_str(),
            Arpg::Monsters::BaseEntry(c->GetEntry()), c->IsInCombat() ? 1 : 0, wasDead ? 1 : 0, wasEvading ? 1 : 0, c->IsFriendlyTo(p) ? 1 : 0,
            c->InSamePhase(p) ? 1 : 0);
        return true;
    }

    // .arpg test potion <char> <itemId>   drinks one (put in the bags if missing) from half health/power through the real cast
    // path: heal and resource by the % rules, the shared cooldown
    static bool HandleTestPotion(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 2 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test potion <char> <itemId>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        handler->PSendSysMessage("%s", Arpg::Loot::TestDrink(p, uint32(std::strtoul(t[1].c_str(), nullptr, 10))).c_str());
        return true;
    }

    // .arpg paragon info <char>
    static bool HandleParagonInfo(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = OnlineChar(handler, t, "usage: .arpg paragon info <char>");
        if (!p)
            return false;
        handler->PSendSysMessage("%s", Arpg::Paragon::Describe(p).c_str());
        return true;
    }

    // .arpg paragon set <char> <level> [xp]
    static bool HandleParagonSet(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() < 2)
            return Fail(handler, "usage: .arpg paragon set <char> <level> [xp]");
        Player* p = OnlineChar(handler, t, "usage: .arpg paragon set <char> <level> [xp]");
        if (!p)
            return false;
        Arpg::Paragon::SetParagon(p, atoi(t[1].c_str()), t.size() > 2 ? std::strtoull(t[2].c_str(), nullptr, 10) : 0);
        handler->PSendSysMessage("ok %s", Arpg::Paragon::Describe(p).c_str());
        return true;
    }

    static Player* Me(ChatHandler* handler)
    {
        WorldSession* s = handler->GetSession();
        return s ? s->GetPlayer() : nullptr;
    }

    // ArpgUI data lines (hidden by the addon): "ARPGF|count|rule|rule|..." and "ARPGL|on|model".
    static std::string FilterDataLine(Player* p)
    {
        std::vector<std::string> rules = Arpg::Loot::FilterRules(p);
        std::string out = "ARPGF|" + std::to_string(rules.size());
        for (std::string const& r : rules)
            out += "|" + r;
        return out;
    }

    // "ARPGC|count|name:class:rules:enabled|..." - characters of this account whose filter can be copied (m62)
    static std::string FilterSourcesLine(Player* p)
    {
        std::vector<Arpg::Loot::FilterSource> const list = Arpg::Loot::FilterSources(p);
        std::string out = "ARPGC|" + std::to_string(list.size());
        for (Arpg::Loot::FilterSource const& s : list)
            out += "|" + s.name + ":" + std::to_string(s.classId) + ":" + std::to_string(s.rules) + ":" + std::to_string(s.enabled);
        return out;
    }

    // .arpg filter sources <char> / .arpg filter copy <char> <from>   (tests) as the player commands
    static bool HandleFilterSources(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = OnlineChar(handler, t, "usage: .arpg filter sources <char>");
        if (!p)
            return false;
        handler->PSendSysMessage("ok %s", FilterSourcesLine(p).c_str());
        return true;
    }

    static bool HandleFilterCopy(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 2)
            return Fail(handler, "usage: .arpg filter copy <char> <from>");
        Player* p = OnlineChar(handler, t, "usage: .arpg filter copy <char> <from>");
        if (!p)
            return false;
        std::string error;
        int const n = Arpg::Loot::CopyFilter(p, NormalizeName(t[1]), error);
        if (n < 0)
            return Fail(handler, error);
        handler->PSendSysMessage("ok copied=%d %s", n, FilterDataLine(p).c_str());
        return true;
    }

    static std::string LootPetDataLine(Player* p)
    {
        return std::string("ARPGL|") + (Arpg::Loot::LootPetOn(p) ? "1" : "0");
    }

    // .arpg filter toggle <char> <n> / .arpg filter presets <char>   (tests) as the player commands
    static bool HandleFilterToggle(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 2 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg filter toggle <char> <n>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        std::string error;
        if (!Arpg::Loot::ToggleFilterRule(p, std::atoi(t[1].c_str()), error))
            return Fail(handler, error);
        handler->PSendSysMessage("ok %s", FilterDataLine(p).c_str());
        return true;
    }

    static bool HandleFilterPresets(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 1 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg filter presets <char>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        int const added = Arpg::Loot::AddFilterPresets(p);
        handler->PSendSysMessage("ok presets added=%d %s", added, FilterDataLine(p).c_str());
        return true;
    }

    // .arpg filter upgradecheck <char> <itemId>   the loot filter's upgrade check for an item, and what is in the off-hand after
    // it (2026-11-30: the old check unequipped a paladin's shield when a ranged weapon / staff dropped).
    static bool HandleFilterUpgradeCheck(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 2 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg filter upgradecheck <char> <itemId>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        uint32 itemId = uint32(std::strtoul(t[1].c_str(), nullptr, 10));
        int const lvl = Arpg::Loot::EquippedItemLevelFor(p, itemId);
        Item* off = p->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND);
        handler->PSendSysMessage("ok upgradecheck item=%u equipped_ilvl=%d offhand=%u", itemId, lvl, off ? off->GetEntry() : 0u);
        return true;
    }

    static bool HandleFilterData(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = OnlineChar(handler, t, "usage: .arpg filter data <char>");
        if (!p)
            return false;
        handler->PSendSysMessage("%s", FilterDataLine(p).c_str());
        return true;
    }

    static bool HandleMyLootPetOn(ChatHandler* handler, char const* /*args*/)
    {
        Player* p = Me(handler);
        if (!p)
            return false;
        Arpg::Loot::SetLootPet(p, true);
        handler->SendSysMessage(LootPetDataLine(p).c_str());
        return true;
    }

    static bool HandleMyLootPetOff(ChatHandler* handler, char const* /*args*/)
    {
        Player* p = Me(handler);
        if (!p)
            return false;
        Arpg::Loot::SetLootPet(p, false);
        handler->SendSysMessage(LootPetDataLine(p).c_str());
        return true;
    }

    static bool HandleMyLootPetData(ChatHandler* handler, char const* /*args*/)
    {
        Player* p = Me(handler);
        if (!p)
            return false;
        handler->SendSysMessage(LootPetDataLine(p).c_str());
        return true;
    }

    static bool HandleMyFilterData(ChatHandler* handler, char const* /*args*/)
    {
        Player* p = Me(handler);
        if (!p)
            return false;
        handler->SendSysMessage(FilterDataLine(p).c_str());
        return true;
    }

    // .lootfilter add <rule>
    static bool HandleMyFilterAdd(ChatHandler* handler, char const* args)
    {
        Player* p = Me(handler);
        if (!p)
            return false;
        std::string err;
        if (!Arpg::Loot::AddFilterRule(p, args ? std::string(args) : std::string(), err))
            handler->PSendSysMessage("%s", err.c_str());
        handler->SendSysMessage(FilterDataLine(p).c_str());
        return true;
    }

    static bool HandleMyFilterRemove(ChatHandler* handler, char const* args)
    {
        Player* p = Me(handler);
        if (!p)
            return false;
        std::string err;
        if (!Arpg::Loot::RemoveFilterRule(p, args ? atoi(args) : 0, err))
            handler->PSendSysMessage("%s", err.c_str());
        handler->SendSysMessage(FilterDataLine(p).c_str());
        return true;
    }

    // .lootfilter move <from> <to>
    static bool HandleMyFilterMove(ChatHandler* handler, char const* args)
    {
        Player* p = Me(handler);
        if (!p)
            return false;
        std::vector<std::string> t = Tokens(args);
        std::string err;
        if (t.size() != 2 || !Arpg::Loot::MoveFilterRule(p, atoi(t[0].c_str()), atoi(t[1].c_str()), err))
            handler->PSendSysMessage("%s", err.empty() ? "usage: .lootfilter move <from> <to>" : err.c_str());
        handler->SendSysMessage(FilterDataLine(p).c_str());
        return true;
    }

    // .lootfilter toggle <n>   rule n on <-> off (ArpgUI checkbox)
    static bool HandleMyFilterToggle(ChatHandler* handler, char const* args)
    {
        Player* p = Me(handler);
        if (!p)
            return false;
        std::vector<std::string> t = Tokens(args);
        std::string error;
        if (t.size() != 1 || !Arpg::Loot::ToggleFilterRule(p, std::atoi(t[0].c_str()), error))
            handler->SendSysMessage(error.empty() ? "usage: .lootfilter toggle <n>" : error.c_str());
        handler->SendSysMessage(FilterDataLine(p).c_str());
        return true;
    }

    // .lootfilter presets   adds the preset rules that are missing, switched off
    static bool HandleMyFilterPresets(ChatHandler* handler, char const* /*args*/)
    {
        Player* p = Me(handler);
        if (!p)
            return false;
        Arpg::Loot::AddFilterPresets(p);
        handler->SendSysMessage(FilterDataLine(p).c_str());
        return true;
    }

    static bool HandleMyFilterSources(ChatHandler* handler, char const* /*args*/)
    {
        Player* p = Me(handler);
        if (!p)
            return false;
        handler->SendSysMessage(FilterSourcesLine(p).c_str());
        return true;
    }

    // .lootfilter copy <name>   replaces my rules with that character's (any account)
    static bool HandleMyFilterCopy(ChatHandler* handler, char const* args)
    {
        Player* p = Me(handler);
        if (!p)
            return false;
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 1)
        {
            handler->SendSysMessage("usage: .lootfilter copy <character>");
            return true;
        }
        std::string const from = NormalizeName(t[0]);
        std::string error;
        int const n = Arpg::Loot::CopyFilter(p, from, error);
        if (n < 0)
            handler->PSendSysMessage("%s", error.c_str());
        else
            handler->PSendSysMessage("Loot filter copied from %s (%d rules).", from.c_str(), n);
        handler->SendSysMessage(FilterDataLine(p).c_str());
        return true;
    }

    static bool HandleMyFilterReset(ChatHandler* handler, char const* /*args*/)
    {
        Player* p = Me(handler);
        if (!p)
            return false;
        Arpg::Loot::ResetFilter(p);
        handler->SendSysMessage(FilterDataLine(p).c_str());
        return true;
    }

    static bool HandleMyParagonData(ChatHandler* handler, char const* /*args*/)
    {
        Player* p = Me(handler);
        if (!p)
            return false;
        handler->SendSysMessage(Arpg::Paragon::DataLine(p).c_str());
        return true;
    }

    static bool HandleMyParagonInfo(ChatHandler* handler, char const* /*args*/)
    {
        Player* p = Me(handler);
        if (!p)
            return false;
        handler->PSendSysMessage("%s", Arpg::Paragon::Describe(p).c_str());
        handler->PSendSysMessage("%s", Arpg::Paragon::DescribeApplied(p).c_str());
        return true;
    }

    // .paragon spend <core|offense|defense|utility> <stat> [n]
    static bool HandleMyParagonSpend(ChatHandler* handler, char const* args)
    {
        Player* p = Me(handler);
        if (!p)
            return false;
        std::vector<std::string> t = Tokens(args);
        int tab = 0, stat = 0;
        if (t.size() < 2 || !Arpg::Paragon::ParseTabStat(t[0], t[1], tab, stat))
            return Fail(handler, "usage: .paragon spend <core|offense|defense|utility> <stat> [n]");
        std::string out;
        if (!Arpg::Paragon::Spend(p, tab, stat, t.size() > 2 ? std::max(1, atoi(t[2].c_str())) : 1, out))
            handler->PSendSysMessage("%s", out.c_str());
        Arpg::Paragon::SendData(p);
        return true;
    }

    static bool HandleMyParagonRespec(ChatHandler* handler, char const* /*args*/)
    {
        Player* p = Me(handler);
        if (!p)
            return false;
        Arpg::Paragon::Respec(p);
        handler->SendSysMessage("Paragon points refunded.");
        Arpg::Paragon::SendData(p);
        return true;
    }

    // .arpg paragon spend <char> <tab> <stat> [n]   tab: core|offense|defense|utility; stat: strength|agility|intellect|stamina, crit|haste|mastery,
    // armor|dodge|parry, speed|magicfind|goldfind (Diablo 3 rotation: only points the tab has earned)
    static bool HandleParagonSpend(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        char const* usage = "usage: .arpg paragon spend <char> <core|offense|defense|utility> <stat> [n]";
        if (t.size() < 3 || t.size() > 4)
            return Fail(handler, usage);
        Player* p = OnlineChar(handler, t, usage);
        if (!p)
            return false;
        int tab = 0, stat = 0;
        if (!Arpg::Paragon::ParseTabStat(t[1], t[2], tab, stat))
            return Fail(handler, usage);
        std::string out;
        if (!Arpg::Paragon::Spend(p, tab, stat, t.size() == 4 ? atoi(t[3].c_str()) : 1, out))
            return Fail(handler, out);
        handler->PSendSysMessage("ok %s | %s", out.c_str(), Arpg::Paragon::DescribeApplied(p).c_str());
        return true;
    }

    // .arpg paragon data <char>   the addon's data line (tests)
    static bool HandleParagonData(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = OnlineChar(handler, t, "usage: .arpg paragon data <char>");
        if (!p)
            return false;
        handler->PSendSysMessage("%s", Arpg::Paragon::DataLine(p).c_str());
        return true;
    }

    // .arpg paragon respec <char>   free (owner): every point back
    static bool HandleParagonRespec(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = OnlineChar(handler, t, "usage: .arpg paragon respec <char>");
        if (!p)
            return false;
        Arpg::Paragon::Respec(p);
        handler->PSendSysMessage("ok respec | %s | %s", Arpg::Paragon::Describe(p).c_str(), Arpg::Paragon::DescribeApplied(p).c_str());
        return true;
    }

    // .arpg paragon xp <char> <amount>   gives XP through the core's GiveXP (at the max level it becomes Paragon XP)
    static bool HandleParagonXp(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 2)
            return Fail(handler, "usage: .arpg paragon xp <char> <amount>");
        Player* p = OnlineChar(handler, t, "usage: .arpg paragon xp <char> <amount>");
        if (!p)
            return false;
        p->GiveXP(uint32(std::max(1, atoi(t[1].c_str()))), nullptr);
        handler->PSendSysMessage("ok %s", Arpg::Paragon::Describe(p).c_str());
        return true;
    }

    // .arpg dungeon info <char>   instance, players counted, role, solo, chosen level, raid tier
    static bool HandleDungeonInfo(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = OnlineChar(handler, t, "usage: .arpg dungeon info <char>");
        if (!p)
            return false;
        handler->PSendSysMessage("%s", Arpg::Dungeons::Describe(p).c_str());
        return true;
    }

    // .arpg dungeon level <char> <mapId> <level|0>   the level that dungeon runs at for the character (0 = own level)
    static bool HandleDungeonLevel(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 3)
            return Fail(handler, "usage: .arpg dungeon level <char> <mapId> <level|0>");
        Player* p = OnlineChar(handler, t, "usage: .arpg dungeon level <char> <mapId> <level|0>");
        if (!p)
            return false;
        uint32 map = uint32(std::strtoul(t[1].c_str(), nullptr, 10));
        int level = std::max(0, std::min(atoi(t[2].c_str()), int(p->GetLevel())));
        Arpg::Dungeons::SetChosenLevel(p, map, level);
        handler->PSendSysMessage("ok dungeon level map=%u level=%d", map, Arpg::Dungeons::ChosenLevel(p, map));
        return true;
    }

    // .arpg dungeon boss <char> info|fight|quick|slow|lob|interrupt   the nearest dungeon boss within 60 yd (m42): its numbers,
    // start a fight with the character, use one of its three skills now, interrupt its cast (like a kick).
    static bool HandleDungeonBoss(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 2 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg dungeon boss <char> info|fight|quick|slow|lob|interrupt");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        Creature* c = Arpg::Dungeons::NearestDungeonBoss(p, 60.0f);
        if (!c)
            return Fail(handler, "no dungeon boss within 60 yd");
        if (t[1] == "info")
        {
            handler->PSendSysMessage("ok %s", Arpg::Dungeons::DescribeBoss(p, c).c_str());
            return true;
        }
        if (t[1] == "fight")
        {
            if (!p->IsAlive())
            {
                p->ResurrectPlayer(1.0f);
                p->SpawnCorpseBones();
            }
            p->SetFullHealth();
            c->GetThreatManager().AddThreat(p, 100000.0f, nullptr, true, true);
            if (c->AI())
                c->AI()->AttackStart(p);
            handler->PSendSysMessage("ok boss fight entry=%u in_combat=%d", c->GetEntry(), c->IsInCombat() ? 1 : 0);
            return true;
        }
        if (t[1] == "interrupt")
        {
            bool const casting = c->HasUnitState(UNIT_STATE_CASTING);
            c->InterruptNonMeleeSpells(true);
            handler->PSendSysMessage("ok interrupted=%u", casting ? 1u : 0u);
            return true;
        }
        std::string out;
        if (!Arpg::Dungeons::ForceBossSkill(p, c, t[1], out))
            return Fail(handler, out);
        handler->PSendSysMessage("ok boss skill %s", out.c_str());
        return true;
    }

    // .arpg dungeon reset <char>   resets the character's 5-man instances (tests: a fresh instance fixes its difficulty anew).
    // The character must be outside them.
    static bool HandleDungeonReset(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = OnlineChar(handler, t, "usage: .arpg dungeon reset <char>");
        if (!p)
            return false;
        if (p->GetMap()->IsDungeon())
            return Fail(handler, "leave the dungeon first");
        p->ResetInstances(INSTANCE_RESET_ALL, false);
        handler->PSendSysMessage("ok dungeon reset %s", p->GetName().c_str());
        return true;
    }

    static void SendFilterList(ChatHandler* handler, Player* p)
    {
        std::vector<std::string> rules = Arpg::Loot::FilterRules(p);
        std::string out = "filter " + std::to_string(rules.size()) + " rules";
        for (size_t i = 0; i < rules.size(); ++i)
            out += " | " + std::to_string(i + 1) + ": " + rules[i];
        handler->PSendSysMessage("%s", out.c_str());
    }

    // .arpg filter list <char>
    static bool HandleFilterList(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = OnlineChar(handler, t, "usage: .arpg filter list <char>");
        if (!p)
            return false;
        SendFilterList(handler, p);
        return true;
    }

    // .arpg filter add <char> <rule...>   e.g. ".arpg filter add Bob quality<=0 -> sell"
    static bool HandleFilterAdd(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = OnlineChar(handler, t, "usage: .arpg filter add <char> <rule>");
        if (!p || t.size() < 2)
            return p ? Fail(handler, "usage: .arpg filter add <char> <rule>") : false;
        std::string text;
        for (size_t i = 1; i < t.size(); ++i)
            text += (i > 1 ? " " : "") + t[i];
        std::string err;
        if (!Arpg::Loot::AddFilterRule(p, text, err))
            return Fail(handler, err);
        SendFilterList(handler, p);
        return true;
    }

    // .arpg filter remove <char> <position>
    static bool HandleFilterRemove(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = OnlineChar(handler, t, "usage: .arpg filter remove <char> <position>");
        if (!p || t.size() != 2)
            return p ? Fail(handler, "usage: .arpg filter remove <char> <position>") : false;
        std::string err;
        if (!Arpg::Loot::RemoveFilterRule(p, atoi(t[1].c_str()), err))
            return Fail(handler, err);
        SendFilterList(handler, p);
        return true;
    }

    // .arpg filter move <char> <from> <to>
    static bool HandleFilterMove(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = OnlineChar(handler, t, "usage: .arpg filter move <char> <from> <to>");
        if (!p || t.size() != 3)
            return p ? Fail(handler, "usage: .arpg filter move <char> <from> <to>") : false;
        std::string err;
        if (!Arpg::Loot::MoveFilterRule(p, atoi(t[1].c_str()), atoi(t[2].c_str()), err))
            return Fail(handler, err);
        SendFilterList(handler, p);
        return true;
    }

    // .arpg filter reset <char>   back to the default (sell greys)
    static bool HandleFilterReset(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = OnlineChar(handler, t, "usage: .arpg filter reset <char>");
        if (!p)
            return false;
        Arpg::Loot::ResetFilter(p);
        SendFilterList(handler, p);
        return true;
    }

    // .arpg lootpet on|off|info <char>   the loot companion (persists per character)
    static bool HandleLootPetOn(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = OnlineChar(handler, t, "usage: .arpg lootpet on <char>");
        if (!p)
            return false;
        Arpg::Loot::SetLootPet(p, true);
        handler->PSendSysMessage("ok %s", Arpg::Loot::DescribeLootPet(p).c_str());
        return true;
    }

    static bool HandleLootPetOff(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = OnlineChar(handler, t, "usage: .arpg lootpet off <char>");
        if (!p)
            return false;
        Arpg::Loot::SetLootPet(p, false);
        handler->PSendSysMessage("ok %s", Arpg::Loot::DescribeLootPet(p).c_str());
        return true;
    }

    // .arpg lootpet model <char> <id>   the companion's look (arpg_companion_model), saved per character
    static bool HandleLootPetModel(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 2)
            return Fail(handler, "usage: .arpg lootpet model <char> <id>");
        Player* p = OnlineChar(handler, t, "usage: .arpg lootpet model <char> <id>");
        if (!p)
            return false;
        std::string out;
        if (!Arpg::Loot::SetCompanionModel(p, uint32(atoi(t[1].c_str())), out))
            return Fail(handler, out);
        handler->PSendSysMessage("ok %s", out.c_str());
        return true;
    }

    static bool HandleLootPetInfo(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        Player* p = OnlineChar(handler, t, "usage: .arpg lootpet info <char>");
        if (!p)
            return false;
        handler->PSendSysMessage("%s", Arpg::Loot::DescribeLootPet(p).c_str());
        return true;
    }

    // .arpg test debuff <char> <spellId>   the nearest hostile creature puts the aura on the character; reports its base and
    // final duration (CC / snare reduction affixes), then removes it
    static bool HandleTestDebuff(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 2)
            return Fail(handler, "usage: .arpg test debuff <char> <spellId>");
        Player* p = OnlineChar(handler, t, "usage: .arpg test debuff <char> <spellId>");
        if (!p)
            return false;
        uint32 spellId = uint32(std::strtoul(t[1].c_str(), nullptr, 10));
        SpellInfo const* si = sSpellMgr->GetSpellInfo(spellId);
        if (!si)
            return Fail(handler, "unknown spell " + t[1]);
        Creature* c = NearestHostile(p);
        if (!c)
            return Fail(handler, "no hostile creature within 30 yards");
        Aura* a = c->AddAura(spellId, p);
        if (!a)
            return Fail(handler, "aura not applied");
        int32 base = si->GetMaxDuration();
        int32 dur = a->GetMaxDuration();
        p->RemoveAurasDueToSpell(spellId);
        handler->PSendSysMessage("ok aura spell=%u base=%d duration=%d", spellId, base, dur);
        return true;
    }

    // .arpg test fillbags <char> <itemId>   fills every free bag slot with that (non-stacking) item (overflow tests)
    static bool HandleTestFillBags(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 2)
            return Fail(handler, "usage: .arpg test fillbags <char> <itemId>");
        Player* p = OnlineChar(handler, t, "usage: .arpg test fillbags <char> <itemId>");
        if (!p)
            return false;
        uint32 itemId = uint32(std::strtoul(t[1].c_str(), nullptr, 10));
        if (!sObjectMgr->GetItemTemplate(itemId))
            return Fail(handler, "unknown item " + t[1]);
        uint32 n = 0;
        for (; n < 200; ++n)
        {
            ItemPosCountVec dest;
            if (p->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, itemId, 1) != EQUIP_ERR_OK)
                break;
            if (!p->StoreNewItem(dest, itemId, true))
                break;
        }
        handler->PSendSysMessage("ok %s filled=%u", p->GetName().c_str(), n);
        return true;
    }

    static bool HandleTestClearBags(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 1 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test clearbags <char>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        uint32 n = 0;
        // Worn gear too: tests equip what they need, and leftovers (Uniques, unique-equipped rings) leak into later tests.
        for (uint8 slot = EQUIPMENT_SLOT_START; slot < EQUIPMENT_SLOT_END; ++slot)
            if (p->GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
            {
                p->DestroyItem(INVENTORY_SLOT_BAG_0, slot, true);
                ++n;
            }
        for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < INVENTORY_SLOT_ITEM_END; ++slot)
            if (p->GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
            {
                p->DestroyItem(INVENTORY_SLOT_BAG_0, slot, true);
                ++n;
            }
        for (uint8 bagSlot = INVENTORY_SLOT_BAG_START; bagSlot < INVENTORY_SLOT_BAG_END; ++bagSlot)
            if (Bag* bag = p->GetBagByPos(bagSlot))
                for (uint8 slot = 0; slot < bag->GetBagSize(); ++slot)
                    if (bag->GetItemByPos(slot))
                    {
                        p->DestroyItem(bagSlot, slot, true);
                        ++n;
                    }
        handler->PSendSysMessage("ok %s destroyed=%u", p->GetName().c_str(), n);
        return true;
    }

    // .arpg test events <char> [clear]   (event recorder; needs Arpg.Test.RecordEvents = 1)
    // .arpg superunique mechanic <char> <shape> <1 interruptible|0 not|s small>: the nearest Superunique (80 yd) starts that ground
    // mechanic at the character now (m13; tests and owner checks).
    static bool HandleSuperuniqueMechanic(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 3 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg superunique mechanic <char> <shape> <1|0|s>   (s = small skill)");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        Creature* c = Arpg::Monsters::NearestSuperunique(p, 80.0f);
        if (!c)
            return Fail(handler, "no Superunique within 80 yd");
        std::string out;
        if (!Arpg::Monsters::ForceMechanic(p, c, t[1], t[2] == "1", t[2] == "s", out))
            return Fail(handler, out);
        handler->PSendSysMessage("ok %s", out.c_str());
        return true;
    }

    // .arpg superunique interrupt <char>: interrupts the nearest Superunique's cast, like a kick (m13 tests).
    static bool HandleSuperuniqueInterrupt(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 1 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg superunique interrupt <char>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        // The one running a mechanic: with a second Superunique on the spot the nearest one can change between the
        // mechanic and the kick (test 73, 2026-12-01).
        Creature* c = Arpg::Monsters::MechanicSuperunique(p, 80.0f);
        if (!c)
            return Fail(handler, "no Superunique within 80 yd");
        bool const casting = c->HasUnitState(UNIT_STATE_CASTING);
        c->InterruptNonMeleeSpells(true);   // true: also a cast in progress (like a kick)
        handler->PSendSysMessage("ok interrupted=%u", casting ? 1u : 0u);
        return true;
    }

    // .arpg superunique cc <char> <spellId>: the character puts that spell's aura on the nearest Superunique (80 yd) and
    // prints its base and final duration (m18 crowd-control resistance tests: 70% / 90% / 99% shorter in a row).
    static bool HandleSuperuniqueCc(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 2 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg superunique cc <char> <spellId>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        Creature* c = Arpg::Monsters::NearestSuperunique(p, 80.0f);
        if (!c)
            return Fail(handler, "no Superunique within 80 yd");
        uint32 const spell = uint32(std::atoi(t[1].c_str()));
        SpellInfo const* si = sSpellMgr->GetSpellInfo(spell);
        if (!si)
            return Fail(handler, "unknown spell");
        c->RemoveAurasDueToSpell(spell);
        Aura* a = p->AddAura(spell, c);
        if (!a)
            return Fail(handler, "aura not applied (immune?)");
        handler->PSendSysMessage("ok cc spell=%u base=%d duration=%d", spell, si->GetMaxDuration(), a->GetMaxDuration());
        c->RemoveAurasDueToSpell(spell);   // the fight goes on
        return true;
    }

    // .arpg lob preview <char> <missileSpell> <artSpell> [artRadius]: look only - a helper 15 yd in front of the character throws
    // the missile at its spot and the pool art is drawn there at Arpg.Lob.PoolRadius (m19; the owner picks the colours).
    // 0 = skip that part. artRadius = yd the art covers at scale 1 (default 10).
    static bool HandleLobPreview(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() < 3 || t.size() > 4 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg lob preview <char> <missileSpell|0> <artSpell|0> [artRadius]");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        float const artRadius = t.size() == 4 ? float(std::atof(t[3].c_str())) : 10.0f;
        std::string out;
        if (!Arpg::Monsters::PreviewLob(p, uint32(std::atoi(t[1].c_str())), uint32(std::atoi(t[2].c_str())), artRadius, out))
            return Fail(handler, out);
        handler->PSendSysMessage("ok %s", out.c_str());
        return true;
    }

    // .arpg lob throw <char> [colour]: the nearest Superunique (80 yd, in combat) throws its Lob at the character now
    // (colour = venom|embers|frost|shadow|radiance|storm overrides its own; m19 tests).
    static bool HandleLobThrow(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.empty() || t.size() > 2 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg lob throw <char> [colour]");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        Creature* c = Arpg::Monsters::NearestSuperunique(p, 80.0f);
        if (!c)
            return Fail(handler, "no Superunique within 80 yd");
        std::string out;
        if (!Arpg::Monsters::ForceLob(p, c, t.size() == 2 ? t[1] : std::string(), out))
            return Fail(handler, out);
        handler->PSendSysMessage("ok %s", out.c_str());
        return true;
    }

    // .arpg lob info <char>: the nearest Superunique's Lob - "colour=.. next_ms=.. pools=.. inside=0|1 debuff=0|1".
    // .arpg warlock siphon <char>   Demonic Siphon now, free (no stance / Fury): m20b tests and owner looks.
    // .arpg warlock info <char>   m20c: Demonic Slash charges / refill and Soul Fire's cast time after the character's spell mods
    static bool HandleWarlockInfo(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 1 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg warlock info <char>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        handler->PSendSysMessage("ok warlock %s", Arpg::Character::WarlockInfo(p).c_str());
        return true;
    }

    // .arpg warlock imp <char>   test: a Wild Imp at the nearest enemy (owner 2026-12-15 imp threat in Dark Apotheosis)
    static bool HandleWarlockImp(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 1 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg warlock imp <char>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        std::string out;
        if (!Arpg::Character::SummonTestImp(p, out))
            return Fail(handler, out.c_str());
        handler->PSendSysMessage("ok imp %s", out.c_str());
        return true;
    }

    // .arpg warlock threat <char>   the nearest enemy's threat on the character and on the character's Wild Imps
    static bool HandleWarlockThreat(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 1 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg warlock threat <char>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        handler->PSendSysMessage("ok threat %s", Arpg::Character::ImpThreatLine(p).c_str());
        return true;
    }

    // .arpg warlock soulfire <char>   m20c test: an instant Soul Fire at the nearest enemy (event: crit_chance / crit)
    static bool HandleWarlockSoulFire(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 1 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg warlock soulfire <char>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        std::string out;
        if (!Arpg::Character::CastTestSoulFire(p, out))
            return Fail(handler, out.c_str());
        handler->PSendSysMessage("ok soulfire %s", out.c_str());
        return true;
    }

    static bool HandleWarlockSiphon(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 1 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg warlock siphon <char>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        std::string out;
        if (!Arpg::Character::DoSiphon(p, true, out))
            return Fail(handler, out.c_str());
        handler->PSendSysMessage("ok siphon %s", out.c_str());
        return true;
    }

    static bool HandleLobInfo(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 1 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg lob info <char>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        Creature* c = Arpg::Monsters::NearestSuperunique(p, 80.0f);
        if (!c)
            return Fail(handler, "no Superunique within 80 yd");
        handler->PSendSysMessage("ok lob %s", Arpg::Monsters::DescribeLob(p, c).c_str());
        return true;
    }

    // .arpg test shape <char> <shape|pool> [size] [seconds=10] [move|kick | pool colour 0-5]   (m43): draws one of our own ground
    // shapes from the client patch at the character (cone / lane / half-moon point where it looks). Art only, no damage.
    static bool HandleTestShape(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        char const* usage = "usage: .arpg test shape <char> <circle|cone|cones|starburst|beams|grid|square|triangle|triangles|wall|nova|checkers|x|doublex|spiral|lane|halfmoon|meteors|pool> [size] [seconds=10] [move|kick | pool colour 0-5]";
        if (t.size() < 2 || !IsNameLike(t[0]))
            return Fail(handler, usage);
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        bool const pool = t[1] == "pool";
        Arpg::Core::GroundShape shape = Arpg::Core::GroundShape::Circle;
        if (!pool && !Arpg::Core::GroundShapeFromName(t[1], shape))
            return Fail(handler, usage);
        float const size = t.size() > 2 ? float(std::atof(t[2].c_str())) : pool ? 12.0f : 20.0f;
        uint32 const secs = t.size() > 3 ? uint32(std::strtoul(t[3].c_str(), nullptr, 10)) : 10u;
        std::string const kind = t.size() > 4 ? t[4] : "move";
        if (size <= 0.0f || size > 100.0f || !secs || secs > 120)
            return Fail(handler, "bad size (0-100) / seconds (1-120)");
        int const art = pool ? Arpg::Core::PoolArtIndex(std::atoi(kind.c_str())) : Arpg::Core::ShapeArtIndex(shape, kind == "kick");
        auto const t0 = std::chrono::steady_clock::now();
        // The fill (m44) takes the whole time, as in a cast; a pool shows its flight.
        Arpg::Monsters::ShapeArt const sa = pool
            ? Arpg::Monsters::DrawPool(p, std::atoi(kind.c_str()), size / 2.0f, p->GetPositionX(), p->GetPositionY(), p->GetPositionZ(),
                int32(secs * 1000), secs * 1000)
            : Arpg::Monsters::DrawShape(p, shape, kind == "kick", size, p->GetPositionX(), p->GetPositionY(), p->GetPositionZ(),
                p->GetOrientation(), int32(secs * 1000), secs * 1000);
        if (sa.guids.empty())
            return Fail(handler, "could not draw");
        handler->PSendSysMessage("ok shape=%s art=%d size=%.1f seconds=%u outline=%d fills=%d contour=%d layers=%d objects=%u us=%u", t[1].c_str(), art, size, secs,
            int(sa.outline), sa.fills, sa.contour, sa.layers, uint32(sa.guids.size()),
            uint32(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - t0).count()));
        return true;
    }

    // .arpg test marker <char> <shape> [spellId] [size] [seconds] [scale] [dyn|at] [atEntry]   (m13 spike, owner review)
    // dyn = dynamic object (the client draws some ground art at the spell's own size); at = area trigger whose explicit
    // scale = circle radius * scale / 8 (Earthquake's art is ~8 yd), so each circle can shrink.
    // Draws circle|cone|square|triangle|nova from circles of a spell's ground visual (an aura-less dynamic object: art only,
    // no effect). Cone points from the nearest Superunique (80 yd) at the character, nova rings the Superunique, the other
    // shapes sit on the character. scale multiplies the radius sent to the client (visual calibration).
    static bool HandleTestMarker(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        char const* usage = "usage: .arpg test marker <char> circle|cone|square|triangle|nova|checkers|x|spiral|lane|halfmoon|meteors [spellId=43265] [size=16] [seconds=8] [scale=1] [dyn|at] [atEntry=0] [boomSpell=0]";
        if (t.size() < 2 || !IsNameLike(t[0]))
            return Fail(handler, usage);
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        Arpg::Core::GroundShape shape;
        if (!Arpg::Core::GroundShapeFromName(t[1], shape))
            return Fail(handler, usage);
        uint32 const spellId = t.size() > 2 ? uint32(std::strtoul(t[2].c_str(), nullptr, 10)) : 43265u;
        float const size = t.size() > 3 ? float(std::atof(t[3].c_str())) : 16.0f;
        uint32 const secs = t.size() > 4 ? uint32(std::strtoul(t[4].c_str(), nullptr, 10)) : 8u;
        float const scale = t.size() > 5 ? float(std::atof(t[5].c_str())) : 1.0f;
        bool const useAt = t.size() > 6 && t[6] == "at";
        uint32 const atEntry = t.size() > 7 ? uint32(std::strtoul(t[7].c_str(), nullptr, 10)) : 0u;
        // boom: <spellId> = play its visual on the spot (cosmetic); b<spellId> = an invisible helper scaled to the circle casts
        // it on itself (friendly to everyone, gone after 3 s).
        // v<spellId> = the helper (scaled to the circle) only shows the spell's visual on itself (impact art follows its size).
        // mix = the owner's pick (2026-11-30): 60081 (micro) on circles under 4 yd radius, 46419 on bigger ones, cast by helpers.
        bool const boomMix = t.size() > 8 && t[8] == "mix";
        char const boomMode = boomMix ? 'b' : t.size() > 8 && !t[8].empty() && (t[8][0] == 'b' || t[8][0] == 'v') ? t[8][0] : 0;
        bool const boomBunny = boomMode != 0;
        uint32 const boomSpell = boomMix ? 46419u : t.size() > 8 ? uint32(std::strtoul(t[8].c_str() + (boomMode ? 1 : 0), nullptr, 10)) : 0u;
        if (boomSpell && !sSpellMgr->GetSpellInfo(boomSpell))
            return Fail(handler, "bad boom spell");
        std::vector<std::pair<Position, float>> booms;   // where each circle ends: its spot + scale
        SpellInfo const* si = sSpellMgr->GetSpellInfo(spellId);
        if (!si || size <= 0.0f || size > 100.0f || !secs || secs > 120)
            return Fail(handler, "bad spell / size (0-100) / seconds (1-120)");
        Creature* su = Arpg::Monsters::NearestSuperunique(p, 80.0f);
        WorldObject const* originObj = (su && (shape == Arpg::Core::GroundShape::Cone || shape == Arpg::Core::GroundShape::Nova || shape == Arpg::Core::GroundShape::Cross ||
            shape == Arpg::Core::GroundShape::Spiral || shape == Arpg::Core::GroundShape::Lane || shape == Arpg::Core::GroundShape::HalfMoon)) ?
            static_cast<WorldObject const*>(su) : static_cast<WorldObject const*>(p);
        float const ox = originObj->GetPositionX(), oy = originObj->GetPositionY(), oz = originObj->GetPositionZ();
        float const angle = su ? su->GetAngle(p) : p->GetOrientation();
        uint32 n = 0;
        for (Arpg::Core::GroundCircle const& c : Arpg::Core::ShapeCircles(shape, size))
        {
            float const wx = ox + c.x * std::cos(angle) - c.y * std::sin(angle);
            float const wy = oy + c.x * std::sin(angle) + c.y * std::cos(angle);
            float wz = p->GetMap()->GetHeight(p->GetPhaseMask(), wx, wy, oz + 5.0f);
            if (wz < oz - 20.0f)
                wz = oz;
            if (useAt)
            {
                AreaTrigger* at = new AreaTrigger;
                at->SetArpgOverrides(c.r * scale / 8.0f, int32(secs * 1000));
                booms.push_back({ Position(wx, wy, wz), c.r * scale / 8.0f });
                if (!at->CreateAreaTrigger(p->GetMap()->GenerateLowGuid<HighGuid::AreaTrigger>(), atEntry, p, si, Position(wx, wy, wz)))
                {
                    delete at;
                    continue;
                }
                ++n;
                continue;
            }
            DynamicObject* d = new DynamicObject(false);
            if (!d->CreateDynamicObject(p->GetMap()->GenerateLowGuid<HighGuid::DynamicObject>(), p, si, Position(wx, wy, wz),
                c.r * scale, DYNAMIC_OBJECT_AREA_SPELL))
            {
                delete d;
                continue;
            }
            d->SetDuration(int32(secs * 1000));
            ++n;
        }
        // The end: one short burst of the boom spell's art on every circle, same scale (owner: "so the player knows the AoE
        // has ended"). Runs on the character's own event queue.
        if (boomSpell && !booms.empty())
        {
            ObjectGuid const who = p->GetGUID();
            p->Schedule(Milliseconds(secs * 1000), [who, booms, boomSpell, boomBunny, boomMode, boomMix, scale](Unit* u)
            {
                Player* pl = u ? u->ToPlayer() : nullptr;
                SpellInfo const* bs = sSpellMgr->GetSpellInfo(boomSpell);
                if (!pl || pl->GetGUID() != who || !pl->IsInWorld() || !bs)
                    return;
                for (auto const& b : booms)
                {
                    if (boomBunny)
                    {
                        Position const& q = b.first;
                        if (Creature* h = pl->SummonCreature(WORLD_TRIGGER, q.GetPositionX(), q.GetPositionY(), q.GetPositionZ(), 0.0f,
                            TEMPSUMMON_TIMED_DESPAWN, Milliseconds(3000)))
                        {
                            h->SetFaction(35);
                            h->SetObjectScale(std::max(0.1f, b.second));
                            if (boomMix)
                                h->CastSpell(h, b.second * 8.0f / std::max(0.01f, scale) < 4.0f ? 60081u : 46419u, TRIGGERED_FULL_MASK);
                            else if (boomMode == 'v')
                                h->SendPlaySpellVisual(bs->SpellVisual[0], h->GetGUID(), 0.0f);
                            else
                                h->CastSpell(h, boomSpell, TRIGGERED_FULL_MASK);
                        }
                    }
                    else
                        pl->SendPlaySpellVisual(bs->SpellVisual[0], b.first.GetPositionX(), b.first.GetPositionY(),
                            b.first.GetPositionZ(), 0.0f);
                }
            });
        }
        handler->PSendSysMessage("ok marker shape=%s circles=%u spell=%u size=%.0f seconds=%u scale=%.2f mode=%s boom=%u superunique=%s", t[1].c_str(),
            n, spellId, size, secs, scale, useAt ? "at" : "dyn", boomSpell, su ? su->GetName().c_str() : "none");
        return true;
    }

    static bool HandleTestEvents(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.empty() || t.size() > 2 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg test events <char> [clear]");
        QueryResult r = CharacterDatabase.PQuery("SELECT guid FROM characters WHERE name = '%s'", NormalizeName(t[0]).c_str());
        if (!r)
            return Fail(handler, "character not found");
        uint64 key = r->Fetch()[0].GetUInt64();
        if (t.size() == 2 && t[1] == "clear")
        {
            Arpg::TestEvents::Clear(key);
            handler->PSendSysMessage("ok events cleared");
            return true;
        }
        std::vector<std::string> lines = Arpg::TestEvents::Get(key, 120);
        handler->PSendSysMessage("events=%u recording=%s", uint32(lines.size()), Arpg::TestEvents::Enabled() ? "on" : "off");
        for (std::string const& l : lines)
            handler->PSendSysMessage("%s", l.c_str());
        return true;
    }

    // .arpg test pack <char> <entry> <n> [kill]   spawns n creatures around the character (max 40); "kill" kills them
    // credited to the character, so the real loot code runs for that character. "kill loot other": the creature dies by
    // itself with the character as loot owner, as when a Warlock's demon or a party member lands the killing blow.
    static bool HandleTestPack(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        // .arpg test pack <char> clear   despawns the plain creatures this character summoned within 100 yd (earlier packs;
        // 2026-12-18: 87's strike took a poisoned 42 hp leftover of an earlier pack as "the nearest hostile" and killed it).
        // Only ones the character can attack (what strike / nearest-hostile tools pick): the Bodyguard / Mender, the loot
        // companion and farm summons are plain summons too, and stay.
        if (t.size() == 2 && t[1] == "clear" && IsNameLike(t[0]))
        {
            Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
            if (!p || !p->IsInWorld())
                return Fail(handler, "character not online");
            std::list<Creature*> found;
            Trinity::AllWorldObjectsInRange check(p, 100.0f);
            Trinity::CreatureListSearcher<Trinity::AllWorldObjectsInRange> searcher(p, found, check);
            Cell::VisitAllObjects(p, searcher, 100.0f);
            int removed = 0;
            for (Creature* c : found)
                if (c->IsSummon() && !c->IsPet() && !c->IsGuardian() && !c->IsVehicle() && !c->HasUnitTypeMask(UNIT_MASK_MINION) &&
                    c->ToTempSummon()->GetSummonerGUID() == p->GetGUID() && c->IsAlive() && p->IsValidAttackTarget(c))
                {
                    c->DespawnOrUnsummon();
                    ++removed;
                }
            handler->PSendSysMessage("ok pack clear removed=%d", removed);
            return true;
        }
        bool const withLoot = t.size() >= 5 && t[3] == "kill" && t[4] == "loot";
        bool const otherKiller = t.size() == 6 && withLoot && t[5] == "other";
        if (t.size() < 3 || t.size() > 6 || !IsNameLike(t[0]) || (t.size() == 4 && t[3] != "kill" && t[3] != "aggro") ||
            (t.size() >= 5 && !withLoot) || (t.size() == 6 && !otherKiller))
            return Fail(handler, "usage: .arpg test pack <char> <entry> <n> [kill [loot [other]]|aggro]");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        uint32 entry = uint32(std::strtoul(t[1].c_str(), nullptr, 10));
        int n = std::atoi(t[2].c_str());
        if (!sObjectMgr->GetCreatureTemplate(entry))
            return Fail(handler, "unknown creature entry " + t[1]);
        if (n < 1 || n > 40)
            return Fail(handler, "n must be 1-40");
        bool kill = t.size() >= 4 && t[3] == "kill";
        bool aggro = t.size() == 4 && t[3] == "aggro";   // the pack fights the character (neutral mobs too)

        int spawned = 0, killed = 0;
        for (int i = 0; i < n; ++i)
        {
            float angle = float(i) * (2.0f * float(M_PI) / float(n));
            Position pos = p->GetNearPosition(6.0f + float(i % 3) * 2.0f, angle);
            Creature* c = p->SummonCreature(entry, pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ(), pos.GetOrientation(),
                TEMPSUMMON_TIMED_OR_DEAD_DESPAWN, Milliseconds(300000));
            if (!c)
                continue;
            ++spawned;
            if (aggro && c->IsAIEnabled)
                c->AI()->AttackStart(p);
            if (kill)
            {
                c->SetLootRecipient(p);
                if (withLoot)   // "kill loot": counts as the player's damage, so the core fills the corpse's loot
                    c->LowerPlayerDamageReq(c->GetMaxHealth());
                if (otherKiller)
                    c->Kill(c);   // not the player's killing blow: no OnCreatureKill for them
                else
                    p->Kill(c);
                ++killed;
            }
        }
        Arpg::TestEvents::Record(p->GetGUID().GetCounter(), "pack entry=" + std::to_string(entry) + " spawned=" +
            std::to_string(spawned) + " killed=" + std::to_string(killed));
        handler->PSendSysMessage("ok %s pack entry=%u spawned=%d killed=%d", p->GetName().c_str(), entry, spawned, killed);
        return true;
    }

    // .arpg scale probe <char> nearest|<spawnId>
    // .arpg scale combat <char> <spawnId> on|off   (m1 3.4) the bot lock without bots: "on" makes that creature fight a
    // summoned stand-in (a Young Wolf on a player faction, defensive, with a million health) that is not a real player, as when a bot pulls it;
    // "off" removes the stand-in so the creature leaves combat. A creature in such a fight must keep its level.
    static bool HandleScaleCombat(ChatHandler* handler, char const* args)
    {
        static std::map<uint32, ObjectGuid> standIns;   // spawnId -> stand-in
        std::vector<std::string> t = Tokens(args);
        static std::map<uint32, uint32> savedHealth;    // spawnId -> max health before "bot"
        if (t.size() != 3 || !IsNameLike(t[0]) || (t[2] != "on" && t[2] != "off" && t[2] != "status" && t[2] != "bot"))
            return Fail(handler, "usage: .arpg scale combat <char> <spawnId> on|bot|off|status");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        uint32 spawnId = uint32(std::strtoul(t[1].c_str(), nullptr, 10));
        float radius = sArpgConfig.Get().scaleRadius;
        Creature* c = nullptr;
        std::list<Unit*> units;
        Trinity::AnyUnitInObjectRangeCheck check(p, radius);
        Trinity::UnitListSearcher<Trinity::AnyUnitInObjectRangeCheck> searcher(p, units, check);
        Cell::VisitAllObjects(p, searcher, radius);
        for (Unit* u : units)
            if (Creature* cr = u->ToCreature())
                if (cr->GetDBTableGUIDLow() == spawnId)
                    c = cr;
        if (!c || !c->IsAlive())
            return Fail(handler, "spawn " + t[1] + " not found alive near " + p->GetName());

        if (t[2] == "status")
        {
            Unit* v = c->GetVictim();
            Creature* d = nullptr;
            auto it = standIns.find(spawnId);
            if (it != standIns.end())
                d = ObjectAccessor::GetCreature(*p, it->second);
            Player* tb = TestBotOf(p);
            if (tb && c->GetThreatManager().IsThreatenedBy(tb))   // "bot" mode: the grouped random bot is on its threat list
            {
                handler->PSendSysMessage("ok combat status spawn=%u incombat=%u victim_player=%s real=%d level=%u alive=%u hp=%u", spawnId,
                    c->IsInCombat() ? 1u : 0u, tb->GetName().c_str(), Arpg::Scaling::IsRealPlayer(tb) ? 1 : 0, c->GetLevel(),
                    c->IsAlive() ? 1u : 0u, c->GetHealth());
                return true;
            }
            if (v && v->ToPlayer())
            {
                handler->PSendSysMessage("ok combat status spawn=%u incombat=%u victim_player=%s real=%d level=%u alive=%u hp=%u", spawnId,
                    c->IsInCombat() ? 1u : 0u, v->GetName().c_str(), Arpg::Scaling::IsRealPlayer(v->ToPlayer()) ? 1 : 0, c->GetLevel(),
                    c->IsAlive() ? 1u : 0u, c->GetHealth());
                return true;
            }
            handler->PSendSysMessage("ok combat status spawn=%u incombat=%u victim=%u evading=%u standin=%u alive=%u hp=%u faction=%u "
                "hostile=%u valid=%u standin_combat=%u", spawnId, c->IsInCombat() ? 1u : 0u,
                v && v->ToCreature() ? v->ToCreature()->GetEntry() : 0u, c->IsInEvadeMode() ? 1u : 0u, d ? 1u : 0u,
                d && d->IsAlive() ? 1u : 0u, d ? d->GetHealth() : 0u, d ? d->GetFaction() : 0u, d && c->IsHostileTo(d) ? 1u : 0u,
                d && c->IsValidAttackTarget(d) ? 1u : 0u, d && d->IsInCombat() ? 1u : 0u);
            return true;
        }
        if (t[2] == "off")
        {
            auto it = standIns.find(spawnId);
            if (it != standIns.end())
            {
                if (Creature* d = ObjectAccessor::GetCreature(*p, it->second))
                    d->DespawnOrUnsummon();
                standIns.erase(it);
            }
            c->RestoreFaction();
            c->CombatStop(true);
            if (auto h = savedHealth.find(spawnId); h != savedHealth.end())
            {
                c->SetMaxHealth(h->second);
                c->SetFullHealth();
                savedHealth.erase(h);
            }
            if (Player* b = TestBotOf(p))
            {
                b->CombatStop(true);
                b->UpdateMaxHealth();
                b->SetFullHealth();
                // Away from the mob: left next to it, the bot attacks it again and kills it at its normal health.
                b->TeleportTo(b->m_homebindMapId, b->m_homebindX, b->m_homebindY, b->m_homebindZ, 0.0f);
            }
            handler->PSendSysMessage("ok combat off spawn=%u", spawnId);
            return true;
        }

        if (t[2] == "bot")   // m7 2.1: the character's grouped random bot fights it (both made unkillable for the test)
        {
            Player* b = TestBotOf(p);
            if (!b || !b->IsInWorld() || b->GetMapId() != c->GetMapId())
                return Fail(handler, "no grouped bot on this map (.arpg test bot <char> join, then bring)");
            if (!b->IsAlive())
                b->ResurrectPlayer(1.0f);   // bots are reused across runs; a dead one cannot be attacked
            Position pos = c->GetNearPosition(2.0f, 0.0f);
            b->NearTeleportTo(pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ(), c->GetOrientation());
            b->SetMaxHealth(1000000);
            b->SetFullHealth();
            savedHealth.emplace(spawnId, c->GetMaxHealth());   // keep the first value: a run aborted before "off" must not save the raised health
            c->SetMaxHealth(200000000);   // a level-90 bot must not kill it during the test
            c->SetFullHealth();
            c->SetFaction(14);
            c->GetThreatManager().AddThreat(b, 1000.0f, nullptr, true, true);
            if (c->AI())
                c->AI()->AttackStart(b);
            handler->PSendSysMessage("ok combat bot spawn=%u bot=%s incombat=%u (valid=%u bot_alive=%u phase=%u/%u dist=%.1f flight=%u gm=%u)",
                spawnId, b->GetName().c_str(), c->IsInCombat() ? 1u : 0u, c->IsValidAttackTarget(b) ? 1u : 0u, b->IsAlive() ? 1u : 0u,
                b->GetPhaseMask(), c->GetPhaseMask(), c->GetDistance(b), b->IsInFlight() ? 1u : 0u, b->IsGameMaster() ? 1u : 0u);
            return true;
        }

        uint32 const youngWolf = 299;   // a plain beast: a valid target (a critter is not, the fight dropped at once)
        // Summoned by the map, not by the creature: a creature's own summon counts as its side.
        Creature* d = c->GetMap()->SummonCreature(youngWolf, c->GetNearPosition(3.0f, 0.0f), nullptr, Milliseconds(120000));
        if (!d)
            return Fail(handler, "stand-in not summoned");
        d->SetFaction(1);                      // a player faction (Human): world monsters treat it as an enemy, like a bot
        d->SetReactState(REACT_DEFENSIVE);     // hits back only at what hits it
        d->SetMaxHealth(1000000);
        d->SetFullHealth();
        standIns[spawnId] = d->GetGUID();
        // Hostile for the test, so random bots passing by attack it: they must not kill it (a respawn comes back unlocked).
        savedHealth.emplace(spawnId, c->GetMaxHealth());   // first value only, as in "bot"; "off" restores it
        c->SetMaxHealth(200000000);
        c->SetFullHealth();
        // Neutral world mobs (faction 7) don't fight NPCs of any side; for the test the creature turns Monster (14, hostile to
        // players and so to the stand-in) until "off".
        c->SetFaction(14);
        // Threat first: AttackStart alone leaves the threat list empty until a hit lands, and UpdateVictim then evades at once.
        c->GetThreatManager().AddThreat(d, 1000.0f, nullptr, true, true);
        if (c->AI())
            c->AI()->AttackStart(d);
        handler->PSendSysMessage("ok combat on spawn=%u incombat=%u", spawnId, c->IsInCombat() ? 1u : 0u);
        return true;
    }

    static bool HandleScaleProbe(ChatHandler* handler, char const* args)
    {
        std::vector<std::string> t = Tokens(args);
        if (t.size() != 2 || !IsNameLike(t[0]))
            return Fail(handler, "usage: .arpg scale probe <char> nearest|scaled|tiered|<spawnId>");
        Player* p = ObjectAccessor::FindPlayerByName(NormalizeName(t[0]));
        if (!p || !p->IsInWorld())
            return Fail(handler, "character not online");
        float radius = sArpgConfig.Get().scaleRadius;

        Creature* c = nullptr;
        if (t[1] == "nearest")
            c = Arpg::Scaling::FindNearestCandidate(p, radius);
        else if (t[1] == "scaled" || t[1] == "tiered")
            c = Arpg::Scaling::FindNearestScaled(p, radius, t[1] == "tiered");
        else
        {
            uint32 spawnId = uint32(std::strtoul(t[1].c_str(), nullptr, 10));
            std::list<Unit*> units;
            Trinity::AnyUnitInObjectRangeCheck check(p, radius);
            Trinity::UnitListSearcher<Trinity::AnyUnitInObjectRangeCheck> searcher(p, units, check);
            Cell::VisitAllObjects(p, searcher, radius);
            for (Unit* u : units)
                if (Creature* cr = u->ToCreature())
                    if (cr->GetDBTableGUIDLow() == spawnId)
                        c = cr;
        }
        if (!c)
        {
            // Nothing scalable nearby is a valid answer ("nothing is scaled here"), not an error.
            handler->PSendSysMessage("no candidate creature within %d yd of %s scaled=none", int(radius), p->GetName().c_str());
            return true;
        }
        handler->PSendSysMessage("%s", Arpg::Scaling::Describe(c).c_str());
        return true;
    }
};

void AddSC_arpg_commandscript()
{
    new arpg_commandscript();
}
