#include "Character/DeathKnight.h"

#include "ArpgConfig.h"
#include "ArpgHooks.h"
#include "Core/AffixEffects.h"
#include "Core/WeaponScaling.h"
#include "Loot/AffixEffects.h"
#include "Test/TestEvents.h"
#include "Timer.h"

#include "DatabaseEnv.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Item.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptMgr.h"
#include "SpellInfo.h"
#include "SpellMgr.h"

#include <cstdio>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <unordered_set>
#include <vector>

namespace Arpg::Character
{
    namespace
    {
        uint32 const PlateMailSkill = 293;
        uint32 const PlateMailLevel = 40;   // like Warriors / Paladins (owner 2026-12-01: "Yes, agreed")

        struct LevelOriginal { uint32 base, spell; };
        std::map<SpellInfo*, LevelOriginal> g_levels;   // SpellInfo we changed -> its original levels
        SkillRaceClassInfoEntry* g_plateRow = nullptr;
        uint32 g_plateOriginal = 0;

        struct Skip { uint32 quest; uint32 thenAdd; };
        std::mutex g_lock;
        std::vector<Skip> g_skips;                       // in order
        std::map<uint32, uint32> g_spellLevel;           // spell -> level (for .arpg dk info)
        std::map<uint32, uint32> g_questTaught;          // class / rune spell -> level: taught at that level (Acherus quests
                                                         // teach Death Gate, Runeforging and the runes; no level-up does)
        std::set<uint32> g_acherusItems;                 // every Death Knight start-outfit item (CharStartOutfit class 6)

        bool Enabled() { return sArpgConfig.Get().m9.dkLevelOne; }

        // m15c (owner 2026-12-03 "my worgen has ALL flight paths"): the core gives Death Knights every old-continent flight
        // path at each create / login / level-up (made for level-55 DKs). Level-1 DKs discover them like everyone else;
        // nodes already saved on a character stay.
        uint32 KnownTaxiNodes(Player* p)
        {
            uint32 n = 0;
            for (uint32 i = 0; i < sTaxiNodesStore.GetNumRows(); ++i)
                if (sTaxiNodesStore.LookupEntry(i) && p->m_taxi.IsTaximaskNodeKnown(i))
                    ++n;
            return n;
        }

        bool ClassTaxiNodes(uint32 chrClass)
        {
            return !(chrClass == CLASS_DEATH_KNIGHT && Enabled());
        }

        template <class F> void ForEachVariant(uint32 id, F&& f)
        {
            std::set<SpellInfo const*> seen;
            for (uint32 d = 0; d < MAX_DIFFICULTY; ++d)
                if (SpellInfo const* info = sSpellMgr->GetSpellInfo(id, Difficulty(d)))
                    if (seen.insert(info).second)
                        f(const_cast<SpellInfo*>(info));
        }

        void RestoreAll()
        {
            for (auto const& [info, o] : g_levels)
            {
                info->BaseLevel = o.base;
                info->SpellLevel = o.spell;
            }
            g_levels.clear();
            if (g_plateRow)
                g_plateRow->ReqLevel = g_plateOriginal;
            g_plateRow = nullptr;
        }

        void Rec(Player* p, std::string const& s)
        {
            Arpg::TestEvents::Record(p->GetGUID().GetCounter(), s);
        }

