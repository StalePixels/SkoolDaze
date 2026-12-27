-- The harness's probe of lockstep.py. It gives the program on the Next the random
-- numbers, the keys and the pokes of a log of the original, and writes the state of the
-- rules after each pass, and the time of each picture.
--   SKOOL_MAP the link map    SKOOL_LOG the original's log    SKOOL_OUT the file to write
--   SKOOL_DEMO 1: the log is of the demo
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem = cpu.spaces["program"]
local at = {}
for l in io.lines(os.getenv("SKOOL_MAP")) do
    local n, a = l:match("^_([%w_]+)%s+= %$(%x+) ;")
    if n then at[n] = tonumber(a, 16) end
end
local lines = {}
for l in io.lines(os.getenv("SKOOL_LOG")) do
    if not l:match("^[TP]") then lines[#lines + 1] = l elseif l:match("^P") then lines[#lines + 1] = "P" end
end
local out = assert(io.open(os.getenv("SKOOL_OUT"), "w"))
local demo = os.getenv("SKOOL_DEMO") == "1"
local next_line, feeding, over = 1, false, false
local idle, idle_keys = 0, { 120, 110 }         -- a key ends the demo, then n: no new names

if os.getenv("SKOOL_60") == "1" then            -- NextReg 5 bit 2
    local io_space, n = cpu.spaces["io"], 0
    SIXTY = emu.add_machine_frame_notifier(function()
        n = n + 1
        if n == 370 then
            io_space:write_u8(0x243b, 5)
            io_space:write_u8(0x253b, io_space:read_u8(0x253b) | 4)
        end
    end)
end

local function take(kind)
    local v = lines[next_line] and lines[next_line]:match("^" .. kind .. " (%d+)")
    if v then next_line = next_line + 1 end
    return tonumber(v)
end

-- a function of main memory becomes: LD A,(address); LD L,A; RET
local function patch(name, address)
    local a = at[name]
    for i, v in ipairs({ 0x3A, address & 255, address >> 8, 0x6F, 0xC9 }) do mem:write_u8(a + i - 1, v) end
end

local G = { [32711] = 43, [32746] = 51, [32747] = 52, [32760] = 59, [32761] = 60, [32763] = 61, [32512] = 0, [32749] = 17, [32751] = 24, [32753] = 31 }
for i = 0, 3 do
    G[32667 + i], G[32671 + i] = 4 + i, 8 + i
    for b = 0, 2 do G[32680 + 6 * b + i] = 18 + 7 * b + i end
end
local function pokes()
    while lines[next_line] and lines[next_line]:match("^W") do
        local a, v = lines[next_line]:match("^W (%d+) (%d+)")
        a, v = tonumber(a), tonumber(v)
        next_line = next_line + 1
        if a >= 38912 and a < 44300 then
            mem:write_u8(at.people + 32 * ((a >> 8) - 152) + (a & 255) - 96, v)
        elseif a >= 65024 then mem:write_u8(a - 0x8000, v)      -- the timetable, in MMU3
        elseif a == 32760 then
            local c = ((mem:read_u8(at.g + 58) - 1) & 255 | v << 8) + 1
            mem:write_u8(at.g + 58, c & 255) mem:write_u8(at.g + 59, c >> 8)
        else
            mem:write_u8(at.g + assert(G[a], "poke " .. a), v)
        end
    end
end

local pass, clock = 0, -1
local function state()
    local t = {}
    for i = 0, 671 do t[#t + 1] = string.format("%02x", mem:read_u8(at.people + i)) end
    t[#t + 1] = " "
    for i = 0, 65 do t[#t + 1] = string.format("%02x", mem:read_u8(at.g + i)) end
    pass = pass + 1
    out:write("S ", pass, " ", table.concat(t), "\n")
end

local function pass_ends()
    if not feeding or over then return end
    local c = mem:read_u16(at.g + 58)
    if c == clock then return end
    if pass == 0 and c == 1 then pokes() return end      -- a new game is ready
    clock = c
    if lines[next_line] ~= "P" then
        out:write("LEFT ", pass + 1, " ", tostring(lines[next_line]), "\n") out:close() over = true m:exit() return
    end
    state()
    next_line = next_line + 1
    pokes()
    clock = mem:read_u16(at.g + 58)     -- a poke can change it
    if not lines[next_line] or lines[next_line] == "DONE" then out:write("END\n") out:close() over = true m:exit() end
end

local frames, set = 0, false
PROBE = {}
PROBE.frame = emu.add_machine_frame_notifier(function()
    if set or m.time:as_double() < 11 or mem:read_u8(at.chance) == 0 then return end
    set = true
    PROBE.go = mem:install_write_tap(at.g + 51, at.g + 51, "mode", function(_, v)
        if not demo and v == 1 and not feeding then feeding = true end
    end)
    patch("chance", 0xBFF0) patch("frames_low", 0xBFF1) patch("key_get", 0xBFF2)
    if demo then feeding = true end
    PROBE.chance = mem:install_read_tap(0xBFF0, 0xBFF0, "chance", function()
        if not feeding then idle = (idle * 5 + 77) & 255 return idle end
        local v = take("R")
        if not v and not over then
            out:write("WANTS R ", pass + 1, " ", tostring(lines[next_line]), "\n") out:close() over = true m:exit()
        end
        return v or 0
    end)
    PROBE.low = mem:install_read_tap(0xBFF1, 0xBFF1, "low", function()
        return feeding and take("F") or 0
    end)
    PROBE.key = mem:install_read_tap(0xBFF2, 0xBFF2, "key", function()
        if not feeding then
            if m.time:as_double() < 20 then return 0 end
            return table.remove(idle_keys, 1) or 0
        end
        local v = take("K") or 0
        if (v < 32 and v ~= 13) or v > 127 then v = 0 end
        return v
    end)
    PROBE.clock = mem:install_write_tap(at.phase, at.phase, "phase", pass_ends)
    -- the time of the work for each picture
    PROBE.ready = mem:install_write_tap(at.ready, at.ready, "ready", function(_, v)
        if v == 0 then PROBE.sent = m.time:as_double()
        elseif PROBE.sent then
            PROBE.work = m.time:as_double() - PROBE.sent
        end
    end)
    PROBE.seen = 0
    PROBE.frames = emu.add_machine_frame_notifier(function()
        if over then return end
        out:write(string.format("F %d %.3f\n", pass, (PROBE.work or 0) * 1000))
        PROBE.work = nil
    end)
end)
