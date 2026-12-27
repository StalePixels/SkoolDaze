-- Calls each sound of the original in MAME's Spectrum and logs when the speaker changes.
local out = assert(io.open(os.getenv("SKOOL_LOG"), "w"))
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem, ports = cpu.spaces["program"], cpu.spaces["io"]
local LIST = { { "walk", 65106 }, { "hit", 60128 }, { "jump", 60139 }, { "shot", 65141 }, { "down", 65114 }, { "shield", 58604 },
    { "bell", 26450, HL = 249 }, { "lines_1", 30552, DE = 10240, AF = 0x0200, stop = 30566 },
    { "lines_2", 30578, DE = 5120, AF = 0x0200, stop = 30592 }, { "theme", 32400 }, { "shields", 32406 } }
local n, level, from = 0, 0, 0
local function next_one()
    n = n + 1
    local s = LIST[n]
    if not s then out:write("DONE\n") out:close() m:exit() return end
    out:write("SOUND ", s[1], "\n")
    level = 0
    mem:write_u8(0x5B80, 0xF3)                          -- 5B80: DI; LD (5BF0),A; HALT
    mem:write_u8(0x5B81, 0x32) mem:write_u8(0x5B82, 0xF0) mem:write_u8(0x5B83, 0x5B) mem:write_u8(0x5B84, 0x76)
    if s.stop then                                      -- a part of a routine: a jump out at its end
        mem:write_u8(s.stop, 0xC3) mem:write_u8(s.stop + 1, 0x80) mem:write_u8(s.stop + 2, 0x5B)
    end
    mem:write_u16(0x5BE0, 0x5B80)
    cpu.state["SP"].value = 0x5BE0
    if s.HL then cpu.state["HL"].value = s.HL end
    if s.DE then cpu.state["DE"].value = s.DE end
    if s.AF then cpu.state["AF"].value = s.AF end
    if cpu.state["HALT"] then cpu.state["HALT"].value = 0 end
    cpu.state["PC"].value = s[2]
    from = m.time:as_double()
end
local wait = 0
local frames = 0
F = emu.add_machine_frame_notifier(function()
    frames = frames + 1
    if frames == 100 then
        local f = assert(io.open(os.getenv("SKOOL_TAP"), "rb"))
        f:seek("set", 7010)
        local code = f:read(40960) f:close()
        for i = 1, #code do mem:write_u8(0x6000 + i - 1, code:byte(i)) end
        TAP = ports:install_write_tap(0x00FE, 0xFFFE, "speaker", function(a, v)
            if a % 2 == 1 or n == 0 then return end
            local l = v >> 4 & 1
            if l ~= level then level = l out:write(math.floor((m.time:as_double() - from) * 3500000 + .5), "\n") end
        end)
        END = mem:install_write_tap(0x5BF0, 0x5BF0, "end", function()
            out:write("END ", math.floor((m.time:as_double() - from) * 3500000 + .5), "\n")
            wait = 3
        end)
        next_one()
    elseif wait > 0 then
        wait = wait - 1
        if wait == 0 then next_one() end
    end
end)
