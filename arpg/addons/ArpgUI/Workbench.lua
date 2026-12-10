-- Workbench window (change m11-crafting, owner 2026-11-30: "a nice menu ... similar to crafting in the base game"). The
-- companion's Professions > <profession> > Workbench sends "ARPGW|open|<skill>"; the window asks ".workbench data <skill>" and
-- shows the server's hidden lines:
--   ARPGW|head|skill|name|skillValue|bracket|needSkill|money|ownBracket|skillColour|essenceHave
--   ARPGW|opt|idx|label|green|blue|epic          (1 = makeable in the shown bracket)
--   ARPGW|cost|quality|material|count|have|catalyst|catalystHave|copper|catalystCount|essence
-- m11c (owner 2026-12-01): any bracket 10-90 (< > buttons), skill-ups like a recipe of the bracket's colour, catalysts x3
-- (blue) / x5 (epic) and Salvaged Essence per bracket.
--   ARPGW|end            ARPGW|result|ok|text    ARPGW|none|skill
-- Craft = ".workbench craft <skill> <option> <quality> <bracket>" (the server answers with a result and fresh data).
-- m24-exotic-crafting (owner 2026-12-10): Jewelcrafting and Enchanting also get an "Exotics" page (button top right):
--   ARPGW|exocost|material|count|have|copper|rank
--   ARPGW|exo|effectIdx|name|label|valueMin|valueMax|damageMin|damageMax|enchantSlots   (hundredths of a percent)
--   ARPGW|worn|equipSlot|itemGuid|itemId|slotGroup                                     (Enchanting: worn items)
-- ".workbench exotic <skill> <effectIdx> <bracket> [itemGuid]" cuts the gem / enchants the picked worn item.
-- /workbench <skill id> opens it by hand (164 Blacksmithing, 165 Leatherworking, 197 Tailoring, 755 Jewelcrafting,
-- 202 Engineering, 773 Inscription, 333 Enchanting).

local QUALITY = {
    [2] = { name = "Green", color = "|cff1eff00" },
    [3] = { name = "Blue",  color = "|cff0070dd" },
    [4] = { name = "Epic",  color = "|cffa335ee" },
}
local ROWS = 16
local ESSENCE = 700010
local COLOUR = {
    [4] = "|cffff8040orange - a sure skill-up|r",
    [3] = "|cffffff00yellow - skill-up likely|r",
    [2] = "|cff40c040green - skill-up sometimes|r",
    [1] = "|cff808080grey - no skill-up|r",
    [0] = "|cffff2020skill too low|r",
}

local state = { skill = 0, name = "", skillValue = 0, bracket = 0, need = 0, money = 0, options = {}, costs = {},
                selected = nil, quality = 2, scroll = 0, pending = {}, ownBracket = 0, colour = 0, essence = 0, want = 0,
                exotic = false, exo = {}, exocost = nil, worn = {}, exoSel = nil, target = 1 }
local EXOTIC_SKILLS = { [755] = "Gem", [333] = "Enchant" }

local function Send(cmd) SendChatMessage(cmd, "SAY") end

local frame = CreateFrame("Frame", "ArpgWorkbenchFrame", UIParent)
frame:SetSize(560, 460)
frame:SetPoint("CENTER", -60, 20)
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
tinsert(UISpecialFrames, "ArpgWorkbenchFrame")
CreateFrame("Button", nil, frame, "UIPanelCloseButton"):SetPoint("TOPRIGHT", -6, -6)

local title = frame:CreateFontString(nil, "OVERLAY", "GameFontNormalLarge")
title:SetPoint("TOP", 0, -18)
local sub = frame:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall")
sub:SetPoint("TOP", title, "BOTTOM", 0, -4)

-- Bracket selector (top left): < Level 20 >
local function AskBracket(b)
    state.want = math.max(10, math.min(90, b))
    Send(string.format(".workbench data %d %d", state.skill, state.want))
