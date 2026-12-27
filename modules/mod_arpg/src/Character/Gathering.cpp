#include "Character/Gathering.h"
#include "Character/LevelNodes.h"

#include "ArpgConfig.h"
#include "Core/Gathering.h"
#include "Scaling/WorldScaling.h"
#include "Test/TestEvents.h"

#include "ArpgHooks.h"
#include "Chat.h"
#include "Creature.h"
#include "DatabaseEnv.h"
#include "DBCStores.h"
#include "Item.h"
#include "GameObjectData.h"
#include "LootMgr.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "ObjectAccessor.h"
#include "ScriptMgr.h"
#include "Random.h"
#include "SharedDefines.h"
#include "Timer.h"

#include <mutex>
#include <unordered_map>
#include <vector>

namespace Arpg::Character
{
    namespace
    {
        uint32 const SpellDisenchant = 13262;

        struct NodeType
        {
            uint32 entry = 0;
            uint32 skill = 0;       // SKILL_HERBALISM / SKILL_MINING
            int32 required = 0;     // Lock.dbc skill
            uint32 lootId = 0;
            uint32 spawns = 0;
        };

        // Leather by skinning bracket (Core::LeatherBracket): Light, Medium, Heavy, Thick, Rugged, Knothide, Borean, Savage, Exotic.
        // 33568 Borean Leather (was 33470 = Frostweave Cloth until 2026-12-01)
        uint32 const Leather[] = { 2318, 2319, 4234, 4304, 8170, 21887, 33568, 52976, 72120 };
        struct NextTier { uint32 item; int minLevel; };
        std::unordered_map<uint32, NextTier> g_nextTier;   // arpg_gather_next_tier (m10b)

        std::mutex g_lock;
        std::unordered_map<uint32, uint32> g_lastNotice;     // player guid -> getMSTime of the last notice
        std::unordered_map<uint32, NodeType> g_nodes;         // gameobject entry -> herb / ore node
        std::unordered_map<uint32, std::vector<NodeType>> g_bySkill;
        // Skinning catch-up (owner 2026-11-28 "requires skinning 110"): the client refuses a corpse above your skill itself,
        // so a skinnable corpse's level drops to the highest your Skinning allows; its real level is kept for the leather.
        struct PendingSkin { uint64 creature; uint32 at; };
        std::unordered_map<uint32, std::vector<PendingSkin>> g_pendingSkin;   // player guid -> corpses to lower
        std::unordered_map<uint64, uint8> g_skinOriginal;                      // creature guid -> level before lowering

        bool NodeOf(uint32 entry, NodeType& out)
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto it = g_nodes.find(entry);
            if (it == g_nodes.end())
                return false;
            out = it->second;
            return true;
        }

        // m10d: no "try again" failures on skinning for real players (bots keep the core rule).
        bool GatherCanFail(Unit* caster, uint32 /*skillId*/)
        {
            Player* p = caster ? caster->ToPlayer() : nullptr;
            return !(sArpgConfig.Get().m9.gatherNoFail && p && Arpg::Scaling::IsRealPlayer(p));
        }

