-- Superunique ground mechanics: countdown + banner (change m13-superunique-mechanics, owner 2026-11-30: "give the player a
-- countdown ... similar to DBM ... and also remind them to interrupt when possible"). Our own code (not DBM's).
-- Server lines (hidden from chat):
--   ARPGM|start|interruptible(1/0)|castMs|shape|mobName
--   ARPGM|end|hit|damage   ARPGM|end|dodged|0   ARPGM|end|interrupted|0   ARPGM|end|dead|0   ARPGM|end|hooked|0
--   m19 Lob: ARPGM|lob|throw|colour|flightMs|poolMs|mobName   ARPGM|lob|enter|colour   ARPGM|lob|leave|colour
-- /arpgmech sound on|off   /arpgmech test   /arpgmech lob [colour]   /arpgmech move | reset (where the text is; not DBM's)

-- Where both texts hang (owner 2026-12-26: "the text is too low on the screen"): near the top, dragged with /arpgmech move.
local DEFAULT_Y = -50
local anchor = CreateFrame("Frame", "ArpgMechanicsAnchor", UIParent)
anchor:SetSize(600, 220)
anchor:SetPoint("TOP", 0, DEFAULT_Y)
anchor:SetFrameStrata("DIALOG")
anchor:SetBackdrop({ bgFile = "Interface\\Tooltips\\UI-Tooltip-Background", edgeFile = "Interface\\Tooltips\\UI-Tooltip-Border",
    tile = true, tileSize = 16, edgeSize = 16, insets = { left = 4, right = 4, top = 4, bottom = 4 } })
anchor:SetBackdropColor(0, 0, 0, 0.6)
anchor:SetMovable(true)
anchor:SetClampedToScreen(true)
anchor:EnableMouse(true)
anchor:RegisterForDrag("LeftButton")
anchor:Hide()
local anchorText = anchor:CreateFontString(nil, "OVERLAY", "GameFontNormalLarge")
anchorText:SetPoint("CENTER")
anchorText:SetText("Superunique skill warnings\nDrag me. Type /arpgmech move again when done.")
anchor:SetScript("OnDragStart", anchor.StartMoving)
anchor:SetScript("OnDragStop", function(self)
    self:StopMovingOrSizing()
    local point, _, rel, x, y = self:GetPoint()
    ArpgUIDB = ArpgUIDB or {}
    ArpgUIDB.mechPos = { point, rel, x, y }
end)
local function PlaceAnchor()
    local saved = ArpgUIDB and ArpgUIDB.mechPos
    anchor:ClearAllPoints()
    if saved then
        anchor:SetPoint(saved[1], UIParent, saved[2], saved[3], saved[4])
    else
        anchor:SetPoint("TOP", UIParent, "TOP", 0, DEFAULT_Y)
    end
end
anchor:RegisterEvent("PLAYER_LOGIN")
anchor:SetScript("OnEvent", PlaceAnchor)

local frame = CreateFrame("Frame", "ArpgMechanicsFrame", UIParent)
frame:SetSize(600, 140)
frame:SetPoint("TOP", anchor, "TOP", 0, 0)
frame:SetFrameStrata("HIGH")
frame:Hide()

local banner = frame:CreateFontString(nil, "OVERLAY", "GameFontNormalHuge")
banner:SetPoint("TOP", 0, 0)
local count = frame:CreateFontString(nil, "OVERLAY", "GameFontNormalHuge")
count:SetPoint("TOP", banner, "BOTTOM", 0, -8)
count:SetFont(STANDARD_TEXT_FONT, 54, "THICKOUTLINE")
local sub = frame:CreateFontString(nil, "OVERLAY", "GameFontHighlight")
sub:SetPoint("TOP", count, "BOTTOM", 0, -6)

local state = { endsAt = 0, lastShown = -1, resultUntil = 0, interruptible = false }

local function SoundOn()
    return not (ArpgUIDB and ArpgUIDB.mechSoundOff)
end

local function Play(kind)
    if not SoundOn() then return end
    if kind == "start" then
        PlaySound("RaidWarning")
    elseif kind == "tick" then
        PlaySound("igMainMenuOptionCheckBoxOn")
    elseif kind == "go" then
        PlaySound("ReadyCheck")
    end
end

local function ShowResult(text, r, g, b)
    banner:SetText("")
    count:SetText("")
    sub:SetText(text)
    sub:SetTextColor(r, g, b)
    state.endsAt = 0
    state.resultUntil = GetTime() + 2
    frame:Show()
end

frame:SetScript("OnUpdate", function()
    local now = GetTime()
    if state.endsAt > 0 then
        local left = state.endsAt - now
        if left <= 0 then
            count:SetText("")
            state.endsAt = 0
            state.resultUntil = now + 1.5
            return
        end
        local n = math.ceil(left)
        if n ~= state.lastShown then
            state.lastShown = n
            count:SetText(n)
            if n <= 3 then count:SetTextColor(1, 0.2, 0.2) else count:SetTextColor(1, 0.82, 0) end
            if n <= 3 then Play("tick") end
        end
    elseif state.resultUntil > 0 and now > state.resultUntil then
        state.resultUntil = 0
        frame:Hide()
    end
end)

-- m53: shapes too big to run out of
local STAY = {
    checkers = "stand on a clear square",
    meteors = "stand between the circles",
    cones = "stand between two cones",
    starburst = "get away from it, between two cones - then swap!",
    starburst2 = "SWAP: step onto the ground that just burned",
    beams = "step between two beams - two more waves follow you",
    beams2 = "now crosswise: find the next gap",
    grid = "stand in a clear square",
    triangles = "stand between two triangles",
    spiral = "stand clear of the lines",
    doublex = "get away from it, between two arms",
    -- m54: skills that move you
    undertow = "run away from it, against the pull",
    crosswind = "hold a clear square against the wind - it turns around",
    shockwave = "you get thrown back: land between the rings",
    displace = "you get moved to a random spot: find a gap",
    hook = "step out of the lane or it pulls you in",
    headwind = "run to it, against the wind, or past the wall",
    carousel = "walk against the spin, between two cones",
    trade = "you swapped places: run through it, get behind it",
}

local function Start(interruptible, ms, shape, name)
    local how = STAY[shape]
    state.interruptible = interruptible
    state.endsAt = GetTime() + ms / 1000
    state.lastShown = -1
    state.resultUntil = 0
    if interruptible then
        banner:SetText("INTERRUPT " .. name .. "!")
        banner:SetTextColor(1, 0.82, 0)
        sub:SetText("Kick, stun or silence it - or " .. (how or "get out of the " .. shape))
    else
        banner:SetText("MOVE!  " .. name)
        banner:SetTextColor(1, 0.25, 0.25)
        sub:SetText("Can't be interrupted - " .. (how or "leave the " .. shape))
    end
    sub:SetTextColor(1, 1, 1)
    frame:Show()
    Play("start")
end

-- m19 Lob: a second, smaller alert below the ground-skill one (a ground skill may start while a Lob is in the air).
local LOB = {
    venom    = { "Venom",    0.35, 1.0,  0.25, "" },
    embers   = { "Embers",   1.0,  0.35, 0.1,  "" },
    frost    = { "Frost",    0.4,  0.75, 1.0,  "Slowed" },
    shadow   = { "Shadow",   0.75, 0.4,  1.0,  "Silenced" },
    radiance = { "Radiance", 1.0,  0.9,  0.35, "Blinded" },
    storm    = { "Storm",    0.55, 0.85, 1.0,  "Disarmed" },
}
local lob = CreateFrame("Frame", "ArpgLobFrame", UIParent)
lob:SetSize(500, 90)
lob:SetPoint("TOP", anchor, "TOP", 0, -130)
lob:SetFrameStrata("HIGH")
lob:Hide()
local lobBanner = lob:CreateFontString(nil, "OVERLAY", "GameFontNormalLarge")
lobBanner:SetPoint("TOP", 0, 0)
lobBanner:SetFont(STANDARD_TEXT_FONT, 26, "THICKOUTLINE")
local lobCount = lob:CreateFontString(nil, "OVERLAY", "GameFontNormalLarge")
lobCount:SetPoint("TOP", lobBanner, "BOTTOM", 0, -4)
lobCount:SetFont(STANDARD_TEXT_FONT, 34, "THICKOUTLINE")
local lobSub = lob:CreateFontString(nil, "OVERLAY", "GameFontHighlight")
lobSub:SetPoint("TOP", lobCount, "BOTTOM", 0, -4)
local lobState = { landsAt = 0, inside = false, hideAt = 0 }

local function LobInfo(colour)
    return LOB[colour] or { "Pool", 1, 1, 1, "" }
end

lob:SetScript("OnUpdate", function()
    local now = GetTime()
    if lobState.inside then return end
    if lobState.landsAt > 0 then
        local left = lobState.landsAt - now
        if left > 0 then
            lobCount:SetText(string.format("%.1f", left))
            return
        end
        lobState.landsAt = 0
        lobCount:SetText("")
        lobSub:SetText("Pool down - stay out of it")
        lobState.hideAt = now + 1.5
    end
    if lobState.hideAt > 0 and now > lobState.hideAt then
        lobState.hideAt = 0
        lob:Hide()
    end
end)

local function LobThrow(colour, ms, name)
    local i = LobInfo(colour)
    lobState.landsAt = GetTime() + (ms or 2000) / 1000
    lobState.hideAt = 0
    lobBanner:SetText("INCOMING: " .. i[1] .. " pool")
    lobBanner:SetTextColor(i[2], i[3], i[4])
    lobCount:SetTextColor(i[2], i[3], i[4])
    lobSub:SetText((name or "Superunique") .. " lobbed it at your spot - move away!")
    lobSub:SetTextColor(1, 1, 1)
    lob:Show()
    Play("tick")
end

local function LobEnter(colour)
    local i = LobInfo(colour)
    lobState.inside = true
    lobState.landsAt = 0
    lobState.hideAt = 0
    lobBanner:SetText("LEAVE THE POOL!" .. (i[5] ~= "" and ("  " .. i[5]) or ""))
    lobBanner:SetTextColor(1, 0.25, 0.25)
    lobCount:SetText("")
    lobSub:SetText(i[1] .. ": " .. "damage every second while you stand in it")
    lobSub:SetTextColor(i[2], i[3], i[4])
    lob:Show()
    Play("start")
end

local function LobLeave()
    lobState.inside = false
    lobBanner:SetText("")
    lobSub:SetText("Out of the pool")
    lobSub:SetTextColor(0.2, 1, 0.2)
    lobState.hideAt = GetTime() + 1
end

ChatFrame_AddMessageEventFilter("CHAT_MSG_SYSTEM", function(_, _, msg)
    if string.sub(msg, 1, 6) ~= "ARPGM|" then return false end
    local p = { strsplit("|", msg) }
    if p[2] == "lob" then
        if p[3] == "throw" then
            LobThrow(p[4], tonumber(p[5]), p[7])
        elseif p[3] == "enter" then
            LobEnter(p[4])
        elseif p[3] == "leave" then
            LobLeave()
        end
    elseif p[2] == "start" then
        Start(p[3] == "1", tonumber(p[4]) or 5000, p[5] or "area", p[6] or "Superunique")
    elseif p[2] == "end" then
        local what = p[3]
        if what == "hit" then
            ShowResult("Hit for " .. (p[4] or "?") .. "!", 1, 0.25, 0.25)
        elseif what == "dodged" then
            ShowResult("Dodged!", 0.2, 1, 0.2)
            Play("go")
        elseif what == "hooked" then
            ShowResult("Hooked!", 1, 0.25, 0.25)
        elseif what == "interrupted" then
            ShowResult("Interrupted!", 0.2, 1, 0.2)
            Play("go")
        else
            ShowResult("", 1, 1, 1)
        end
    end
    return true
end)

SLASH_ARPGMECH1 = "/arpgmech"
SlashCmdList["ARPGMECH"] = function(msg)
    msg = string.lower(msg or "")
    ArpgUIDB = ArpgUIDB or {}
    if msg == "sound off" then
        ArpgUIDB.mechSoundOff = true
        DEFAULT_CHAT_FRAME:AddMessage("ArpgUI: mechanic sounds off")
    elseif msg == "sound on" then
        ArpgUIDB.mechSoundOff = nil
        DEFAULT_CHAT_FRAME:AddMessage("ArpgUI: mechanic sounds on")
    elseif msg == "move" then
        if anchor:IsShown() then anchor:Hide() else anchor:Show() end
    elseif msg == "reset" then
        ArpgUIDB.mechPos = nil
        PlaceAnchor()
    elseif msg == "test" then
        Start(true, 5000, "circle", "Test Superunique")
    elseif string.sub(msg, 1, 3) == "lob" then
        local colour = string.match(msg, "^lob%s+(%a+)") or "shadow"
        LobThrow(colour, 2000, "Test Superunique")
    else
        DEFAULT_CHAT_FRAME:AddMessage("/arpgmech move (drag the text), /arpgmech reset, /arpgmech sound on|off, /arpgmech test, /arpgmech lob [venom|embers|frost|shadow|radiance|storm]")
    end
end