end
local prevB = CreateFrame("Button", nil, frame, "UIPanelButtonTemplate")
prevB:SetSize(24, 20)
prevB:SetPoint("TOPLEFT", 22, -20)
prevB:SetText("<")
prevB:SetScript("OnClick", function() AskBracket(state.bracket - 10) end)
local bracketText = frame:CreateFontString(nil, "OVERLAY", "GameFontNormal")
bracketText:SetPoint("LEFT", prevB, "RIGHT", 6, 0)
bracketText:SetWidth(66)
local nextB = CreateFrame("Button", nil, frame, "UIPanelButtonTemplate")
nextB:SetSize(24, 20)
nextB:SetPoint("LEFT", bracketText, "RIGHT", 6, 0)
nextB:SetText(">")
nextB:SetScript("OnClick", function() AskBracket(state.bracket + 10) end)

-- Bases / Exotics switch (Jewelcrafting, Enchanting).
local modeB = CreateFrame("Button", nil, frame, "UIPanelButtonTemplate")
modeB:SetSize(90, 20)
modeB:SetPoint("TOPRIGHT", -40, -20)
modeB:SetScript("OnClick", function()
    state.exotic = not state.exotic
    state.scroll = 0
    Refresh()
end)

-- Left: what this profession makes.
local listBg = CreateFrame("Frame", nil, frame)
listBg:SetPoint("TOPLEFT", 20, -56)
listBg:SetSize(230, ROWS * 22 + 8)
listBg:SetBackdrop({ bgFile = "Interface\\Tooltips\\UI-Tooltip-Background", edgeFile = "Interface\\Tooltips\\UI-Tooltip-Border",
    tile = true, tileSize = 16, edgeSize = 12, insets = { left = 3, right = 3, top = 3, bottom = 3 } })
listBg:SetBackdropColor(0, 0, 0, 0.5)

local Refresh
local rows = {}
for i = 1, ROWS do
    local b = CreateFrame("Button", nil, listBg)
    b:SetSize(212, 20)
    b:SetPoint("TOPLEFT", 6, -5 - (i - 1) * 22)
    b:SetHighlightTexture("Interface\\QuestFrame\\UI-QuestTitleHighlight", "ADD")
    local t = b:CreateFontString(nil, "OVERLAY", "GameFontHighlight")
    t:SetPoint("LEFT", 4, 0)
    t:SetJustifyH("LEFT")
    b.text = t
    local sel = b:CreateTexture(nil, "BACKGROUND")
    sel:SetAllPoints()
    sel:SetTexture(1, 0.82, 0, 0.18)
    sel:Hide()
    b.sel = sel
    b:SetScript("OnClick", function(self)
        if state.exotic then state.exoSel = self.idx; state.target = 1 else state.selected = self.idx end
        Refresh()
    end)
    rows[i] = b
end
listBg:EnableMouseWheel(true)
listBg:SetScript("OnMouseWheel", function(_, delta)
    local n = state.exotic and #state.exo or #state.options
    state.scroll = math.max(0, math.min(math.max(0, n - ROWS), state.scroll - delta))
    Refresh()
end)

-- Right: quality tabs, the recipe card, Craft.
local card = CreateFrame("Frame", nil, frame)
card:SetPoint("TOPLEFT", listBg, "TOPRIGHT", 14, 0)
card:SetPoint("BOTTOMRIGHT", -20, 60)

local tabs = {}
for q = 2, 4 do
    local t = CreateFrame("Button", nil, card, "UIPanelButtonTemplate")
    t:SetSize(84, 22)
    t:SetPoint("TOPLEFT", (q - 2) * 90, 0)
    t:SetText(QUALITY[q].name)
    t:SetScript("OnClick", function() state.quality = q; Refresh() end)
    tabs[q] = t
end

local itemName = card:CreateFontString(nil, "OVERLAY", "GameFontNormalLarge")
itemName:SetPoint("TOPLEFT", 0, -36)
itemName:SetWidth(280)
itemName:SetJustifyH("LEFT")
local desc = card:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall")
desc:SetPoint("TOPLEFT", itemName, "BOTTOMLEFT", 0, -4)
desc:SetWidth(280)
desc:SetJustifyH("LEFT")
desc:SetText("A blank base of the chosen level bracket: it rolls the most affixes for its quality.")

