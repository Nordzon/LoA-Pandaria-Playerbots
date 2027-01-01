#include "Character/IndoorMounts.h"

#include "ArpgConfig.h"
#include "ArpgHooks.h"
#include "DatabaseEnv.h"
#include "Map.h"
#include "Player.h"
#include "SharedDefines.h"
#include "SpellInfo.h"
#include "SpellMgr.h"

#include <map>
#include <set>

namespace
{
    std::map<SpellInfo*, uint32> g_changed;   // SpellInfo -> its Attributes before we touched it (world thread only)
    std::set<uint32> g_ground;                // arpg_indoor_mount: ground-only mounts (written at startup / reload only)

    template <class F> void ForEachVariant(uint32 id, F&& f)
    {
        std::set<SpellInfo const*> seen;
        for (uint32 d = 0; d < MAX_DIFFICULTY; ++d)
            if (SpellInfo const* info = sSpellMgr->GetSpellInfo(id, Difficulty(d)))
                if (seen.insert(info).second)
                    f(const_cast<SpellInfo*>(info));
    }

    // m82: where a mount is still refused in combat (its data allows it everywhere once the switch is on).
    bool CombatCastBlockedHook(Unit* caster, SpellInfo const* spell)
    {
        if (!caster->IsPlayer() || !spell->HasAura(SPELL_AURA_MOUNTED))
            return false;
        auto const& s = sArpgConfig.Get();
        Map const* map = caster->FindMap();
        if (!s.mountInCombat || !map)
            return false;
        if (map->IsBattlegroundOrArena())
            return true;
        return map->IsDungeon() && (!s.mountInCombatDungeon || !g_ground.count(spell->Id));
    }
}

namespace Arpg::Character
{
    std::string ApplyIndoorMounts()
    {
        for (auto const& kv : g_changed)
            kv.first->Attributes = kv.second;
        g_changed.clear();
        g_ground.clear();
        ArpgHooks::CombatCastBlocked = &CombatCastBlockedHook;
        bool const indoor = sArpgConfig.Get().mountIndoorGround;
        uint32 rows = 0, cleared = 0, combat = 0;
        if (QueryResult r = WorldDatabase.Query("SELECT spell_id FROM arpg_indoor_mount"))
            do
            {
                ++rows;
                uint32 const id = r->Fetch()[0].GetUInt32();
                g_ground.insert(id);
                if (!indoor)
                    continue;
                ForEachVariant(id, [&](SpellInfo* info)
                {
                    if (!(info->Attributes & SPELL_ATTR0_OUTDOORS_ONLY))
                        return;
                    g_changed.emplace(info, info->Attributes);
                    info->Attributes &= ~uint32(SPELL_ATTR0_OUTDOORS_ONLY);
                    ++cleared;
                });
            } while (r->NextRow());
        // m82: every mount spell may be cast in combat; CombatCastBlockedHook keeps the exceptions.
        if (sArpgConfig.Get().mountInCombat)
            for (uint32 id = 1; id < sSpellMgr->GetSpellInfoStoreSize(); ++id)
                if (SpellInfo const* base = sSpellMgr->GetSpellInfo(id))
                    if (base->HasAura(SPELL_AURA_MOUNTED))
                        ForEachVariant(id, [&](SpellInfo* info)
                        {
                            if (!(info->Attributes & SPELL_ATTR0_CANT_USED_IN_COMBAT))
                                return;
                            g_changed.emplace(info, info->Attributes);   // keeps the original if the loop above was here first
                            info->Attributes &= ~uint32(SPELL_ATTR0_CANT_USED_IN_COMBAT);
                            ++combat;
                        });
        return "indoor mounts=" + std::to_string(rows) + " cleared=" + std::to_string(cleared) + " in_combat=" + std::to_string(combat);
    }

    bool IsOutdoorsOnly(uint32 spellId)
    {
        SpellInfo const* info = sSpellMgr->GetSpellInfo(spellId);
        return info && (info->Attributes & SPELL_ATTR0_OUTDOORS_ONLY);
    }
}
