-- Vow window (change m17b-vows-more, owner 2026-12-04: "a nice UI that opens when you click the option in the pet").
-- The companion's "Vows (powers with a price)" sends "ARPGO|open"; the window closes the gossip page, asks ".vow data" and
-- shows the server's hidden lines:
--   ARPGO|head|slots|vow1|vow2|minLevel|secondLevel|level|wait1|wait2|inCombat
--   ARPGO|vow|id|category|spell|allowed|why|name|boon|price
--   ARPGO|end            ARPGO|result|ok|text
-- Swear = ".vow swear <slot> <id>", give up = ".vow swear <slot> 0" (the server answers with a result and fresh data).
-- /vows opens it by hand.

local ROWS = 7
local ROW_H = 46
local TABS = {
    { key = "general",  label = "General" },
    { key = "healer",   label = "Healer" },
    { key = "dot",      label = "Damage over time" },
    { key = "mana",     label = "Mana" },
    { key = "mechanic", label = "Mechanics" },
}

local state = { slots = 0, vow = { 0, 0 }, minLevel = 20, secondLevel = 80, level = 0, wait = { 0, 0 }, combat = false,
                vows = {}, byId = {}, tab = "general", selected = nil, scroll = 0, pending = nil }

local function Send(cmd) SendChatMessage(cmd, "SAY") end

local frame = CreateFrame("Frame", "ArpgVowFrame", UIParent)
frame:SetSize(620, 560)
frame:SetPoint("CENTER", 0, 20)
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
tinsert(UISpecialFrames, "ArpgVowFrame")
CreateFrame("Button", nil, frame, "UIPanelCloseButton"):SetPoint("TOPRIGHT", -6, -6)

local title = frame:CreateFontString(nil, "OVERLAY", "GameFontNormalLarge")
title:SetPoint("TOP", 0, -18)
title:SetText("Vows - power, at a price")
local sub = frame:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall")
sub:SetPoint("TOP", title, "BOTTOM", 0, -4)
sub:SetText("Any class can swear any Vow (some need mana). Switching is free out of combat.")

-- Top: the two slots.
local slotBox = {}
for i = 1, 2 do
    local b = CreateFrame("Frame", nil, frame)
    b:SetSize(282, 54)
    b:SetPoint("TOPLEFT", 22 + (i - 1) * 292, -54)
    b:SetBackdrop({ bgFile = "Interface\\Tooltips\\UI-Tooltip-Background", edgeFile = "Interface\\Tooltips\\UI-Tooltip-Border",
                    tile = true, tileSize = 16, edgeSize = 12, insets = { left = 3, right = 3, top = 3, bottom = 3 } })
    b:SetBackdropColor(0, 0, 0, 0.6)
    b.icon = b:CreateTexture(nil, "ARTWORK")
    b.icon:SetSize(36, 36)
    b.icon:SetPoint("LEFT", 9, 0)
    b.head = b:CreateFontString(nil, "OVERLAY", "GameFontNormalSmall")
    b.head:SetPoint("TOPLEFT", b.icon, "TOPRIGHT", 8, 0)
    b.head:SetText("Vow " .. i)
    b.name = b:CreateFontString(nil, "OVERLAY", "GameFontHighlight")
    b.name:SetPoint("TOPLEFT", b.head, "BOTTOMLEFT", 0, -3)
    b.name:SetWidth(150)
    b.name:SetJustifyH("LEFT")
    b.giveUp = CreateFrame("Button", nil, b, "UIPanelButtonTemplate")
    b.giveUp:SetSize(72, 20)
    b.giveUp:SetPoint("RIGHT", -8, 0)
    b.giveUp:SetText("Give up")
    b.giveUp:SetScript("OnClick", function() Send(".vow swear " .. i .. " 0") end)
    slotBox[i] = b
end

-- Tabs.
local tabButtons = {}
for i, t in ipairs(TABS) do
    local b = CreateFrame("Button", nil, frame, "UIPanelButtonTemplate")
    b:SetSize(t.key == "dot" and 128 or 104, 22)
    if i == 1 then b:SetPoint("TOPLEFT", 22, -116) else b:SetPoint("LEFT", tabButtons[i - 1], "RIGHT", 4, 0) end
    b:SetText(t.label)
    b:SetScript("OnClick", function()
        state.tab, state.scroll, state.selected = t.key, 0, nil
        frame.Refresh()
    end)
    b.key = t.key
    tabButtons[i] = b
end

-- The list.
local listBg = CreateFrame("Frame", nil, frame)
listBg:SetPoint("TOPLEFT", 20, -144)
listBg:SetSize(580, ROWS * ROW_H + 8)
listBg:SetBackdrop({ bgFile = "Interface\\Tooltips\\UI-Tooltip-Background", edgeFile = "Interface\\Tooltips\\UI-Tooltip-Border",
                     tile = true, tileSize = 16, edgeSize = 12, insets = { left = 3, right = 3, top = 3, bottom = 3 } })
