-- The harness's probe of sound.py: the levels that the program makes for the DAC in each
-- frame, from the start of the program. SKOOL_MAP the link map, SKOOL_OUT the file to write.
local m = manager.machine
local mem = m.devices[":maincpu"].spaces["program"]
local at = {}
for l in io.lines(os.getenv("SKOOL_MAP")) do
    local n, a = l:match("^_([%w_]+)%s+= %$(%x+) ;")
    if not n then n, a = l:match("^sound_c__([%w_]+)%s+= %$(%x+) ;") end
    if n then at[n] = tonumber(a, 16) end
end
local out = assert(io.open(os.getenv("SKOOL_OUT"), "w"))
P = {}
P.frame = emu.add_machine_frame_notifier(function()
    if P.set or m.time:as_double() < 11 or mem:read_u8(at.sound_frame) == 0 then return end
    P.set = true
    P.sent = mem:install_write_tap(at.send_to, at.send_to, "sent", function()
        local t = m.time:as_double()
        if P.last and t - P.last < 0.005 then return end        -- the second part of a frame
        P.last = t
        local n, h = mem:read_u16(at.lines), {}
        for i = 0, n - 1 do h[#h + 1] = string.format("%02x", mem:read_u8(at.made + i)) end
        out:write(string.format("%.4f ", t), table.concat(h), "\n") out:flush()
    end)
end)
