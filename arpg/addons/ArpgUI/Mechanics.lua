-- Superunique ground mechanics: countdown + banner (change m13-superunique-mechanics, owner 2026-11-30: "give the player a
-- countdown ... similar to DBM ... and also remind them to interrupt when possible"). Our own code (not DBM's).
-- Server lines (hidden from chat):
--   ARPGM|start|interruptible(1/0)|castMs|shape|mobName
--   ARPGM|end|hit|damage   ARPGM|end|dodged|0   ARPGM|end|interrupted|0   ARPGM|end|dead|0
-- /arpgmech sound on|off   /arpgmech test

local frame = CreateFrame("Frame", "ArpgMechanicsFrame", UIParent)
frame:SetSize(600, 140)
frame:SetPoint("CENTER", 0, 170)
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

local function Start(interruptible, ms, shape, name)
    state.interruptible = interruptible
    state.endsAt = GetTime() + ms / 1000
    state.lastShown = -1
    state.resultUntil = 0
    if interruptible then
        banner:SetText("INTERRUPT " .. name .. "!")
        banner:SetTextColor(1, 0.82, 0)
        sub:SetText("Kick, stun or silence it - or get out of the " .. shape)
    else
        banner:SetText("MOVE!  " .. name)
        banner:SetTextColor(1, 0.25, 0.25)
        sub:SetText("Can't be interrupted - leave the " .. shape)
    end
    sub:SetTextColor(1, 1, 1)
    frame:Show()
    Play("start")
end

ChatFrame_AddMessageEventFilter("CHAT_MSG_SYSTEM", function(_, _, msg)
    if string.sub(msg, 1, 6) ~= "ARPGM|" then return false end
    local p = { strsplit("|", msg) }
    if p[2] == "start" then
        Start(p[3] == "1", tonumber(p[4]) or 5000, p[5] or "area", p[6] or "Superunique")
    elseif p[2] == "end" then
        local what = p[3]
        if what == "hit" then
            ShowResult("Hit for " .. (p[4] or "?") .. "!", 1, 0.25, 0.25)
        elseif what == "dodged" then
            ShowResult("Dodged!", 0.2, 1, 0.2)
            Play("go")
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
    elseif msg == "test" then
        Start(true, 5000, "circle", "Test Superunique")
    else
        DEFAULT_CHAT_FRAME:AddMessage("/arpgmech sound on|off, /arpgmech test")
    end
end
