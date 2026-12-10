-- Imbue window (change m11-crafting, owner 2026-11-30: "Require enchanting and add it as an addition to normal enchantment,
-- all 3 actions ... a nice menu for these similar to crafting in the base game"). The companion's Professions > Enchanting >
-- Imbue sends "ARPGI|open"; the window asks ".imbue data" and shows the server's hidden lines:
--   ARPGI|head|skill|essences|lesser|greater|grand|needReroll|needRaise|needAdd|essenceCost|maxTier
--   ARPGI|item|guid|itemId|lines|maxLines
--   ARPGI|line|guid|pos|affixId|name|tier|value|unit|P/S|code|damage   (unit: B flat, pct hundredths of a percent, flag;
--        code: "s:<stat>:<value>" / "e:<effect>:<tenths>" as in LootTooltip.lua, damage: proc damage % in hundredths, 0 = none)
--   ARPGI|end    ARPGI|opt|guid|affixId|name|P/S|code ... ARPGI|optend|guid    ARPGI|result|ok|text
-- 2026-12-10 (owner): wider window, each line spells out what it does (texts from AffixText.lua).
-- Actions: ".imbue reroll <item> <line>", ".imbue raise <item> <line>", ".imbue add <item> <affix>" (the server answers with a
-- result and fresh data). /imbue opens it by hand.

local ESSENCE, LESSER, GREATER, GRAND = 700010, 700001, 700002, 700003
local ITEM_ROWS, OPT_ROWS, LINE_H = 20, 7, 36

local state = { head = {}, items = {}, selected = nil, line = nil, opts = {}, optFor = nil, pick = nil, optScroll = 0,
                itemScroll = 0, pending = nil, pendingOpts = nil }

local function Send(cmd) SendChatMessage(cmd, "SAY") end

local frame = CreateFrame("Frame", "ArpgImbueFrame", UIParent)
frame:SetSize(860, 580)
frame:SetPoint("CENTER", -40, 20)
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
tinsert(UISpecialFrames, "ArpgImbueFrame")
CreateFrame("Button", nil, frame, "UIPanelCloseButton"):SetPoint("TOPRIGHT", -6, -6)

local title = frame:CreateFontString(nil, "OVERLAY", "GameFontNormalLarge")
title:SetPoint("TOP", 0, -18)
title:SetText("Imbue")
local sub = frame:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall")
sub:SetPoint("TOP", title, "BOTTOM", 0, -4)

local function Box(parent, w, h)
    local f = CreateFrame("Frame", nil, parent)
    f:SetSize(w, h)
    f:SetBackdrop({ bgFile = "Interface\\Tooltips\\UI-Tooltip-Background", edgeFile = "Interface\\Tooltips\\UI-Tooltip-Border",
        tile = true, tileSize = 16, edgeSize = 12, insets = { left = 3, right = 3, top = 3, bottom = 3 } })
    f:SetBackdropColor(0, 0, 0, 0.5)
    return f
end

local function RowButton(parent, w, i, y0, h)
    h = h or 20
    local b = CreateFrame("Button", nil, parent)
    b:SetSize(w, h)
    b:SetPoint("TOPLEFT", 6, y0 - (i - 1) * (h + 2))
    b:SetHighlightTexture("Interface\\QuestFrame\\UI-QuestTitleHighlight", "ADD")
    local t = b:CreateFontString(nil, "OVERLAY", "GameFontHighlight")
    t:SetJustifyH("LEFT")
    b.text = t
    if h > 20 then   -- name on top, what it does below
        t:SetPoint("TOPLEFT", 24, -3)
        t:SetPoint("RIGHT", -2, 0)
        local d = b:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall")
        d:SetPoint("TOPLEFT", t, "BOTTOMLEFT", 0, -2)
        d:SetPoint("RIGHT", -2, 0)
        d:SetJustifyH("LEFT")
        d:SetTextColor(0.6, 1, 0.6)
        b.desc = d
    else
        t:SetPoint("LEFT", 24, 0)
        t:SetPoint("RIGHT", -2, 0)
    end
    local icon = b:CreateTexture(nil, "ARTWORK")
    icon:SetSize(18, 18)
    icon:SetPoint(h > 20 and "TOPLEFT" or "LEFT", 2, h > 20 and -2 or 0)
    b.icon = icon
    local sel = b:CreateTexture(nil, "BACKGROUND")
    sel:SetAllPoints()
    sel:SetTexture(1, 0.82, 0, 0.18)
    sel:Hide()
    b.sel = sel
    return b
end

local Refresh

-- Left: the affixed items in the bags.
local itemBox = Box(frame, 220, ITEM_ROWS * 22 + 8)
itemBox:SetPoint("TOPLEFT", 20, -56)
local itemRows = {}
for i = 1, ITEM_ROWS do
    local b = RowButton(itemBox, 206, i, -5)
    b:SetScript("OnClick", function(self)
        if state.selected ~= self.guid then
            state.selected, state.line, state.pick, state.opts, state.optFor, state.optScroll = self.guid, nil, nil, {}, nil, 0
            Send(".imbue options " .. self.guid)
        end
        Refresh()
    end)
    b:SetScript("OnEnter", function(self)
        if self.itemId then
            GameTooltip:SetOwner(self, "ANCHOR_RIGHT")
            GameTooltip:SetHyperlink("item:" .. self.itemId)
            GameTooltip:Show()
        end
    end)
    b:SetScript("OnLeave", function() GameTooltip:Hide() end)
    itemRows[i] = b
end
itemBox:EnableMouseWheel(true)
itemBox:SetScript("OnMouseWheel", function(_, delta)
    state.itemScroll = math.max(0, math.min(math.max(0, #state.items - ITEM_ROWS), state.itemScroll - delta))
    Refresh()
end)
local emptyText = itemBox:CreateFontString(nil, "OVERLAY", "GameFontDisableSmall")
emptyText:SetPoint("CENTER")
emptyText:SetWidth(190)
emptyText:SetText("No affixed items in your bags.\n(Equipped gear and Uniques can't be imbued.)")

-- Right: the item's lines.
local right = CreateFrame("Frame", nil, frame)
right:SetPoint("TOPLEFT", itemBox, "TOPRIGHT", 14, 0)
right:SetPoint("BOTTOMRIGHT", -20, 56)

local itemName = right:CreateFontString(nil, "OVERLAY", "GameFontNormalLarge")
itemName:SetPoint("TOPLEFT", 0, 0)
itemName:SetWidth(580)
itemName:SetJustifyH("LEFT")

local lineBox = Box(right, 586, 5 * (LINE_H + 2) + 8)
lineBox:SetPoint("TOPLEFT", 0, -24)
local lineRows = {}
for i = 1, 5 do
    local b = RowButton(lineBox, 572, i, -5, LINE_H)
    b:SetScript("OnClick", function(self)
        if self.pos then state.line = self.pos; Refresh() end
    end)
    lineRows[i] = b
end

-- Actions with their costs.
local function ActionButton(label, x)
    local b = CreateFrame("Button", nil, right, "UIPanelButtonTemplate")
    b:SetSize(116, 24)
    b:SetPoint("TOPLEFT", lineBox, "BOTTOMLEFT", x, -8)
    b:SetText(label)
    local cost = right:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall")
    cost:SetPoint("TOP", b, "BOTTOM", 0, -3)
    cost:SetWidth(120)
    b.cost = cost
    return b
end
local rerollBtn = ActionButton("Reroll line", 0)
local raiseBtn = ActionButton("Raise tier", 235)
local addBtn = ActionButton("Add affix", 470)

-- Add: which affix (only those the item allows and doesn't clash with).
local optLabel = right:CreateFontString(nil, "OVERLAY", "GameFontNormal")
optLabel:SetPoint("TOPLEFT", lineBox, "BOTTOMLEFT", 0, -64)
optLabel:SetText("Affix to add:")
local optBox = Box(right, 586, OPT_ROWS * 22 + 8)
optBox:SetPoint("TOPLEFT", optLabel, "BOTTOMLEFT", 0, -4)
local optRows = {}
for i = 1, OPT_ROWS do
    local b = RowButton(optBox, 572, i, -5)
    b:SetScript("OnClick", function(self)
        if self.affixId then state.pick = self.affixId; Refresh() end
    end)
    optRows[i] = b
end
optBox:EnableMouseWheel(true)
optBox:SetScript("OnMouseWheel", function(_, delta)
    state.optScroll = math.max(0, math.min(math.max(0, #state.opts - OPT_ROWS), state.optScroll - delta))
    Refresh()
end)

local result = frame:CreateFontString(nil, "OVERLAY", "GameFontNormal")
result:SetPoint("BOTTOMLEFT", 24, 24)
result:SetWidth(800)
result:SetJustifyH("LEFT")

local function ItemLabel(id)
    local name, _, quality = GetItemInfo(id)
    if not name then return "item " .. id end
    local c = ITEM_QUALITY_COLORS and ITEM_QUALITY_COLORS[quality]
    return (c and c.hex or "") .. name .. "|r"
end

local function ValueText(l)
    if l.unit == "pct" then return string.format("%.2f%%", l.value / 100) end
    if l.unit == "flag" then return "" end
    return "+" .. l.value
end

-- What a line does, from its code ("s:<stat>:<value>" / "e:<effect>:<tenths>"); value nil = an option (no roll yet).
local function Describe(code, damage, isOption)
    local kind, idx, value = (code or ""):match("^(%a):(%d+):(%-?%d+)$")
    idx, value = tonumber(idx), tonumber(value)
    local text
    if kind == "s" and ArpgStatNames and ArpgStatNames[idx] then
        text = isOption and ArpgStatNames[idx] or ("+" .. value .. " " .. ArpgStatNames[idx])
    elseif kind == "e" and ArpgEffectTexts and ArpgEffectTexts[idx] then
        local v = isOption and "X" or (value % 10 == 0 and string.format("%d", value / 10) or string.format("%.1f", value / 10))
        text = ArpgEffectTexts[idx]:gsub("{v}", v)
    end
    if text and damage and damage > 0 then
        local pct = math.floor(damage / 100 + 0.5)
        if kind == "e" and idx == 6 then   -- Crushing Blow: the % scales its share of the target's health
            text = text .. string.format("  |cffb0b0b0(%.1f%% of current health, elites %.2f%%)|r", 10 * pct / 100, 2.5 * pct / 100)
        else
            text = text .. string.format("  |cffb0b0b0(damage %d%% of attack or spell power)|r", pct)
        end
    end
    return text
end

local function Have(n, need)
    return string.format("%s%d/%d|r", n >= need and "|cff1eff00" or "|cffff2020", n, need)
end

local function CurrentItem()
    for _, it in ipairs(state.items) do if it.guid == state.selected then return it end end
end

Refresh = function()
    local h = state.head
    sub:SetText(string.format("Enchanting %d   -   highest tier at your level: T%d", h.skill or 0, h.maxTier or 0))
    -- items
    if #state.items == 0 then emptyText:Show() else emptyText:Hide() end
    for i = 1, ITEM_ROWS do
        local it = state.items[i + state.itemScroll]
        local b = itemRows[i]
        if it then
            b.guid, b.itemId = it.guid, it.itemId
            b.icon:SetTexture(GetItemIcon(it.itemId))
            b.text:SetText(ItemLabel(it.itemId) .. string.format(" |cff808080%d/%d|r", #it.lines, it.maxLines))
            if state.selected == it.guid then b.sel:Show() else b.sel:Hide() end
            b:Show()
        else
            b:Hide()
        end
    end
    local it = CurrentItem()
    if not it then
        state.selected = nil
        itemName:SetText("Pick an item")
    else
        itemName:SetText(ItemLabel(it.itemId))
    end
    -- lines
    local lineTier
    for i = 1, 5 do
        local b = lineRows[i]
        local l = it and it.lines[i]
        if l then
            b.pos = l.pos
            b.icon:SetTexture(l.kind == "P" and "Interface\\Icons\\INV_Enchant_EssenceMagicLarge" or "Interface\\Icons\\INV_Enchant_EssenceEternalLarge")
            b.text:SetText(string.format("|cff8080ff%s|r  %s  |cffffd100T%d|r", ValueText(l), l.name, l.tier))
            b.desc:SetText(Describe(l.code, l.damage) or "|cff808080(no description)|r")
            if state.line == l.pos then b.sel:Show(); lineTier = l.tier else b.sel:Hide() end
            b:Show()
        elseif it and i <= it.maxLines then
            b.pos = nil
            b.icon:SetTexture(nil)
            b.text:SetText("|cff808080(free line)|r")
            b.desc:SetText("")
            b.sel:Hide()
            b:Show()
        else
            b:Hide()
        end
    end
    -- costs and buttons
    local skill = h.skill or 0
    local function Need(n) return skill >= n and "" or string.format("|cffff2020Enchanting %d|r\n", n) end
    rerollBtn.cost:SetText(Need(h.needReroll or 0) .. Have(h.essences or 0, h.essenceCost or 0) .. " essences, " ..
        Have(h.lesser or 0, 1) .. " Lesser")
    raiseBtn.cost:SetText(Need(h.needRaise or 0) .. Have(h.greater or 0, 1) .. " Greater Catalyst")
    addBtn.cost:SetText(Need(h.needAdd or 0) .. Have(h.grand or 0, 1) .. " Grand Catalyst")
    local hasLine = it and state.line ~= nil
    if hasLine and skill >= (h.needReroll or 0) and (h.lesser or 0) >= 1 and (h.essences or 0) >= (h.essenceCost or 0) then
        rerollBtn:Enable() else rerollBtn:Disable() end
    if hasLine and lineTier and lineTier < (h.maxTier or 0) and skill >= (h.needRaise or 0) and (h.greater or 0) >= 1 then
        raiseBtn:Enable() else raiseBtn:Disable() end
    local free = it and #it.lines < it.maxLines
    if free and state.pick and skill >= (h.needAdd or 0) and (h.grand or 0) >= 1 then addBtn:Enable() else addBtn:Disable() end
    -- add picker
    optLabel:SetText(free and "Affix to add (at T" .. (h.maxTier or 0) .. "):" or "Affix to add: |cff808080no free line|r")
    for i = 1, OPT_ROWS do
        local b = optRows[i]
        local o = free and state.opts[i + state.optScroll]
        if o then
            b.affixId = o.affixId
            b.icon:SetTexture(o.kind == "P" and "Interface\\Icons\\INV_Enchant_EssenceMagicLarge" or "Interface\\Icons\\INV_Enchant_EssenceEternalLarge")
            local d = Describe(o.code, 0, true)
            b.text:SetText(o.name .. (o.kind == "P" and " |cff808080(prefix)|r" or " |cff808080(suffix)|r") ..
                (d and ("  |cff99ff99" .. d .. "|r") or ""))
            if state.pick == o.affixId then b.sel:Show() else b.sel:Hide() end
            b:Show()
        else
            b:Hide()
        end
    end
end

rerollBtn:SetScript("OnClick", function()
    if state.selected and state.line then
        result:SetText("|cffffd100Imbuing...|r")
        Send(string.format(".imbue reroll %d %d", state.selected, state.line))
    end
end)
raiseBtn:SetScript("OnClick", function()
    if state.selected and state.line then
        result:SetText("|cffffd100Imbuing...|r")
        Send(string.format(".imbue raise %d %d", state.selected, state.line))
    end
end)
addBtn:SetScript("OnClick", function()
    if state.selected and state.pick then
        result:SetText("|cffffd100Imbuing...|r")
        Send(string.format(".imbue add %d %d", state.selected, state.pick))
        state.pick = nil
    end
end)

local function Open()
    state.items, state.selected, state.line, state.pick, state.opts, state.itemScroll = {}, nil, nil, nil, {}, 0
    result:SetText("")
    frame:Show()
    Send(".imbue data")
end

ChatFrame_AddMessageEventFilter("CHAT_MSG_SYSTEM", function(_, _, msg)
    if string.sub(msg, 1, 6) ~= "ARPGI|" then return false end
    local p = { strsplit("|", msg) }
    local kind = p[2]
    if kind == "open" then
        Open()
    elseif kind == "head" then
        state.pending = { head = { skill = tonumber(p[3]) or 0, essences = tonumber(p[4]) or 0, lesser = tonumber(p[5]) or 0,
            greater = tonumber(p[6]) or 0, grand = tonumber(p[7]) or 0, needReroll = tonumber(p[8]) or 0,
            needRaise = tonumber(p[9]) or 0, needAdd = tonumber(p[10]) or 0, essenceCost = tonumber(p[11]) or 0,
            maxTier = tonumber(p[12]) or 0 }, items = {} }
    elseif kind == "item" and state.pending then
        table.insert(state.pending.items, { guid = tonumber(p[3]), itemId = tonumber(p[4]), maxLines = tonumber(p[6]) or 0, lines = {} })
    elseif kind == "line" and state.pending then
        local guid = tonumber(p[3])
        for _, it in ipairs(state.pending.items) do
            if it.guid == guid then
                table.insert(it.lines, { pos = tonumber(p[4]), affixId = tonumber(p[5]), name = p[6] or "", tier = tonumber(p[7]) or 0,
                    value = tonumber(p[8]) or 0, unit = p[9] or "B", kind = p[10] or "P", code = p[11], damage = tonumber(p[12]) or 0 })
            end
        end
    elseif kind == "end" and state.pending then
        state.head, state.items = state.pending.head, state.pending.items
        state.pending = nil
        -- after an action: fresh add options for the selected item
        if state.selected then Send(".imbue options " .. state.selected) end
        Refresh()
    elseif kind == "opt" then
        if not state.pendingOpts then state.pendingOpts = {} end
        table.insert(state.pendingOpts, { affixId = tonumber(p[4]), name = p[5] or "", kind = p[6] or "P", code = p[7] })
    elseif kind == "optend" then
        if tonumber(p[3]) == state.selected then
            state.opts, state.optScroll = state.pendingOpts or {}, 0
        end
        state.pendingOpts = nil
        Refresh()
    elseif kind == "result" then
        result:SetText((p[3] == "1" and "|cff1eff00" or "|cffff2020") .. (p[4] or "") .. "|r")
    end
    return true
end)

frame:RegisterEvent("GET_ITEM_INFO_RECEIVED")
frame:SetScript("OnEvent", function() if frame:IsShown() then Refresh() end end)

SLASH_ARPGIMBUE1 = "/imbue"
SlashCmdList["ARPGIMBUE"] = function() Open() end