        bool GatherUnderskilled(Unit* caster, uint32 skillId, int32 skillValue, int32 reqSkillValue)
        {
            if (!caster)
                return false;
            Player* p = caster->ToPlayer();
            if (skillId == SKILL_ENCHANTING)
            {
                // m25 (owner 2026-12-10): disenchant any item; below its requirement DisenchantLootId gives your skill's materials.
                if (!p || !sArpgConfig.Get().m9.disenchantAnySkill || !p->HasSkill(SKILL_ENCHANTING))
                    return false;
                Arpg::TestEvents::Record(p->GetGUID().GetCounter(), "disenchant underskilled have=" + std::to_string(skillValue) +
                    " need=" + std::to_string(reqSkillValue));
                return true;
            }
            if (!sArpgConfig.Get().m9.gatherAnySkill)
                return false;
            if (!p || (skillId != SKILL_HERBALISM && skillId != SKILL_MINING && skillId != SKILL_FISHING && skillId != SKILL_SKINNING))
                return false;
            if (!p->HasSkill(skillId))
                return false;   // you still need the profession itself
            bool say = false;
            {
                std::lock_guard<std::mutex> l(g_lock);
                uint32& last = g_lastNotice[p->GetGUID().GetCounter()];
                if (last == 0 || getMSTimeDiff(last, getMSTime()) > 5000)
                {
                    last = getMSTime();
                    say = true;
                }
            }
            if (say)
            {
                if (skillId == SKILL_FISHING)
                    ChatHandler(p->GetSession()).PSendSysMessage("|cffff8800Above your skill (needs %d, you have %d):|r no catch, but you learn from it.",
                        reqSkillValue, skillValue);
                else
                    ChatHandler(p->GetSession()).PSendSysMessage("|cffff8800Above your skill (needs %d, you have %d):|r you get materials of your level and learn from it.",
                        reqSkillValue, skillValue);
            }
            // Every time (the chat notice above is throttled to once per 5 s; tests read this event).
            Arpg::TestEvents::Record(p->GetGUID().GetCounter(), "gather underskilled skill=" + std::to_string(skillId) +
                " have=" + std::to_string(skillValue) + " need=" + std::to_string(reqSkillValue));
            return true;
        }

