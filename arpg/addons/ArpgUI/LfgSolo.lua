-- ArpgUI: Dungeon Finder extras (owner 2026-12-08).
--  1. Warlocks can pick Tank (m20 warlock tank: "allow ALL warlocks to queue as Tanks"). The client greys the box out from its
--     class table and drops Tank from what it sends, so the role query answers "tank too" for a warlock, the add-on keeps the
--     Tank choice itself and the server joins the warlock as Tank (".lfgtank on|off", core hook ArpgHooks::LfgRoles).
--  2. A "Solo" box on the Dungeon Finder: while ticked, joining alone gives an instant proposal for you only (no queue, no
--     travel). Leaving the dungeon takes you back to where you joined, as any Dungeon Finder group. Saved per character and
--     sent to the server at login (".lfgsolo on|off"; the answer "ARPGS|lfgsolo|0|1" is hidden).

ArpgUIDB = ArpgUIDB or {}

local _, myClass = UnitClass("player")

-- ---------------------------------------------------------------- 1. warlock tank
if myClass == "WARLOCK" then
    local origUnit = UnitGetAvailableRoles
    if origUnit then
        UnitGetAvailableRoles = function(unit, ...)
            local tank, heal, dps = origUnit(unit, ...)
            if unit and UnitIsUnit(unit, "player") then tank = true end
            return tank, heal, dps
        end
    end
    local origGet = GetAvailableRoles
    if origGet then
        GetAvailableRoles = function(...)
            local tank, heal, dps = origGet(...)
            return true, heal, dps
        end
    end
    -- The client drops Tank from a warlock's stored roles (the box un-ticks itself, owner 2026-12-08), so the add-on keeps the
    -- Tank choice (ArpgUIDB.lfgTank), shows it, and tells the server (".lfgtank on|off"), which joins the warlock as Tank.
    local origSet, origRoles = SetLFGRoles, GetLFGRoles
    if origSet and origRoles then
        SetLFGRoles = function(leader, tank, healer, dps, ...)
            local want = tank and true or false
            if want ~= (ArpgUIDB.lfgTank and true or false) then
                ArpgUIDB.lfgTank = want
                SendChatMessage(".lfgtank " .. (want and "on" or "off"), "SAY")
            end
            -- The client counts no role when only Tank is ticked ("You must select at least one role", owner 2026-12-08), so it
            -- is handed DPS under the hood; the server turns the join into Tank anyway. The real DPS tick is kept apart.
            ArpgUIDB.lfgDps = dps and true or false
            return origSet(leader, tank, healer, (dps or tank) and true or false, ...)
        end
        GetLFGRoles = function(...)
            local leader, tank, healer, dps = origRoles(...)
            if ArpgUIDB.lfgTank then dps = ArpgUIDB.lfgDps and true or false end
            return leader, (ArpgUIDB.lfgTank and true or false), healer, dps
        end
    end
end

local function EnableTankButtons()
    if myClass ~= "WARLOCK" or not LFG_EnableRoleButton then return end
    for _, name in ipairs({ "LFDQueueFrameRoleButtonTank", "RaidFinderQueueFrameRoleButtonTank",
                            "LFDRoleCheckPopupRoleButtonTank", "LFGInvitePopupRoleButtonTank" }) do
        local b = _G[name]
        if b then
            b.permDisabled = false
            LFG_EnableRoleButton(b)
        end
    end
end

-- A one-player Dungeon Finder group makes Blizzard's raid frames release an empty frame (CompactUnitFrame.lua:
-- "Usage: UnitHealthMax("unit")", owner 2026-12-08). Harmless; only that message is dropped, every other error still shows.
do
    local orig = geterrorhandler()
    seterrorhandler(function(msg, ...)
        if type(msg) == "string" and msg:find("CompactUnitFrame", 1, true) and msg:find("UnitHealthMax", 1, true) then
            return
        end
        return orig(msg, ...)
    end)
end

-- ---------------------------------------------------------------- 2. solo box
local function Send(on)
    SendChatMessage(".lfgsolo " .. (on and "on" or "off"), "SAY")
end

ChatFrame_AddMessageEventFilter("CHAT_MSG_SYSTEM", function(_, _, msg)
    if type(msg) ~= "string" then return false end
    local head = string.sub(msg, 1, 14)
    return head == "ARPGS|lfgsolo|" or head == "ARPGS|lfgtank|"
end)

local check
local function MakeCheck()
    if check or not LFDQueueFrame then return end
    check = CreateFrame("CheckButton", "ArpgLfgSoloCheck", LFDQueueFrame, "UICheckButtonTemplate")
    check:SetSize(24, 24)
    local anchor = LFDQueueFrameFindGroupButton
    if anchor then
        check:SetPoint("RIGHT", anchor, "LEFT", -44, 0)   -- left of Find Group: above it covered the list (owner 2026-12-08)
    else
        check:SetPoint("BOTTOMLEFT", LFDQueueFrame, "BOTTOMLEFT", 10, 30)
    end
    local text = _G["ArpgLfgSoloCheckText"]
    if text then text:SetText("Solo") end
    check:SetChecked(ArpgUIDB.lfgSolo and true or false)
    check:SetScript("OnClick", function(self)
        ArpgUIDB.lfgSolo = self:GetChecked() and true or false
        Send(ArpgUIDB.lfgSolo)
    end)
    check:SetScript("OnEnter", function(self)
        GameTooltip:SetOwner(self, "ANCHOR_RIGHT")
        GameTooltip:SetText("Solo Dungeon Finder")
        GameTooltip:AddLine("Ticked: Find Group puts you straight into the dungeon alone - no queue, no travel. Leaving the dungeon takes you back to where you were.", 1, 1, 1, true)
        GameTooltip:AddLine("Only when you are not in a group.", 0.7, 0.7, 0.7, true)
        GameTooltip:Show()
    end)
    check:SetScript("OnLeave", function() GameTooltip:Hide() end)
    LFDQueueFrame:HookScript("OnShow", EnableTankButtons)
end

local boot = CreateFrame("Frame")
boot:RegisterEvent("PLAYER_ENTERING_WORLD")
boot:RegisterEvent("LFG_UPDATE_RANDOM_INFO")
boot:RegisterEvent("PLAYER_SPECIALIZATION_CHANGED")
local sent = false
boot:SetScript("OnEvent", function(_, event)
    MakeCheck()
    EnableTankButtons()
    if event == "PLAYER_ENTERING_WORLD" and not sent then
        sent = true
        Send(ArpgUIDB.lfgSolo and true or false)
        if myClass == "WARLOCK" then
            SendChatMessage(".lfgtank " .. (ArpgUIDB.lfgTank and "on" or "off"), "SAY")
        end
    end
end)
