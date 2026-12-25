-- ArpgUI: "New rule..." window for the loot filter (owner 2026-11-28: "a window with options to select/compile the rule").
-- One button per condition; clicking cycles its options (right-click cycles back). The preview shows the rule in words
-- (ArpgLootFilterPretty from Loot.lua) and as text; "Add rule" sends ".lootfilter add <rule>" (ArpgLootFilterSend).
local QUALITIES = { "Grey", "White", "Green", "Blue", "Purple", "Orange" }   -- index - 1 = quality

-- Each field: label, options { shown text, rule fragment builder }.
local fields = {
    { key = "qmin", label = "Quality from", options = { "any", "Grey", "White", "Green", "Blue", "Purple", "Orange" } },
    { key = "qmax", label = "Quality to", options = { "any", "Grey", "White", "Green", "Blue", "Purple", "Orange" } },
    { key = "gear", label = "Item type", options = { "any", "gear only", "not gear (materials...)" } },
    { key = "usable", label = "Usable by my class", options = { "any", "yes", "no" } },
    { key = "affixes", label = "Affixes at least", options = { "any", "1", "2", "3", "4", "5" } },
    { key = "tier", label = "Best affix tier at least", options = { "any", "T1", "T2", "T3", "T4", "T5" } },
    { key = "vs", label = "Compared to equipped", options = { "any", "worse", "upgrade" } },
    { key = "action", label = "Then", options = { "sell", "dismantle (essences)", "leave on the corpse", "pick up", "highlight" } },
}
local ACTIONS = { "sell", "dismantle", "leave", "pickup", "highlight" }
local state = {}

local function BuildRule()
    local parts = {}
    local qmin, qmax = state.qmin - 1, state.qmax - 1       -- 0 = any, else quality + 1
    if qmin > 0 then parts[#parts + 1] = "quality>=" .. (qmin - 1) end
    if qmax > 0 then parts[#parts + 1] = "quality<=" .. (qmax - 1) end
    if state.gear == 2 then parts[#parts + 1] = "gear=1" elseif state.gear == 3 then parts[#parts + 1] = "gear=0" end
    if state.usable == 2 then parts[#parts + 1] = "usable=1" elseif state.usable == 3 then parts[#parts + 1] = "usable=0" end
    if state.affixes > 1 then parts[#parts + 1] = "affixes>=" .. (state.affixes - 1) end
    if state.tier > 1 then parts[#parts + 1] = "tier>=" .. (state.tier - 1) end
    if state.vs == 2 then parts[#parts + 1] = "vs=0" elseif state.vs == 3 then parts[#parts + 1] = "vs=1" end
    return table.concat(parts, " ") .. (#parts > 0 and " " or "") .. "-> " .. ACTIONS[state.action]
end

local win = CreateFrame("Frame", "ArpgLootFilterBuilder", UIParent)
win:SetSize(360, 360)
win:SetPoint("CENTER", 300, 0)
win:SetFrameStrata("DIALOG")
win:SetBackdrop({
    bgFile = "Interface\\DialogFrame\\UI-DialogBox-Background",
    edgeFile = "Interface\\DialogFrame\\UI-DialogBox-Border",
    tile = true, tileSize = 32, edgeSize = 32,
    insets = { left = 11, right = 12, top = 12, bottom = 11 },
})
win:EnableMouse(true)
win:SetMovable(true)
win:RegisterForDrag("LeftButton")
win:SetScript("OnDragStart", win.StartMoving)
win:SetScript("OnDragStop", win.StopMovingOrSizing)
win:Hide()
tinsert(UISpecialFrames, "ArpgLootFilterBuilder")

local close = CreateFrame("Button", nil, win, "UIPanelCloseButton")
close:SetPoint("TOPRIGHT", -6, -6)
local title = win:CreateFontString(nil, "OVERLAY", "GameFontNormalLarge")
title:SetPoint("TOP", 0, -20)
title:SetText("New loot filter rule")
local hint = win:CreateFontString(nil, "OVERLAY", "GameFontDisableSmall")
hint:SetPoint("TOP", title, "BOTTOM", 0, -4)
hint:SetText("Click to change, right-click to go back.")

local preview = win:CreateFontString(nil, "OVERLAY", "GameFontHighlight")
preview:SetPoint("BOTTOMLEFT", 24, 76)
preview:SetWidth(312)
preview:SetJustifyH("LEFT")
local raw = win:CreateFontString(nil, "OVERLAY", "GameFontDisableSmall")
raw:SetPoint("TOPLEFT", preview, "BOTTOMLEFT", 0, -4)
raw:SetWidth(312)
raw:SetJustifyH("LEFT")

local buttons = {}
local function Refresh()
    for i, f in ipairs(fields) do
        buttons[i]:SetText(f.options[state[f.key]])
    end
    local rule = BuildRule()
    preview:SetText(ArpgLootFilterPretty and ArpgLootFilterPretty(rule) or rule)
    raw:SetText(rule)
end

for i, f in ipairs(fields) do
    local y = -56 - (i - 1) * 28
    local label = win:CreateFontString(nil, "OVERLAY", "GameFontNormal")
    label:SetPoint("TOPLEFT", 24, y - 4)
    label:SetText(f.label)
    local b = CreateFrame("Button", nil, win, "UIPanelButtonTemplate")
    b:SetSize(150, 22)
    b:SetPoint("TOPRIGHT", -24, y)
    b:RegisterForClicks("LeftButtonUp", "RightButtonUp")
    b:SetScript("OnClick", function(_, mouse)
        local n = #f.options
        if mouse == "RightButton" then
            state[f.key] = (state[f.key] - 2) % n + 1
        else
            state[f.key] = state[f.key] % n + 1
        end
        Refresh()
    end)
    buttons[i] = b
end

local function Defaults()
    for _, f in ipairs(fields) do state[f.key] = 1 end
end

local addBtn = CreateFrame("Button", nil, win, "UIPanelButtonTemplate")
addBtn:SetSize(110, 22)
addBtn:SetPoint("BOTTOMLEFT", 24, 20)
addBtn:SetText("Add rule")
addBtn:SetScript("OnClick", function()
    if ArpgLootFilterSend then ArpgLootFilterSend(".lootfilter add " .. BuildRule()) end
    win:Hide()
end)
local cancel = CreateFrame("Button", nil, win, "UIPanelButtonTemplate")
cancel:SetSize(110, 22)
cancel:SetPoint("BOTTOMRIGHT", -24, 20)
cancel:SetText("Cancel")
cancel:SetScript("OnClick", function() win:Hide() end)

win:SetScript("OnShow", function() Defaults(); Refresh() end)

-- "New rule..." on the filter window (ArpgLootFilterFrame, Loot.lua).
if ArpgLootFilterFrame then
    local open = CreateFrame("Button", nil, ArpgLootFilterFrame, "UIPanelButtonTemplate")
    open:SetSize(100, 22)
    open:SetPoint("BOTTOMRIGHT", -24, 18)
    open:SetText("New rule...")
    open:SetScript("OnClick", function() if win:IsShown() then win:Hide() else win:Show() end end)
end

SLASH_ARPGLOOTRULE1 = "/lootrule"
SlashCmdList["ARPGLOOTRULE"] = function() win:Show() end
