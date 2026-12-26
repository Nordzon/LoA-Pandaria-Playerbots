-- ArpgUI: Difficulty panel (change m35-difficulty). The server answers ".difficulty data" with one hidden system line
--   "ARPGY|difficulty|champions|tier|tierCap|maxDifficulty|tierHealthPct|tierDamagePct|tierXpPct|tierMfPct|xpPremiumPct|atMax
--    |dungeon|dungeonMax|mfPerLevel|goldPerLevel|bonusItemPerLevel|qualityPerLevel|uniquePerLevel|bossItemPerLevel|uniquePts
--    |dungeonLevel|suStep|suMaxStep|suHealthPct|suXpPct|suItemPct|suQuality|suUniquePct|suEssencePct"   (m57: the last 8, per step)
--   (m39-difficulty-rewards: fields 13-22; ".difficulty dungeon N" sets the separate dungeon slider, ".difficulty dungeonlevel N"
--   the level every dungeon runs at, 0 = your level)
-- and every change (".difficulty level N", ".difficulty champions normal|fewer|duel", ".difficulty tier N") answers a fresh
-- one. Open with the "D" button by the minimap or /difficulty.

ArpgUIDB = ArpgUIDB or {}

local MODES = {
    { key = "normal", label = "Normal",  text = "Camps of a Champion and 2-4 minions, 1 item." },
    { key = "fewer",  label = "Fewer",   text = "Rarer camps, 1-2 minions, tougher (x1.7 health), 1-2 items. Champion loot: +25% magic find and gold, better items, Unique x1.25." },
    { key = "duel",   label = "Duel",    text = "Rare lone Champions, x3 health, +1 affix, x3 XP, 2 items. Champion loot: +50% magic find and gold, better items, Unique x1.5." },
}

local data = nil

local function Send(cmd)
    SendChatMessage(cmd, "SAY")
end

-- ---------------------------------------------------------------- window
local frame = CreateFrame("Frame", "ArpgDifficultyFrame", UIParent)
frame:SetSize(360, 584)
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

-- Dungeons (m39: a separate slider for 5-man dungeons, solo or grouped; not rifts or raids)
Header("Dungeons", -136)
local dungeonValue = frame:CreateFontString(nil, "OVERLAY", "GameFontHighlight")
dungeonValue:SetPoint("TOPRIGHT", -82, -136)
local dungeonDown = SmallButton("-", -54, -132, function()
    if data and data.dungeon > 0 then Send(".difficulty dungeon " .. (data.dungeon - 1)) end
end)
local dungeonUp = SmallButton("+", -26, -132, function()
    if data and data.dungeon < data.dungeonMax then Send(".difficulty dungeon " .. (data.dungeon + 1)) end
end)
local dungeonNote = Note(-158)

-- Dungeon level (m39, owner 2026-12-17): run every 5-man dungeon at a lower level (catch-up, old loot); shift-click = 5.
Header("Dungeon level", -214)
local dlevelValue = frame:CreateFontString(nil, "OVERLAY", "GameFontHighlight")
dlevelValue:SetPoint("TOPRIGHT", -82, -214)
local function DungeonLevelStep(delta)
    if not data then return end
    local mine = UnitLevel("player")
    local cur = data.dungeonLevel > 0 and data.dungeonLevel or mine
    if IsShiftKeyDown() then delta = delta * 5 end
    local new = math.max(1, math.min(mine, cur + delta))
    Send(".difficulty dungeonlevel " .. (new >= mine and 0 or new))
end
local dlevelDown = SmallButton("-", -54, -210, function() DungeonLevelStep(-1) end)
local dlevelUp = SmallButton("+", -26, -210, function() DungeonLevelStep(1) end)
local dlevelNote = Note(-236)

