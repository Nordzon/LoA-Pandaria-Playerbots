#include "World/Farm.h"

#include "ArpgConfig.h"
#include "Core/Farm.h"
#include "Scaling/WorldScaling.h"
#include "Test/TestEvents.h"

#include "Creature.h"
#include "CreatureAI.h"
#include "DatabaseEnv.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "Random.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdlib>
#include <ctime>
#include <mutex>
#include <unordered_map>

namespace Arpg::World
{
    namespace
    {
        using Core::FarmFix;
        using Core::FarmPlot;
        using Core::PlotState;

        uint32 const MaxPlots = 16;
        // arpg_farm_crop state columns, in this order (Core::PlotState Growing .. Tangled)
        PlotState const CropStates[] = { PlotState::Growing, PlotState::Ripe, PlotState::Plump, PlotState::Bursting, PlotState::Runty,
                                         PlotState::Parched, PlotState::Infested, PlotState::Wiggling, PlotState::Alluring,
                                         PlotState::Smothered, PlotState::Wild, PlotState::Tangled };
        size_t const CropStateCount = sizeof(CropStates) / sizeof(CropStates[0]);

        struct CropDef
        {
            uint32 id = 0;
            std::string name;
            uint32 seedSpell = 0, bagSpell = 0, plantCredit = 0, harvestSpell = 0, harvestPlumpSpell = 0;
            uint32 growSeconds = 0, growState = 0;                   // per-crop overrides (EZ-Gro tutorial crop); 0 = config / roll
            std::array<uint32, size_t(PlotState::Count)> entry{};   // by PlotState (crop states only)
        };
        struct Spot { uint32 map = 0; float x = 0, y = 0, z = 0, o = 0; };
        struct Unlock { uint32 kind = 0, value = 0, rank = 0, plots = 0; };
        struct EntryInfo { uint32 crop = 0; PlotState state = PlotState::Untilled; };

        struct Pest { uint32 owner = 0; uint32 plot = 0; };

        struct CharFarm
        {
            bool loaded = false;
            std::array<FarmPlot, MaxPlots> plots{};
            std::array<ObjectGuid, MaxPlots> summon{};     // plot creature shown now (empty = not shown)
            uint32 extraPlots = 0;                         // GM ".arpg farm unlock" on top of the earned plots
            uint32 nextTickMs = 0;
            bool present = false;                          // the plots are summoned
        };

        std::mutex g_lock;
        std::vector<CropDef> g_crops;                      // index = crop id - 1
        std::array<Spot, MaxPlots> g_spots{};
        uint32 g_spotCount = 0;
        std::vector<Unlock> g_unlocks;
        std::unordered_map<uint32, uint32> g_bySeed;        // seed or bag spell -> crop id
        std::unordered_map<uint32, EntryInfo> g_byEntry;    // creature entry of a crop state -> crop + state
        std::unordered_map<uint32, CharFarm> g_farms;       // character guid -> farm
        std::unordered_map<ObjectGuid, Pest> g_pests;       // summoned pest -> plot it sits on
        thread_local ObjectGuid t_castPlot;                 // GM ".arpg farm cast": the plot creature the cast is meant for

        uint64 Now() { return uint64(time(nullptr)); }

        CropDef const* Crop(uint32 id) { return id >= 1 && id <= g_crops.size() ? &g_crops[id - 1] : nullptr; }

        // Caller holds g_lock. Config rules, with the crop's own grow time / fixed outcome on top.
        Core::FarmRules Rules(uint32 crop)
        {
            M9Settings const& m = sArpgConfig.Get().m9;
            Core::FarmRules r;
            r.growSeconds = m.farmGrowMinutes * 60;
            r.problemPct = m.farmProblemPct;
            r.burstingPct = m.farmBurstingPct;
            r.plumpPct = m.farmPlumpPct;
            r.runtyPct = m.farmRuntyPct;
            if (CropDef const* c = Crop(crop))
            {
                if (c->growSeconds)
                    r.growSeconds = c->growSeconds;
                r.forcedState = uint8(c->growState);
            }
            return r;
        }

