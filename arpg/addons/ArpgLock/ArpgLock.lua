-- ArpgLock (m26-item-locks, owner 2026-12-10: "a menu or lock toggle with a customizable keybind in a separate add-on ...
-- players have full control"). Lock / unlock the item under the mouse:
--   - key binding: Esc > Key Bindings > ArpgLock > "Lock / unlock the item under the mouse" (no default key)
--   - Alt + Right-click an item in the bags (default bags, Bagnon) or on the character pane
--   - /lock (item under the mouse), /lock list (refresh)
-- The server keeps the lock (mod_arpg, item_instance_arpg_lock): a locked item can be equipped, socketed, enchanted and
-- imbued, but not sold, destroyed, disenchanted, salvaged, mailed, auctioned or traded.
-- Server lines (hidden from chat): ARPGK|list|<bag>:<slot>,...   ARPGK|set|<bag>|<slot>|<0/1>|<item id>   ARPGK|err|<text>
-- Server positions: bag 255 = worn (slots 0-18) and backpack (23-38); bags 1-4 = server bags 19-22.

BINDING_HEADER_ARPGLOCK = "ArpgLock"
BINDING_NAME_ARPGLOCK_TOGGLE = "Lock / unlock the item under the mouse"

local locked = {}                       -- ["<server bag>:<server slot>"] = true
local buttons = setmetatable({}, { __mode = "k" })   -- every button we marked or may mark: button -> { kind, a, b }
local LOCK_TEXTURE = "Interface\\Buttons\\LockButton-Locked-Up"

local function ServerPos(kind, a, b)
	if kind == "inv" then return 255, a - 1 end              -- worn: Lua slot 1-19 = server 0-18
	if a == 0 then return 255, 23 + b - 1 end                -- backpack: server slots 23-38
	if a >= 1 and a <= 4 then return 18 + a, b - 1 end       -- bags 1-4: server 19-22
end

local function IsLocked(kind, a, b)
	local bag, slot = ServerPos(kind, a, b)
	return bag and locked[bag .. ":" .. slot] or false
end

local function Say(msg) DEFAULT_CHAT_FRAME:AddMessage("|cff66ccffArpgLock:|r " .. msg) end
local function Send(cmd) SendChatMessage(cmd, "SAY") end

-- Padlock in the bottom-right corner of a slot.
local function Mark(button, on)
	if not button then return end
	if on and not button.arpgLock then
		local t = button:CreateTexture(nil, "OVERLAY", nil, 7)
		t:SetTexture(LOCK_TEXTURE)
		t:SetSize(16, 16)
		t:SetPoint("BOTTOMRIGHT", 2, -2)
		button.arpgLock = t
	end
	if button.arpgLock then button.arpgLock:SetShown(on) end
end

local function Remember(button, kind, a, b)
	buttons[button] = { kind, a, b }
	Mark(button, IsLocked(kind, a, b))
end

local function RemarkAll()
	for button, pos in pairs(buttons) do
		if button:IsVisible() then Mark(button, IsLocked(pos[1], pos[2], pos[3])) end
	end
end

-- Which slot a frame is: ("bag", bag, slot) / ("inv", slot) / nil. Default bags, Bagnon, character pane.
local function PositionOf(f)
	if not f then return end
	if f.GetBag and f.GetID then                             -- Bagnon ItemSlot
		if f.IsCached and f:IsCached() then return end
		local bag = f:GetBag()
		if type(bag) == "number" and bag >= 0 and bag <= 4 then return "bag", bag, f:GetID() end
		return
	end
	local name = f.GetName and f:GetName() or ""
	if name:match("^ContainerFrame%d+Item%d+$") then         -- default bags
		local bag = f:GetParent():GetID()
		if bag >= 0 and bag <= 4 then return "bag", bag, f:GetID() end
		return
	end
	if name:match("^Character.+Slot$") and f.GetID then      -- character pane
		local slot = f:GetID()
		if slot >= 1 and slot <= 19 then return "inv", slot end
	end
end

local function Toggle(kind, a, b)
	local bag, slot = ServerPos(kind, a, b)
	if not bag then return end
	local link = kind == "inv" and GetInventoryItemLink("player", a) or GetContainerItemLink(a, b)
	if not link then return end
	Send(".lock " .. bag .. " " .. slot)
end

function ArpgLock_ToggleHovered()
	local kind, a, b = PositionOf(GetMouseFocus())
	if kind then
		Toggle(kind, a, b)
	else
		Say("point at an item in your bags or on the character pane.")
	end
end

-- Alt + Right-click (modified clicks don't use or equip the item).
hooksecurefunc("ContainerFrameItemButton_OnModifiedClick", function(self, button)
	if button == "RightButton" and IsAltKeyDown() and not IsShiftKeyDown() and not IsControlKeyDown() then
		local kind, a, b = PositionOf(self)
		if not kind then kind, a, b = "bag", self:GetParent():GetID(), self:GetID() end
		Toggle(kind, a, b)
	end
end)
hooksecurefunc("PaperDollItemSlotButton_OnModifiedClick", function(self, button)
	if button == "RightButton" and IsAltKeyDown() and not IsShiftKeyDown() and not IsControlKeyDown() then
		Toggle("inv", self:GetID())
	end
end)

-- Marks: default bags, character pane, Bagnon.
hooksecurefunc("ContainerFrame_Update", function(frame)
	local bag, name = frame:GetID(), frame:GetName()
	for i = 1, frame.size or 0 do
		local button = _G[name .. "Item" .. i]
		if button then Remember(button, "bag", bag, button:GetID()) end
	end
end)
hooksecurefunc("PaperDollItemSlotButton_Update", function(button)
	local slot = button:GetID()
	if slot and slot >= 1 and slot <= 19 then Remember(button, "inv", slot) end
end)
local function HookBagnon()
	local slot = Bagnon and Bagnon.ItemSlot
	if not slot or slot.arpgLockHooked then return end
	slot.arpgLockHooked = true
	hooksecurefunc(slot, "Update", function(self)
		local kind, a, b = PositionOf(self)
		if kind then Remember(self, kind, a, b) else Mark(self, false) end
	end)
end

-- Tooltip line.
local function AddLine(tip, kind, a, b)
	if IsLocked(kind, a, b) then
		tip:AddLine("|T" .. LOCK_TEXTURE .. ":14|t Locked (Alt+Right-click to unlock)", 1, 0.82, 0)
		tip:Show()
	end
end
hooksecurefunc(GameTooltip, "SetBagItem", function(tip, bag, slot) AddLine(tip, "bag", bag, slot) end)
hooksecurefunc(GameTooltip, "SetInventoryItem", function(tip, unit, slot)
	if unit == "player" and slot and slot <= 19 then AddLine(tip, "inv", slot) end
end)

-- Ask for the list (throttled: bag events come in bursts).
local pending
local ticker = CreateFrame("Frame")
ticker:Hide()
ticker:SetScript("OnUpdate", function(self, elapsed)
	pending = pending - elapsed
	if pending <= 0 then
		self:Hide()
		Send(".lock list")
	end
end)
local function AskList()
	pending = 0.4
	ticker:Show()
end

ChatFrame_AddMessageEventFilter("CHAT_MSG_SYSTEM", function(_, _, msg)
	if msg:sub(1, 6) ~= "ARPGK|" then return false end
	local kind, rest = msg:match("^ARPGK|(%a+)|(.*)$")
	if not kind then return false end
	if kind == "list" then
		wipe(locked)
		for pos in rest:gmatch("(%d+:%d+)") do locked[pos] = true end
		RemarkAll()
	elseif kind == "set" then
		local on, item = rest:match("^%d+|%d+|(%d)|(%d+)$")
		local name = item and select(2, GetItemInfo(tonumber(item))) or "item"
		Say((on == "1" and "|cffffd100Locked|r " or "Unlocked ") .. name)
	elseif kind == "err" then
		Say(rest)
	end
	return true
end)

local f = CreateFrame("Frame")
f:RegisterEvent("PLAYER_LOGIN")
f:RegisterEvent("ADDON_LOADED")
f:RegisterEvent("BAG_UPDATE_DELAYED")
f:RegisterEvent("PLAYER_EQUIPMENT_CHANGED")
f:SetScript("OnEvent", function(_, event)
	HookBagnon()
	if event ~= "ADDON_LOADED" then AskList() end
end)
HookBagnon()

SLASH_ARPGLOCK1 = "/lock"
SlashCmdList["ARPGLOCK"] = function(arg)
	if arg == "list" then AskList() else ArpgLock_ToggleHovered() end
end