local reagentsLabel = card:CreateFontString(nil, "OVERLAY", "GameFontNormal")
reagentsLabel:SetPoint("TOPLEFT", desc, "BOTTOMLEFT", 0, -16)
reagentsLabel:SetText("Reagents:")

local function ReagentLine(y)
    local f = CreateFrame("Button", nil, card)
    f:SetSize(280, 40)
    f:SetPoint("TOPLEFT", reagentsLabel, "BOTTOMLEFT", 0, y)
    local icon = f:CreateTexture(nil, "ARTWORK")
    icon:SetSize(36, 36)
    icon:SetPoint("LEFT")
    local name = f:CreateFontString(nil, "OVERLAY", "GameFontHighlight")
    name:SetPoint("LEFT", icon, "RIGHT", 8, 6)
    name:SetJustifyH("LEFT")
    local count = f:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall")
    count:SetPoint("LEFT", icon, "RIGHT", 8, -9)
    f.icon, f.name, f.count = icon, name, count
    f:SetScript("OnEnter", function(self)
        if self.item and self.item > 0 then
            GameTooltip:SetOwner(self, "ANCHOR_RIGHT")
            GameTooltip:SetHyperlink("item:" .. self.item)
            GameTooltip:Show()
        end
    end)
    f:SetScript("OnLeave", function() GameTooltip:Hide() end)
    return f
end
local matLine = ReagentLine(-6)
local catLine = ReagentLine(-50)
local essLine = ReagentLine(-94)

-- Exotic enchant target (Enchanting): < worn item >
local tPrev = CreateFrame("Button", nil, card, "UIPanelButtonTemplate")
tPrev:SetSize(24, 20)
tPrev:SetPoint("TOPLEFT", reagentsLabel, "BOTTOMLEFT", 0, -56)
tPrev:SetText("<")
local tText = card:CreateFontString(nil, "OVERLAY", "GameFontHighlight")
tText:SetPoint("LEFT", tPrev, "RIGHT", 6, 0)
tText:SetWidth(200)
local tNext = CreateFrame("Button", nil, card, "UIPanelButtonTemplate")
tNext:SetSize(24, 20)
tNext:SetPoint("LEFT", tText, "RIGHT", 6, 0)
tNext:SetText(">")
tPrev:SetScript("OnClick", function() state.target = state.target - 1; Refresh() end)
tNext:SetScript("OnClick", function() state.target = state.target + 1; Refresh() end)

local goldText = card:CreateFontString(nil, "OVERLAY", "GameFontHighlight")
goldText:SetPoint("TOPLEFT", reagentsLabel, "BOTTOMLEFT", 0, -144)
local skillText = card:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall")
skillText:SetPoint("TOPLEFT", goldText, "BOTTOMLEFT", 0, -8)

local result = frame:CreateFontString(nil, "OVERLAY", "GameFontNormal")
result:SetPoint("BOTTOMLEFT", 24, 26)
result:SetWidth(330)
result:SetJustifyH("LEFT")

local craft = CreateFrame("Button", nil, frame, "UIPanelButtonTemplate")
craft:SetSize(120, 24)
craft:SetPoint("BOTTOMRIGHT", -24, 20)
craft:SetText("Craft")
local function FittingWorn()
    local out, e = {}, nil
    for _, x in ipairs(state.exo) do if x.idx == state.exoSel then e = x end end
    if not e then return out end
    for _, w in ipairs(state.worn) do
        if bit.band(w.group, e.slots) ~= 0 then table.insert(out, w) end
    end
    return out
end

