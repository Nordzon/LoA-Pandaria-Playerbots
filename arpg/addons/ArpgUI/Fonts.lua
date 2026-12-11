-- ArpgUI: bigger text without touching UI Scale (owner 2026-12-12: "increase the font size ... I want to read the quests";
-- MoveAnything only scales whole windows). Two groups, each a percent of the game's own size, saved account-wide
-- (ArpgUIAccountDB.fonts) and applied at every login:
--   /fonts quest 130   quest log, quest offer / turn-in, gossip and book texts
--   /fonts ui 115      the general game fonts (buttons, lists, tooltips, the objectives tracker)
--   /fonts reset       both back to 100;  /fonts   shows the current values
-- Sizes are taken from the game's fonts once, before any change, so applying again never grows them twice.
local QUEST = {
    "QuestFont", "QuestFontLeft", "QuestFontNormalSmall", "QuestFontHighlight", "QuestFontNormalLarge",
    "QuestTitleFont", "QuestTitleFontBlackShadow", "QuestFont_Large", "QuestFont_Shadow_Huge", "QuestFont_Super_Huge",
    "QuestFont_Shadow_Small", "QuestFont_Huge", "QuestFont_Outline_Huge", "MailTextFontNormal", "ItemTextFontNormal",
}
local UI = {
    "SystemFont_Tiny", "SystemFont_Small", "SystemFont_Outline_Small", "SystemFont_Outline", "SystemFont_Shadow_Small",
    "SystemFont_InverseShadow_Small", "SystemFont_Med1", "SystemFont_Shadow_Med1", "SystemFont_Med2",
    "SystemFont_Shadow_Med2", "SystemFont_Med3", "SystemFont_Shadow_Med3", "SystemFont_Large", "SystemFont_Shadow_Large",
    "GameFontNormal", "GameFontHighlight", "GameFontDisable", "GameFontGreen", "GameFontRed", "GameFontBlack",
    "GameFontWhite", "GameFontNormalSmall", "GameFontHighlightSmall", "GameFontDisableSmall", "GameFontNormalLarge",
    "GameFontHighlightLarge", "GameFontNormalMed3", "GameFontHighlightMedium", "GameFontNormalLeft",
    "GameFontHighlightLeft", "GameFontHighlightSmallLeft", "GameFontNormalSmallLeft", "GameFontDisableLeft",
    "NumberFontNormal", "NumberFontNormalSmall", "GameTooltipText", "GameTooltipTextSmall", "GameTooltipHeaderText",
    "Tooltip_Med", "Tooltip_Small", "FriendsFont_Normal", "FriendsFont_Small", "FriendsFont_Large",
}

local original = {}   -- font object name -> { path, size, flags } as the game made it

local function Capture(list)
    for _, name in ipairs(list) do
        local f = _G[name]
        if f and not original[name] and f.GetFont then
            local path, size, flags = f:GetFont()
            if path and size then
                original[name] = { path, size, flags }
            end
        end
    end
end

local function ApplyGroup(list, pct)
    for _, name in ipairs(list) do
        local o, f = original[name], _G[name]
        if o and f then
            f:SetFont(o[1], math.floor(o[2] * pct / 100 + 0.5), o[3])
        end
    end
end

local function DB()
    ArpgUIAccountDB = ArpgUIAccountDB or {}
    ArpgUIAccountDB.fonts = ArpgUIAccountDB.fonts or {}
    return ArpgUIAccountDB.fonts
end

local function ApplyAll()
    Capture(UI)
    Capture(QUEST)
    local db = DB()
    -- the general fonts first: a quest font that inherits one of them still gets its own size afterwards
    ApplyGroup(UI, db.ui or 100)
    ApplyGroup(QUEST, db.quest or 100)
end

local frame = CreateFrame("Frame")
frame:RegisterEvent("PLAYER_LOGIN")
frame:SetScript("OnEvent", ApplyAll)

local function Show()
    local db = DB()
    DEFAULT_CHAT_FRAME:AddMessage(string.format(
        "ArpgUI fonts: quest %d%%, ui %d%%.  /fonts quest 130  |  /fonts ui 115  |  /fonts reset", db.quest or 100, db.ui or 100))
end

SLASH_ARPGFONTS1 = "/fonts"
SLASH_ARPGFONTS2 = "/arpgfonts"
SlashCmdList["ARPGFONTS"] = function(msg)
    local what, value = strsplit(" ", strlower(strtrim(msg or "")))
    local db = DB()
    if what == "reset" then
        db.quest, db.ui = 100, 100
        ApplyAll()
    elseif (what == "quest" or what == "ui") and tonumber(value) then
        db[what] = math.max(70, math.min(200, tonumber(value)))
        ApplyAll()
    elseif what ~= "" then
        DEFAULT_CHAT_FRAME:AddMessage("ArpgUI fonts: usage /fonts quest <70-200> | /fonts ui <70-200> | /fonts reset")
    end
    Show()
end
