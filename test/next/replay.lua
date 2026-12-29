-- A probe of pinesy-harness for replay.sh: plays with random keys and writes
-- the state of the game at each call of the rules, and all dice, to MOVIE_LOG.
--   MOVIE_SEED     the random keys
local pinesy = ...
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem = cpu.spaces["program"]
local out = assert(io.open(os.getenv("MOVIE_LOG"), "w"))
local at = {}
for l in io.lines(os.getenv("MOVIE_MAP")) do
    local n, a = l:match("^_?([%w_]+)%s+= %$(%x+)")
    if n then at[n] = tonumber(a, 16) & 0xFFFF end
end
local seed = tonumber(os.getenv("MOVIE_SEED") or "1") * 7919 + 12345
local function rnd(n) seed = (seed * 1103515245 + 12345) & 0x7FFFFFFF; return (seed >> 12) % n end
local fields = {}
for _, p in pairs(m.ioport.ports) do
    for name, f in pairs(p.fields) do
        local k = name:match("^(%w)%s") or name:match("^(%w)$")
        if k and not fields[k:upper()] then fields[k:upper()] = f end
        if name:match("^ENTER") then fields.ENTER = f end
        if name:match("^SPACE") then fields.SPACE = f end
    end
end
-- Every variable that the rules change, with its size. replay.c has the same list.
local vars = {}
for n, s in (os.getenv("MOVIE_VARS")):gmatch("([%w_]+):(%d+)") do vars[#vars + 1] = { assert(at[n], n), tonumber(s) } end
local held, dice, passes, busy = nil, {}, 0, false
local function press(k) if held then held:clear_value(); held = nil end if k then held = fields[k]; held:set_value(1) end end
local dice_at
for n, a in pairs(at) do if n:match("^main_c__dice_d_") then dice_at = a end end
DICE = mem:install_write_tap(dice_at, dice_at, "dice", function(o, d) dice[#dice + 1] = string.format("%02x", d & 255) end)
local function poke(n, o, v) mem:write_u8(at[n] + o, v); out:write(string.format("poke %s %d %d\n", n, o, v)) end
local function dump(name)
    out:write(name, " ", table.concat(dice), " ")
    dice = {}
    local t = {}
    for _, v in ipairs(vars) do for i = 0, v[2] - 1 do t[#t + 1] = string.format("%02x", mem:read_u8(v[1] + i)) end end
    out:write(table.concat(t), "\n")
end
-- How many pictures come in how many frames, for each room.
local frames, shown, worst = 0, 0, 0
local out_at
for n, a in pairs(at) do if n:match("^show_c__queue_out") then out_at = a end end
SHOWN = mem:install_write_tap(out_at, out_at, "shown", function(o, d) if d & 255 ~= 0 then shown = shown + 1 end end)
FRAMES = mem:install_write_tap(at.frames, at.frames, "frames", function() frames = frames + 1 end)
local stack, room_was = 0xFFFF, nil
local function rate()
    if room_was and frames > 20 then
        out:write(string.format("rate %02x %d %d short %d stack %04x\n", room_was, frames, shown, mem:read_u8(at.slots_short), stack)); out:flush()
    end
    room_was = mem:read_u8(at.at + 6)
    frames, shown = 0, 0
end
-- Every picture of a thing must be one that build.c has made.
local told = {}
local function pictures()
    for i = 0, 39 do
        local a = at.things + i * 20
        local p = mem:read_u8(a + 1)
        if mem:read_u8(a) ~= 0 and p ~= 0 and p ~= 0xAE and not told[p] then
            local w = at.pics - 0xC000 + p * 5 + 1
            if pinesy.ram_read(0x40000 + (34 + (w >> 13)) * 0x2000 + (w & 0x1FFF), 1):byte() == 0 then
                told[p] = true
                out:write(string.format("rate MISSING picture %02x\n", p)); out:flush()
            end
        end
    end
end
local HERO = at.things + 6 * 20
local function before_pass()
    passes = passes + 1
    if passes % 7 == 0 then
        local act = mem:read_u8(HERO + 11)
        if act == 4 then
            local k = { "A", "T", "H", "E", "Y", "O", "U", "W", "I", "S", "SPACE", "SPACE", "ENTER", "M", "N", "R" }
            press(k[rnd(#k) + 1])
        else
            local k = { "Q", "Q", "Q", "Z", "X", "1", "A", "C", "Q" }
            press(rnd(4) > 0 and k[rnd(#k) + 1] or nil)
        end
    elseif passes % 7 == 5 then press() end
    if rnd(60) == 0 then poke("things", 120 + 14, 1 + rnd(12)) end
    if rnd(90) == 0 then
        poke("things", 120 + 18, (mem:read_u8(HERO + 18) & 15) | ({ 0x80, 0x40, 0x20, 0x10 })[rnd(4) + 1])
        poke("at", 7, 4); poke("at", 8, 0xFF)
    end
    if rnd(70) == 0 then
        local k = 1 + rnd(23)
        local used = false
        for i = 0, 3 do used = used or mem:read_u8(at.pockets + i) == k end
        for i = 1, 3 do used = used or mem:read_u8(at.things + i * 20 + 17) == k end
        if not used then poke("items", k * 6 + 1, (mem:read_u8(at.at + 6) + ({ 1, 255, 16, 240 })[rnd(4) + 1]) & 255) end
    end
    if rnd(300) == 0 then poke("things", 120 + 8, 31) end
end
TAPS = {}
for _, n in ipairs({ "rules_start", "title_begin", "title_pass", "title_say", "title_score", "game_begin", "rules_room", "rules_pass" }) do
    local a = at[n]
    TAPS[#TAPS + 1] = mem:install_read_tap(a, a, n, function()
        if busy or cpu.state["PC"].value ~= a then return end
        busy = true
        local there = pinesy.ram_read(0x40000 + (32 + ((a - 0xC000) >> 13)) * 0x2000 + ((a - 0xC000) & 0x1FFF), 12)
        local same = true
        for i = 0, 11 do if mem:read_u8(a + i) ~= there:byte(i + 1) then same = false end end
        if same then
            if n == "title_say" then press("S") end
            if n == "rules_room" or n == "title_begin" then rate() end
            if n == "rules_pass" then pictures(); before_pass() end
            local sp = cpu.state["SP"].value
            if sp < stack then stack = sp end
            if n == "game_begin" then press() end
            dump(n)
        end
        busy = false
    end)
end
END = emu.add_machine_stop_notifier(function() out:close() end)