craft:SetScript("OnClick", function()
    if state.exotic then
        if not state.exoSel then return end
        local target = ""
        if state.skill == 333 then
            local fit = FittingWorn()
            local w = fit[state.target]
            if not w then return end
            target = " " .. w.guid
        end
        result:SetText("|cffffd100Crafting...|r")
        Send(string.format(".workbench exotic %d %d %d%s", state.skill, state.exoSel, state.bracket, target))
        return
    end
    if state.selected then
        result:SetText("|cffffd100Crafting...|r")
        Send(string.format(".workbench craft %d %d %d %d", state.skill, state.selected, state.quality, state.bracket))
    end
end)

local function ItemLabel(id)
    local name = GetItemInfo(id)
    return name or ("item " .. id)
end

local function Money(copper)
    return GetCoinTextureString and GetCoinTextureString(copper) or (math.floor(copper / 10000) .. "g")
end

local function Pct(h)
    if h % 100 == 0 then return string.format("%d%%", h / 100) end
    return string.format("%.1f%%", h / 100)
end

local function RefreshExotic()
    for q = 2, 4 do tabs[q]:Hide() end
    catLine:Hide(); essLine:Hide()
    for i = 1, ROWS do
        local e = state.exo[i + state.scroll]
        local b = rows[i]
        if e then
            b.idx = e.idx
            b.text:SetText(e.name)
            if state.exoSel == e.idx then b.sel:Show() else b.sel:Hide() end
            b:Show()
        else
            b:Hide()
        end
    end
    local e
    for _, x in ipairs(state.exo) do if x.idx == state.exoSel then e = x end end
    local c = state.exocost
    local isGem = state.skill == 755
    craft:SetText(isGem and "Cut Gem" or "Enchant")
    if not e or not c then
        itemName:SetText("Pick an exotic effect")
        desc:SetText("")
        matLine:Hide(); goldText:SetText(""); skillText:SetText("")
        tPrev:Hide(); tText:Hide(); tNext:Hide()
        craft:Disable()
        return
    end
    itemName:SetText("|cffa335ee" .. (isGem and "Exotic Gem: " or "Exotic Enchant: ") .. e.name .. "|r")
    local line = string.format("%s\n\nRank %d: %s - %s", e.label, c.rank, Pct(e.vmin), Pct(e.vmax))
    if e.dmax > 0 then
        line = line .. string.format(", damage %s - %s of your attack or spell power (the higher)", Pct(e.dmin), Pct(e.dmax))
    end
    desc:SetText(line .. (isGem and "\nFits any socket. One of each exotic effect counts." or ""))
    matLine.item = c.mat
    matLine.icon:SetTexture(c.mat > 0 and GetItemIcon(c.mat) or "Interface\\Icons\\INV_Misc_QuestionMark")
    matLine.name:SetText(ItemLabel(c.mat))
    local enough = c.have >= c.count
    matLine.count:SetText(string.format("%s%d / %d|r", enough and "|cff1eff00" or "|cffff2020", c.have, c.count))
    matLine:Show()
    local ok = enough and state.money >= c.copper
    if not isGem then
        local fit = FittingWorn()
        if #fit == 0 then
            state.target = 1
            tText:SetText("|cffff2020Nothing worn fits this enchant|r")
            ok = false
        else
            if state.target < 1 then state.target = #fit end
            if state.target > #fit then state.target = 1 end
            local w = fit[state.target]
            tText:SetText("On: " .. ItemLabel(w.item))
        end
        tPrev:Show(); tText:Show(); tNext:Show()
    else
        tPrev:Hide(); tText:Hide(); tNext:Hide()
    end
    goldText:SetText("Cost: " .. Money(c.copper))
    local skillOk = state.skillValue >= state.need
    skillText:SetText(skillOk and "" or string.format("|cffff2020Requires %s %d|r", state.name, state.need))
    if ok and skillOk then craft:Enable() else craft:Disable() end
end

