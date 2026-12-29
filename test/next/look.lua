-- A probe of pinesy-harness for look.sh. MOVIE_KEYS has steps:
--   T:KEYS          at T seconds, the keys go down together. Names: a letter or a
--                   digit, ENTER, SPACE, or - for none. They stay down until the next step
--   T=NAME+N:HEX    at T, bytes to a variable
--   T?NAME+N:COUNT  at T, bytes of a variable to the log
--   T!PAGE+N:COUNT  at T, bytes of an 8K page of RAM to the log
--   T@            at T, the CPU's registers and what is on the stack
--   T#NAME        at T, the frames and the new pictures since the last such step
local pinesy = ...
local m = manager.machine
local mem = m.devices[":maincpu"].spaces["program"]
local cpu = m.devices[":maincpu"]
local out = assert(io.open(os.getenv("MOVIE_LOG"), "w"))
local at = {}
for l in io.lines(os.getenv("MOVIE_MAP")) do
    local n, a = l:match("^_(%w[%w_]*)%s+= %$(%x+)")
    if n then at[n] = tonumber(a, 16) & 0xFFFF end
end
local frames, shown, out_at = 0, 0, nil
for l in io.lines(os.getenv("MOVIE_MAP")) do
    local a = l:match("^show_c__queue_out%S*%s+= %$(%x+)")
    if a then out_at = tonumber(a, 16) & 0xFFFF end
end
SHOWN = mem:install_write_tap(out_at, out_at, "shown", function(o, d) if d & 255 ~= 0 then shown = shown + 1 end end)
FRAMES = mem:install_write_tap(at.frames, at.frames, "frames", function() frames = frames + 1 end)
local fields = {}
for _, p in pairs(m.ioport.ports) do
    for name, f in pairs(p.fields) do
        local k = name:match("^(%w)%s") or name:match("^(%w)$")
        if k and not fields[k:upper()] then fields[k:upper()] = f end
        if name:match("^ENTER") then fields.ENTER = f end
        if name:match("^SPACE") then fields.SPACE = f end
    end
end
local steps = {}
for s in os.getenv("MOVIE_KEYS"):gmatch("%S+") do
    local t, kind, rest = s:match("^([%d.]+)([:=?!#@])(.*)$")
    steps[#steps + 1] = { tonumber(t), kind, rest }
end
local held, next_ = {}, 1
NOTE = emu.add_machine_frame_notifier(function()
    local now = m.time.seconds + m.time.attoseconds / 1e18
    while steps[next_] and steps[next_][1] <= now do
        local s = steps[next_]; next_ = next_ + 1
        if s[2] == "@" then
            local sp, t = cpu.state["SP"].value, {}
            for i = 0, 38, 2 do t[#t + 1] = string.format("%04x", mem:read_u16(sp + i)) end
            local r = {}
            for _, n in ipairs({ "PC", "SP", "AF", "BC", "DE", "HL", "IX", "IFF1" }) do r[#r + 1] = string.format("%s %x", n, cpu.state[n].value) end
            for i = 0, 7 do r[#r + 1] = string.format("%02x", mem:read_u8((cpu.state["PC"].value + i) & 65535)) end
            out:write(string.format("%.2f %s\n   %s\n", now, table.concat(r, " "), table.concat(t, " "))); out:flush()
        elseif s[2] == "#" then
            out:write(string.format("%.2f %s: %d frames, %d pictures, %d patterns missing\n", now, s[3], frames, shown, mem:read_u8(at.slots_short))); out:flush()
            frames, shown = 0, 0
        elseif s[2] == ":" then
            for _, f in ipairs(held) do f:clear_value() end
            held = {}
            if s[3] ~= "-" then
                local f = fields[s[3]]
                if f then f:set_value(1); held = { f } else out:write("no key ", s[3], "\n") end
            end
        else
            local n, o, v = s[3]:match("^([%w_]+)%+(%d+):(%w+)$")
            if s[2] == "!" then
                local b = pinesy.ram_read(0x40000 + tonumber(n) * 0x2000 + tonumber(o), tonumber(v))
                out:write(string.format("%.2f page %s+%s %s\n", now, n, o, b:gsub(".", function(c) return string.format("%02x ", c:byte()) end))); out:flush()
                goto done
            end
            local a = (at[n] or error("no variable " .. n)) + tonumber(o)
            if s[2] == "=" then
                for i = 1, #v, 2 do mem:write_u8(a + i // 2, tonumber(v:sub(i, i + 1), 16)) end
            else
                local t = {}
                for i = 0, tonumber(v) - 1 do t[#t + 1] = string.format("%02x", mem:read_u8(a + i)) end
                out:write(string.format("%.2f %s+%s %s pc %04x\n", now, n, o, table.concat(t, " "), cpu.state["PC"].value)); out:flush()
            end
            ::done::
        end
    end
end)