        uint32 EntryFor(FarmPlot const& p)
        {
            M9Settings const& m = sArpgConfig.Get().m9;
            switch (p.state)
            {
                case PlotState::Untilled: return m.farmUntilledEntry;
                case PlotState::Occupied: return m.farmOccupiedEntry;
                case PlotState::Tilled:   return m.farmTilledEntry;
                default:
                    if (CropDef const* c = Crop(p.crop))
                        return c->entry[size_t(p.state)];
                    return m.farmTilledEntry;
            }
        }

        // Caller holds g_lock.
        CharFarm& FarmOf(uint32 guid)
        {
            CharFarm& f = g_farms[guid];
            if (!f.loaded)
            {
                f.loaded = true;
                if (QueryResult r = CharacterDatabase.PQuery("SELECT plot, state, crop, planted_at FROM character_arpg_farm_plot WHERE guid = %u", guid))
                    do
                    {
                        Field* fl = r->Fetch();
                        uint32 plot = fl[0].GetUInt8();
                        if (plot >= MaxPlots || !Core::IsValidState(fl[1].GetUInt8()))
                            continue;
                        f.plots[plot].state = PlotState(fl[1].GetUInt8());
                        f.plots[plot].crop = fl[2].GetUInt8();
                        f.plots[plot].plantedAt = fl[3].GetUInt64();
                    } while (r->NextRow());
            }
            return f;
        }

        void Save(uint32 guid, uint32 plot, FarmPlot const& p)
        {
            if (p.state == PlotState::Untilled)
                CharacterDatabase.PExecute("DELETE FROM character_arpg_farm_plot WHERE guid = %u AND plot = %u", guid, plot);
            else
                CharacterDatabase.PExecute("REPLACE INTO character_arpg_farm_plot (guid, plot, state, crop, planted_at) VALUES (%u, %u, %u, %u, " UI64FMTD ")",
                    guid, plot, uint32(p.state), p.crop, p.plantedAt);
        }

        uint32 PlotsOf(Player* player, CharFarm const& f)
        {
            std::vector<uint32> earned;
            for (Unlock const& u : g_unlocks)
            {
                bool got = u.kind == 0 ? player->GetQuestRewardStatus(u.value)
                         : u.kind == 2 ? player->GetQuestStatus(u.value) == QUEST_STATUS_INCOMPLETE ||
                                             player->GetQuestStatus(u.value) == QUEST_STATUS_COMPLETE   // tutorial: while in the log
                                       : uint32(player->GetReputationRank(u.value)) >= u.rank;
                if (got)
                    earned.push_back(u.plots);
            }
            earned.push_back(f.extraPlots);
            uint32 n = Core::PlotsUnlocked(sArpgConfig.Get().m9.farmStartPlots, earned);
            return std::min(n, g_spotCount);
        }

        bool OnRanch(Player* player)
        {
            M9Settings const& m = sArpgConfig.Get().m9;
            return m.farmEnabled && player->IsInWorld() && player->GetAreaId() == m.farmArea && g_spotCount &&
                   player->GetMapId() == g_spots[0].map;
        }

        // Caller holds g_lock. Shows plot `i` as its current state (replaces what is shown).
        void Show(Player* player, CharFarm& f, uint32 i)
        {
            if (Creature* old = f.summon[i].IsEmpty() ? nullptr : ObjectAccessor::GetCreature(*player, f.summon[i]))
                old->DespawnOrUnsummon();
            f.summon[i].Clear();
            uint32 entry = EntryFor(f.plots[i]);
            if (!entry || !sObjectMgr->GetCreatureTemplate(entry))
                return;
            Spot const& s = g_spots[i];
            if (TempSummon* c = player->SummonCreature(entry, s.x, s.y, s.z, s.o, TEMPSUMMON_MANUAL_DESPAWN, 0ms, player->GetGUID()))
            {
                c->SetFacingTo(s.o);
                f.summon[i] = c->GetGUID();
            }
        }

        void HideAll(Player* player, CharFarm& f)
        {
            for (uint32 i = 0; i < MaxPlots; ++i)
                if (!f.summon[i].IsEmpty())
                {
                    if (Creature* c = ObjectAccessor::GetCreature(*player, f.summon[i]))
                        c->DespawnOrUnsummon();
                    f.summon[i].Clear();
                }
            f.present = false;
        }