        // The race's Warrior outfit instead of the Acherus one (level-55 epics). At the first login: the core saves a new
        // character before its create hook runs, so a change made there is lost (test-dk 2026-12-01).
        void ReplaceAcherusOutfit(Player* p)
        {
            std::set<uint32> acherus;
            {
                std::lock_guard<std::mutex> l(g_lock);
                acherus = g_acherusItems;
            }
            uint32 removed = 0;
            for (uint32 id : acherus)
                if (uint32 n = p->GetItemCount(id, true))
                {
                    p->DestroyItemCount(id, n, true, false);
                    removed += n;
                }
            if (!removed)
                return;
            CharStartOutfitEntry const* w = sDBCManager.GetCharStartOutfitEntry(p->GetRace(), CLASS_WARRIOR, p->GetGender());
            if (!w)
                return;
            int given = 0;
            for (int j = 0; j < MAX_OUTFIT_ITEMS; ++j)
            {
                if (w->ItemID[j] <= 0)
                    continue;
                ItemTemplate const* proto = sObjectMgr->GetItemTemplate(uint32(w->ItemID[j]));
                if (!proto)
                    continue;
                uint32 count = std::max<uint32>(1, proto->BuyCount);
                if (proto->Class == ITEM_CLASS_CONSUMABLE && proto->SubClass == ITEM_SUBCLASS_FOOD_DRINK)
                    count = std::min<uint32>(4, proto->GetMaxStackSize());
                given += p->StoreNewItemInBestSlots(proto->ItemId, count) ? 1 : 0;
            }
            Rec(p, "dk outfit acherus_removed=" + std::to_string(removed) + " warrior_items=" + std::to_string(given));
            // The core cast the create spells (playercreateinfo_cast_spell) before this swap; cast them again so the ones
            // that act on the outfit see it (Pandaren: "Remove weapon" takes the Trainee's Sword the first quest gives back,
            // m15b). Spells that do not apply twice do nothing (a quest already in the log, an aura already on).
            if (PlayerInfo const* info = sObjectMgr->GetPlayerInfo(p->GetRace(), p->GetClass()))
                for (uint32 spell : info->castSpells)
                {
                    p->CastSpell(p, spell, true);
                    Rec(p, "dk recast create spell=" + std::to_string(spell));
                }
        }

        void LearnQuestTaught(Player* p)
        {
            std::map<uint32, uint32> spells;
            {
                std::lock_guard<std::mutex> l(g_lock);
                spells = g_questTaught;
            }
            for (auto const& [spell, level] : spells)
                if (level <= p->GetLevel() && !p->HasSpell(spell) && sSpellMgr->GetSpellInfo(spell))
                {
                    p->LearnSpell(spell, false);
                    Rec(p, "dk learn spell=" + std::to_string(spell));
                }
        }

        // A Death Knight spell known before its level (the core casts Frost Presence on every new DK from
        // playercreateinfo_cast_spell, which also teaches it): unlearn it and drop its aura until the level comes.
        void RemoveEarlySpells(Player* p)
        {
            std::map<uint32, uint32> levels;
            {
                std::lock_guard<std::mutex> l(g_lock);
                levels = g_spellLevel;
            }
            for (auto const& [spell, level] : levels)
                if (level > p->GetLevel() && (p->HasSpell(spell) || p->HasAura(spell)))
                {
                    p->RemoveAurasDueToSpell(spell);
                    if (p->HasSpell(spell))
                        p->RemoveSpell(spell, false, false);
                    Rec(p, "dk unlearn early spell=" + std::to_string(spell) + " level=" + std::to_string(level));
                }
        }

        class DeathKnightPlayerScript : public PlayerScript
        {
        public:
            DeathKnightPlayerScript() : PlayerScript("arpg_death_knight") { }

            void OnLogin(Player* player) override
            {
                if (!Enabled() || player->GetClass() != CLASS_DEATH_KNIGHT)
                    return;
                if (player->GetLevel() < 55)
                    ReplaceAcherusOutfit(player);
                RemoveEarlySpells(player);
                LearnQuestTaught(player);
                RunDeathKnightQuestSkip(player);
            }

            void OnLevelChanged(Player* player, uint8 /*oldLevel*/) override
            {
                if (Enabled() && player->GetClass() == CLASS_DEATH_KNIGHT)
                {
                    RemoveEarlySpells(player);
                    LearnQuestTaught(player);
                }
            }

            void OnQuestRewarded(Player* player, Quest const* /*quest*/) override
            {
                if (Enabled() && player->GetClass() == CLASS_DEATH_KNIGHT)
                    RunDeathKnightQuestSkip(player);
            }
        };
        // ---- m32-dk-weapon-scaling (owner 2026-12-12): weapon-blind DK damage x the weapon factor ----------------------
        struct WeaponData
        {
            std::unordered_set<uint32> spells;      // DK spells scaled (rule + includes - excludes)
            std::unordered_set<uint32> creatures;   // pet / guardian entries scaled
            std::vector<Arpg::Core::WeaponRefRow> ref;
        };
        std::mutex g_wLock;
        std::shared_ptr<WeaponData const> g_wData = std::make_shared<WeaponData>();

