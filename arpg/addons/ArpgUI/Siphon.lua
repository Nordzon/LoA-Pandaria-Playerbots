-- ArpgUI: Demonic Siphon tooltip with real numbers (m20b-warlock-tank, owner 2026-12-08: "show the exact damage numbers it
-- does instead of an explanation"). The server's numbers (DB arpg_warlock_siphon) come as a hidden system line:
--   "ARPGW|siphon|basePerLevel|spellPowerPct|upfrontPct|dotMs|maxStacks|healPct|harvestDamagePct|harvestHealPct|fury|range|single"
-- single (m20c, owner 2026-12-15): damage x this when the Siphon hits exactly one enemy (healing unchanged).
-- Damage per enemy = basePerLevel x level + spellPowerPct % of shadow spell power (x Harvest Life when talented), before the
-- warlock's damage-increase effects and crits.

local SIPHON = 910173
local HARVEST_LIFE = 108371
local data = nil

local function Ask()
    SendChatMessage(".siphon data", "SAY")
end

ChatFrame_AddMessageEventFilter("CHAT_MSG_SYSTEM", function(_, _, msg)
    if type(msg) ~= "string" or string.sub(msg, 1, 13) ~= "ARPGW|siphon|" then return false end
    local f = {}
    for v in string.gmatch(string.sub(msg, 14), "([^|]+)") do f[#f + 1] = tonumber(v) end
    if #f >= 10 then
        data = { base = f[1], sp = f[2], upfront = f[3], dotMs = f[4], stacks = f[5], heal = f[6],
                 harvestDmg = f[7], harvestHeal = f[8], fury = f[9], range = f[10], single = f[11] or 1 }
    end
    return true
end)

local function Knows(id)
    if IsPlayerSpell then return IsPlayerSpell(id) end
    return IsSpellKnown(id)
end

local lastAsk = 0
local function Fill(tip, id, name)
    -- On the bar Siphon is Drain Life's button swapped by Dark Apotheosis: the tooltip may carry Drain Life's id, so the name
    -- counts too (owner 2026-12-09: no numbers shown).
    if id ~= SIPHON and name ~= (GetSpellInfo(SIPHON) or "Demonic Siphon") then return end
    if not data then
        if GetTime() - lastAsk > 5 then lastAsk = GetTime(); Ask() end   -- numbers not here yet: ask again
        return
    end
    local level = UnitLevel("player") or 1
    local sp = GetSpellBonusDamage(6) or 0   -- 6 = shadow
    local harvest = Knows(HARVEST_LIFE)
    local per = data.base * level + sp * data.sp / 100
    if harvest then per = per * (1 + data.harvestDmg / 100) end
    local now = math.floor(per * data.upfront / 100)
    local later = math.floor(per) - now
    local heal = data.heal * (harvest and (1 + data.harvestHeal / 100) or 1)
    tip:ClearLines()
    tip:AddLine("Demonic Siphon", 1, 1, 1)
    tip:AddDoubleLine(data.fury .. " Demonic Fury", "Instant", 1, 1, 1, 1, 1, 1)
    tip:AddLine(string.format("Every enemy within %d yards takes |cffffffff%d|r Shadow damage at once and |cffffffff%d|r more over %d sec.",
        data.range, now, later, math.floor(data.dotMs / 1000)), 1, 0.82, 0, true)
    tip:AddLine(string.format("Stacks up to %d times on each enemy (a new one replaces the oldest). Heals you for %d%% of all damage it deals.",
        data.stacks, math.floor(heal + 0.5)), 1, 0.82, 0, true)
    if data.single and data.single > 1 then
        tip:AddLine(string.format("Only one enemy in range: x%g damage (|cffffffff%d|r at once, |cffffffff%d|r over time), same healing.",
            data.single, math.floor(now * data.single), math.floor(later * data.single)), 1, 0.82, 0, true)
    end
    if harvest then
        tip:AddLine(string.format("Harvest Life: +%d%% damage and healing.", data.harvestDmg), 0.5, 1, 0.5, true)
    end
    tip:AddLine("Dark Apotheosis only. Before your damage bonuses and crits.", 0.6, 0.6, 0.6, true)
    tip:Show()
end

GameTooltip:HookScript("OnTooltipSetSpell", function(self)
    local name, _, id = self:GetSpell()
    Fill(self, id, name)
end)

local boot = CreateFrame("Frame")
boot:RegisterEvent("PLAYER_ENTERING_WORLD")
boot:RegisterEvent("SPELLS_CHANGED")
boot:SetScript("OnEvent", function(_, event)
    if event == "SPELLS_CHANGED" and data then return end
    local _, class = UnitClass("player")
    if class == "WARLOCK" and GetTime() - lastAsk > 5 then lastAsk = GetTime(); Ask() end
end)
