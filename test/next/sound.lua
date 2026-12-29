-- A probe of pinesy-harness: writes each change of the AY registers with its time
-- to MOVIE_LOG, and lets look.lua press the keys.
local pinesy = ...
local m = manager.machine
local io_ = m.devices[":maincpu"].spaces["io"]
local out = assert(io.open(os.getenv("MOVIE_LOG") .. ".ay", "w"))
local reg, was = 0, {}
AY1 = io_:install_write_tap(0xFFFD, 0xFFFD, "reg", function(o, d) reg = d end)
AY2 = io_:install_write_tap(0xBFFD, 0xBFFD, "value", function(o, d)
    if was[reg] ~= d then
        was[reg] = d
        out:write(string.format("%.3f r%d=%d\n", m.time.seconds + m.time.attoseconds / 1e18, reg, d)); out:flush()
    end
end)
assert(loadfile((os.getenv("PINESY_HARNESS_PROBE"):gsub("sound.lua$", "look.lua"))))(pinesy)