        std::shared_ptr<WeaponData const> WData()
        {
            std::lock_guard<std::mutex> l(g_wLock);
            return g_wData;
        }

        // Settings snapshot per thread, refreshed each second (the config copy is too heavy for every hit).
        struct WeaponCfg { bool on = false; uint32 floorPct = 50, capPct = 200; uint32 stamp = 0; bool init = false; };
        WeaponCfg const& WCfg()
        {
            thread_local WeaponCfg c;
            uint32 const now = getMSTime();
            if (!c.init || getMSTimeDiff(c.stamp, now) > 1000)
            {
                auto const s = sArpgConfig.Get();
                c.on = s.m9.dkWeaponScaling;
                c.floorPct = s.m9.dkWeaponFloorPct;
                c.capPct = s.m9.dkWeaponCapPct;
                c.stamp = now;
                c.init = true;
            }
            return c;
        }

        bool UsesWeapon(SpellInfo const* info)
        {
            for (SpellEffectInfo const& e : info->GetEffects())
                switch (e.Effect)
                {
                    case SPELL_EFFECT_WEAPON_DAMAGE_NOSCHOOL: case SPELL_EFFECT_WEAPON_PERCENT_DAMAGE:
                    case SPELL_EFFECT_WEAPON_DAMAGE: case SPELL_EFFECT_NORMALIZED_WEAPON_DMG:
                        return true;
                    default:
                        break;
                }
            return false;
        }

        bool Damages(SpellInfo const* info)
        {
            for (SpellEffectInfo const& e : info->GetEffects())
            {
                if (e.Effect == SPELL_EFFECT_SCHOOL_DAMAGE || e.Effect == SPELL_EFFECT_HEALTH_LEECH)
                    return true;
                if (e.Effect == SPELL_EFFECT_APPLY_AURA &&
                    (e.ApplyAuraName == SPELL_AURA_PERIODIC_DAMAGE || e.ApplyAuraName == SPELL_AURA_PERIODIC_LEECH ||
                     e.ApplyAuraName == SPELL_AURA_PERIODIC_DAMAGE_PERCENT))
                    return true;
            }
            return false;
        }

        struct FactorParts { double dps = 0, refDps = 0, ap = 0, weaponPct = 1.0, factor = 1.0; bool twoHand = false; };

        FactorParts ComputeFactor(Player* p, WeaponData const& d, WeaponCfg const& c)
        {
            FactorParts f;
            if (Item* mh = p->GetWeaponForAttack(BASE_ATTACK, true))
            {
                f.dps = mh->GetTemplate()->DPS;
                f.twoHand = mh->GetTemplate()->InventoryType == INVTYPE_2HWEAPON;
            }
            f.ap = p->GetTotalAttackPowerValue(BASE_ATTACK);
            f.refDps = Arpg::Core::ReferenceDps(d.ref, p->GetLevel(), f.twoHand);
            f.weaponPct = 1.0 + double(Arpg::Loot::EffectTotal(p, Arpg::Core::Effect::WeaponDmgPct)) / 10000.0;
            f.factor = Arpg::Core::WeaponFactor(f.dps, f.twoHand, f.ap, f.refDps, f.weaponPct, c.floorPct, c.capPct);
            return f;
        }

        // The DK whose damage this is, or null: the DK himself casting a listed spell, or his listed pet / guardian.
        Player* ScaledOwner(Unit* attacker, SpellInfo const* spell, WeaponData const& d)
        {
            if (!attacker)
                return nullptr;
            if (Player* p = attacker->ToPlayer())
                return p->GetClass() == CLASS_DEATH_KNIGHT && spell && d.spells.count(spell->Id) ? p : nullptr;
            Creature* c = attacker->ToCreature();
            if (!c || !d.creatures.count(c->GetEntry()))
                return nullptr;
            Player* owner = c->GetCharmerOrOwnerPlayerOrPlayerItself();
            return owner && owner->GetClass() == CLASS_DEATH_KNIGHT ? owner : nullptr;
        }