        // Caller holds g_lock. Grows due crops; true for each plot that changed (shown again if present).
        void Grow(Player* player, CharFarm& f, uint32 guid, bool show)
        {
            uint64 const now = Now();
            for (uint32 i = 0; i < MaxPlots; ++i)
                if (Core::Advance(f.plots[i], now, Rules(f.plots[i].crop), urand(0, 99), urand(0, 1000)))
                {
                    Save(guid, i, f.plots[i]);
                    if (show && f.present)
                        Show(player, f, i);
                }
        }

        // Caller holds g_lock. Summons / removes the plots as the character arrives / leaves.
        void Refresh(Player* player)
        {
            uint32 const guid = player->GetGUID().GetCounter();
            CharFarm& f = FarmOf(guid);
            if (!OnRanch(player))
            {
                if (f.present)
                    HideAll(player, f);
                return;
            }
            Grow(player, f, guid, true);
            if (f.present)
                return;
            uint32 const n = PlotsOf(player, f);
            for (uint32 i = 0; i < n; ++i)
                Show(player, f, i);
            f.present = true;
            Arpg::TestEvents::Record(guid, "farm shown plots=" + std::to_string(n));
        }

        // Caller holds g_lock. Which plot of `player` is this creature (or -1)?
        int PlotOf(Player* player, Creature* c)
        {
            if (!c)
                return -1;
            auto it = g_farms.find(player->GetGUID().GetCounter());
            if (it == g_farms.end())
                return -1;
            for (uint32 i = 0; i < MaxPlots; ++i)
                if (it->second.summon[i] == c->GetGUID())
                    return int(i);
            return -1;
        }

        void SummonPest(Player* player, Creature* at, uint32 entry, uint32 plot)
        {
            if (!entry)
                return;
            Position pos = at->GetPosition();
            pos.m_positionX += 2.0f;
            if (TempSummon* pest = player->SummonCreature(entry, pos, TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, 60000ms, 0, player->GetGUID()))
            {
                pest->SetFaction(14);
                pest->SetLevel(player->GetLevel());
                pest->UpdateAllStats();
                pest->SetFullHealth();
                pest->AI()->AttackStart(player);
                g_pests[pest->GetGUID()] = { player->GetGUID().GetCounter(), plot };
            }
        }

        // Caller holds g_lock. The plot was hit by a farm spell: do what that spell means for its state.
        bool Act(Player* player, uint32 plot, uint32 spellId, Creature* target, std::string& out)
        {
            uint32 const guid = player->GetGUID().GetCounter();
            CharFarm& f = FarmOf(guid);
            FarmPlot& p = f.plots[plot];
            M9Settings const& m = sArpgConfig.Get().m9;
            bool changed = false;
            auto seed = g_bySeed.find(spellId);
            if (spellId == m.farmTillSpell)
            {
                changed = Core::Till(p);
                if (changed && m.farmTillCredit)
                    player->KilledMonsterCredit(m.farmTillCredit);   // Learn and Grow II "Soil Tilled" (only counts with the quest)
            }
            else if (seed != g_bySeed.end())
            {
                changed = Core::Plant(p, seed->second, Now());
                if (changed)
                    if (CropDef const* c = Crop(seed->second))
                        if (c->plantCredit)
                            player->KilledMonsterCredit(c->plantCredit);
            }
            else if (spellId == m.farmWaterSpell)
                changed = Core::ApplyFix(p, FarmFix::Water);
            else if (spellId == m.farmSpraySpell)
                changed = Core::ApplyFix(p, FarmFix::Spray);
            else if (spellId == m.farmGrabSpell || spellId == m.farmGuardSpell)
            {
                FarmFix const need = Core::FixFor(p.state);
                if (need == FarmFix::Pull)
                    changed = Core::ApplyFix(p, FarmFix::Pull);
                else if (need == FarmFix::Kill && target)
                {
                    uint32 pest = p.state == PlotState::Alluring ? m.farmHawkEntry
                                : p.state == PlotState::Occupied ? m.farmSquatterEntry : m.farmVirmenEntry;
                    if (p.state == PlotState::Wild)
                        changed = Core::ApplyFix(p, FarmFix::Kill);   // the wild crop gives in after a tug
                    else
                    {
                        SummonPest(player, target, pest, plot);
                        out = "pest " + std::to_string(pest);
                        return true;
                    }
                }
            }
            else
            {
                for (CropDef const& c : g_crops)
                    if (spellId == c.harvestSpell || spellId == c.harvestPlumpSpell)
                    {
                        Core::HarvestPlan h = Core::Harvest(p);
                        changed = h.ok;
                        if (h.ok && h.casts > 1)
                            for (uint32 k = 1; k < h.casts; ++k)
                                player->CastSpell(player, c.harvestPlumpSpell, true);   // Bursting: one more plump harvest
                        break;
                    }
            }
            out = "plot=" + std::to_string(plot) + " state=" + std::to_string(uint32(p.state)) + " crop=" + std::to_string(p.crop) +
                  (changed ? "" : " unchanged");
            if (!changed)
                return false;
            Save(guid, plot, p);
            if (f.present)
                Show(player, f, plot);
            Arpg::TestEvents::Record(guid, "farm spell=" + std::to_string(spellId) + " " + out);
            return true;
        }