Refresh = function()
    title:SetText((state.name ~= "" and state.name or "Profession") .. " Workbench")
    if EXOTIC_SKILLS[state.skill] and #state.exo > 0 then
        modeB:Show()
        modeB:SetText(state.exotic and "Bases" or "Exotics")
    else
        modeB:Hide()
        state.exotic = false
    end
    bracketText:SetText("Level " .. state.bracket)
    if state.bracket <= 10 then prevB:Disable() else prevB:Enable() end
    if state.bracket >= 90 then nextB:Disable() else nextB:Enable() end
    sub:SetText(string.format("Bracket %d%s   -   skill %d (%d needed)   -   %s", state.bracket,
        state.bracket == state.ownBracket and " (yours)" or "", state.skillValue, state.need, COLOUR[state.colour] or ""))
    if state.exotic then
        RefreshExotic()
        return
    end
    for q = 2, 4 do tabs[q]:Show() end
    tPrev:Hide(); tText:Hide(); tNext:Hide()
    craft:SetText("Craft")
    desc:SetText("A blank base of the chosen level bracket: it rolls the most affixes for its quality.")
    -- list
    for i = 1, ROWS do
        local o = state.options[i + state.scroll]
        local b = rows[i]
        if o then
            b.idx = o.idx
            local any = o.q[2] or o.q[3] or o.q[4]
            b.text:SetText((any and "" or "|cff808080") .. o.label)
            if state.selected == o.idx then b.sel:Show() else b.sel:Hide() end
            b:Show()
        else
            b:Hide()
        end
    end
    local o
    for _, x in ipairs(state.options) do if x.idx == state.selected then o = x end end
    for q = 2, 4 do
        if o and o.q[q] then tabs[q]:Enable() else tabs[q]:Disable() end
    end
    local c = state.costs[state.quality]
    if not o or not c then
        itemName:SetText(o and (o.label .. " - not in this bracket") or "Pick something to make")
        matLine:Hide(); catLine:Hide(); essLine:Hide(); goldText:SetText(""); skillText:SetText("")
        craft:Disable()
        return
    end
    itemName:SetText(QUALITY[state.quality].color .. QUALITY[state.quality].name .. " " .. o.label .. "|r")
    local ok = o.q[state.quality] and c.count > 0
    -- material
    matLine.item = c.mat
    matLine.icon:SetTexture(c.mat > 0 and GetItemIcon(c.mat) or "Interface\\Icons\\INV_Misc_QuestionMark")
    matLine.name:SetText(ItemLabel(c.mat))
    local enough = c.have >= c.count
    matLine.count:SetText(string.format("%s%d / %d|r", enough and "|cff1eff00" or "|cffff2020", c.have, c.count))
    matLine:Show()
    ok = ok and enough
    -- catalyst
    if c.cat > 0 then
        catLine.item = c.cat
        catLine.icon:SetTexture(GetItemIcon(c.cat))
        catLine.name:SetText(ItemLabel(c.cat))
        local need = math.max(1, c.catCount)
        catLine.count:SetText(string.format("%s%d / %d|r", c.catHave >= need and "|cff1eff00" or "|cffff2020", c.catHave, need))
        catLine:Show()
        ok = ok and c.catHave >= need
    else
        catLine:Hide()
    end
    -- essences
    if c.essence > 0 then
        essLine.item = ESSENCE
        essLine.icon:SetTexture(GetItemIcon(ESSENCE) or "Interface\\Icons\\INV_Enchant_EssenceCosmicGreater")
        essLine.name:SetText(ItemLabel(ESSENCE))
        essLine.count:SetText(string.format("%s%d / %d|r", state.essence >= c.essence and "|cff1eff00" or "|cffff2020", state.essence, c.essence))
        essLine:Show()
        ok = ok and state.essence >= c.essence
    else
        essLine:Hide()
    end
    goldText:SetText("Cost: " .. Money(c.copper))
    ok = ok and state.money >= c.copper
    local skillOk = state.skillValue >= state.need
    skillText:SetText(skillOk and "" or string.format("|cffff2020Requires %s %d|r", state.name, state.need))
    if ok and skillOk then craft:Enable() else craft:Disable() end
end

local function Open(skill)
    state.skill = skill
    state.options, state.costs, state.selected, state.scroll = {}, {}, nil, 0
    state.exo, state.exocost, state.worn, state.exoSel, state.target, state.exotic = {}, nil, {}, nil, 1, false
    result:SetText("")
    frame:Show()
    Send(".workbench data " .. skill)   -- opens on the character's own bracket