listBg:SetBackdropColor(0, 0, 0, 0.5)
listBg:EnableMouseWheel(true)

local rows = {}
for i = 1, ROWS do
    local r = CreateFrame("Button", nil, listBg)
    r:SetSize(568, ROW_H - 2)
    r:SetPoint("TOPLEFT", 6, -4 - (i - 1) * ROW_H)
    r:SetHighlightTexture("Interface\\QuestFrame\\UI-QuestTitleHighlight", "ADD")
    r.sel = r:CreateTexture(nil, "BACKGROUND")
    r.sel:SetAllPoints()
    r.sel:SetTexture(1, 0.82, 0, 0.18)
    r.icon = r:CreateTexture(nil, "ARTWORK")
    r.icon:SetSize(36, 36)
    r.icon:SetPoint("LEFT", 4, 0)
    r.name = r:CreateFontString(nil, "OVERLAY", "GameFontNormal")
    r.name:SetPoint("TOPLEFT", r.icon, "TOPRIGHT", 8, 1)
    r.name:SetJustifyH("LEFT")
    r.tag = r:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall")
    r.tag:SetPoint("LEFT", r.name, "RIGHT", 8, 0)
    r.boon = r:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall")
    r.boon:SetPoint("TOPLEFT", r.name, "BOTTOMLEFT", 0, -2)
    r.boon:SetWidth(512)
    r.boon:SetJustifyH("LEFT")
    r.price = r:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall")
    r.price:SetPoint("TOPLEFT", r.boon, "BOTTOMLEFT", 0, -1)
    r.price:SetWidth(512)
    r.price:SetJustifyH("LEFT")
    r:SetScript("OnClick", function(self)
        if self.vowId then
            state.selected = self.vowId
            frame.Refresh()
        end
    end)
    rows[i] = r
end

local scrollText = listBg:CreateFontString(nil, "OVERLAY", "GameFontDisableSmall")
scrollText:SetPoint("BOTTOMRIGHT", listBg, "TOPRIGHT", -4, 4)

-- Bottom: swear buttons + result line.
local swear = {}
for i = 1, 2 do
    local b = CreateFrame("Button", nil, frame, "UIPanelButtonTemplate")
    b:SetSize(150, 24)
    b:SetPoint("BOTTOMLEFT", 22 + (i - 1) * 158, 44)
    b:SetText("Swear in slot " .. i)
    b:SetScript("OnClick", function()
        if state.selected then Send(".vow swear " .. i .. " " .. state.selected) end
    end)
    swear[i] = b
end
local result = frame:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall")
result:SetPoint("BOTTOMLEFT", 24, 22)
result:SetWidth(570)
result:SetJustifyH("LEFT")
local hint = frame:CreateFontString(nil, "OVERLAY", "GameFontDisableSmall")
hint:SetPoint("LEFT", swear[2], "RIGHT", 10, 0)
hint:SetWidth(250)
hint:SetJustifyH("LEFT")

local function TabList()
    local out = {}
    for _, v in ipairs(state.vows) do
        if v.category == state.tab then table.insert(out, v) end
    end
    return out
end

local function Icon(spell)
    local _, _, tex = GetSpellInfo(spell or 0)
    return tex or "Interface\\Icons\\INV_Misc_QuestionMark"
end