        // One spell script for every farm spell (seeds, bags, till, tools, harvest). Bound to the cast, not an effect: the
        // retail spells have different effects (dummy, script, loot, credit) and some none on the plot. The explicit target
        // (clicked / targeted plot creature) decides; a seed bag plants every tilled plot of the caster within BagRange.
        class spell_arpg_farm : public SpellScript
        {
            PrepareSpellScript(spell_arpg_farm);

            void HandleAfterCast()
            {
                Unit* caster = GetOriginalCaster() ? GetOriginalCaster() : GetCaster();
                Player* player = caster ? caster->ToPlayer() : nullptr;
                if (!player)
                    return;
                uint32 const spellId = GetSpellInfo()->Id;
                Unit* expl = GetExplTargetUnit();
                Creature* target = expl ? expl->ToCreature() : nullptr;
                std::lock_guard<std::mutex> l(g_lock);
                auto seed = g_bySeed.find(spellId);
                CropDef const* crop = seed != g_bySeed.end() ? Crop(seed->second) : nullptr;
                if (crop && crop->bagSpell == spellId)
                {
                    auto it = g_farms.find(player->GetGUID().GetCounter());
                    if (it == g_farms.end())
                        return;
                    WorldLocation const* dest = GetExplTargetDest();
                    Position const at = dest ? Position(*dest) : (target ? target->GetPosition() : player->GetPosition());
                    for (uint32 i = 0; i < MaxPlots; ++i)
                    {
                        if (it->second.plots[i].state != PlotState::Tilled || it->second.summon[i].IsEmpty())
                            continue;
                        Creature* c = ObjectAccessor::GetCreature(*player, it->second.summon[i]);
                        if (c && c->GetExactDist(&at) <= sArpgConfig.Get().m9.farmBagRange)
                        {
                            std::string out;
                            Act(player, i, spellId, c, out);
                        }
                    }
                    return;
                }
                // Tools like the watering can / bug sprayer aim at a spot, not a unit: then the GM hint, the player's
                // selected plot, or the caster's nearest shown plot within BagRange.
                int plot = PlotOf(player, target);
                auto pick = [&](ObjectGuid g)
                {
                    if (plot >= 0 || g.IsEmpty())
                        return;
                    if (Creature* c = ObjectAccessor::GetCreature(*player, g))
                        if ((plot = PlotOf(player, c)) >= 0)
                            target = c;
                };
                pick(t_castPlot);
                pick(player->GetTarget());
                if (plot < 0)
                {
                    auto it = g_farms.find(player->GetGUID().GetCounter());
                    float best = sArpgConfig.Get().m9.farmBagRange;
                    if (it != g_farms.end())
                        for (uint32 i = 0; i < MaxPlots; ++i)
                            if (Creature* c = it->second.summon[i].IsEmpty() ? nullptr : ObjectAccessor::GetCreature(*player, it->second.summon[i]))
                                if (c->GetExactDist(player) <= best)
                                {
                                    best = c->GetExactDist(player);
                                    plot = int(i);
                                    target = c;
                                }
                }
                if (plot < 0)
                    return;
                std::string out;
                Act(player, uint32(plot), spellId, target, out);
            }