end

ChatFrame_AddMessageEventFilter("CHAT_MSG_SYSTEM", function(_, _, msg)
    if string.sub(msg, 1, 6) ~= "ARPGW|" then return false end
    local p = { strsplit("|", msg) }
    local kind = p[2]
    if kind == "open" then
        Open(tonumber(p[3]) or 0)
    elseif kind == "head" then
        state.skill, state.name = tonumber(p[3]) or 0, p[4] or ""
        state.skillValue, state.bracket, state.need, state.money = tonumber(p[5]) or 0, tonumber(p[6]) or 0, tonumber(p[7]) or 0, tonumber(p[8]) or 0
        state.ownBracket, state.colour, state.essence = tonumber(p[9]) or state.bracket, tonumber(p[10]) or 0, tonumber(p[11]) or 0
        state.pending = { options = {}, costs = {}, exo = {}, worn = {} }
    elseif kind == "opt" and state.pending.options then
        table.insert(state.pending.options, { idx = tonumber(p[3]), label = p[4], q = { [2] = p[5] == "1", [3] = p[6] == "1", [4] = p[7] == "1" } })
    elseif kind == "cost" and state.pending.costs then
        state.pending.costs[tonumber(p[3])] = { mat = tonumber(p[4]) or 0, count = tonumber(p[5]) or 0, have = tonumber(p[6]) or 0,
            cat = tonumber(p[7]) or 0, catHave = tonumber(p[8]) or 0, copper = tonumber(p[9]) or 0,
            catCount = tonumber(p[10]) or 1, essence = tonumber(p[11]) or 0 }
    elseif kind == "exocost" and state.pending.exo then
        state.pending.exocost = { mat = tonumber(p[3]) or 0, count = tonumber(p[4]) or 0, have = tonumber(p[5]) or 0,
            copper = tonumber(p[6]) or 0, rank = tonumber(p[7]) or 0 }
    elseif kind == "exo" and state.pending.exo then
        table.insert(state.pending.exo, { idx = tonumber(p[3]), name = p[4] or "", label = p[5] or "", vmin = tonumber(p[6]) or 0,
            vmax = tonumber(p[7]) or 0, dmin = tonumber(p[8]) or 0, dmax = tonumber(p[9]) or 0, slots = tonumber(p[10]) or 0 })
    elseif kind == "worn" and state.pending.worn then
        table.insert(state.pending.worn, { slot = tonumber(p[3]), guid = p[4], item = tonumber(p[5]) or 0, group = tonumber(p[6]) or 0 })
    elseif kind == "end" then
        state.options, state.costs = state.pending.options or {}, state.pending.costs or {}
        state.exo, state.exocost, state.worn = state.pending.exo or {}, state.pending.exocost, state.pending.worn or {}
        state.pending = {}
        if not state.selected then
            for _, o in ipairs(state.options) do
                if o.q[2] or o.q[3] then state.selected = o.idx break end
            end
        end
        Refresh()
    elseif kind == "result" then
        result:SetText((p[3] == "1" and "|cff1eff00" or "|cffff2020") .. (p[4] or "") .. "|r")
    elseif kind == "none" then
        title:SetText("No workbench for this profession")
    end
    return true
end)

-- Item names arrive later the first time: redraw.
frame:RegisterEvent("GET_ITEM_INFO_RECEIVED")
frame:SetScript("OnEvent", function() if frame:IsShown() then Refresh() end end)

SLASH_ARPGWORKBENCH1 = "/workbench"
SlashCmdList["ARPGWORKBENCH"] = function(msg)
    local skill = tonumber(msg)
    if skill then Open(skill) else DEFAULT_CHAT_FRAME:AddMessage("/workbench <skill id>: 164 Blacksmithing, 165 Leatherworking, 197 Tailoring, 755 Jewelcrafting, 202 Engineering, 773 Inscription, 333 Enchanting") end
end
