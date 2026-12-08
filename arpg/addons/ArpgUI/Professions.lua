-- ArpgUI: professions panel (change m1b task 2.1). A character here can know all 11 primary professions, but the client's own
-- spellbook tab shows only two, so the server sends the list as a hidden system line (".professions data"):
--   "ARPGT|skill:value:max:spell;skill:value:max:spell;..."   spell = the spell that opens the profession window, 0 = none
-- Per profession: a header (name, skill) and secure spell buttons under it - its window plus extras like Disenchant,
-- Milling, Prospecting, Smelting (owner 2026-12-07). Buttons cannot be rearranged in combat.

ArpgUIDB = ArpgUIDB or {}

local NAMES = {
    [171] = "Alchemy", [164] = "Blacksmithing", [333] = "Enchanting", [202] = "Engineering", [182] = "Herbalism",
    [773] = "Inscription", [755] = "Jewelcrafting", [165] = "Leatherworking", [186] = "Mining", [393] = "Skinning",
    [197] = "Tailoring",
}
local MAX_PROFS = 11
local MAX_ACTIONS = 40
local HEAD_H = 22
local ACT_H = 26

-- Owner 2026-12-07: a mini menu per profession - its own window plus the extra skills (Disenchant, Milling, ...).
-- skill line -> extra spells shown under it when the character knows them (the profession window comes from the server).
local EXTRAS = {
    [773] = { 51005 },   -- Inscription: Milling
    [333] = { 13262 },   -- Enchanting: Disenchant
    [755] = { 31252 },   -- Jewelcrafting: Prospecting
    [186] = { 2656 },    -- Mining: Smelting (its window)
    [185] = { 818 },     -- Cooking: Basic Campfire
}

local profs = {}
local pending = false   -- data arrived in combat: apply when combat ends

local function Send(cmd)
    SendChatMessage(cmd, "SAY")
end

local function Knows(spellId)
    if IsPlayerSpell then return IsPlayerSpell(spellId) end
    return IsSpellKnown(spellId)
end

-- ---------------------------------------------------------------- window
local frame = CreateFrame("Frame", "ArpgProfessionsFrame", UIParent)
frame:SetSize(300, 120)
frame:SetPoint("CENTER", 220, 0)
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
tinsert(UISpecialFrames, "ArpgProfessionsFrame")

local close = CreateFrame("Button", nil, frame, "UIPanelCloseButton")
close:SetPoint("TOPRIGHT", -6, -6)

local title = frame:CreateFontString(nil, "OVERLAY", "GameFontNormalLarge")
title:SetPoint("TOP", 0, -20)
title:SetText("Professions")

local empty = frame:CreateFontString(nil, "OVERLAY", "GameFontDisable")
empty:SetPoint("TOP", 0, -60)
empty:SetText("No professions learned yet - visit a trainer.")

-- Headers: the profession's name and skill (not clickable).
local heads = {}
for i = 1, MAX_PROFS do
    local h = CreateFrame("Frame", nil, frame)
    h:SetSize(256, HEAD_H)
    h.name = h:CreateFontString(nil, "OVERLAY", "GameFontNormal")
    h.name:SetPoint("LEFT", 2, 0)
    h.skill = h:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall")
    h.skill:SetPoint("RIGHT", -4, 0)
    h:Hide()
    heads[i] = h
end

-- Actions: secure spell buttons (one per window / skill), indented under their profession.
local acts = {}
for i = 1, MAX_ACTIONS do
    local b = CreateFrame("Button", "ArpgProfessionAction" .. i, frame, "SecureActionButtonTemplate")
    b:SetSize(236, ACT_H - 2)
    b:RegisterForClicks("LeftButtonUp")
    b:SetHighlightTexture("Interface\\QuestFrame\\UI-QuestTitleHighlight", "ADD")
    b.icon = b:CreateTexture(nil, "ARTWORK")
    b.icon:SetSize(20, 20)
    b.icon:SetPoint("LEFT", 2, 0)
    b.name = b:CreateFontString(nil, "OVERLAY", "GameFontHighlight")
    b.name:SetPoint("LEFT", b.icon, "RIGHT", 6, 0)
    b:SetScript("OnEnter", function(self)
        if not self.spellName then return end
        GameTooltip:SetOwner(self, "ANCHOR_RIGHT")
        GameTooltip:SetText(self.spellName)
        GameTooltip:AddLine(self.isWindow and "Click: open the window" or "Click, then click the item", 1, 1, 1)
        GameTooltip:Show()
    end)
    b:SetScript("OnLeave", function() GameTooltip:Hide() end)
    b:Hide()
    acts[i] = b
end