        // Wider recipe ranges (owner 2026-11-28: "one recipe to jump several skill levels"): yellow and grey thresholds later.
        void CraftSkillRange(Player* /*player*/, uint32 spellId, uint32& yellow, uint32& grey)
        {
            M9Settings const& s = sArpgConfig.Get().m9;
            // m25 (owner 2026-12-10: "grant skills at any point"): every disenchant is orange, so it always gives the skill-up.
            if (spellId == SpellDisenchant && s.disenchantAlwaysSkillUp)
            {
                yellow = grey = 10000;
                return;
            }
            if (yellow)
                yellow += s.craftYellowExtend;
            if (grey)
                grey += s.craftGreyExtend;
        }
    }

    std::string LoadGatherNodes()
    {
        {
            std::unordered_map<uint32, NextTier> next;
            if (QueryResult r = WorldDatabase.Query("SELECT item_id, next_item_id, min_level FROM arpg_gather_next_tier"))
                do
                {
                    Field* f = r->Fetch();
                    next[f[0].GetUInt32()] = { f[1].GetUInt32(), int(f[2].GetUInt8()) };
                } while (r->NextRow());
            std::lock_guard<std::mutex> l(g_lock);
            g_nextTier = std::move(next);
        }
        std::unordered_map<uint32, uint32> spawns;
        if (QueryResult r = WorldDatabase.Query("SELECT id, COUNT(*) FROM gameobject GROUP BY id"))
            do
            {
                Field* f = r->Fetch();
                spawns[f[0].GetUInt32()] = uint32(f[1].GetUInt64());
            } while (r->NextRow());
        std::unordered_map<uint32, NodeType> nodes;
        std::unordered_map<uint32, std::vector<NodeType>> bySkill;
        for (auto const& kv : *sObjectMgr->GetGameObjectTemplates())
        {
            GameObjectTemplate const& go = kv.second;
            if (go.type != GAMEOBJECT_TYPE_CHEST || !go.chest.lockId || !go.chest.lootId)
                continue;
            LockEntry const* lock = sLockStore.LookupEntry(go.chest.lockId);
            if (!lock)
                continue;
            for (uint8 j = 0; j < MAX_LOCK_CASE; ++j)
            {
                if (lock->Type[j] != LOCK_KEY_SKILL || (lock->Index[j] != LOCKTYPE_HERBALISM && lock->Index[j] != LOCKTYPE_MINING))
                    continue;
                NodeType n;
                n.entry = go.entry;
                n.skill = lock->Index[j] == LOCKTYPE_HERBALISM ? SKILL_HERBALISM : SKILL_MINING;
                n.required = int32(lock->Skill[j]);
                n.lootId = go.chest.lootId;
                auto sp = spawns.find(go.entry);
                n.spawns = sp == spawns.end() ? 0 : sp->second;
                nodes[go.entry] = n;
                // Only real, spawned node types are catch-up sources. Quest objects share the herb lock but give no experience
                // (2026-12-27: Tear of Tilloa, a quest item, was the pick below Herbalism 15 = an empty loot window).
                if (n.spawns > 0 && go.chest.xpLevel > 0)
                    bySkill[n.skill].push_back(n);
                break;
            }
        }
        size_t herbs = bySkill[SKILL_HERBALISM].size(), ores = bySkill[SKILL_MINING].size();
        std::lock_guard<std::mutex> l(g_lock);
        g_nodes = std::move(nodes);
        g_bySkill = std::move(bySkill);
        return "gather nodes herb=" + std::to_string(herbs) + " ore=" + std::to_string(ores);
    }

    class ArpgGatheringPlayerScript : public PlayerScript
    {
    public:
        ArpgGatheringPlayerScript() : PlayerScript("arpg_gathering") { }

        void OnCreatureKill(Player* killer, Creature* killed) override
        {
            if (!sArpgConfig.Get().m9.gatherAnySkill || !killer || !killed || !killer->HasSkill(SKILL_SKINNING) ||
                !killed->GetCreatureTemplate()->SkinLootId || killed->GetCreatureTemplate()->GetRequiredLootSkill() != SKILL_SKINNING)
                return;
            std::lock_guard<std::mutex> l(g_lock);
            g_pendingSkin[killer->GetGUID().GetCounter()].push_back({ killed->GetGUID().GetRawValue(), getMSTime() });
        }

        // Half a second after the kill (every other kill hook has run): lower the corpse for the client's skinning check.
        void OnUpdate(Player* player, uint32 /*diff*/) override
        {
            std::vector<PendingSkin> due;
            {
                std::lock_guard<std::mutex> l(g_lock);
                auto it = g_pendingSkin.find(player->GetGUID().GetCounter());
                if (it == g_pendingSkin.end() || it->second.empty())
                    return;
                std::vector<PendingSkin> keep;
                for (PendingSkin const& p : it->second)
                    (getMSTimeDiff(p.at, getMSTime()) >= 500 ? due : keep).push_back(p);
                it->second = std::move(keep);
            }
            int32 const skill = int32(player->GetSkillValue(SKILL_SKINNING));
            for (PendingSkin const& p : due)
            {
                Creature* c = ObjectAccessor::GetCreature(*player, ObjectGuid(p.creature));
                if (!c || c->IsAlive())
                    continue;
                int32 const allowed = Arpg::Core::SkinnableLevel(skill);
                if (int32(c->GetLevel()) <= allowed)
                    continue;
                {
                    std::lock_guard<std::mutex> l(g_lock);
                    if (g_skinOriginal.size() > 5000)
                        g_skinOriginal.clear();
                    g_skinOriginal[p.creature] = uint8(c->GetLevel());
                }
                Arpg::TestEvents::Record(player->GetGUID().GetCounter(), "skin corpse lowered from=" + std::to_string(c->GetLevel()) +
                    " to=" + std::to_string(allowed) + " skill=" + std::to_string(skill));
                c->SetLevel(uint8(allowed));
            }
        }
    };

    uint32 DisenchantLootId(Player* player, Item* item, uint32 lootId)
    {
        if (!player || !item || !sArpgConfig.Get().m9.disenchantAnySkill)
            return lootId;
        ItemTemplate const* t = item->GetTemplate();
        int32 const skill = player->GetSkillValue(SKILL_ENCHANTING);
        if (!t || int32(t->RequiredDisenchantSkill) <= skill)
            return lootId;
        // The best ItemDisenchantLoot row the skill allows: same class, the item's quality first (then lower, down to green),
        // highest requirement, then highest item level. Only rows that have loot.
        uint32 best = 0;
        for (int q = int(t->Quality); q >= 2 && !best; --q)
        {
            ItemDisenchantLootEntry const* pick = nullptr;
            for (uint32 i = 0; i < sItemDisenchantLootStore.GetNumRows(); ++i)
            {
                ItemDisenchantLootEntry const* e = sItemDisenchantLootStore.LookupEntry(i);
                if (!e || e->ItemClass != t->Class || int(e->ItemQuality) != q || int32(e->RequiredDisenchantSkill) > skill ||
                    !LootTemplates_Disenchant.HaveLootFor(e->Id))
                    continue;
                if (!pick || e->RequiredDisenchantSkill > pick->RequiredDisenchantSkill ||
                    (e->RequiredDisenchantSkill == pick->RequiredDisenchantSkill && e->MaxItemLevel > pick->MaxItemLevel))
                    pick = e;
            }
            if (pick)
                best = pick->Id;
        }
        if (!best)
            return lootId;
        Arpg::TestEvents::Record(player->GetGUID().GetCounter(), "disenchant catchup item=" + std::to_string(t->ItemId) +
            " need=" + std::to_string(t->RequiredDisenchantSkill) + " have=" + std::to_string(skill) + " loot=" +
            std::to_string(lootId) + "->" + std::to_string(best));
        return best;
    }

    void InstallGathering()
    {
        new ArpgGatheringPlayerScript();
        ArpgHooks::GatherUnderskilled = &GatherUnderskilled;
        ArpgHooks::GatherCanFail = &GatherCanFail;
        ArpgHooks::CraftSkillRange = &CraftSkillRange;
        ArpgHooks::DisenchantLootId = &DisenchantLootId;
    }

    std::string DescribeCraftRange(uint32 yellow, uint32 grey, uint32 spellId)
    {
        CraftSkillRange(nullptr, spellId, yellow, grey);
        return "craftrange yellow=" + std::to_string(yellow) + " grey=" + std::to_string(grey);
    }

    uint32 CatchUpLootId(uint32 nodeEntry, int32 skillValue)
    {
        NodeType node;
        if (!NodeOf(nodeEntry, node) || skillValue >= node.required)
            return 0;
        std::vector<NodeType> list;
        {
            std::lock_guard<std::mutex> l(g_lock);
            list = g_bySkill[node.skill];
        }
        std::vector<Arpg::Core::GatherNode> pure;
        for (NodeType const& n : list)
            pure.push_back({ n.required, n.spawns, n.entry });
        int pick = Arpg::Core::PickFallbackNode(pure, skillValue);
        return pick < 0 ? 0 : list[size_t(pick)].lootId;
    }

    void LevelUpMaterials(::Loot* loot, Player* owner)
    {
        if (!loot || !owner || loot->sourceTypeId != TYPEID_UNIT)
            return;
        Creature* c = loot->GetSource() ? loot->GetSource()->ToCreature() : nullptr;
        if (!c)
            return;
        int level = int(c->GetLevel());
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto it = g_skinOriginal.find(c->GetGUID().GetRawValue());
            if (it != g_skinOriginal.end())
                level = std::max(level, int(it->second));   // lowered for the client: the monster's real level
        }
        LevelMaterials(loot, owner, c, level);
    }

    void DowngradeGatherLoot(::Loot* loot, Player* owner)
    {
        if (!loot || !owner || !sArpgConfig.Get().m9.gatherAnySkill)
            return;
        if (loot->sourceTypeId == TYPEID_GAMEOBJECT)
        {
            NodeType node;
            if (!NodeOf(loot->sourceEntry, node))
                return;
            int32 const have = int32(owner->GetSkillValue(node.skill));
            if (have >= node.required)
                return;
            uint32 const fallback = CatchUpLootId(node.entry, have);
            LootTemplate const* tab = fallback ? LootTemplates_Gameobject.GetLootFor(fallback) : nullptr;
            loot->items.clear();
            loot->unlootedCount = 0;
            if (tab)
                tab->Process(*loot, LootTemplates_Gameobject.IsRatesAllowed(), 1, 0, owner);
            Arpg::TestEvents::Record(owner->GetGUID().GetCounter(), "gather catch_up node=" + std::to_string(node.entry) +
                " need=" + std::to_string(node.required) + " have=" + std::to_string(have) + " loot=" + std::to_string(fallback) +
                " items=" + std::to_string(loot->items.size()));
            return;
        }
        // Skinning above your skill: the leather becomes the leather of your bracket (same count).
        if (loot->sourceTypeId != TYPEID_UNIT)
            return;
        Creature* c = loot->GetSource() ? loot->GetSource()->ToCreature() : nullptr;
        if (!c || c->GetCreatureTemplate()->GetRequiredLootSkill() != SKILL_SKINNING)
            return;
        int32 const have = int32(owner->GetSkillValue(SKILL_SKINNING));
        int32 level = int32(c->GetLevel());
        {
            std::lock_guard<std::mutex> l(g_lock);
            auto it = g_skinOriginal.find(c->GetGUID().GetRawValue());
            if (it != g_skinOriginal.end())
            {
                level = it->second;          // the corpse was lowered for the client: judge the leather by its real level
                g_skinOriginal.erase(it);
            }
        }
        if (!have || have >= Arpg::Core::SkinningRequired(level))
            return;
        uint32 const leather = Leather[Arpg::Core::LeatherBracket(have)];
        uint32 changed = 0;
        for (LootItem& li : loot->items)
            if (ItemTemplate const* proto = sObjectMgr->GetItemTemplate(li.itemid))
                if (proto->Class == ITEM_CLASS_TRADE_GOODS && proto->SubClass == ITEM_SUBCLASS_LEATHER && li.itemid != leather)
                {
                    li.itemid = leather;
                    ++changed;
                }
        if (changed)
            Arpg::TestEvents::Record(owner->GetGUID().GetCounter(), "skin catch_up level=" + std::to_string(c->GetLevel()) +
                " have=" + std::to_string(have) + " leather=" + std::to_string(leather));
    }

    void AddNextTier(::Loot* loot, Player* owner)
    {
        M9Settings const& s = sArpgConfig.Get().m9;
        if (!loot || !owner || s.nextTierMax <= 0 || !Arpg::Scaling::IsRealPlayer(owner))
            return;
        // One bonus per material kind in the loot (a node with two ore stacks still gives one handful).
        std::vector<std::pair<uint32, uint32>> add;   // next item, count
        {
            std::lock_guard<std::mutex> l(g_lock);
            for (LootItem const& li : loot->items)
            {
                if (li.type != 0 || li.needs_quest)
                    continue;
                auto it = g_nextTier.find(li.itemid);
                if (it == g_nextTier.end())
                    continue;
                bool seen = false;
                for (auto const& a : add)
                    seen = seen || a.first == it->second.item;
                if (seen)
                    continue;
                int const n = Arpg::Core::NextTierCount(int(owner->GetLevel()), it->second.minLevel, s.nextTierMin, s.nextTierMax, urand(0, 1000));
                if (n > 0)
                    add.push_back({ it->second.item, uint32(n) });
            }
        }
        for (auto const& a : add)
        {
            if (loot->items.size() >= MAX_LOOT_ITEMS)
                break;
            loot->AddItem(LootStoreItem(a.first, 0, 100.0f, 0, 0, int32(a.second), a.second), a.second);
            Arpg::TestEvents::Record(owner->GetGUID().GetCounter(), "next tier item=" + std::to_string(a.first) + " count=" +
                std::to_string(a.second));
        }
    }

    void MultiplyMaterials(::Loot* loot, Player* owner)
    {
        M9Settings const& s = sArpgConfig.Get().m9;
        if (!loot || !owner || s.materialMultMax <= 1 || !Arpg::Scaling::IsRealPlayer(owner))
            return;
        for (LootItem& li : loot->items)
        {
            if (li.type != 0 || li.needs_quest)
                continue;
            ItemTemplate const* proto = sObjectMgr->GetItemTemplate(li.itemid);
            if (!proto || proto->Class != ITEM_CLASS_TRADE_GOODS)
                continue;
            uint32 const mult = urand(uint32(std::max(1, s.materialMultMin)), uint32(std::max(s.materialMultMin, s.materialMultMax)));
            uint32 const before = li.count;
            li.count = std::min<uint32>(li.count * mult, std::max<uint32>(1, proto->GetMaxStackSize()));
            Arpg::TestEvents::Record(owner->GetGUID().GetCounter(), "materials item=" + std::to_string(li.itemid) + " count=" +
                std::to_string(before) + "->" + std::to_string(li.count));
        }
    }
}
