#include "ArpgConfig.h"

#include "Log.h"
#include "World.h"

#include <algorithm>
#include <cstdlib>
#include <set>
#include <sstream>

namespace
{
    // Keys .arpg config set accepts (the ones Apply reads).
    std::set<std::string> const KnownKeys =
    {
        "Arpg.Scale.Enabled", "Arpg.Respawn.MinSeconds", "Arpg.Respawn.NamedQuestSeconds", "Arpg.Scale.LevelOffset", "Arpg.Scale.LevelBelowMin", "Arpg.Scale.LevelBelowMax", "Arpg.Scale.Radius", "Arpg.Scale.HealthMod",
        "Arpg.Scale.DamageMod", "Arpg.Scale.SpellDamagePct", "Arpg.Scale.SpellFormulaPct", "Arpg.Scale.SpellExtraLevelPct", "Arpg.Scale.TickMs", "Arpg.Test.RecordEvents", "Arpg.Test.SwingLog", "Arpg.Combat.AbilityStartsAttack", "Arpg.Combat.SpellStartsAttack", "Arpg.Loot.EpicIlvlCurve",
        "Arpg.Loot.Enabled", "Arpg.Loot.AffixBotItems", "Arpg.Loot.SmartLootPct", "Arpg.Display.Enabled",
        "Arpg.Display.EnchantBase", "Arpg.Display.EnchantStride", "Arpg.Display.EffectBase", "Arpg.Display.SuffixBase", "Arpg.Display.UniqueBase", "Arpg.Test.ForceProcs", "Arpg.Test.ForceAffixCount", "Arpg.Scale.ZoneCapAbove", "Arpg.Scale.XpByLevel", "Arpg.Scale.FullXpOldZones", "Arpg.Escort.MatchSpeed", "Arpg.Escort.MaxSpeed", "Arpg.Escort.WaitRange", "Arpg.Escort.Exclude", "Arpg.Scale.UncappedZones",
        "Arpg.Loot.ZoneCeilingMargin", "Arpg.Loot.SubstituteGap", "Arpg.Loot.StrongPurples", "Arpg.Loot.WeakPct", "Arpg.Loot.SellCopperPerAffixLevel", "Arpg.Loot.GodRollPityEvery",
        "Arpg.Craft.MaxSkill", "Arpg.Craft.UniqueChance", "Arpg.Craft.UniquePityStep", "Arpg.Potion.DropMult",
        "Arpg.Companion.Vendor", "Arpg.Companion.Repair", "Arpg.Companion.Bank", "Arpg.Companion.Mail",
        "Arpg.Companion.Reforge", "Arpg.Companion.Transmog", "Arpg.Companion.VoidStorage", "Arpg.Companion.InCombat",
        "Arpg.LootPet.Enabled", "Arpg.LootPet.WaitForCombatEnd", "Arpg.LootPet.ReachTimeoutMs", "Arpg.LootPet.FollowSpeedPct", "Arpg.LootPet.HideFlying",
        "Arpg.AnyWeapon.Enabled", "Arpg.AnyWeapon.Bots", "Arpg.AnyWeapon.DualWield", "Arpg.AnyWeapon.Skills", "Arpg.AnyWeapon.MainHandSpells", "Arpg.Shield.Enabled", "Arpg.Shield.Bots", "Arpg.Shield.Tanks", "Arpg.Shield.CritImmune", "Arpg.Shield.BlockChance", "Arpg.Shield.MagicReductionPct", "Arpg.StartQuests.Enabled", "Arpg.Quest.SkipBreadcrumbs", "Arpg.Quest.BreadcrumbRewards",
        "Arpg.MountShop.Enabled", "Arpg.MountShop.Price", "Arpg.GlyphShop.Enabled", "Arpg.GlyphShop.VendorBase", "Arpg.Mount.IndoorGround", "Arpg.Mount.InCombat", "Arpg.Mount.InCombatDungeon", "Arpg.Blank.Enabled", "Arpg.Blank.DropChance", "Arpg.Blank.Crafted", "Arpg.Blank.EssenceCost.Green", "Arpg.Blank.EssenceCost.Blue", "Arpg.Blank.EssenceCost.Epic", "Arpg.Bots.AffixScoring", "Arpg.Bots.PartyGear", "Arpg.Bots.PartyAffixTierOffset", "Arpg.AH.AffixShare", "Arpg.AH.TierOffset", "Arpg.AH.AffixMarkup",
        "Arpg.Catalyst.ChampionChance", "Arpg.Catalyst.SuperuniqueChance", "Arpg.Catalyst.AutoUse", "Arpg.Catalyst.EssenceCostLesser",
        "Arpg.Catalyst.EssenceCostGreater", "Arpg.Catalyst.EssenceCostGrand", "Arpg.Catalyst.BreakGreater", "Arpg.Catalyst.BreakGrand", "Arpg.Salvage.EssencePerAffix",
        "Arpg.Salvage.UniqueBonus", "Arpg.Salvage.AscendedBonus", "Arpg.Salvage.MaxQuality", "Arpg.Salvage.IncludeUniques",
        "Arpg.Dungeon.Enabled", "Arpg.Dungeon.SoloNonTankDamage", "Arpg.Dungeon.SoloTankDamageDealt",
        "Arpg.Dungeon.SoloHealerDamageDealt", "Arpg.Dungeon.RaidTierStep",
        "Arpg.Paragon.Enabled", "Arpg.Paragon.XpBase", "Arpg.Paragon.XpGrowth", "Arpg.Paragon.QuestXpPct",
        "Arpg.Paragon.WorldTierPct", "Arpg.Paragon.WorldTierCapPct", "Arpg.Paragon.WorldTierMode", "Arpg.Superunique.DropTable", "Arpg.Superunique.UniqueTable", "Arpg.Superunique.EssencesAtLevel1", "Arpg.Superunique.EssencesAtLevel90", "Arpg.Superunique.CatalystTable", "Arpg.Party.PersonalLoot", "Arpg.Party.PersonalLootRange", "Arpg.Paragon.StatPctPerPoint", "Arpg.Paragon.RatingPerPoint", "Arpg.Paragon.ArmorPctPerPoint",
        "Arpg.Paragon.MoveSpeedPerPoint", "Arpg.Paragon.MoveSpeedCap", "Arpg.Paragon.FindPerPoint", "Arpg.Paragon.MagicFindCap",
        "Arpg.Superunique.Enabled", "Arpg.Superunique.PerZone", "Arpg.Superunique.RespawnDelay", 
        "Arpg.Champion.DropTable", "Arpg.Superunique.Scale", "Arpg.Champion.EntryOffset", "Arpg.Superunique.EntryOffset",
        "Arpg.Superunique.PatrolRadius", "Arpg.Superunique.WaterDistance", "Arpg.Superunique.AlertRange", "Arpg.Companion.FreeRespec", "Arpg.Superunique.Announce",
        "Arpg.Champion.Enabled", "Arpg.Champion.Chance", "Arpg.Champion.Scale", "Arpg.Champion.XpMult", "Arpg.Superunique.XpMult", "Arpg.Champion.VisualAura", "Arpg.Superunique.VisualAura", "Arpg.Loot.BeamAura", "Arpg.Loot.BeamMinQuality", 
        "Arpg.Champion.ChillSpell", "Arpg.Champion.SparkChance", "Arpg.Champion.NukeSpell", "Arpg.Champion.NukeEveryMs",
        "Arpg.Champion.ExplosionRadius", "Arpg.Champion.ExplosionDelayMs",
        "Arpg.Difficulty.Enabled", "Arpg.Difficulty.MaxLevel", "Arpg.Difficulty.MaxAbove", "Arpg.Difficulty.XpPremiumPct",
        "Arpg.Difficulty.TierMax", "Arpg.Difficulty.TierParagonStep", "Arpg.Difficulty.TierHealthPct", "Arpg.Difficulty.TierDamagePct",
        "Arpg.Difficulty.TierXpPct", "Arpg.Difficulty.TierMagicFindPct", "Arpg.Difficulty.ChampionModes", "Arpg.Difficulty.RewardMagicFindPct", "Arpg.Difficulty.RewardGoldFindPct", "Arpg.Difficulty.RewardBonusItemPct", "Arpg.Difficulty.RewardQualityShift", "Arpg.Difficulty.RewardUniquePct", "Arpg.Difficulty.ChampionModeRewards", "Arpg.Difficulty.DungeonMaxLevel", "Arpg.Difficulty.DungeonBossItemPct", "Arpg.Difficulty.DungeonUniquePoints", "Arpg.Difficulty.SuperuniqueHealthMaxPct", "Arpg.Difficulty.SuperuniqueHealthStepPct", "Arpg.Difficulty.SuperuniqueXpPct", "Arpg.Difficulty.SuperuniqueItemPct", "Arpg.Difficulty.SuperuniqueQualityShift", "Arpg.Difficulty.SuperuniqueUniquePct", "Arpg.Difficulty.SuperuniqueEssencePct",
    };
    char const* const DefaultSpellFormulaPct = "1:100,83:100,85:170,88:300,90:330";
    char const* const DefaultSpellDamagePct = "1:100,40:100,50:70,60:60,63:60,70:35,80:42,85:100";
    char const* const DefaultEpicIlvlCurve = "1:6,59:64,60:66,70:115,80:213,85:359,90:463";
}