            void Register() override
            {
                AfterCast += SpellCastFn(spell_arpg_farm::HandleAfterCast);
            }
        };

        class ArpgFarmPlayerScript : public PlayerScript
        {
        public:
            ArpgFarmPlayerScript() : PlayerScript("arpg_farm") { }

            void OnUpdate(Player* player, uint32 /*diff*/) override
            {
                if (!Arpg::Scaling::IsRealPlayer(player))
                    return;
                M9Settings const& m = sArpgConfig.Get().m9;
                uint32 const nowMs = getMSTime();
                std::lock_guard<std::mutex> l(g_lock);
                auto it = g_farms.find(player->GetGUID().GetCounter());
                bool const known = it != g_farms.end();
                if (!known && (!m.farmEnabled || player->GetAreaId() != m.farmArea))
                    return;   // never been to the ranch this session: nothing to do
                CharFarm& f = known ? it->second : FarmOf(player->GetGUID().GetCounter());
                if (nowMs < f.nextTickMs)
                    return;
                f.nextTickMs = nowMs + m.farmUpdateSeconds * 1000;
                Refresh(player);
            }

            void OnLogout(Player* player) override
            {
                std::lock_guard<std::mutex> l(g_lock);
                auto it = g_farms.find(player->GetGUID().GetCounter());
                if (it == g_farms.end())
                    return;
                HideAll(player, it->second);
                g_farms.erase(it);
            }

            void OnCreatureKill(Player* killer, Creature* killed) override
            {
                if (!killer || !killed)
                    return;
                std::lock_guard<std::mutex> l(g_lock);
                auto it = g_pests.find(killed->GetGUID());
                if (it == g_pests.end())
                    return;
                Pest const pest = it->second;
                g_pests.erase(it);
                Player* owner = ObjectAccessor::FindPlayerByLowGUID(pest.owner);
                if (!owner)
                    return;
                CharFarm& f = FarmOf(pest.owner);
                if (Core::ApplyFix(f.plots[pest.plot], FarmFix::Kill))
                {
                    Save(pest.owner, pest.plot, f.plots[pest.plot]);
                    if (f.present)
                        Show(owner, f, pest.plot);
                    Arpg::TestEvents::Record(pest.owner, "farm pest killed plot=" + std::to_string(pest.plot));
                }
            }
        };

        char const* StateName(PlotState s)
        {
            static char const* const names[] = { "untilled", "occupied", "tilled", "growing", "ripe", "plump", "bursting", "runty",
                                                 "parched", "infested", "wiggling", "alluring", "smothered", "wild", "tangled" };
            return uint32(s) < uint32(PlotState::Count) ? names[uint32(s)] : "?";
        }

        PlotState StateFromName(std::string const& n, bool& ok)
        {
            for (uint32 i = 0; i < uint32(PlotState::Count); ++i)
                if (n == StateName(PlotState(i)))
                {
                    ok = true;
                    return PlotState(i);
                }
            ok = false;
            return PlotState::Untilled;
        }

        uint32 CropByName(std::string const& n)
        {
            uint32 id = uint32(std::strtoul(n.c_str(), nullptr, 10));
            if (Crop(id))
                return id;
            for (CropDef const& c : g_crops)
            {
                std::string a = c.name;
                for (char& ch : a)
                    ch = ch == ' ' ? '-' : char(std::tolower(uint8(ch)));
                if (a == n)
                    return c.id;
            }
            return 0;
        }
    }

