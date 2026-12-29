-- look.lua, and a trap: the first instruction that runs below 0x8000 goes to
-- MOVIE_LOG.stray with the registers and the stack. Set MOVIE_FROM to the second it starts.
local pinesy = ...
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem = cpu.spaces["program"]
local from, done = tonumber(os.getenv("MOVIE_FROM") or "20"), false
local function check(o)
    if done or cpu.state["PC"].value ~= o or m.time.seconds + m.time.attoseconds / 1e18 < from then return end
    done = true
    local out = assert(io.open(os.getenv("MOVIE_LOG") .. ".stray", "w"))
    out:write("at ", tostring(m.time.seconds + m.time.attoseconds / 1e18), "\n")
    for _, n in ipairs({ "PC", "SP", "AF", "BC", "DE", "HL", "IX", "IY" }) do out:write(n, string.format(" %04x ", cpu.state[n].value)) end
    out:write("\n")
    for a = 0xBF20, 0xBFDE, 2 do out:write(string.format("%s%04x", (a & 31) == 0 and string.format("\n%04x: ", a) or " ", mem:read_u16(a))) end
    out:write("\nbanks ")
    for i = 0, 7 do io_ = cpu.spaces["io"]; io_:write_u8(0x243B, 0x50 + i); out:write(string.format("%02x ", io_:read_u8(0x253B))) end
    out:write("\n")
    out:close()
end
STRAY = mem:install_read_tap(0x0000, 0x7FFF, "stray", function(o) check(o) end)
-- MOVIE_WATCH=FROM-TO, in hexadecimal: who writes there goes to MOVIE_LOG.watch.
local a, b = (os.getenv("MOVIE_WATCH") or ""):match("(%x+)-(%x+)")
if a then
    local w, n = assert(io.open(os.getenv("MOVIE_LOG") .. ".watch", "w")), 0
    WATCH = mem:install_write_tap(tonumber(a, 16), tonumber(b, 16), "watch", function(o, d)
        n = n + 1
        if n > 400 or m.time.seconds + m.time.attoseconds / 1e18 < from then return end
        w:write(string.format("%.4f %04x=%02x pc %04x sp %04x bc %04x de %04x hl %04x ret %04x\n", m.time.seconds + m.time.attoseconds / 1e18, o, d, cpu.state["PC"].value,
            cpu.state["SP"].value, cpu.state["BC"].value, cpu.state["DE"].value, cpu.state["HL"].value, mem:read_u16(cpu.state["SP"].value))); w:flush()
    end)
end
assert(loadfile((os.getenv("PINESY_HARNESS_PROBE"):gsub("stray.lua$", "look.lua"))))(pinesy)
