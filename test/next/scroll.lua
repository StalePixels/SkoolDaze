-- The harness's probe of the scroll: every few seconds of the demo, when the view stands
-- still, all pixels of the skool on Layer 2 must be those of the skool in RAM. SKOOL_MAP
-- is the link map.
local pinesy = ...
local m = manager.machine
local mem = m.devices[":maincpu"].spaces["program"]
local at = {}
for l in io.lines(os.getenv("SKOOL_MAP")) do
    local n, a = l:match("^_([%w_]+)%s+= %$(%x+) ;")
    if n then at[n] = tonumber(a, 16) end
end
local last, seen, count = 0, -1, 0
CHECK = emu.add_machine_frame_notifier(function()
    local now = m.time:as_double()
    if now < 30 or now - last < 1 then return end
    local left, scroll = mem:read_u8(at.g), mem:read_u16(at.scroll)
    if scroll ~= left * 8 or left == seen or mem:read_u8(at.ready) ~= 0 then return end
    last, seen = now, left
    local page, wrong = {}, 0
    local function pixel(p, o)
        page[p] = page[p] or pinesy.ram_read(0x40000 + p * 0x2000, 0x2000)
        return page[p]:byte(o + 1)
    end
    for y = 0, 167 do
        for x = scroll, scroll + 255 do
            local o = (y % 32) * 256 + x % 256
            local v = pixel(18 + y // 32, o)
            -- 240 to 244: the bubble of a teacher, which is on Layer 2 only
            if v ~= pixel(53 + 6 * (x // 256) + y // 32, o) and (v < 240 or v > 244) then wrong = wrong + 1 end
        end
    end
    count = count + 1
    print(string.format("harness: expect view %d at %.1f s, %d pixels differ: %s", left, now, wrong, wrong == 0 and "MATCH" or "DIFFERENT"))
end)
