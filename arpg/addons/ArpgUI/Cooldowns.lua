-- ArpgUI: spell tooltips show the cooldown / recharge your gear really gives (m66-charge-cooldowns, owner 2026-12-28).
-- The client only knows the stock numbers; the server answers ".cdr data" with the hidden line
-- "ARPGR|<hundredths of a percent>" = the capped "-X% ability cooldowns" total of the worn items.

local HEARTHSTONE = 8690   -- the server gives it its own short cooldown
local pct = 0
local wait = nil

ChatFrame_AddMessageEventFilter("CHAT_MSG_SYSTEM", function(_, _, msg)
    local value = type(msg) == "string" and string.match(msg, "^ARPGR|(%d+)$")   -- more fields = a Rift line (Rift.lua)
    if not value then return false end
    pct = tonumber(value) or 0
    return true
end)

local SECONDS = { sec = 1, min = 60, hour = 3600, hr = 3600, hrs = 3600, hours = 3600 }

-- "15 sec recharge" -> "13.1 sec recharge"; nil when the text is no cooldown (or the server leaves it alone: 1.5 s and less)
local function Shorter(text)
    local n, unit, word = string.match(text, "^([%d%.]+) (%a+) (%a+)$")
    if not n or (word ~= "cooldown" and word ~= "recharge") or not SECONDS[unit] then return nil end
    local secs = (tonumber(n) or 0) * SECONDS[unit]
    if word == "cooldown" and secs <= 1.5 then return nil end
    secs = secs * (1 - pct / 10000)
    if secs >= 3600 then return string.format("%.3g hour %s", secs / 3600, word) end
    if secs >= 60 then return string.format("%.3g min %s", secs / 60, word) end
    return string.format("%.3g sec %s", secs, word)
end

GameTooltip:HookScript("OnTooltipSetSpell", function(self)
    if pct <= 0 then return end
    local _, _, id = self:GetSpell()
    if not id or id == HEARTHSTONE or IsSpellKnown(id, true) then return end   -- true = a pet's spell: not shortened
    for i = 2, math.min(self:NumLines(), 5) do
        for _, side in ipairs({ "Left", "Right" }) do
            local line = _G["GameTooltipText" .. side .. i]
            local new = line and line:GetText() and Shorter(line:GetText())
            if new then
                line:SetText("|cff40ff40" .. new .. "|r")
                self:Show()
                return
            end
        end
    end
end)

-- Asked at login and a moment after a gear change (several swaps in a row = one question).
local f = CreateFrame("Frame")
f:RegisterEvent("PLAYER_ENTERING_WORLD")
f:RegisterEvent("PLAYER_EQUIPMENT_CHANGED")
f:SetScript("OnEvent", function(_, event) wait = event == "PLAYER_ENTERING_WORLD" and 4 or 1 end)
f:SetScript("OnUpdate", function(_, elapsed)
    if not wait then return end
    wait = wait - elapsed
    if wait <= 0 then
        wait = nil
        SendChatMessage(".cdr data", "SAY")
    end
end)