        template <class T> void ScaleDamage(Unit* attacker, SpellInfo const* spell, T& damage, char const* kind)
        {
            if (damage <= 0 || !attacker || Arpg::Loot::InOurDamage())
                return;
            // Cheap exits first: this runs for every hit in the world.
            if (Player* p = attacker->ToPlayer())
            {
                if (p->GetClass() != CLASS_DEATH_KNIGHT || !spell)
                    return;
            }
            else if (!attacker->ToCreature() || attacker->GetOwnerGUID().IsEmpty())
                return;
            WeaponCfg const& c = WCfg();
            if (!c.on)
                return;
            std::shared_ptr<WeaponData const> d = WData();
            Player* dk = ScaledOwner(attacker, spell, *d);
            if (!dk)
                return;
            FactorParts const f = ComputeFactor(dk, *d, c);
            T const before = damage;
            damage = T(double(damage) * f.factor + 0.5);
            if (Arpg::TestEvents::Enabled())
            {
                char buf[160];
                std::snprintf(buf, sizeof(buf), "dk weapon %s spell=%u dmg=%lld->%lld factor=%.3f", kind, spell ? spell->Id : 0,
                    (long long)before, (long long)damage, f.factor);
                Rec(dk, buf);
            }
        }

        class DkWeaponUnitScript : public UnitScript
        {
        public:
            DkWeaponUnitScript() : UnitScript("arpg_dk_weapon_scaling") { }

            void ModifySpellDamageTaken(Unit* /*target*/, Unit* attacker, int32& damage, SpellInfo const* spellInfo) override
            {
                ScaleDamage(attacker, spellInfo, damage, "spell");
            }

            void ModifyPeriodicDamageAurasTick(Unit* /*target*/, Unit* attacker, int32& damage, SpellInfo const* spellInfo) override
            {
                ScaleDamage(attacker, spellInfo, damage, "tick");
            }

            void ModifyMeleeDamage(Unit* /*target*/, Unit* attacker, uint32& damage) override
            {
                if (attacker && !attacker->ToPlayer())   // pets only: the DK's own swings already use his weapon
                    ScaleDamage(attacker, nullptr, damage, "melee");
            }
        };

        std::string LoadWeaponScaling()
        {
            auto d = std::make_shared<WeaponData>();
            if (QueryResult r = WorldDatabase.Query("SELECT level, dps_2h, dps_1h FROM arpg_weapon_ref"))
                do
                {
                    Field* f = r->Fetch();
                    d->ref.push_back({ f[0].GetUInt8(), double(f[1].GetFloat()), double(f[2].GetFloat()) });
                } while (r->NextRow());
            std::set<uint32> include, exclude;
            if (QueryResult r = WorldDatabase.Query("SELECT kind, id, mode FROM arpg_dk_weapon_scaling"))
                do
                {
                    Field* f = r->Fetch();
                    std::string const kind = f[0].GetString(), mode = f[2].GetString();
                    uint32 const id = f[1].GetUInt32();
                    if (kind == "creature" && mode == "include")
                        d->creatures.insert(id);
                    else if (kind == "spell")
                        (mode == "exclude" ? exclude : include).insert(id);
                } while (r->NextRow());
            for (uint32 i = 0; i < sSpellMgr->GetSpellInfoStoreSize(); ++i)
                if (SpellInfo const* info = sSpellMgr->GetSpellInfo(i))
                    if ((include.count(i) || (info->SpellFamilyName == SPELLFAMILY_DEATHKNIGHT && Damages(info) && !UsesWeapon(info)))
                        && !exclude.count(i))
                        d->spells.insert(i);
            std::string const out = "dk weapon: spells=" + std::to_string(d->spells.size()) + " pets=" +
                std::to_string(d->creatures.size()) + " ref_levels=" + std::to_string(d->ref.size());
            std::lock_guard<std::mutex> l(g_wLock);
            g_wData = d;
            return out;
        }
    }

