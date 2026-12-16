-- ArpgUI: Difficulty panel (change m35-difficulty). The server answers ".difficulty data" with one hidden system line
--   "ARPGY|difficulty|champions|tier|tierCap|maxDifficulty|tierHealthPct|tierDamagePct|tierXpPct|tierMfPct|xpPremiumPct|atMax"
-- and every change (".difficulty level N", ".difficulty champions normal|fewer|duel", ".difficulty tier N") answers a fresh
-- one. Open with the "D" button by the minimap or /difficulty.

ArpgUIDB = ArpgUIDB or {}

local MODES = {
    { key = "normal", label = "Normal",  text = "Camps of a Champion and 2-4 minions, 1 item." },
    { key = "fewer",  label = "Fewer",   text = "Rarer camps, 1-2 minions, tougher (x1.7 health), 1-2 items." },
    { key = "duel",   label = "Duel",    text = "Rare lone Champions, x3 health, +1 affix, x3 XP, 2 items." },
}

local data = nil

local function Send(cmd)
    SendChatMessage(cmd, "SAY")
end

-- ---------------------------------------------------------------- window
local frame = CreateFrame("Frame", "ArpgDifficultyFrame", UIParent)
frame:SetSize(360, 330)
frame:SetPoint("CENTER")
frame:SetFrameStrata("DIALOG")
frame:SetBackdrop({
    bgFile = "Interface\\DialogFrame\\UI-DialogBox-Background",
    edgeFile = "Interface\\DialogFrame\\UI-DialogBox-Border",
    tile = true, tileSize = 32, edgeSize = 32,
    insets = { left = 11, right = 12, top = 12, bottom = 11 },
})
frame:EnableMouse(true)
frame:SetMovable(true)
frame:RegisterForDrag("LeftButton")
frame:SetScript("OnDragStart", frame.StartMoving)
frame:SetScript("OnDragStop", frame.StopMovingOrSizing)
frame:Hide()
tinsert(UISpecialFrames, "ArpgDifficultyFrame")   -- Escape closes it

local close = CreateFrame("Button", nil, frame, "UIPanelCloseButton")
close:SetPoint("TOPRIGHT", -6, -6)

local title = frame:CreateFontString(nil, "OVERLAY", "GameFontNormalLarge")
title:SetPoint("TOP", 0, -20)
title:SetText("Difficulty")

local function Header(text, y)
    local h = frame:CreateFontString(nil, "OVERLAY", "GameFontNormal")
    h:SetPoint("TOPLEFT", 26, y)
    h:SetText(text)
    return h
end

local function SmallButton(text, x, y, onClick)
    local b = CreateFrame("Button", nil, frame, "UIPanelButtonTemplate")
    b:SetSize(26, 22)
    b:SetPoint("TOPRIGHT", x, y)
    b:SetText(text)
    b:SetScript("OnClick", onClick)
    return b
end

local function Note(y)
    local n = frame:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall")
    n:SetPoint("TOPLEFT", 26, y)
    n:SetWidth(310)
    n:SetJustifyH("LEFT")
    return n
end

-- Monster levels
Header("Monster levels", -52)
local levelValue = frame:CreateFontString(nil, "OVERLAY", "GameFontHighlight")
levelValue:SetPoint("TOPRIGHT", -82, -52)
local levelDown = SmallButton("-", -54, -48, function()
    if data and data.difficulty > 0 then Send(".difficulty level " .. (data.difficulty - 1)) end
end)
local levelUp = SmallButton("+", -26, -48, function()
    if data and data.difficulty < data.max then Send(".difficulty level " .. (data.difficulty + 1)) end
end)
local levelNote = Note(-74)

-- Champions
Header("Champions", -112)
local modeValue = frame:CreateFontString(nil, "OVERLAY", "GameFontHighlight")
modeValue:SetPoint("TOPRIGHT", -30, -112)
local modeButtons = {}
for i, m in ipairs(MODES) do
    local b = CreateFrame("Button", nil, frame, "UIPanelButtonTemplate")
    b:SetSize(96, 22)
    b:SetPoint("TOPLEFT", 26 + (i - 1) * 102, -132)
    b:SetText(m.label)
    b:SetScript("OnClick", function() Send(".difficulty champions " .. m.key) end)
    -- The selected mode: a check mark on the button and green text (owner 2026-12-16: "what this char has selected").
    b.check = b:CreateTexture(nil, "OVERLAY")
    b.check:SetTexture("Interface\\Buttons\\UI-CheckBox-Check")
    b.check:SetSize(20, 20)
    b.check:SetPoint("LEFT", 2, 0)
    b.check:Hide()
    modeButtons[i] = b
end
local modeNote = Note(-160)

-- Tier (level 90)
Header("Monster tier", -198)
local tierValue = frame:CreateFontString(nil, "OVERLAY", "GameFontHighlight")
tierValue:SetPoint("TOPRIGHT", -82, -198)
local tierDown = SmallButton("-", -54, -194, function()
    if data and data.tier > 0 then Send(".difficulty tier " .. (data.tier - 1)) end
end)
local tierUp = SmallButton("+", -26, -194, function()
    if data and data.tier < data.tierCap then Send(".difficulty tier " .. (data.tier + 1)) end
end)
local tierNote = Note(-220)

local footer = Note(-286)
footer:SetText("|cff999999Monsters near you change within a few seconds. With friends, monsters follow everyone's average.|r")

local function SetEnabled(b, on)
    if on then b:Enable() else b:Disable() end
end