    std::string LoadFarmData()
    {
        std::vector<CropDef> crops;
        std::unordered_map<uint32, uint32> bySeed;
        std::unordered_map<uint32, EntryInfo> byEntry;
        if (QueryResult r = WorldDatabase.Query("SELECT crop_id, name, seed_spell, bag_spell, plant_credit, harvest_spell, harvest_plump_spell, "
            "growing, ripe, plump, bursting, runty, parched, infested, wiggling, alluring, smothered, wild, tangled, grow_seconds, grow_state FROM arpg_farm_crop ORDER BY crop_id"))
            do
            {
                Field* f = r->Fetch();
                CropDef c;
                c.id = f[0].GetUInt8();
                c.name = f[1].GetString();
                c.seedSpell = f[2].GetUInt32();
                c.bagSpell = f[3].GetUInt32();
                c.plantCredit = f[4].GetUInt32();
                c.harvestSpell = f[5].GetUInt32();
                c.harvestPlumpSpell = f[6].GetUInt32();
                for (size_t k = 0; k < CropStateCount; ++k)
                {
                    c.entry[size_t(CropStates[k])] = f[7 + k].GetUInt32();
                    byEntry.emplace(f[7 + k].GetUInt32(), EntryInfo{ c.id, CropStates[k] });   // first crop wins (EZ-Gro reuses cabbage)
                }
                c.growSeconds = f[7 + CropStateCount].GetUInt32();
                c.growState = f[8 + CropStateCount].GetUInt8();
                if (c.id != crops.size() + 1)
                    continue;   // ids must be 1..n without gaps
                bySeed[c.seedSpell] = c.id;
                if (c.bagSpell)
                    bySeed[c.bagSpell] = c.id;
                crops.push_back(c);
            } while (r->NextRow());
        std::array<Spot, MaxPlots> spots{};
        uint32 spotCount = 0;
        if (QueryResult r = WorldDatabase.Query("SELECT plot, map, x, y, z, o FROM arpg_farm_plot_pos ORDER BY plot"))
            do
            {
                Field* f = r->Fetch();
                uint32 plot = f[0].GetUInt8();
                if (plot != spotCount || plot >= MaxPlots)
                    continue;
                spots[plot] = { f[1].GetUInt16(), f[2].GetFloat(), f[3].GetFloat(), f[4].GetFloat(), f[5].GetFloat() };
                ++spotCount;
            } while (r->NextRow());
        std::vector<Unlock> unlocks;
        if (QueryResult r = WorldDatabase.Query("SELECT kind, value, `rank`, plots FROM arpg_farm_unlock ORDER BY id"))
            do
            {
                Field* f = r->Fetch();
                unlocks.push_back({ f[0].GetUInt8(), f[1].GetUInt32(), f[2].GetUInt8(), f[3].GetUInt8() });
            } while (r->NextRow());
        std::lock_guard<std::mutex> l(g_lock);
        g_crops = crops;
        g_bySeed = bySeed;
        g_byEntry = byEntry;
        g_spots = spots;
        g_spotCount = spotCount;
        g_unlocks = unlocks;
        return "farm crops=" + std::to_string(crops.size()) + " plots=" + std::to_string(spotCount);
    }

    void InstallFarm()
    {
        RegisterSpellScript(spell_arpg_farm);
        new ArpgFarmPlayerScript();
    }