-- Champions
Header("Champions", -276)
local modeValue = frame:CreateFontString(nil, "OVERLAY", "GameFontHighlight")
modeValue:SetPoint("TOPRIGHT", -30, -276)
local modeButtons = {}
for i, m in ipairs(MODES) do
    local b = CreateFrame("Button", nil, frame, "UIPanelButtonTemplate")
    b:SetSize(96, 22)
    b:SetPoint("TOPLEFT", 26 + (i - 1) * 102, -296)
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
local modeNote = Note(-324)

-- Superunique health (m57, owner 2026-12-26: "a difficulty slider for superunique HP with boni - up to 200%")
Header("Superunique health", -374)
local suValue = frame:CreateFontString(nil, "OVERLAY", "GameFontHighlight")
suValue:SetPoint("TOPRIGHT", -82, -374)
local suDown = SmallButton("-", -54, -370, function()
    if data and data.su > 0 then Send(".difficulty superunique " .. (data.su - 1)) end
end)
local suUp = SmallButton("+", -26, -370, function()
    if data and data.su < data.suMax then Send(".difficulty superunique " .. (data.su + 1)) end
end)
local suNote = Note(-396)

-- Tier (level 90)
Header("Monster tier", -452)
local tierValue = frame:CreateFontString(nil, "OVERLAY", "GameFontHighlight")
tierValue:SetPoint("TOPRIGHT", -82, -452)
local tierDown = SmallButton("-", -54, -448, function()
    if data and data.tier > 0 then Send(".difficulty tier " .. (data.tier - 1)) end
end)
local tierUp = SmallButton("+", -26, -448, function()
    if data and data.tier < data.tierCap then Send(".difficulty tier " .. (data.tier + 1)) end
end)
local tierNote = Note(-474)

local footer = Note(-538)
footer:SetText("|cff999999Monsters near you change within a few seconds. With friends, monsters follow everyone's average.|r")

local function SetEnabled(b, on)
    if on then b:Enable() else b:Disable() end
end

-- "+20% magic find, +20% gold, 2% bonus item on kills, Champion items better, Unique x1.2."
local function RewardText(d)
    if not data or d <= 0 then return "" end
    return string.format("|cff40ff40+%d%% magic find, +%d%% gold, %g%% extra item per kill, better Champion loot, Unique x%g.|r",
        d * data.rMf, d * data.rGold, d * data.rItem, 1 + d * data.rUnique / 100)
end

