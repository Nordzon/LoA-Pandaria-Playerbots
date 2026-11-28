-- Auction house (2026-11-28): the auction list packet carries no affix enchant slots, so the tooltip of a listed item would
-- show only its stock suffix. On hover we ask ".ahinfo data <item> <suffix> <buyout>" once per listing and add the answer
--   "ARPGA|<item>|<suffix>|<buyout>|s:<stat>:<value>;e:<effect>:<tenths>;u:<unique>:0"
-- with ArpgAddAffixLines (LootTooltip.lua). Listings without affixes get no answer (asked once).
local known, asked = {}, {}
local lastType, lastIndex

local function KeyFor(kind, index)
    local link = GetAuctionItemLink(kind, index)
    if not link then return nil end
    local id, suffix = link:match("item:(%-?%d+):%-?%d+:%-?%d+:%-?%d+:%-?%d+:%-?%d+:(%-?%d+)")
    local buyout = select(10, GetAuctionItemInfo(kind, index))
    if not id or not buyout then return nil end
    return id, suffix, buyout
end

hooksecurefunc(GameTooltip, "SetAuctionItem", function(tooltip, kind, index)
    lastType, lastIndex = kind, index
    local id, suffix, buyout = KeyFor(kind, index)
    if not id or tonumber(suffix) >= 0 then return end   -- our affixed items carry a negative suffix id
    local key = id .. ":" .. suffix .. ":" .. buyout
    if known[key] then
        ArpgAddAffixLines(tooltip, known[key])
    elseif not asked[key] then
        asked[key] = true
        SendChatMessage(".ahinfo data " .. id .. " " .. suffix .. " " .. buyout, "SAY")
    end
end)

ChatFrame_AddMessageEventFilter("CHAT_MSG_SYSTEM", function(_, _, msg)
    if string.sub(msg, 1, 6) ~= "ARPGA|" then return false end
    local id, suffix, buyout, lines = msg:match("^ARPGA|(%d+)|(%-?%d+)|(%d+)|(.*)$")
    if id then known[id .. ":" .. suffix .. ":" .. buyout] = lines end
    -- Redraw the tooltip that is still open on that listing.
    if GameTooltip:IsShown() and lastType and lastIndex then
        local i2, s2, b2 = KeyFor(lastType, lastIndex)
        if i2 == id and s2 == suffix and tostring(b2) == buyout then
            GameTooltip:SetAuctionItem(lastType, lastIndex)
        end
    end
    return true
end)