local function Refresh()
    if InCombatLockdown() then pending = true; return end
    pending = false
    for _, h in ipairs(heads) do h:Hide() end
    for _, b in ipairs(acts) do b:Hide(); b:SetAttribute("type", nil); b:SetAttribute("spell", nil); b.spellName = nil end
    local y, a = -46, 0
    for i, p in ipairs(profs) do
        if i > MAX_PROFS then break end
        local h = heads[i]
        h:ClearAllPoints()
        h:SetPoint("TOPLEFT", 22, y)
        local craftName = p.spell > 0 and GetSpellInfo(p.spell) or nil
        h.name:SetText(NAMES[p.skill] or craftName or ("Skill " .. p.skill))
        h.skill:SetText(p.value .. " / " .. p.max)
        h:Show()
        y = y - HEAD_H
        local list = {}
        if p.spell > 0 then list[#list + 1] = { p.spell, true } end
        for _, id in ipairs(EXTRAS[p.skill] or {}) do
            if id ~= p.spell and Knows(id) then list[#list + 1] = { id, id == 2656 } end
        end
        for _, e in ipairs(list) do
            local name, _, icon = GetSpellInfo(e[1])
            if name and a < MAX_ACTIONS then
                a = a + 1
                local b = acts[a]
                b:ClearAllPoints()
                b:SetPoint("TOPLEFT", 42, y)
                b.icon:SetTexture(icon or "Interface\\Icons\\INV_Misc_QuestionMark")
                b.name:SetText(name)
                b.spellName = name
                b.isWindow = e[2]
                b:SetAttribute("type", "spell")
                b:SetAttribute("spell", name)
                b:Show()
                y = y - ACT_H
            end
        end
        if #list == 0 then
            y = y - 2   -- gathering only: just the header
        end
        y = y - 4
    end
    frame:SetHeight(math.max(120, -y + 24))
    if #profs == 0 then empty:Show() else empty:Hide() end
end

frame:SetScript("OnShow", function() Refresh(); Send(".professions data") end)

-- ---------------------------------------------------------------- server line
ChatFrame_AddMessageEventFilter("CHAT_MSG_SYSTEM", function(_, _, msg)
    if type(msg) ~= "string" or string.sub(msg, 1, 6) ~= "ARPGT|" then return false end
    profs = {}
    for skill, value, max, spell in string.gmatch(string.sub(msg, 7), "(%d+):(%d+):(%d+):(%d+)") do
        profs[#profs + 1] = { skill = tonumber(skill), value = tonumber(value), max = tonumber(max), spell = tonumber(spell) }
    end
    Refresh()
    return true
end)

local combat = CreateFrame("Frame")
combat:RegisterEvent("PLAYER_REGEN_ENABLED")
combat:RegisterEvent("SKILL_LINES_CHANGED")
combat:SetScript("OnEvent", function(_, event)
    if event == "PLAYER_REGEN_ENABLED" then
        if pending then Refresh() end
    elseif frame:IsShown() then
        Send(".professions data")   -- learned / skilled up while the panel is open
    end
end)

-- ---------------------------------------------------------------- launcher "T" (next to the Paragon "P" and loot "L")
local launcher = CreateFrame("Button", "ArpgProfessionsLauncher", UIParent, "UIPanelButtonTemplate")
launcher:SetSize(26, 26)
launcher:SetText("T")
launcher:SetMovable(true)
launcher:RegisterForDrag("LeftButton")
launcher:SetScript("OnDragStart", launcher.StartMoving)
launcher:SetScript("OnDragStop", function(self)
    self:StopMovingOrSizing()
    local point, _, rel, x, y = self:GetPoint()
    ArpgUIDB.profLauncher = { point, rel, x, y }
end)
launcher:SetScript("OnClick", function() if frame:IsShown() then frame:Hide() else frame:Show() end end)
launcher:SetScript("OnEnter", function(self)
    GameTooltip:SetOwner(self, "ANCHOR_LEFT")
    GameTooltip:SetText("Professions")
    GameTooltip:AddLine("Click: your professions with their windows and skills (Disenchant, Milling, ...)", 1, 1, 1)
    GameTooltip:Show()
end)
launcher:SetScript("OnLeave", function() GameTooltip:Hide() end)

SLASH_ARPGPROFESSIONS1 = "/professions"
SLASH_ARPGPROFESSIONS2 = "/prof"
SlashCmdList["ARPGPROFESSIONS"] = function() if frame:IsShown() then frame:Hide() else frame:Show() end end

local boot = CreateFrame("Frame")
boot:RegisterEvent("PLAYER_ENTERING_WORLD")
boot:SetScript("OnEvent", function()
    local saved = ArpgUIDB.profLauncher
    launcher:ClearAllPoints()
    if saved then
        launcher:SetPoint(saved[1], UIParent, saved[2], saved[3], saved[4])
    else
        launcher:SetPoint("TOPRIGHT", Minimap, "BOTTOMLEFT", 60, 4)   -- right of the loot "L"
    end
end)
