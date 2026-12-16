-- ArpgUI: proc damage on owned items (m24-exotic-crafting). A proc line's chance is in the client's enchant text; its rolled
-- damage (% of the higher of attack power and spell power) is not, so the server sends it on request:
--   ".procinfo <bag> <slot>" -> "ARPGD|<bag>|<slot>|<effect>:<damage hundredths>;..."   (bag 255 = worn items and backpack)
-- Answers are cached per item link + position (a new gem, enchant or reroll changes the link).

local cache = {}     -- key -> { {effect, damage}, ... }
local asked = {}     -- "bag:slot" -> { key = key, at = time }
local shown = nil    -- what the tooltip shows now: { kind, a, b }

local function ServerPos(kind, a, b)
    if kind == "inv" then return 255, a - 1 end              -- worn: Lua slot 1-19 = server 0-18
    if a == 0 then return 255, 23 + b - 1 end                -- backpack: server slots 23-38
    if a >= 1 and a <= 4 then return 18 + a, b - 1 end       -- bags 1-4: server 19-22
    return nil
end

local function Describe(effect)
    local t = ArpgEffectTexts and ArpgEffectTexts[effect]
    if not t then return "proc" end
    t = t:gsub("^{v}%% chance ", ""):gsub("{v}%%? ?", "")
    return t
end

local function Fill(tip, kind, a, b, link)
    if not link then return end
    local bag, slot = ServerPos(kind, a, b)
    if not bag then return end
    shown = { kind, a, b }
    local key = link .. "@" .. bag .. ":" .. slot
    local lines = cache[key]
    if lines then
        for _, l in ipairs(lines) do
            local pct = math.floor(l[2] / 100 + 0.5)
            if tonumber(l[1]) == 6 then   -- Crushing Blow (2026-12-11): the % scales its share of the target's health
                tip:AddLine(string.format("Crushing Blow damage %d%%: hits for %.1f%% of the target's current health (elites %.2f%%)",
                    pct, 10 * pct / 100, 2.5 * pct / 100), 0.4, 0.8, 1, true)
            else
                tip:AddLine(string.format("Proc damage %d%% of power: %s", pct, Describe(l[1])), 0.4, 0.8, 1, true)
            end
        end
        if #lines > 0 then tip:Show() end
        return
    end
    local pos = bag .. ":" .. slot
    local q = asked[pos]
    if q and q.key == key and GetTime() - q.at < 5 then return end
    asked[pos] = { key = key, at = GetTime() }
    SendChatMessage(".procinfo " .. bag .. " " .. slot, "SAY")
end

hooksecurefunc(GameTooltip, "SetBagItem", function(tip, bag, slot)
    Fill(tip, "bag", bag, slot, GetContainerItemLink(bag, slot))
end)
hooksecurefunc(GameTooltip, "SetInventoryItem", function(tip, unit, slot)
    if unit ~= "player" or not slot or slot > 19 then return end
    Fill(tip, "inv", slot, nil, GetInventoryItemLink("player", slot))
end)
GameTooltip:HookScript("OnHide", function() shown = nil end)

ChatFrame_AddMessageEventFilter("CHAT_MSG_SYSTEM", function(_, _, msg)
    if type(msg) ~= "string" or string.sub(msg, 1, 6) ~= "ARPGD|" then return false end
    if select("#", strsplit("|", msg)) >= 12 then return false end   -- a Difficulty panel line from an older server (m35 used ARPGD| too)
    local bag, slot, rest = msg:match("^ARPGD|(%d+)|(%d+)|(.*)$")
    if not bag then return true end
    local q = asked[bag .. ":" .. slot]
    if not q then return true end
    local lines = {}
    for e, d in string.gmatch(rest, "(%d+):(%d+);") do lines[#lines + 1] = { tonumber(e), tonumber(d) } end
    cache[q.key] = lines
    -- Still hovering that item: show it again, now with the numbers.
    if shown and GameTooltip:IsShown() then
        local kind, a, b = shown[1], shown[2], shown[3]
        local sb, ss = ServerPos(kind, a, b)
        if sb == tonumber(bag) and ss == tonumber(slot) and #lines > 0 then
            if kind == "inv" then GameTooltip:SetInventoryItem("player", a) else GameTooltip:SetBagItem(a, b) end
        end
    end
    return true
end)
