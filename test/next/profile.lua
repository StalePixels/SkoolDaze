-- The harness's probe for a profile: lockstep.lua, and what the CPU does in the frames
-- that take more than SKOOL_SLOW ms. Writes SKOOL_OUT.prof, functions by their time.
local chunk = assert(loadfile(os.getenv("SKOOL_HERE") .. "/lockstep.lua"))
chunk(...)
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem = cpu.spaces["program"]
local names = { main = {}, rules = {}, view = {} }
for l in io.lines(os.getenv("SKOOL_MAP")) do
    local n, a, rest = l:match("^([%w_]+)%s+= %$(%x+) ;(.*)")
    if n and not n:match("^__") and rest:match("addr") then
        a = tonumber(a, 16)
        local where = rest:match("BANK_22") and "rules" or rest:match("BANK_23") and "view" or (a >= 0x8000 and a < 0xC000) and "main"
        if where and not n:match("_%d+_%d+$") and not n:match("^l_") then table.insert(names[where], { a, n }) end
    end
end
for _, t in pairs(names) do table.sort(t, function(x, y) return x[1] < y[1] end) end
local function find(t, pc)
    local best = "?"
    for _, e in ipairs(t) do if e[1] > pc then break end best = e[2] end
    return best
end
local limit = tonumber(os.getenv("SKOOL_SLOW") or "17") / 1000
local total, now, since = {}, {}, 0
local view_mark
local co = coroutine.create(function()
    while m.time:as_double() < 21 do emu.wait(0.05) end
    PROFILE_READY = mem:install_write_tap(tonumber(os.getenv("SKOOL_READY")), tonumber(os.getenv("SKOOL_READY")), "prof", function(_, v)
        local t = m.time:as_double()
        if v == 0 then now, since = {}, t
        elseif since > 0 and t - since > limit then
            for k, c in pairs(now) do total[k] = (total[k] or 0) + c end
            total.frames = (total.frames or 0) + 1
        end
    end)
    local last = 0
    while true do
        emu.wait(0.0002)
        local pc = cpu.state["PC"].value
        local k
        if pc >= 0xC000 then
            local v = mem:read_u16(tonumber(os.getenv("SKOOL_SIGN"))) == tonumber(os.getenv("SKOOL_SIGN_VIEW"))
            k = (v and "view." or "rules.") .. find(v and names.view or names.rules, pc)
        else k = "main." .. find(names.main, pc) end
        now[k] = (now[k] or 0) + 1
        last = last + 1
        if last % 20000 == 0 then
            local t = {}
            for n, c in pairs(total) do t[#t + 1] = { c, n } end
            table.sort(t, function(a, b) return a[1] > b[1] end)
            local f = assert(io.open(os.getenv("SKOOL_OUT") .. ".prof", "w"))
            for i = 1, math.min(40, #t) do f:write(t[i][1], " ", t[i][2], "\n") end
            f:close()
        end
    end
end)
coroutine.resume(co)
PROFILE = co
