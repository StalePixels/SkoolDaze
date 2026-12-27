-- Runs the original in a 48K Spectrum in MAME, from the bytes of the tape, and logs
-- each pass of its main loop. test/rules/rules.py starts it. The log has a line for each
-- random number (R), each frame count that a rule reads (F), each key (K), each pass (P),
-- with the state at its end, and T with the time of the pass in T-states.
local out = assert(io.open(os.getenv("SKOOL_LOG"), "w"))
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem = cpu.spaces["program"]
local PASSES = tonumber(os.getenv("SKOOL_PASSES"))

-- "key PASS CODE" and "poke PASS ADDRESS VALUE"
local todo = {}
for l in io.lines(os.getenv("SKOOL_LIST")) do
    local w, p, a, b = l:match("^(%a+) (%d+) (%d+) ?(%d*)")
    if w then
        p = tonumber(p)
        todo[p] = todo[p] or {}
        table.insert(todo[p], { w, tonumber(a), tonumber(b) })
    end
end

local function hex(a, n)
    local t = {}
    for i = a, a + n - 1 do t[#t + 1] = string.format("%02x", mem:read_u8(i)) end
    return table.concat(t)
end

local pass, started, stopped, begin = 0, false, false, 0
local function pc() return cpu.state["PC"].value end
local function finish(why)
    if stopped then return end
    stopped = true
    out:write(why, "\n") out:close() m:exit()
end

-- The clock is counted down in this moment, so a poke of it waits for the next read.
local clock_poke
local function poke(a, v)
    mem:write_u8(a, v)
    out:write(string.format("W %d %d\n", a, v))
end

local function pass_start()
    pass = pass + 1
    begin = m.time:as_double()
    for _, e in ipairs(todo[pass] or {}) do
        if e[1] == "key" then
            mem:write_u8(23560, e[2])
            mem:write_u8(23611, mem:read_u8(23611) | 32)
        elseif e[2] == 32760 then
            clock_poke = e[3]
        else
            poke(e[2], e[3])
        end
    end
end

local function pass_pokes()
    if clock_poke then
        local v = clock_poke
        clock_poke = nil
        poke(32760, v)
    end
end

local function pass_end()
    local t = { string.format("P %d ", pass) }
    for h = 152, 172 do t[#t + 1] = hex(h * 256 + 96, 30) end
    t[#t + 1] = " " .. hex(32512, 256)
    out:write(table.concat(t), "\n")
    if pass >= PASSES then finish("DONE") end
end

local function start()
    local f = assert(io.open(os.getenv("SKOOL_TAP"), "rb"))
    f:seek("set", 7010)
    local code = f:read(40960)
    f:close()
    for i = 1, #code do mem:write_u8(0x6000 + i - 1, code:byte(i)) end
    taps = {
        mem:install_write_tap(32766, 32766, "random", function()
            if pc() >= 24993 and pc() < 25008 then out:write("R ", cpu.state["AF"].value >> 8, "\n") end
        end),
        mem:install_read_tap(23672, 23672, "frames", function(_, v)
            local p = pc()
            if (p >= 31698 and p <= 31702) or (p >= 63046 and p <= 63050) then out:write("F ", v, "\n") end
        end),
        mem:install_read_tap(23560, 23560, "key", function(_, v)
            local p = pc()
            if p >= 26434 and p <= 26438 then out:write("K ", v, "\n") end
        end),
        mem:install_write_tap(32760, 32760, "clock", function()
            if pc() >= 26477 and pc() <= 26481 then pass_start() end
        end),
        mem:install_read_tap(32765, 32765, "moved", pass_pokes),
        mem:install_read_tap(32762, 32762, "wait", function()
            if begin > 0 then
                out:write(string.format("T %d %d %d\n", pass, math.floor((m.time:as_double() - begin) * 3500000 + .5), mem:read_u8(23672)))
                begin = 0
            end
        end),
        mem:install_write_tap(32762, 32762, "end", function()
            if pc() >= 26568 and pc() <= 26570 then pass_end() end
        end),
    }
    if os.getenv("SKOOL_MODE") == "demo" then
        mem:write_u8(32705, 0)
        cpu.state["HL"].value = 0
        cpu.state["PC"].value = 26902
    else
        cpu.state["PC"].value = 26909
    end
    cpu.state["SP"].value = 23806
    started = true
end

local frames = 0
emu.register_frame_done(function()
    frames = frames + 1
    if frames == 100 then
        local ok, e = pcall(start)
        if not ok then finish("ERROR " .. tostring(e)) end
    end
end)