    bool FarmCommand(Player* player, std::vector<std::string> const& a, std::string& out)
    {
        std::unique_lock<std::mutex> l(g_lock);
        uint32 const guid = player->GetGUID().GetCounter();
        CharFarm& f = FarmOf(guid);
        std::string const op = a.empty() ? "status" : a[0];
        auto plotArg = [&](size_t i, uint32& plot) -> bool
        {
            if (a.size() <= i)
                return false;
            plot = uint32(std::strtoul(a[i].c_str(), nullptr, 10));
            return plot < MaxPlots;
        };
        auto after = [&](uint32 plot)
        {
            Save(guid, plot, f.plots[plot]);
            if (f.present)
                Show(player, f, plot);
        };
        uint32 plot = 0;
        if (op == "status")
        {
            std::string s = "farm plots=" + std::to_string(PlotsOf(player, f)) + " shown=" + std::to_string(f.present ? 1 : 0) +
                            " onranch=" + std::to_string(OnRanch(player) ? 1 : 0);
            for (uint32 i = 0; i < MaxPlots; ++i)
                if (f.plots[i].state != PlotState::Untilled || i < PlotsOf(player, f))
                {
                    s += " | " + std::to_string(i) + ":" + StateName(f.plots[i].state);
                    if (CropDef const* c = Crop(f.plots[i].crop))
                        s += "/" + c->name;
                    if (uint32 w = Core::SecondsToGrown(f.plots[i], Now(), Rules(f.plots[i].crop)))
                        s += "/" + std::to_string(w) + "s";
                }
            out = s;
            return true;
        }
        if (op == "unlock" && a.size() == 2)
        {
            f.extraPlots = uint32(std::strtoul(a[1].c_str(), nullptr, 10));
            HideAll(player, f);
            f.nextTickMs = 0;
            Refresh(player);
            out = "farm unlock extra=" + std::to_string(f.extraPlots) + " plots=" + std::to_string(PlotsOf(player, f));
            return true;
        }
        if (op == "reset")
        {
            HideAll(player, f);
            f.plots = {};
            f.extraPlots = 0;
            CharacterDatabase.PExecute("DELETE FROM character_arpg_farm_plot WHERE guid = %u", guid);
            out = "farm reset";
            return true;
        }
        if (op == "show")
        {
            f.nextTickMs = 0;
            Refresh(player);
            out = "farm shown=" + std::to_string(f.present ? 1 : 0);
            return true;
        }
        if (!plotArg(1, plot))
        {
            out = "usage: status | unlock <n> | reset | show | set <plot> <state> [crop] | grow <plot> [ago_s] | cast <plot> <spell> | entry <plot>";
            return false;
        }
        FarmPlot& p = f.plots[plot];
        if (op == "set" && a.size() >= 3)
        {
            bool ok = false;
            PlotState st = StateFromName(a[2], ok);
            if (!ok)
            {
                out = "unknown state " + a[2];
                return false;
            }
            p.state = st;
            p.crop = a.size() >= 4 ? CropByName(a[3]) : (Core::HasCrop(st) ? (p.crop ? p.crop : 1) : 0);
            p.plantedAt = Now();
            after(plot);
            out = "farm set plot=" + std::to_string(plot) + " state=" + StateName(p.state) + " crop=" + std::to_string(p.crop);
            return true;
        }
        if (op == "grow")
        {
            // Make the crop due (planted `ago` seconds earlier, default the grow time) and roll it now; optional forced outcome.
            uint32 ago = a.size() >= 3 ? uint32(std::strtoul(a[2].c_str(), nullptr, 10)) : Rules(p.crop).growSeconds;
            if (p.state != PlotState::Growing)
            {
                out = std::string("error: plot is ") + StateName(p.state);
                return false;
            }
            p.plantedAt = Now() - ago;
            bool changed = Core::Advance(p, Now(), Rules(p.crop), urand(0, 99), urand(0, 1000));
            if (changed)
                after(plot);
            out = "farm grow plot=" + std::to_string(plot) + " state=" + StateName(p.state);
            return true;
        }
        if (op == "entry")
        {
            Creature* c = f.summon[plot].IsEmpty() ? nullptr : ObjectAccessor::GetCreature(*player, f.summon[plot]);
            out = "farm entry plot=" + std::to_string(plot) + " entry=" + std::to_string(c ? c->GetEntry() : 0) +
                  " want=" + std::to_string(EntryFor(p)) + " private=" + std::to_string(c && c->GetPrivateObjectOwner() == player->GetGUID() ? 1 : 0);
            return true;
        }
        if (op == "cast" && a.size() >= 3)
        {
            // The character casts `spell` at the plot creature (triggered), like the click / item would.
            uint32 spell = uint32(std::strtoul(a[2].c_str(), nullptr, 10));
            Creature* c = f.summon[plot].IsEmpty() ? nullptr : ObjectAccessor::GetCreature(*player, f.summon[plot]);
            if (!c)
            {
                out = "error: plot not shown (not on the ranch / not unlocked)";
                return false;
            }
            if (!sSpellMgr->GetSpellInfo(spell))
            {
                out = "error: no spell";
                return false;
            }
            std::string before = StateName(p.state);
            l.unlock();   // the spell script takes the lock
            t_castPlot = c->GetGUID();
            player->SetOrientation(player->GetAngle(c));   // tools are cones in front of the caster
            player->CastSpell(c, spell, true);
            t_castPlot.Clear();
            l.lock();
            out = "farm cast plot=" + std::to_string(plot) + " spell=" + std::to_string(spell) + " " + before + "->" + StateName(p.state);
            return true;
        }
        out = "unknown op " + op;
        return false;
    }
}