namespace Arpg
{
    Config& Config::Instance()
    {
        static Config instance;
        return instance;
    }

    void Config::Apply(Core::ConfigFile const& file)
    {
        Settings s;
        s.scale.enabled = file.GetBool("Arpg.Scale.Enabled", true);
        s.scale.levelOffset = file.GetInt("Arpg.Scale.LevelOffset", 0);
        s.scale.levelBelowMin = std::clamp(file.GetInt("Arpg.Scale.LevelBelowMin", -2), -10, 20);
        s.scale.levelBelowMax = std::max(s.scale.levelBelowMin, file.GetInt("Arpg.Scale.LevelBelowMax", 1));
        s.respawnMinSeconds = uint32_t(std::clamp(file.GetInt("Arpg.Respawn.MinSeconds", 180), 0, 86400));
        s.respawnNamedQuestSeconds = uint32_t(std::clamp(file.GetInt("Arpg.Respawn.NamedQuestSeconds", 30), 0, 86400));
        s.scale.healthMod = file.GetFloat("Arpg.Scale.HealthMod", 1.1f);
        s.scale.damageMod = file.GetFloat("Arpg.Scale.DamageMod", 1.1f);
        if (!s.scaleSpellFormulaPct.Parse(file.GetString("Arpg.Scale.SpellFormulaPct", DefaultSpellFormulaPct)))
        {
            TC_LOG_ERROR("server.loading", "mod_arpg: Arpg.Scale.SpellFormulaPct is malformed; using the default");
            s.scaleSpellFormulaPct.Parse(DefaultSpellFormulaPct);
        }
        if (!s.scaleSpellDamagePct.Parse(file.GetString("Arpg.Scale.SpellDamagePct", DefaultSpellDamagePct)))
        {
            TC_LOG_ERROR("server.loading", "mod_arpg: Arpg.Scale.SpellDamagePct is malformed; using the default");
            s.scaleSpellDamagePct.Parse(DefaultSpellDamagePct);
        }
        s.scaleSpellExtraLevelPct = std::clamp(file.GetInt("Arpg.Scale.SpellExtraLevelPct", 50), 0, 100);
        s.scale.maxLevel = int(sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL));
        s.scaleRadius = file.GetFloat("Arpg.Scale.Radius", 100.0f);
        s.scaleTickMs = uint32_t(std::max(200, file.GetInt("Arpg.Scale.TickMs", 1000)));
        s.recordEvents = file.GetBool("Arpg.Test.RecordEvents", false);
        s.swingLog = file.GetBool("Arpg.Test.SwingLog", false);
        s.abilityStartsAttack = file.GetBool("Arpg.Combat.AbilityStartsAttack", true);
        s.spellStartsAttack = file.GetBool("Arpg.Combat.SpellStartsAttack", true);
        s.forceProcs = file.GetBool("Arpg.Test.ForceProcs", false);
        s.forceAffixCount = std::clamp(file.GetInt("Arpg.Test.ForceAffixCount", 0), 0, 5);
        s.scaleXpByLevel = file.GetInt("Arpg.Scale.XpByLevel", 1) != 0;
        s.scaleFullXpOldZones = file.GetInt("Arpg.Scale.FullXpOldZones", 1) != 0;
        s.escortMatchSpeed = file.GetInt("Arpg.Escort.MatchSpeed", 1) != 0;
        s.escortRules.maxSpeed = std::clamp(file.GetFloat("Arpg.Escort.MaxSpeed", 10.0f), 7.0f, 20.0f);
        s.escortRules.waitRange = std::clamp(file.GetFloat("Arpg.Escort.WaitRange", 25.0f), 10.0f, 35.0f);
        s.escortExclude.clear();
        {
            std::istringstream list(file.GetString("Arpg.Escort.Exclude", ""));
            for (std::string part; std::getline(list, part, ',');)
                if (unsigned long entry = std::strtoul(part.c_str(), nullptr, 10))
                    s.escortExclude.insert(uint32_t(entry));
        }
        s.scaleZoneCapAbove = std::max(0, file.GetInt("Arpg.Scale.ZoneCapAbove", 15));
        s.lootZoneCeilingMargin = std::max(0, file.GetInt("Arpg.Loot.ZoneCeilingMargin", 15));
        s.lootWeakPct = std::min(100, std::max(0, file.GetInt("Arpg.Loot.WeakPct", 70)));
        s.lootStrongPurples = file.GetInt("Arpg.Loot.StrongPurples", 1) != 0;
        s.lootSubstituteGap = std::max(0, file.GetInt("Arpg.Loot.SubstituteGap", 5));
        s.sellCopperPerAffixLevel = uint32_t(std::max(0, file.GetInt("Arpg.Loot.SellCopperPerAffixLevel", 200)));
        s.godRollPityEvery = std::max(1, file.GetInt("Arpg.Loot.GodRollPityEvery", 3));
        s.craftMaxSkill = std::max(1, file.GetInt("Arpg.Craft.MaxSkill", 600));
        s.ahAffixSharePct = std::max(0.0f, std::min(100.0f, file.GetFloat("Arpg.AH.AffixShare", 30.0f)));
        s.ahTierOffset = std::max(-4, std::min(2, file.GetInt("Arpg.AH.TierOffset", -1)));
        s.ahAffixMarkup = std::max(1.0f, file.GetFloat("Arpg.AH.AffixMarkup", 4.0f));
        s.botPartyGear = file.GetBool("Arpg.Bots.PartyGear", true);
        s.botPartyTierOffset = std::max(-4, std::min(2, file.GetInt("Arpg.Bots.PartyAffixTierOffset", -1)));
        s.botAffixScoring = file.GetBool("Arpg.Bots.AffixScoring", true);
        s.mountShopEnabled = file.GetBool("Arpg.MountShop.Enabled", true);
        s.mountShopPriceGold = uint32_t(std::max(0, file.GetInt("Arpg.MountShop.Price", 5000)));
        s.glyphShopEnabled = file.GetBool("Arpg.GlyphShop.Enabled", true);
        s.mountIndoorGround = file.GetBool("Arpg.Mount.IndoorGround", true);
        s.mountInCombat = file.GetBool("Arpg.Mount.InCombat", true);
        s.mountInCombatDungeon = file.GetBool("Arpg.Mount.InCombatDungeon", true);
        s.glyphShopVendorBase = uint32_t(std::max(0, file.GetInt("Arpg.GlyphShop.VendorBase", 1000500)));
        s.blankEnabled = file.GetBool("Arpg.Blank.Enabled", true);
        s.blankDropChance = uint32_t(std::max(0, std::min(100, file.GetInt("Arpg.Blank.DropChance", 10))));
        s.blankCrafted = file.GetBool("Arpg.Blank.Crafted", true);
        s.blankEssenceGreen = uint32_t(std::max(0, file.GetInt("Arpg.Blank.EssenceCost.Green", 15)));
        s.blankEssenceBlue = uint32_t(std::max(0, file.GetInt("Arpg.Blank.EssenceCost.Blue", 45)));
        s.blankEssenceEpic = uint32_t(std::max(0, file.GetInt("Arpg.Blank.EssenceCost.Epic", 135)));
        s.salvageEssencePerAffix = std::max(0, file.GetInt("Arpg.Salvage.EssencePerAffix", 1));
        s.salvageUniqueBonus = std::max(0, file.GetInt("Arpg.Salvage.UniqueBonus", 5));
        s.salvageAscendedBonus = std::max(0, file.GetInt("Arpg.Salvage.AscendedBonus", 3));
        s.salvageMaxQuality = std::max(0, std::min(5, file.GetInt("Arpg.Salvage.MaxQuality", 3)));
        s.salvageIncludeUniques = file.GetBool("Arpg.Salvage.IncludeUniques", false);
        s.catalystCostLesser = std::max(1, file.GetInt("Arpg.Catalyst.EssenceCostLesser", 30));
        s.catalystCostGreater = std::max(1, file.GetInt("Arpg.Catalyst.EssenceCostGreater", 90));
        s.catalystCostGrand = std::max(1, file.GetInt("Arpg.Catalyst.EssenceCostGrand", 270));
        s.catalystBreakGreater = std::clamp(file.GetInt("Arpg.Catalyst.BreakGreater", 3), 0, 100);
        s.catalystBreakGrand = std::clamp(file.GetInt("Arpg.Catalyst.BreakGrand", 3), 0, 100);
        s.catalystChampionChancePct = std::max(0.0f, file.GetFloat("Arpg.Catalyst.ChampionChance", 25.0f));
        s.catalystSuperuniqueChancePct = std::max(0.0f, file.GetFloat("Arpg.Catalyst.SuperuniqueChance", 100.0f));
        s.catalystAutoUse = file.GetBool("Arpg.Catalyst.AutoUse", false);
        s.potionDropMult = std::max(0.0f, file.GetFloat("Arpg.Potion.DropMult", 1.0f));
        {
            // NPC flags (UnitDefines.h): gossip 0x1, vendor 0x80, repair 0x1000, banker 0x20000, mailbox 0x4000000,
            // reforger 0x8000000, transmogrifier 0x10000000, vault keeper 0x20000000.
            uint32_t f = 0x1;
            if (file.GetBool("Arpg.Companion.Vendor", true))      f |= 0x80;
            if (file.GetBool("Arpg.Companion.Repair", true))      f |= 0x1000 | 0x80;
            if (file.GetBool("Arpg.Companion.Bank", true))        f |= 0x20000;
            if (file.GetBool("Arpg.Companion.Mail", true))        f |= 0x4000000;
            if (file.GetBool("Arpg.Companion.Reforge", true))     f |= 0x8000000;
            if (file.GetBool("Arpg.Companion.Transmog", true))    f |= 0x10000000;
            if (file.GetBool("Arpg.Companion.VoidStorage", true)) f |= 0x20000000;
            // trainer + PROFESSION trainer (0x40): without it the client drops a tradeskill trainer list silently (owner
            // 2026-11-30: "Alchemy Trainer - nothing happens"; the server sent all 143 spells).
            if (file.GetBool("Arpg.Companion.ProfessionTrainer", true)) f |= 0x10 | 0x40;
            s.companionNpcFlags = f;
        }
        s.companionInCombat = file.GetBool("Arpg.Companion.InCombat", false);
        s.anyWeaponEnabled = file.GetBool("Arpg.AnyWeapon.Enabled", true);
        s.anyWeaponBots = file.GetBool("Arpg.AnyWeapon.Bots", false);
        s.anyWeaponDualWield = file.GetBool("Arpg.AnyWeapon.DualWield", false);
        s.anyWeaponSkills = file.GetBool("Arpg.AnyWeapon.Skills", true);
        s.shieldEnabled = file.GetBool("Arpg.Shield.Enabled", true);
        s.shieldBots = file.GetBool("Arpg.Shield.Bots", false);
        s.shieldTanks = file.GetBool("Arpg.Shield.Tanks", true);
        s.shieldCritImmune = file.GetBool("Arpg.Shield.CritImmune", true);
        s.shieldBlockChance = std::clamp(file.GetFloat("Arpg.Shield.BlockChance", 25.0f), 0.0f, 100.0f);
        s.shieldMagicReductionPct = std::clamp(file.GetFloat("Arpg.Shield.MagicReductionPct", 10.0f), 0.0f, 100.0f);
        s.startQuestsEnabled = file.GetBool("Arpg.StartQuests.Enabled", true);
        s.skipBreadcrumbs = file.GetBool("Arpg.Quest.SkipBreadcrumbs", true);
        s.breadcrumbRewards = file.GetBool("Arpg.Quest.BreadcrumbRewards", true);
        s.anyWeaponMainHandSpells.clear();
        {
            std::string list = file.GetString("Arpg.AnyWeapon.MainHandSpells", "1329 60103 100130"), cur;
            for (char ch : list + " ")
            {
                if (ch >= '0' && ch <= '9')
                    cur += ch;
                else if (!cur.empty())
                {
                    s.anyWeaponMainHandSpells.push_back(uint32_t(std::stoul(cur)));
                    cur.clear();
                }
            }
        }
        s.lootPetEnabled = file.GetBool("Arpg.LootPet.Enabled", true);
        s.lootPetWaitForCombatEnd = file.GetBool("Arpg.LootPet.WaitForCombatEnd", false);   // owner 2026-11-30: loot in combat too
        s.lootPetReachTimeoutMs = uint32_t(std::max(500, file.GetInt("Arpg.LootPet.ReachTimeoutMs", 3000)));
        s.lootPetFollowSpeedPct = std::clamp(file.GetInt("Arpg.LootPet.FollowSpeedPct", 115), 50, 300);
        s.lootPetScanRadius = std::max(0.0f, file.GetFloat("Arpg.LootPet.ScanRadius", 40.0f));   // owner 2026-12-01: pet/party kills
        s.dungeonEnabled = file.GetBool("Arpg.Dungeon.Enabled", true);
        s.dungeonSoloNonTankDamage = std::max(0.0f, file.GetFloat("Arpg.Dungeon.SoloNonTankDamage", 0.75f));
        s.dungeonSoloTankDamageDealt = std::max(0.0f, file.GetFloat("Arpg.Dungeon.SoloTankDamageDealt", 1.25f));
        s.dungeonSoloHealerDamageDealt = std::max(0.0f, file.GetFloat("Arpg.Dungeon.SoloHealerDamageDealt", 1.6f));
        s.dungeonRaidTierStep = std::max(0.0f, file.GetFloat("Arpg.Dungeon.RaidTierStep", 0.15f));
        s.paragonEnabled = file.GetBool("Arpg.Paragon.Enabled", true);
        s.paragonXpBase = std::max(1.0, double(file.GetFloat("Arpg.Paragon.XpBase", 600000.0f)));
        s.paragonXpGrowth = std::max(1.0, double(file.GetFloat("Arpg.Paragon.XpGrowth", 1.04f)));
        s.paragonQuestXpPct = std::max(0.0f, file.GetFloat("Arpg.Paragon.QuestXpPct", 100.0f));
        s.paragonWorldTierPct = std::max(0.0f, file.GetFloat("Arpg.Paragon.WorldTierPct", 2.0f));
        s.paragonWorldTierCapPct = std::max(0.0f, file.GetFloat("Arpg.Paragon.WorldTierCapPct", 100.0f));
        s.paragonWorldTierMode = Arpg::Core::WorldTierModeFromName(file.GetString("Arpg.Paragon.WorldTierMode", "highest"));
        s.personalLoot = file.GetBool("Arpg.Party.PersonalLoot", true);
        s.personalLootRange = std::max(0.0f, file.GetFloat("Arpg.Party.PersonalLootRange", 100.0f));
        s.paragonStatPctPerPoint = std::max(0.0f, file.GetFloat("Arpg.Paragon.StatPctPerPoint", 0.5f));
        s.paragonRatingPerPoint = std::max(0, file.GetInt("Arpg.Paragon.RatingPerPoint", 240));
        s.paragonArmorPctPerPoint = std::max(0.0f, file.GetFloat("Arpg.Paragon.ArmorPctPerPoint", 0.4f));
        s.paragonMoveSpeedPerPoint = std::max(0, file.GetInt("Arpg.Paragon.MoveSpeedPerPoint", 100));
        s.paragonMoveSpeedCap = std::max(0, file.GetInt("Arpg.Paragon.MoveSpeedCap", 1000));
        s.paragonFindPerPoint = std::max(0, file.GetInt("Arpg.Paragon.FindPerPoint", 500));
        s.paragonMagicFindCap = std::max(0, file.GetInt("Arpg.Paragon.MagicFindCap", 10000));
        s.superuniqueEnabled = file.GetBool("Arpg.Superunique.Enabled", true);
        s.superuniquePerZone = std::max(0, file.GetInt("Arpg.Superunique.PerZone", 3));
        s.superuniqueRespawnDelaySec = uint32_t(std::max(0, file.GetInt("Arpg.Superunique.RespawnDelay", 300)));
        s.superuniqueDropCount = uint32_t(std::clamp(file.GetInt("Arpg.Superunique.DropCount", 3), 1, 10));
        {
            std::vector<Arpg::Core::DropPoint> t = Arpg::Core::ParseDropTable(file.GetString("Arpg.Superunique.DropTable", "1:90/9/0/1, 50:82/15/0/3, 90:75/20/0/5"));
            if (!t.empty())
                s.superuniqueDrops = t;
            t = Arpg::Core::ParseDropTable(file.GetString("Arpg.Superunique.UniqueTable", "1:0/0/1, 50:0/0/5, 90:0/0/10"));
            if (!t.empty())
                s.superuniqueUniques = t;
            t = Arpg::Core::ParseDropTable(file.GetString("Arpg.Superunique.CatalystTable", "1:100/0/0, 30:60/40/0, 60:20/50/30, 90:0/40/60"));
            if (!t.empty())
                s.superuniqueCatalysts = t;
            s.superuniqueEssences1 = uint32_t(std::clamp(file.GetInt("Arpg.Superunique.EssencesAtLevel1", 1), 0, 100));
            s.superuniqueEssences90 = uint32_t(std::clamp(file.GetInt("Arpg.Superunique.EssencesAtLevel90", 3), 0, 100));
            t = Arpg::Core::ParseDropTable(file.GetString("Arpg.Champion.DropTable", "1:95/5/0, 50:90/9/1, 90:80/15/5"));
            if (!t.empty())
                s.championDrops = t;
        }
        s.superuniqueScale = std::max(0.0f, file.GetFloat("Arpg.Superunique.Scale", 1.4f));
        s.superuniquePatrolRadius = std::max(0.0f, file.GetFloat("Arpg.Superunique.PatrolRadius", 15.0f));
        s.superuniqueAnnounce = file.GetBool("Arpg.Superunique.Announce", true);
        s.championEntryOffset = uint32_t(std::max(0, file.GetInt("Arpg.Champion.EntryOffset", 400000)));
        s.superuniqueEntryOffset = uint32_t(std::max(0, file.GetInt("Arpg.Superunique.EntryOffset", 700000)));
        s.championEnabled = file.GetBool("Arpg.Champion.Enabled", true);
        s.championChancePct = std::max(0.0f, file.GetFloat("Arpg.Champion.Chance", 0.0f));
        s.championScale = std::max(0.0f, file.GetFloat("Arpg.Champion.Scale", 1.25f));
        s.championXpMult = std::max(0.0f, file.GetFloat("Arpg.Champion.XpMult", 2.0f));
        s.superuniqueXpMult = std::max(0.0f, file.GetFloat("Arpg.Superunique.XpMult", 7.0f));
        s.difficultyEnabled = file.GetBool("Arpg.Difficulty.Enabled", true);
        s.difficultyMaxLevel = std::clamp(file.GetInt("Arpg.Difficulty.MaxLevel", 5), 0, 20);
        s.difficultyMaxAbove = std::clamp(file.GetInt("Arpg.Difficulty.MaxAbove", 5), 0, 20);
        s.difficultyXpPremiumPct = std::max(0.0f, file.GetFloat("Arpg.Difficulty.XpPremiumPct", 5.0f));
        s.difficultyTierMax = std::clamp(file.GetInt("Arpg.Difficulty.TierMax", 10), 0, 100);
        s.difficultyTierParagonStep = std::max(0, file.GetInt("Arpg.Difficulty.TierParagonStep", 5));
        s.difficultyTierHealthPct = std::max(0.0f, file.GetFloat("Arpg.Difficulty.TierHealthPct", 25.0f));
        s.difficultyTierDamagePct = std::max(0.0f, file.GetFloat("Arpg.Difficulty.TierDamagePct", 15.0f));
        s.difficultyTierXpPct = std::max(0.0f, file.GetFloat("Arpg.Difficulty.TierXpPct", 30.0f));
        s.difficultyTierMagicFindPct = std::max(0.0f, file.GetFloat("Arpg.Difficulty.TierMagicFindPct", 10.0f));
        s.championModes = Arpg::Core::ParseChampionModes(file.GetString("Arpg.Difficulty.ChampionModes",
            "100:-1:-1:1:1:0:1:1:1, 141:1:2:1.67:1.17:0:1.75:1:2, 200:0:0:3:1.33:1:3:2:2"));
        s.difficultyRewards.magicFindPct = std::max(0.0f, file.GetFloat("Arpg.Difficulty.RewardMagicFindPct", 10.0f));
        s.difficultyRewards.goldFindPct = std::max(0.0f, file.GetFloat("Arpg.Difficulty.RewardGoldFindPct", 10.0f));
        s.difficultyRewards.bonusItemPct = std::clamp(file.GetFloat("Arpg.Difficulty.RewardBonusItemPct", 1.0f), 0.0f, 100.0f);
        s.difficultyRewards.qualityShift = std::max(0.0f, file.GetFloat("Arpg.Difficulty.RewardQualityShift", 2.0f));
        s.difficultyRewards.uniquePct = std::max(0.0f, file.GetFloat("Arpg.Difficulty.RewardUniquePct", 10.0f));
        s.championModeRewards = Arpg::Core::ParseModeRewards(file.GetString("Arpg.Difficulty.ChampionModeRewards",
            "0/0/0/0, 25/25/5/25, 50/50/10/50"));
        s.difficultyDungeonMax = std::clamp(file.GetInt("Arpg.Difficulty.DungeonMaxLevel", 5), 0, 20);
        s.difficultyDungeonBossItemPct = std::clamp(file.GetFloat("Arpg.Difficulty.DungeonBossItemPct", 10.0f), 0.0f, 100.0f);
        s.difficultyDungeonUniquePts = std::max(0.0f, file.GetFloat("Arpg.Difficulty.DungeonUniquePoints", 5.0f));
        s.superuniqueHealth.maxPct = std::clamp(file.GetInt("Arpg.Difficulty.SuperuniqueHealthMaxPct", 200), 100, 1000);
        s.superuniqueHealth.stepPct = std::clamp(file.GetInt("Arpg.Difficulty.SuperuniqueHealthStepPct", 25), 5, 900);
        s.superuniqueHealth.xpPct = std::max(0.0f, file.GetFloat("Arpg.Difficulty.SuperuniqueXpPct", 25.0f));
        s.superuniqueHealth.itemPct = std::clamp(file.GetFloat("Arpg.Difficulty.SuperuniqueItemPct", 25.0f), 0.0f, 100.0f);
        s.superuniqueHealth.qualityShift = std::max(0.0f, file.GetFloat("Arpg.Difficulty.SuperuniqueQualityShift", 3.0f));
        s.superuniqueHealth.uniquePct = std::max(0.0f, file.GetFloat("Arpg.Difficulty.SuperuniqueUniquePct", 25.0f));
        s.superuniqueHealth.essencePct = std::max(0.0f, file.GetFloat("Arpg.Difficulty.SuperuniqueEssencePct", 25.0f));
        s.scale.maxAbove = s.difficultyEnabled ? s.difficultyMaxAbove : 0;
        s.championVisualAura = uint32_t(std::max(0, file.GetInt("Arpg.Champion.VisualAura", 117230)));
        s.superuniqueVisualAura = uint32_t(std::max(0, file.GetInt("Arpg.Superunique.VisualAura", 117230)));
        s.lootBeamAura = uint32_t(std::max(0, file.GetInt("Arpg.Loot.BeamAura", 120720)));
        s.lootBeamMinQuality = uint32_t(std::max(0, std::min(5, file.GetInt("Arpg.Loot.BeamMinQuality", 2))));
        s.championChillSpell = uint32_t(std::max(0, file.GetInt("Arpg.Champion.ChillSpell", 6136)));
        s.championSparkChancePct = std::max(0.0f, file.GetFloat("Arpg.Champion.SparkChance", 25.0f));
        s.championNukeSpell = uint32_t(std::max(0, file.GetInt("Arpg.Champion.NukeSpell", 133)));
        s.championNukeEveryMs = uint32_t(std::max(1000, file.GetInt("Arpg.Champion.NukeEveryMs", 8000)));
        s.championExplosionRadius = std::max(1.0f, file.GetFloat("Arpg.Champion.ExplosionRadius", 8.0f));
        s.championExplosionDelayMs = uint32_t(std::max(0, file.GetInt("Arpg.Champion.ExplosionDelayMs", 1500)));
        s.craftUniqueChancePct = std::max(0.0f, file.GetFloat("Arpg.Craft.UniqueChance", 2.0f));
        s.craftUniquePityStepPct = std::max(0.0f, file.GetFloat("Arpg.Craft.UniquePityStep", 1.0f));
        s.uncappedZones.clear();
        {
            std::string list = file.GetString("Arpg.Scale.UncappedZones", "5840"), cur;
            for (char ch : list + ",")
            {
                if (ch >= '0' && ch <= '9')
                    cur += ch;
                else if (!cur.empty())
                {
                    s.uncappedZones.insert(uint32_t(std::stoul(cur)));
                    cur.clear();
                }
            }
        }
        s.lootEnabled = file.GetBool("Arpg.Loot.Enabled", true);
        s.affixBotItems = file.GetBool("Arpg.Loot.AffixBotItems", false);
        s.smartLootPct = std::clamp(file.GetInt("Arpg.Loot.SmartLootPct", 70), 0, 100);
        s.displayEnabled = file.GetBool("Arpg.Display.Enabled", true);
        s.displayBase = uint32_t(std::max(0, file.GetInt("Arpg.Display.EnchantBase", 60000)));
        s.displayStride = uint32_t(std::max(2, file.GetInt("Arpg.Display.EnchantStride", 2000)));
        s.displayEffectBase = uint32_t(std::max(0, file.GetInt("Arpg.Display.EffectBase", 100000)));
        s.displaySuffixBase = uint32_t(std::clamp(file.GetInt("Arpg.Display.SuffixBase", 30000), 0, 32000));
        s.displayUniqueBase = uint32_t(std::max(0, file.GetInt("Arpg.Display.UniqueBase", 200000)));
        if (!s.epicIlvlCurve.Parse(file.GetString("Arpg.Loot.EpicIlvlCurve", DefaultEpicIlvlCurve)))
        {
            TC_LOG_ERROR("server.loading", "mod_arpg: Arpg.Loot.EpicIlvlCurve is malformed; using the default");
            s.epicIlvlCurve.Parse(DefaultEpicIlvlCurve);
        }