    std::string LoadDeathKnight()
    {
        RestoreAll();
        std::vector<Skip> skips;
        std::map<uint32, uint32> levels;
        if (QueryResult r = WorldDatabase.Query("SELECT quest_id, then_add FROM arpg_dk_quest_skip ORDER BY ord"))
            do
            {
                Field* f = r->Fetch();
                skips.push_back({ f[0].GetUInt32(), f[1].GetUInt32() });
            } while (r->NextRow());
        std::map<uint32, uint32> taught;
        if (QueryResult r = WorldDatabase.Query("SELECT spell_id, level, spec FROM arpg_dk_spell_level"))
            do
            {
                Field* f = r->Fetch();
                levels[f[0].GetUInt32()] = f[1].GetUInt8();
                std::string const spec = f[2].GetString();
                if (spec == "all" || spec == "rune")   // spec spells come with the specialization (core)
                    taught[f[0].GetUInt32()] = f[1].GetUInt8();
            } while (r->NextRow());
        std::set<uint32> acherus;
        for (uint32 i = 0; i < sCharStartOutfitStore.GetNumRows(); ++i)
            if (CharStartOutfitEntry const* e = sCharStartOutfitStore.LookupEntry(i))
                if (e->ClassID == CLASS_DEATH_KNIGHT)
                    for (int j = 0; j < MAX_OUTFIT_ITEMS; ++j)
                        if (e->ItemID[j] > 0)
                            if (ItemTemplate const* proto = sObjectMgr->GetItemTemplate(uint32(e->ItemID[j])))
                                acherus.insert(proto->ItemId);   // gear and the level-55 food (Black Mushroom)
        {
            std::lock_guard<std::mutex> l(g_lock);
            g_skips = skips;
            g_spellLevel = levels;
            g_questTaught = taught;
            g_acherusItems = acherus;
        }
        if (!Enabled())
            return LoadWeaponScaling() + ", death knights: level 55 (off)";
        uint32 changed = 0;
        for (auto const& [spell, level] : levels)
            ForEachVariant(spell, [&](SpellInfo* info)
            {
                if (!g_levels.count(info))
                    g_levels[info] = { info->BaseLevel, info->SpellLevel };
                info->SpellLevel = level;
                info->BaseLevel = std::min(info->BaseLevel, level);   // spell scaling starts at the new level
                ++changed;
            });
        for (uint32 i = 0; i < sSkillRaceClassInfoStore.GetNumRows(); ++i)
            if (SkillRaceClassInfoEntry const* e = sSkillRaceClassInfoStore.LookupEntry(i))
                if (e->SkillID == PlateMailSkill && e->ClassMask == (1u << (CLASS_DEATH_KNIGHT - 1)))
                {
                    g_plateRow = const_cast<SkillRaceClassInfoEntry*>(e);
                    g_plateOriginal = e->ReqLevel;
                    g_plateRow->ReqLevel = PlateMailLevel;
                }
        return LoadWeaponScaling() + ", death knights: level 1, spells=" + std::to_string(levels.size()) + " (" + std::to_string(changed) +
            " infos), acherus_items=" + std::to_string(acherus.size()) + ", skips=" + std::to_string(skips.size()) + (g_plateRow ? ", plate at 40" : ", plate row not found");
    }

    void InstallDeathKnight()
    {
        ArpgHooks::ClassTaxiNodes = &ClassTaxiNodes;
        new DeathKnightPlayerScript();
        new DkWeaponUnitScript();       // m32
    }