function frame.Refresh()
    -- slots
    for i = 1, 2 do
        local b, id = slotBox[i], state.vow[i]
        local v = state.byId[id]
        if i > state.slots then
            b.icon:SetTexture("Interface\\PaperDoll\\UI-Backpack-EmptySlot")
            local lvl = i == 1 and state.minLevel or state.secondLevel
            b.name:SetText(lvl > 0 and ("|cff808080opens at level " .. lvl .. "|r") or "|cff808080no second slot|r")
            b.giveUp:Hide()
        elseif v then
            b.icon:SetTexture(Icon(v.spell))
            b.name:SetText(v.name)
            b.giveUp:Show()
        else
            b.icon:SetTexture("Interface\\PaperDoll\\UI-Backpack-EmptySlot")
            b.name:SetText("|cff1eff00empty - pick a Vow below|r")
            b.giveUp:Hide()
        end
    end
    for _, tb in ipairs(tabButtons) do
        if tb.key == state.tab then tb:LockHighlight() else tb:UnlockHighlight() end
    end
    -- list
    local list = TabList()
    local maxScroll = math.max(0, #list - ROWS)
    state.scroll = math.max(0, math.min(state.scroll, maxScroll))
    for i = 1, ROWS do
        local r, v = rows[i], list[i + state.scroll]
        if v then
            r.vowId = v.id
            r.icon:SetTexture(Icon(v.spell))
            r.icon:SetDesaturated(not v.allowed)
            local sworn = (state.vow[1] == v.id and 1) or (state.vow[2] == v.id and 2) or nil
            r.name:SetText((v.allowed and "|cffffd200" or "|cff808080") .. v.name .. "|r")
            r.tag:SetText(sworn and ("|cff1eff00sworn (slot " .. sworn .. ")|r") or (not v.allowed and ("|cffff4040" .. v.why .. "|r") or ""))
            r.boon:SetText((v.allowed and "|cffffffff" or "|cff909090") .. v.boon .. "|r")
            r.price:SetText((v.allowed and "|cffff7070" or "|cff806060") .. "Price: " .. v.price .. "|r")
            if state.selected == v.id then r.sel:Show() else r.sel:Hide() end
            r:Show()
        else
            r.vowId = nil
            r:Hide()
        end
    end
    scrollText:SetText(maxScroll > 0 and string.format("%d-%d of %d  (mouse wheel)", state.scroll + 1, math.min(#list, state.scroll + ROWS), #list) or "")
    -- buttons
    local v = state.byId[state.selected or 0]
    local why = nil
    if not v then why = "Click a Vow to choose it."
    elseif not v.allowed then why = v.why
    elseif state.combat then why = "Not in combat." end
    for i = 1, 2 do
        local ok = v and v.allowed and not state.combat and i <= state.slots and state.vow[i] ~= v.id
            and state.vow[3 - i] ~= v.id and (state.wait[i] or 0) == 0
        if ok then swear[i]:Enable() else swear[i]:Disable() end
        if i <= math.max(1, state.slots) then swear[i]:Show() else swear[i]:Hide() end
    end
    if not why and v and (state.vow[1] == v.id or state.vow[2] == v.id) then why = "Already sworn." end
    if not why and state.slots == 0 then why = "Vows open at level " .. state.minLevel .. "." end
    hint:SetText(why or "")
end

listBg:SetScript("OnMouseWheel", function(_, delta)
    state.scroll = state.scroll - delta
    frame.Refresh()
end)

local openedAt = 0
local function Open()
    openedAt = GetTime()
    if CloseGossip then CloseGossip() end
    result:SetText("")
    frame:Show()
    Send(".vow data")
end

ChatFrame_AddMessageEventFilter("CHAT_MSG_SYSTEM", function(_, _, msg)
    local tag = string.sub(msg, 1, 6)
    if tag ~= "ARPGO|" and tag ~= "ARPGV|" then return false end   -- ARPGV: servers built before the prefix fix
    if tag == "ARPGV|" and string.match(msg, "^ARPGV|%d") then return false end   -- a loot preview line
    local p = { strsplit("|", msg) }
    local kind = p[2]
    if kind == "open" then
        Open()
    elseif kind == "head" then
        state.slots = tonumber(p[3]) or 0
        state.vow = { tonumber(p[4]) or 0, tonumber(p[5]) or 0 }
        state.minLevel, state.secondLevel, state.level = tonumber(p[6]) or 20, tonumber(p[7]) or 80, tonumber(p[8]) or 0
        state.wait = { tonumber(p[9]) or 0, tonumber(p[10]) or 0 }
        state.combat = p[11] == "1"
        state.pending = {}
    elseif kind == "vow" and state.pending then
        table.insert(state.pending, { id = tonumber(p[3]) or 0, category = p[4] or "general", spell = tonumber(p[5]) or 0,
            allowed = p[6] == "1", why = p[7] or "", name = p[8] or "", boon = p[9] or "", price = p[10] or "" })
    elseif kind == "end" and state.pending then
        state.vows, state.byId = state.pending, {}
        for _, v in ipairs(state.vows) do state.byId[v.id] = v end
        state.pending = nil
        if frame:IsShown() then frame.Refresh() end
    elseif kind == "result" then
        result:SetText((p[3] == "1" and "|cff1eff00" or "|cffff2020") .. (p[4] or "") .. "|r")
    end
    return true
end)

-- The server sends the gossip page right after "open" (the fallback without the add-on): close it when the window took over.
local gossipWatch = CreateFrame("Frame")
gossipWatch:RegisterEvent("GOSSIP_SHOW")
gossipWatch:SetScript("OnEvent", function()
    if frame:IsShown() and GetTime() - openedAt < 1.5 and CloseGossip then CloseGossip() end
end)

SLASH_ARPGVOWS1 = "/vows"
SlashCmdList["ARPGVOWS"] = function() Open() end
