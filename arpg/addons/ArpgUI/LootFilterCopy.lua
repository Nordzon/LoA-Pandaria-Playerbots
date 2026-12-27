-- ArpgUI: "Copy from..." window for the loot filter (m62): takes over another character's rules, order and ticks included.
-- ".lootfilter sources" answers "ARPGC|<count>|<name>:<class>:<rules>:<switched on>|..." (this account's characters);
-- the name box takes any other character. Nothing changes until the Copy button is pressed.
if not ArpgLootFilterFrame then return end

local MAX = 24
local chosen

local win = CreateFrame("Frame", "ArpgLootFilterCopy", UIParent)
win:SetSize(360, 220)
win:SetPoint("CENTER", 300, 0)
win:SetFrameStrata("DIALOG")
win:SetToplevel(true)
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
tinsert(UISpecialFrames, "ArpgLootFilterCopy")

local close = CreateFrame("Button", nil, win, "UIPanelCloseButton")
close:SetPoint("TOPRIGHT", -6, -6)
local title = win:CreateFontString(nil, "OVERLAY", "GameFontNormalLarge")
title:SetPoint("TOP", 0, -20)
title:SetText("Copy loot filter from")
local empty = win:CreateFontString(nil, "OVERLAY", "GameFontDisableSmall")
empty:SetPoint("TOP", title, "BOTTOM", 0, -12)
empty:SetWidth(312)

local question = win:CreateFontString(nil, "OVERLAY", "GameFontHighlight")
question:SetPoint("BOTTOMLEFT", 24, 50)
question:SetWidth(312)
question:SetHeight(28)
question:SetJustifyH("LEFT")

local copy = CreateFrame("Button", nil, win, "UIPanelButtonTemplate")
copy:SetSize(110, 22)
copy:SetPoint("BOTTOMLEFT", 24, 20)
copy:SetText("Copy")
local cancel = CreateFrame("Button", nil, win, "UIPanelButtonTemplate")
cancel:SetSize(110, 22)
cancel:SetPoint("BOTTOMRIGHT", -24, 20)
cancel:SetText("Cancel")
cancel:SetScript("OnClick", function() win:Hide() end)

local buttons = {}
local function Choose(name)
    chosen = name
    for _, b in ipairs(buttons) do
        if name and b.name == name then b:LockHighlight() else b:UnlockHighlight() end
    end
    if name then
        question:SetText("Replace this character's " .. ArpgLootFilterCount() .. " rules with those of |cffffd100" .. name .. "|r?")
        copy:Enable()
    else
        question:SetText("")
        copy:Disable()
    end
end

local box = CreateFrame("EditBox", "ArpgLootFilterCopyName", win, "InputBoxTemplate")
box:SetSize(150, 20)
box:SetPoint("BOTTOMRIGHT", -26, 84)
box:SetAutoFocus(false)
box:SetMaxLetters(24)
box:SetScript("OnTextChanged", function(self, user)
    if not user then return end
    local name = string.gsub(self:GetText(), "%s", "")
    Choose(name ~= "" and name or nil)
end)
box:SetScript("OnEnterPressed", function(self) self:ClearFocus() end)
box:SetScript("OnEscapePressed", function(self) self:ClearFocus() end)
local boxLabel = win:CreateFontString(nil, "OVERLAY", "GameFontNormal")
boxLabel:SetPoint("BOTTOMLEFT", 24, 88)
boxLabel:SetText("Another character:")

copy:SetScript("OnClick", function()
    if chosen then ArpgLootFilterSend(".lootfilter copy " .. chosen) end
    win:Hide()
end)

for i = 1, MAX do
    local b = CreateFrame("Button", nil, win, "UIPanelButtonTemplate")
    b:SetSize(154, 22)
    b:SetPoint("TOPLEFT", 24 + ((i - 1) % 2) * 158, -46 - math.floor((i - 1) / 2) * 25)
    b:SetScript("OnClick", function(self)
        box:SetText("")
        box:ClearFocus()
        Choose(self.name)
    end)
    b:SetScript("OnEnter", function(self)
        GameTooltip:SetOwner(self, "ANCHOR_RIGHT")
        GameTooltip:SetText(self.name)
        GameTooltip:AddLine(self.count .. " rules, " .. self.on .. " switched on", 1, 1, 1)
        GameTooltip:Show()
    end)
    b:SetScript("OnLeave", function() GameTooltip:Hide() end)
    b:Hide()
    buttons[i] = b
end

local function Show(list)
    for i, b in ipairs(buttons) do
        local s = list[i]
        b.name = s and s.name
        if s then
            local _, token = GetClassInfo(s.class)
            local c = token and RAID_CLASS_COLORS[token]
            b.count, b.on = s.count, s.on
            b:SetText((c and string.format("|cff%02x%02x%02x", c.r * 255, c.g * 255, c.b * 255) or "|cffffffff") .. s.name .. "|r (" .. s.on .. "/" .. s.count .. ")")
            b:Show()
        else
            b:Hide()
        end
    end
    local n = math.min(#list, MAX)
    empty:SetText(n == 0 and "No other character on this account has changed its filter yet. Type a name below." or "")
    win:SetHeight(170 + math.max(1, math.ceil(n / 2)) * 25)
    Choose(chosen)
end

win:SetScript("OnShow", function()
    box:SetText("")
    chosen = nil
    Show({})
    empty:SetText("")
    ArpgLootFilterSend(".lootfilter sources")
end)

ChatFrame_AddMessageEventFilter("CHAT_MSG_SYSTEM", function(_, _, msg)
    if type(msg) ~= "string" or string.sub(msg, 1, 6) ~= "ARPGC|" then return false end
    local list = {}
    for name, class, count, on in string.gmatch(msg, "([^|:]+):(%d+):(%d+):(%d+)") do
        list[#list + 1] = { name = name, class = tonumber(class), count = tonumber(count), on = tonumber(on) }
    end
    Show(list)
    return true
end)

local open = CreateFrame("Button", nil, ArpgLootFilterFrame, "UIPanelButtonTemplate")
open:SetSize(106, 22)
open:SetPoint("BOTTOMLEFT", 246, 18)
open:SetText("Copy from...")
open:SetScript("OnClick", function() if win:IsShown() then win:Hide() else win:Show() end end)
ArpgLootFilterFrame:HookScript("OnHide", function() win:Hide() end)