local function Refresh()
    if not data then
        levelValue:SetText("...")
        modeValue:SetText("...")
        return
    end
    levelValue:SetText(data.difficulty == 0 and "your level" or ("+" .. data.difficulty))
    SetEnabled(levelDown, data.difficulty > 0)
    SetEnabled(levelUp, data.difficulty < data.max)
    if data.difficulty == 0 then
        levelNote:SetText("Monsters at your level, as usual.")
    else
        levelNote:SetText(string.format("Monsters up to %d level%s above you (never more than 5). Higher monsters pay XP for their extra health, +%d%% on top.",
            data.difficulty, data.difficulty == 1 and "" or "s", data.difficulty * data.premium))
    end
    for i, b in ipairs(modeButtons) do
        local on = (i - 1 == data.champions)
        b.check:SetShown(on)
        b:SetText(on and ("|cff40ff40" .. MODES[i].label .. "|r") or MODES[i].label)
        if on then b:LockHighlight() else b:UnlockHighlight() end
    end
    modeValue:SetText(MODES[data.champions + 1] and ("|cff40ff40" .. MODES[data.champions + 1].label .. "|r") or "?")
    modeNote:SetText(MODES[data.champions + 1] and MODES[data.champions + 1].text or "")
    tierValue:SetText(data.tierCap > 0 and tostring(data.tier) or "-")
    SetEnabled(tierDown, data.tier > 0)
    SetEnabled(tierUp, data.tier < data.tierCap)
    if not data.atMax then
        tierNote:SetText("|cff999999Unlocks at level 90: one tier per 5 Paragon levels.|r")
    elseif data.tierCap == 0 then
        tierNote:SetText("|cff999999First tier at Paragon 5.|r")
    else
        tierNote:SetText(string.format("Tier %d (max %d): monsters +%d%% health, +%d%% damage; you get +%d%% XP and Paragon XP, +%d%% magic find.",
            data.tier, data.tierCap, data.tier * data.hp, data.tier * data.dmg, data.tier * data.xp, data.tier * data.mf))
    end
end

frame:SetScript("OnShow", function()
    Refresh()
    Send(".difficulty data")
end)

-- ---------------------------------------------------------------- server lines
ChatFrame_AddMessageEventFilter("CHAT_MSG_SYSTEM", function(_, _, msg)
    if type(msg) ~= "string" then return false end
    local tag = string.sub(msg, 1, 6)
    -- ARPGY| since 2026-12-16 23:10; ARPGD| (12 fields) from the first m35 build, which clashed with the proc tooltip's ARPGD|
    if tag ~= "ARPGY|" and not (tag == "ARPGD|" and select("#", strsplit("|", msg)) >= 12) then return false end
    local _, d, c, t, cap, max, hp, dmg, xp, mf, premium, atMax = strsplit("|", msg)
    data = {
        difficulty = tonumber(d) or 0, champions = tonumber(c) or 0, tier = tonumber(t) or 0, tierCap = tonumber(cap) or 0,
        max = tonumber(max) or 0, hp = tonumber(hp) or 0, dmg = tonumber(dmg) or 0, xp = tonumber(xp) or 0,
        mf = tonumber(mf) or 0, premium = tonumber(premium) or 0, atMax = atMax == "1",
    }
    Refresh()
    return true   -- hidden from chat
end)

-- ---------------------------------------------------------------- launcher: /difficulty and a "D" button by the minimap
local function Toggle()
    if frame:IsShown() then frame:Hide() else frame:Show() end
end

SLASH_ARPGDIFFICULTY1 = "/difficulty"
SLASH_ARPGDIFFICULTY2 = "/diff"
SlashCmdList["ARPGDIFFICULTY"] = Toggle

local launcher = CreateFrame("Button", "ArpgDifficultyLauncher", UIParent, "UIPanelButtonTemplate")
launcher:SetSize(26, 26)
launcher:SetText("D")
launcher:SetMovable(true)
launcher:RegisterForDrag("LeftButton")
launcher:SetScript("OnDragStart", launcher.StartMoving)
launcher:SetScript("OnDragStop", function(self)
    self:StopMovingOrSizing()
    local point, _, rel, x, y = self:GetPoint()
    ArpgUIDB.difficultyLauncher = { point, rel, x, y }
end)
launcher:SetScript("OnClick", Toggle)
launcher:SetScript("OnEnter", function(self)
    GameTooltip:SetOwner(self, "ANCHOR_LEFT")
    GameTooltip:SetText("Difficulty")
    if data then
        GameTooltip:AddLine("Monsters " .. (data.difficulty == 0 and "at your level" or ("+" .. data.difficulty)) ..
            ", Champions: " .. (MODES[data.champions + 1] and MODES[data.champions + 1].label or "?") ..
            (data.tierCap > 0 and (", tier " .. data.tier) or ""), 1, 1, 1)
    end
    GameTooltip:Show()
end)
launcher:SetScript("OnLeave", function() GameTooltip:Hide() end)

local boot = CreateFrame("Frame")
boot:RegisterEvent("PLAYER_ENTERING_WORLD")
local wait = 0
boot:SetScript("OnEvent", function(self)
    local saved = ArpgUIDB.difficultyLauncher
    launcher:ClearAllPoints()
    if saved then
        launcher:SetPoint(saved[1], UIParent, saved[2], saved[3], saved[4])
    else
        launcher:SetPoint("TOPRIGHT", Minimap, "BOTTOMLEFT", 88, 4)   -- right of the professions "T"
    end
    wait = 4   -- ask the server a moment after loading (chat must be ready)
    self:SetScript("OnUpdate", function(s, elapsed)
        wait = wait - elapsed
        if wait <= 0 then
            s:SetScript("OnUpdate", nil)
            Send(".difficulty data")
        end
    end)
end)
