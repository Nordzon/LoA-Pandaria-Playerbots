// mod_arpg settings: arpg.conf (next to worldserver.exe), reloadable with .arpg reload, overridable with .arpg config set.
#ifndef ARPG_CONFIG_H
#define ARPG_CONFIG_H

#include "Core/ConfigFile.h"
#include "Core/LevelCurve.h"
#include "Core/Scaling.h"
#include "Core/Paragon.h"
#include "Core/DropTable.h"
#include "Core/Difficulty.h"
#include "Core/EscortPace.h"
#include "M9Settings.h"

#include <mutex>
#include <set>
#include <vector>
#include <string>

#define ARPG_VERSION "0.1.0"
#define ARPG_MILESTONE "m1"

namespace Arpg
{
    struct Settings
    {
        Core::ScaleSettings scale;
        uint32_t respawnNamedQuestSeconds = 30;    // Arpg.Respawn.NamedQuestSeconds (m38: arpg_named_quest_mob; 0 = off)
        uint32_t respawnMinSeconds = 180;          // Arpg.Respawn.MinSeconds (open-world minimum respawn; 0 = off)
        Core::LevelCurve scaleSpellDamagePct;      // Arpg.Scale.SpellDamagePct (m59: victim level -> % of an open-world monster's spell)
        Core::LevelCurve scaleSpellFormulaPct;     // Arpg.Scale.SpellFormulaPct (on top, only spells on the core's level formula)
        int scaleSpellExtraLevelPct = 50;          // Arpg.Scale.SpellExtraLevelPct
        float scaleRadius = 100.0f;      // Arpg.Scale.Radius (yards)
        uint32_t scaleTickMs = 1000;     // Arpg.Scale.TickMs
        bool recordEvents = false;       // Arpg.Test.RecordEvents (event recorder for tests)
        bool abilityStartsAttack = true; // Arpg.Combat.AbilityStartsAttack (melee ability starts auto-attack server-side)
        bool spellStartsAttack = true;   // Arpg.Combat.SpellStartsAttack (damaging spell too; never damage-breakable CC)
        bool swingLog = false;           // Arpg.Test.SwingLog (attack/equip packets of real players to the server log)
        bool forceProcs = false;         // Arpg.Test.ForceProcs (every chance-on-hit affix procs; tests only)
        int forceAffixCount = 0;         // Arpg.Test.ForceAffixCount (>0: every rolled item gets this many lines; tests only)
        Core::LevelCurve epicIlvlCurve;  // Arpg.Loot.EpicIlvlCurve (player level -> epic item level, for B)
        bool lootEnabled = true;         // Arpg.Loot.Enabled
        bool affixBotItems = false;      // Arpg.Loot.AffixBotItems
        int smartLootPct = 70;           // Arpg.Loot.SmartLootPct
        bool scaleXpByLevel = true;      // Arpg.Scale.XpByLevel (m65: scaled monsters pay the XP of their level's content)
        bool scaleFullXpOldZones = true;  // Arpg.Scale.FullXpOldZones (m83: no 10 % XP for outgrown expansions below the max level)
        bool escortMatchSpeed = true;    // Arpg.Escort.MatchSpeed (m84)
        Arpg::Core::EscortPaceRules escortRules;  // Arpg.Escort.MaxSpeed, .WaitRange
        std::set<uint32_t> escortExclude; // Arpg.Escort.Exclude (comma list of creature entries)
        int scaleZoneCapAbove = 15;      // Arpg.Scale.ZoneCapAbove (monsters scale to at most zone max + this)
        std::set<uint32_t> uncappedZones{ 5840 }; // Arpg.Scale.UncappedZones (comma list; Vale of Eternal Blossoms)
        int lootZoneCeilingMargin = 15;  // Arpg.Loot.ZoneCeilingMargin (loot level <= zone max + this)
        int lootWeakPct = 70;            // Arpg.Loot.WeakPct (m76: a swapped / kept blue or purple below this % of a usual blue = our blank)
        bool lootStrongPurples = true;   // Arpg.Loot.StrongPurples (m60: our purples are at least as strong as a blue)
        int lootSubstituteGap = 5;       // Arpg.Loot.SubstituteGap (swap drops more than this below the loot level)
        uint32_t sellCopperPerAffixLevel = 200; // Arpg.Loot.SellCopperPerAffixLevel (vendor value per affix per item level)
        uint32_t championEntryOffset = 400000;     // Arpg.Champion.EntryOffset (tag copies "Champion <name>", gen_monster_tags.py)
        uint32_t superuniqueEntryOffset = 700000;  // Arpg.Superunique.EntryOffset (tag copies "Unique <name>")
        bool championEnabled = true;     // Arpg.Champion.Enabled
        float championChancePct = 0.0f;  // Arpg.Champion.Chance (% extra random Champions on top of camps, rolled once per life on first sight)
        float championScale = 1.25f;     // Arpg.Champion.Scale (model size multiplier)
        float championXpMult = 2.0f;     // Arpg.Champion.XpMult (m34: kill XP x this; 1 = the core's)
        float superuniqueXpMult = 7.0f;  // Arpg.Superunique.XpMult (m34: kill XP x this; 1 = the core's)
        // m35-difficulty (personal difficulty, BALANCE §17): Arpg.Difficulty.*
        bool difficultyEnabled = true;          // Enabled (0: everyone plays at difficulty 0 / normal / tier 0)
        int difficultyMaxLevel = 5;             // MaxLevel: highest personal difficulty
        int difficultyMaxAbove = 5;             // MaxAbove: monsters never more than this above the players' average level
        float difficultyXpPremiumPct = 5.0f;    // XpPremiumPct: kill XP + this % per difficulty level
        int difficultyTierMax = 10;             // TierMax
        int difficultyTierParagonStep = 5;      // TierParagonStep: one tier per this many Paragon levels
        float difficultyTierHealthPct = 25.0f;  // TierHealthPct
        float difficultyTierDamagePct = 15.0f;  // TierDamagePct
        float difficultyTierXpPct = 30.0f;      // TierXpPct (kill XP and Paragon XP)
        float difficultyTierMagicFindPct = 10.0f; // TierMagicFindPct
        std::vector<Arpg::Core::ChampionModeDef> championModes = Arpg::Core::ParseChampionModes(
            "100:-1:-1:1:1:0:1:1:1, 141:1:2:1.67:1.17:0:1.75:1:2, 200:0:0:3:1.33:1:3:2:2");   // ChampionModes
        // m39-difficulty-rewards (owner 2026-12-17): per difficulty level (open world slider; dungeon slider in a 5-man)
        Arpg::Core::RewardRates difficultyRewards;  // RewardMagicFindPct 10, RewardGoldFindPct 10, RewardBonusItemPct 1,
                                                    // RewardQualityShift 2, RewardUniquePct 10
        std::vector<Arpg::Core::RewardBonus> championModeRewards = Arpg::Core::ParseModeRewards(
            "0/0/0/0, 25/25/5/25, 50/50/10/50");   // ChampionModeRewards: mf/gold/shift/unique% per mode, Champion kills
        int difficultyDungeonMax = 5;               // DungeonMaxLevel: highest dungeon difficulty (0 = no dungeon slider)
        float difficultyDungeonBossItemPct = 10.0f; // DungeonBossItemPct: % per level of one more (blue) item from a boss
        float difficultyDungeonUniquePts = 5.0f;    // DungeonUniquePoints: boss Unique ladder start + this per level
        Arpg::Core::SuHealthRates superuniqueHealth; // Superunique* (m57): the Superunique health slider and what it pays
        uint32_t championVisualAura = 117230; // Arpg.Champion.VisualAura (glow aura spell; owner pick 2026-11-26 "Empowered"; 0 = none)
        uint32_t superuniqueVisualAura = 117230; // Arpg.Superunique.VisualAura (same glow on Superuniques; 0 = none)
        uint32_t lootBeamAura = 120720;    // Arpg.Loot.BeamAura (light beam on corpses worth looting; owner pick; 0 = none)
        uint32_t lootBeamMinQuality = 2;   // Arpg.Loot.BeamMinQuality (2 green, 3 blue ...)
        // Arpg.Champion.DropTable (m12-drop-tables): one item per kill, green/blue/Unique % by level, interpolated
        std::vector<Arpg::Core::DropPoint> championDrops = Arpg::Core::ParseDropTable("1:98/2/0, 50:90/9/1, 90:80/15/5");
        uint32_t championChillSpell = 6136;      // Arpg.Champion.ChillSpell (Cold Enchanted slow aura)
        float championSparkChancePct = 25.0f;    // Arpg.Champion.SparkChance (Lightning Enchanted, per hit)
        uint32_t championNukeSpell = 133;        // Arpg.Champion.NukeSpell (Arcane Caster cast; damage replaced by % of max health)
        uint32_t championNukeEveryMs = 8000;     // Arpg.Champion.NukeEveryMs
        float championExplosionRadius = 8.0f;    // Arpg.Champion.ExplosionRadius (Fire Enchanted, yards)
        uint32_t championExplosionDelayMs = 1500; // Arpg.Champion.ExplosionDelayMs (time to step out)
        bool superuniqueEnabled = true;          // Arpg.Superunique.Enabled
        int superuniquePerZone = 3;              // Arpg.Superunique.PerZone
        uint32_t superuniqueRespawnDelaySec = 300; // Arpg.Superunique.RespawnDelay
        uint32_t superuniqueDropCount = 3;        // Arpg.Superunique.DropCount (m24b: equipment rolls per share)
        // Arpg.Superunique.DropTable (m12-drop-tables, no bad-luck counter)
        // m33 (owner 2026-12-13): item rolls green / blue / - / purple; the Unique is its own roll; essences per share.
        std::vector<Arpg::Core::DropPoint> superuniqueDrops = Arpg::Core::ParseDropTable("1:90/9/0/1, 50:82/15/0/3, 90:75/20/0/5");
        std::vector<Arpg::Core::DropPoint> superuniqueUniques = Arpg::Core::ParseDropTable("1:0/0/1, 50:0/0/5, 90:0/0/10");
        uint32_t superuniqueEssences1 = 1;        // Arpg.Superunique.EssencesAtLevel1
        uint32_t superuniqueEssences90 = 3;       // Arpg.Superunique.EssencesAtLevel90 (linear in between)
        // Arpg.Superunique.CatalystTable: one catalyst per share, "level:lesser/greater/grand" % (owner 2026-12-13).
        std::vector<Arpg::Core::DropPoint> superuniqueCatalysts = Arpg::Core::ParseDropTable("1:100/0/0, 30:60/40/0, 60:20/50/30, 90:0/40/60");
        float superuniqueScale = 1.4f;             // Arpg.Superunique.Scale
        float superuniquePatrolRadius = 15.0f;     // Arpg.Superunique.PatrolRadius (yards around its point; 0 = stand)
        bool superuniqueAnnounce = true;           // Arpg.Superunique.Announce (zone message on spawn)
        uint32_t companionNpcFlags = 0;        // computed from Arpg.Companion.* (vendor, repair, bank, mail, reforge, transmog, void)
        bool companionInCombat = false;        // Arpg.Companion.InCombat (roles also work in combat)
        bool anyWeaponEnabled = true;          // Arpg.AnyWeapon.Enabled (every weapon proficiency + Shield for real players)
        bool anyWeaponBots = false;            // Arpg.AnyWeapon.Bots
        bool anyWeaponDualWield = false;       // Arpg.AnyWeapon.DualWield
        // m40 Shield Guard (owner 2026-12-23): anyone with a shield equipped, and tanks that use none
        bool shieldEnabled = true;             // Arpg.Shield.Enabled
        bool shieldBots = false;               // Arpg.Shield.Bots
        bool shieldTanks = true;               // Arpg.Shield.Tanks (no crits + less magic for tanks; block stays the core's)
        bool shieldCritImmune = true;          // Arpg.Shield.CritImmune (monsters cannot crit them)
        float shieldBlockChance = 25.0f;       // Arpg.Shield.BlockChance (%, plus block auras and rating)
        float shieldMagicReductionPct = 10.0f; // Arpg.Shield.MagicReductionPct (monsters' spells and DoTs)
        bool startQuestsEnabled = true;        // Arpg.StartQuests.Enabled (new race/class pairs borrow the Warrior start quests)
        bool skipBreadcrumbs = true;           // Arpg.Quest.SkipBreadcrumbs (missing breadcrumbs never gate a quest; credited on accept)
        bool breadcrumbRewards = true;         // Arpg.Quest.BreadcrumbRewards (credited breadcrumbs give their XP + money)
        bool anyWeaponSkills = true;           // Arpg.AnyWeapon.Skills (class spells take any melee weapon; startup / .arpg reload)
        std::vector<uint32_t> anyWeaponMainHandSpells{ 1329, 60103, 100130 }; // Arpg.AnyWeapon.MainHandSpells (no off hand needed)
        bool lootPetEnabled = true;            // Arpg.LootPet.Enabled (players may turn their companion on)
        bool lootPetWaitForCombatEnd = false;  // Arpg.LootPet.WaitForCombatEnd (owner 2026-11-30: also in combat)
        uint32_t lootPetReachTimeoutMs = 3000; // Arpg.LootPet.ReachTimeoutMs (then loots from where it is)
        int lootPetFollowSpeedPct = 115;      // Arpg.LootPet.FollowSpeedPct (following: % of the player's speed; owner 2026-12-06)
        float lootPetScanRadius = 40.0f;      // Arpg.LootPet.ScanRadius: lootable corpses this close are queued (0 = kills only)
        bool dungeonEnabled = true;            // Arpg.Dungeon.Enabled (m5 party table / raid tiers / solo roles / level selector)
        float dungeonSoloNonTankDamage = 0.75f;   // Arpg.Dungeon.SoloNonTankDamage (creature damage, alone and not a tank)
        float dungeonSoloTankDamageDealt = 1.25f; // Arpg.Dungeon.SoloTankDamageDealt
        float dungeonSoloHealerDamageDealt = 1.6f; // Arpg.Dungeon.SoloHealerDamageDealt
        float dungeonRaidTierStep = 0.15f;     // Arpg.Dungeon.RaidTierStep (raid extra multiplier 1 + step x tier)
        bool paragonEnabled = true;      // Arpg.Paragon.Enabled
        double paragonXpBase = 600000.0; // Arpg.Paragon.XpBase (XP from Paragon 0 to 1)
        double paragonXpGrowth = 1.04;   // Arpg.Paragon.XpGrowth (each level needs this much more)
        float paragonQuestXpPct = 100.0f; // Arpg.Paragon.QuestXpPct (share of a quest's XP at the max level)
        float paragonWorldTierPct = 2.0f;     // Arpg.Paragon.WorldTierPct (uncapped zones: monster health/damage and Paragon XP % per Paragon level)
        float paragonWorldTierCapPct = 100.0f; // Arpg.Paragon.WorldTierCapPct
        Arpg::Core::WorldTierMode paragonWorldTierMode = Arpg::Core::WorldTierMode::Highest; // Arpg.Paragon.WorldTierMode (m8)
        bool personalLoot = true;              // Arpg.Party.PersonalLoot (m8): other real players in the group get their own loot
        float personalLootRange = 100.0f;      // Arpg.Party.PersonalLootRange (yards from the corpse)
        float paragonStatPctPerPoint = 0.5f;   // Arpg.Paragon.StatPctPerPoint (Core: main stat / stamina %)
        int paragonRatingPerPoint = 240;       // Arpg.Paragon.RatingPerPoint (Offense crit/haste/mastery, Defense dodge/parry)
        float paragonArmorPctPerPoint = 0.4f;  // Arpg.Paragon.ArmorPctPerPoint (Defense)
        int paragonMoveSpeedPerPoint = 100;    // Arpg.Paragon.MoveSpeedPerPoint (hundredths of %; cap MoveSpeedCap)
        int paragonMoveSpeedCap = 1000;        // Arpg.Paragon.MoveSpeedCap (+10%)
        int paragonFindPerPoint = 500;         // Arpg.Paragon.FindPerPoint (magic/gold find, hundredths of %)
        int paragonMagicFindCap = 10000;       // Arpg.Paragon.MagicFindCap (+100%)
        float ahAffixSharePct = 30.0f;      // Arpg.AH.AffixShare (% of green-epic gear listings that carry affixes)
        int ahTierOffset = -1;              // Arpg.AH.TierOffset (tiers vs the item's level)
        float ahAffixMarkup = 4.0f;         // Arpg.AH.AffixMarkup (buyout = sell formula x this, never below the core's)
        bool botPartyGear = true;           // Arpg.Bots.PartyGear (bots in your group get affixed gear)
        int botPartyTierOffset = -1;        // Arpg.Bots.PartyAffixTierOffset (their tiers vs yours)
        bool botAffixScoring = true;        // Arpg.Bots.AffixScoring (party bots count affixes when choosing gear)
        bool mountShopEnabled = true;       // Arpg.MountShop.Enabled (companion dialogue)
        uint32_t mountShopPriceGold = 5000; // Arpg.MountShop.Price (gold; a row's price_gold overrides)
        bool mountInCombat = true;          // Arpg.Mount.InCombat (m82: mounts may be cast in combat)
        bool mountInCombatDungeon = true;   // Arpg.Mount.InCombatDungeon (m82: ground-only mounts, in dungeons / raids too)
        bool mountIndoorGround = true;      // Arpg.Mount.IndoorGround (m37: ground-only mounts indoors, arpg_indoor_mount)
        bool glyphShopEnabled = true;       // Arpg.GlyphShop.Enabled (m36: companion "Glyphs" vendor window)
        uint32_t glyphShopVendorBase = 1000500; // Arpg.GlyphShop.VendorBase (+ class id; sql/tools/gen_glyph_shop.py)
        // Typed blank bases (m6-blank-bases, owner 2026-11-27 "all of these")
        bool blankEnabled = true;           // Arpg.Blank.Enabled
        uint32_t blankDropChance = 10;      // Arpg.Blank.DropChance (% per affix-eligible gear drop)
        bool blankCrafted = true;           // Arpg.Blank.Crafted (crafted gear comes out as its blank)
        uint32_t blankEssenceGreen = 15;    // Arpg.Blank.EssenceCost.Green (companion shop)
        uint32_t blankEssenceBlue = 45;     // Arpg.Blank.EssenceCost.Blue
        uint32_t blankEssenceEpic = 135;    // Arpg.Blank.EssenceCost.Epic
        int salvageEssencePerAffix = 1;     // Arpg.Salvage.EssencePerAffix
        int salvageUniqueBonus = 5;         // Arpg.Salvage.UniqueBonus
        int salvageAscendedBonus = 3;       // Arpg.Salvage.AscendedBonus
        int salvageMaxQuality = 3;          // Arpg.Salvage.MaxQuality (3 = blue)
        bool salvageIncludeUniques = false; // Arpg.Salvage.IncludeUniques
        int catalystCostLesser = 30;        // Arpg.Catalyst.EssenceCostLesser (essences per catalyst at the companion)
        int catalystCostGreater = 90;       // Arpg.Catalyst.EssenceCostGreater
        int catalystCostGrand = 270;        // Arpg.Catalyst.EssenceCostGrand
        int catalystBreakGreater = 3;       // Arpg.Catalyst.BreakGreater (Lesser from one Greater at the companion, 0 = off; m67)
        int catalystBreakGrand = 3;         // Arpg.Catalyst.BreakGrand (Greater from one Grand)
        float catalystChampionChancePct = 25.0f;     // Arpg.Catalyst.ChampionChance (% per Champion leader kill)
        float catalystSuperuniqueChancePct = 100.0f; // Arpg.Catalyst.SuperuniqueChance
        bool catalystAutoUse = false;       // Arpg.Catalyst.AutoUse (m11-crafting: normal recipes no longer use them up)
        float potionDropMult = 1.0f;     // Arpg.Potion.DropMult (x arpg_potion_drop.chance_pct; tests set 100 to force)
        int craftMaxSkill = 600;         // Arpg.Craft.MaxSkill (at or above: crafted items roll +1 affix)
        float craftUniqueChancePct = 2.0f;   // Arpg.Craft.UniqueChance (orange/yellow craft -> Unique of its slot)
        float craftUniquePityStepPct = 1.0f; // Arpg.Craft.UniquePityStep (+ per craft without one, per profession)
        int godRollPityEvery = 3;        // Arpg.Loot.GodRollPityEvery (every Nth boss kill without a 5-affix item forces one)
        bool displayEnabled = true;      // Arpg.Display.Enabled (affix lines from our client patch rows)
        uint32_t displayBase = 60000;    // Arpg.Display.EnchantBase   (must match the client patch)
        uint32_t displayStride = 2000;   // Arpg.Display.EnchantStride (must match the client patch)
        uint32_t displayEffectBase = 100000; // Arpg.Display.EffectBase (must match the client patch)
        uint32_t displaySuffixBase = 30000;  // Arpg.Display.SuffixBase (random-suffix rows: 5 lines + item name)
        uint32_t displayUniqueBase = 200000; // Arpg.Display.UniqueBase (Unique power lines: base + power*1000 + tier*100 + roll)
        M9Settings m9;                   // charms, shrines, Treasure Goblins, rifts (Arpg.Charms./Shrine./Goblin./Rift.*)
    };

    class Config
    {
    public:
        static Config& Instance();

        // (Re)reads arpg.conf, then re-applies .arpg config set overrides. Returns false (keeping old values) on error.
        bool Load(std::string& message);
        // .arpg config set: in-memory override (kept across .arpg reload, lost on restart). False if the key is unknown.
        bool SetOverride(std::string const& key, std::string const& value, std::string& message);
        // Drops every ".arpg config set" override and reloads arpg.conf (the test runner calls it at the end of a run).
        bool ClearOverrides(std::string& message);

        Settings Get() const { std::lock_guard<std::mutex> l(_lock); return _settings; }
        std::string Path() const { return _path; }

    private:
        void Apply(Core::ConfigFile const& file);

        mutable std::mutex _lock;
        Settings _settings;
        Core::ConfigFile _overrides;
        std::string _path = "arpg.conf";
    };
}

#define sArpgConfig Arpg::Config::Instance()

#endif