    int RunDeathKnightQuestSkip(Player* player)
    {
        std::vector<Skip> skips;
        {
            std::lock_guard<std::mutex> l(g_lock);
            skips = g_skips;
        }
        int done = 0;
        uint32 prev = 0;   // each row needs the one before it (the chain's order)
        for (Skip const& s : skips)
        {
            Quest const* q = sObjectMgr->GetQuestTemplate(s.quest);
            if (!q)
                continue;
            if (!player->GetQuestRewardStatus(s.quest))
            {
                if (prev && !player->GetQuestRewardStatus(prev))
                    break;
                if (!player->SatisfyQuestPreviousQuest(q, false))
                    break;
                player->ArpgMarkQuestRewarded(s.quest);
                Rec(player, "dk skip quest=" + std::to_string(s.quest));
                ++done;
            }
            if (s.thenAdd)
                if (Quest const* next = sObjectMgr->GetQuestTemplate(s.thenAdd))
                    if (player->GetQuestStatus(s.thenAdd) == QUEST_STATUS_NONE && !player->GetQuestRewardStatus(s.thenAdd) &&
                        player->CanAddQuest(next, false) && player->SatisfyQuestPreviousQuest(next, false))
                    {
                        player->AddQuestAndCheckCompletion(next, nullptr);
                        Rec(player, "dk add quest=" + std::to_string(s.thenAdd));
                        ++done;
                    }
            prev = s.quest;
        }
        return done;
    }

    std::string DescribeDeathKnight(Player* player)
    {
        std::map<uint32, uint32> levels;
        std::vector<Skip> skips;
        {
            std::lock_guard<std::mutex> l(g_lock);
            levels = g_spellLevel;
            skips = g_skips;
        }
        uint32 known = 0, due = 0, early = 0;
        for (auto const& [spell, level] : levels)
        {
            bool const has = player->HasSpell(spell);
            known += has ? 1 : 0;
            due += level <= player->GetLevel() ? 1 : 0;
            early += has && level > player->GetLevel() ? 1 : 0;
        }
        std::string skipped;
        for (Skip const& s : skips)
            if (player->GetQuestRewardStatus(s.quest))
                skipped += (skipped.empty() ? "" : ",") + std::to_string(s.quest);
        return "class=" + std::to_string(player->GetClass()) + " level=" + std::to_string(player->GetLevel()) + " map=" +
            std::to_string(player->GetMapId()) + " zone=" + std::to_string(player->GetZoneId()) + " plate=" +
            (player->HasSkill(PlateMailSkill) ? "1" : "0") + " kit_known=" + std::to_string(known) + " kit_due=" +
            std::to_string(due) + " kit_early=" + std::to_string(early) + " plague_strike=" + (player->HasSpell(45462) ? "1" : "0") +
            " presence_aura=" + (player->HasAura(48266) ? "frost" : player->HasAura(48263) ? "blood" : player->HasAura(48265) ? "unholy" : "none") +
            " death_grip=" + (player->HasSpell(49576) ? "1" : "0") + " death_gate=" + (player->HasSpell(50977) ? "1" : "0") +
            " skipped=" + (skipped.empty() ? "none" : skipped) + " taxi_nodes=" + std::to_string(KnownTaxiNodes(player));
    }
}

namespace Arpg::Character
{
    std::string DescribeDkWeapon(Player* player)
    {
        WeaponCfg const& c = WCfg();
        std::shared_ptr<WeaponData const> d = WData();
        FactorParts const f = ComputeFactor(player, *d, c);
        // base = the weapon part alone (no weapon damage %, no clamp): 1 at the reference weapon
        double const base = Arpg::Core::WeaponFactor(f.dps, f.twoHand, f.ap, f.refDps, 1.0, 0, 1000);
        char buf[288];
        std::snprintf(buf, sizeof(buf), "dkweapon on=%u level=%u dps=%.1f twohand=%u ap=%.0f ref=%.1f base=%.3f weaponpct=%.2f factor=%.3f spells=%u pets=%u",
            c.on ? 1u : 0u, uint32(player->GetLevel()), f.dps, f.twoHand ? 1u : 0u, f.ap, f.refDps, base, f.weaponPct, f.factor,
            uint32(d->spells.size()), uint32(d->creatures.size()));
        return buf;
    }

    double WeaponReferenceDps(uint32 level, bool twoHand)
    {
        return Arpg::Core::ReferenceDps(WData()->ref, level, twoHand);
    }

    bool DkWeaponScales(uint32 spellId)
    {
        return WData()->spells.count(spellId) > 0;
    }
}