        s.m9.Load(file);

        std::lock_guard<std::mutex> l(_lock);
        _settings = s;
    }

    bool Config::Load(std::string& message)
    {
        Core::ConfigFile file;
        std::string error;
        if (!file.LoadFile(_path, error))
        {
            message = "arpg.conf not loaded (" + error + "); using defaults";
            TC_LOG_ERROR("server.loading", "mod_arpg: %s", message.c_str());
            Apply(_overrides); // defaults + overrides
            return false;
        }
        int keys = int(file.Values().size());
        for (auto const& kv : _overrides.Values())
            file.Set(kv.first, kv.second);
        Apply(file);
        message = "arpg.conf loaded (" + std::to_string(keys) + " keys, " + std::to_string(file.BadLines()) + " bad lines, "
            + std::to_string(_overrides.Values().size()) + " overrides)";
        TC_LOG_INFO("server.loading", "mod_arpg %s: %s", ARPG_VERSION, message.c_str());
        return true;
    }

    bool Config::ClearOverrides(std::string& message)
    {
        _overrides = Core::ConfigFile();
        return Load(message);
    }

    bool Config::SetOverride(std::string const& key, std::string const& value, std::string& message)
    {
        if (!KnownKeys.count(key) && !M9Settings::KnownKey(key))
        {
            message = "unknown key " + key;
            return false;
        }
        _overrides.Set(key, value);
        std::string loadMsg;
        Load(loadMsg);
        message = key + " = " + value;
        return true;
    }
}