local function Refresh()
    if not data then
        levelValue:SetText("...")
        dungeonValue:SetText("...")
        dlevelValue:SetText("...")
        modeValue:SetText("...")
        suValue:SetText("...")
        return
    end
    levelValue:SetText(data.difficulty == 0 and "your level" or ("+" .. data.difficulty))
    SetEnabled(levelDown, data.difficulty > 0)
    SetEnabled(levelUp, data.difficulty < data.max)
    if data.difficulty == 0 then
        levelNote:SetText("Monsters at your level, as usual.")
    else
        levelNote:SetText(string.format("Monsters up to %d level%s above you (never more than 5). Higher monsters pay XP for their extra health, +%d%% on top. %s",
            data.difficulty, data.difficulty == 1 and "" or "s", data.difficulty * data.premium, RewardText(data.difficulty)))
    end
    dungeonValue:SetText(data.dungeonMax == 0 and "-" or (data.dungeon == 0 and "normal" or ("+" .. data.dungeon)))
    SetEnabled(dungeonDown, data.dungeon > 0)
    SetEnabled(dungeonUp, data.dungeon < data.dungeonMax)
    if data.dungeonMax == 0 then
        dungeonNote:SetText("|cff999999Waiting for the server (needs the m39 build).|r")
    elseif data.dungeon == 0 then
        dungeonNote:SetText("5-man dungeons at their usual level. Set before you enter: fixed when the dungeon opens (a group uses its average). Not rifts or raids.")
    else
        dungeonNote:SetText(string.format("Monsters +%d level%s (max 5 above you). %s Bosses: %d%% extra blue item, Unique ladder from %d%%.",
            data.dungeon, data.dungeon == 1 and "" or "s", RewardText(data.dungeon), data.dungeon * data.bossItem, 20 + data.dungeon * data.uniquePts))
    end
    local mine = UnitLevel("player")
    dlevelValue:SetText(data.dungeonLevel > 0 and tostring(data.dungeonLevel) or "your level")
    SetEnabled(dlevelDown, mine > 1)
    SetEnabled(dlevelUp, data.dungeonLevel > 0)
    if data.dungeonLevel > 0 then
        dlevelNote:SetText(string.format("Dungeons run at level %d (monsters and loot), plus the Dungeons slider.", data.dungeonLevel))
    else
        dlevelNote:SetText("|cff999999Dungeons run at your level. Lower it to replay old dungeons at a chosen level.|r")
    end
    for i, b in ipairs(modeButtons) do
        local on = (i - 1 == data.champions)
        b.check:SetShown(on)
        b:SetText(on and ("|cff40ff40" .. MODES[i].label .. "|r") or MODES[i].label)
        if on then b:LockHighlight() else b:UnlockHighlight() end
    end
    modeValue:SetText(MODES[data.champions + 1] and ("|cff40ff40" .. MODES[data.champions + 1].label .. "|r") or "?")
    modeNote:SetText(MODES[data.champions + 1] and MODES[data.champions + 1].text or "")
    suValue:SetText(data.suMax == 0 and "-" or (100 + data.su * data.suHp) .. "%")
    SetEnabled(suDown, data.su > 0)
    SetEnabled(suUp, data.su < data.suMax)
    if data.suMax == 0 then
        suNote:SetText("|cff999999Waiting for the server.|r")
    elseif data.su == 0 then
        suNote:SetText(string.format("Normal health and rewards. Up to %d%% for more XP, items and Uniques.", 100 + data.suMax * data.suHp))
    else
        local item = data.su * data.suItem
        suNote:SetText(string.format("|cff40ff40+%g%% XP, +%g%% essences, %s, better quality, Unique x%g.|r Fixed once the fight starts.",
            data.su * data.suXp, data.su * data.suEss, item >= 100 and "1 more item" or (item .. "% for 1 more item"), 1 + data.su * data.suUnique / 100))
    end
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
    local _, d, c, t, cap, max, hp, dmg, xp, mf, premium, atMax, dun, dunMax, rMf, rGold, rItem, rShift, rUnique, bossItem, uPts, dLevel,
        su, suMax, suHp, suXp, suItem, suQuality, suUnique, suEss = strsplit("|", msg)
    data = {
        difficulty = tonumber(d) or 0, champions = tonumber(c) or 0, tier = tonumber(t) or 0, tierCap = tonumber(cap) or 0,
        max = tonumber(max) or 0, hp = tonumber(hp) or 0, dmg = tonumber(dmg) or 0, xp = tonumber(xp) or 0,
        mf = tonumber(mf) or 0, premium = tonumber(premium) or 0, atMax = atMax == "1",
        dungeon = tonumber(dun) or 0, dungeonMax = tonumber(dunMax) or 0, rMf = tonumber(rMf) or 0, rGold = tonumber(rGold) or 0,
        rItem = tonumber(rItem) or 0, rShift = tonumber(rShift) or 0, rUnique = tonumber(rUnique) or 0,
        bossItem = tonumber(bossItem) or 0, uniquePts = tonumber(uPts) or 0, dungeonLevel = tonumber(dLevel) or 0,
        su = tonumber(su) or 0, suMax = tonumber(suMax) or 0, suHp = tonumber(suHp) or 0, suXp = tonumber(suXp) or 0,
        suItem = tonumber(suItem) or 0, suUnique = tonumber(suUnique) or 0, suEss = tonumber(suEss) or 0,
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
            (data.tierCap > 0 and (", tier " .. data.tier) or "") ..
            (data.dungeon > 0 and (", dungeons +" .. data.dungeon) or "") ..
            (data.su > 0 and (", Superuniques " .. (100 + data.su * data.suHp) .. "% health") or ""), 1, 1, 1)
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
