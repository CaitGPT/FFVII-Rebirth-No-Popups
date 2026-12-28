-- No Popups: the scripts' side, run by the Lua host in NoPopups.mod.dll (no UE4SS).
-- boss_start.lua starts the region boss fights (Classified Intel), whose own start is in the world intel panel the pak hides. repair.lua
-- gives saves of earlier versions what those withheld.

local MOD_DIR = package.path:match("([^;]*[\\/]NoPopups[\\/])[Ss]cripts[\\/]%?%.lua")

-- Written on the first start, so that installing an update never replaces the player's own settings.
local SETTINGS = [[
# No Popups. 1 turns a switch on, 0 off. The game reads this file when it starts.

# The region boss fights (Classified Intel) are started from the world intel panel, which the pak hides. This shows
# the game's hold-to-engage icon over Cloud in a boss's area: hold Y (controller) or the right mouse button to bring
# the boss out.
boss_start = 1
# Write what it does to boss-log.txt beside this file (for bug reports).
boss_log = 0
# Earlier versions lost things the game hands out after the "World Intel Complete" notice, which the pak hides: up to
# 1.0.2 the sanctuaries' summon crystals (summons did not level up) and Cosmo Canyon's chocobo side-quest step, and
# Junon's Wainwright quest stopped after Belle was caught. This gives such saves what they missed. It checks the save
# itself, acts about a minute after you load, and does nothing on a save that is not missing anything. What it did goes
# to repair-log.txt.
repair = 1
]]

local function read_settings()
    local settings = { boss_start = true, boss_log = false, repair = true }
    local file = io.open(MOD_DIR .. "settings.txt", "r")
    if not file then
        file = io.open(MOD_DIR .. "settings.txt", "w")
        if file then file:write(SETTINGS); file:close() end
        return settings
    end
    for line in file:lines() do
        local key, value = line:match("^%s*([%w_]+)%s*=%s*(%S+)")
        if settings[key] ~= nil then settings[key] = value == "1" or value == "true" end
    end
    file:close()
    return settings
end

-- A trace function for a module: one line per event in a file of the mod's folder, opened with the first one.
local function trace_to(name)
    local log
    return function(key, message)
        log = log or io.open(MOD_DIR .. name, "a")
        if not log then return end
        log:write(string.format("%s %s %s\n", os.date("!%Y-%m-%dT%H:%M:%SZ"), key, tostring(message)))
        log:flush()
    end
end

local settings = read_settings()

-- Nothing to do before a save is loaded, and the engine is still starting.
ExecuteWithDelay(15000, function()
    if settings.boss_start then
        local boss = require("boss_start")
        if settings.boss_log then
            boss.trace = trace_to("boss-log.txt")
            boss.trace("session", "start")
        end
        -- Ten times a second while the icon is up (the hold gauge), otherwise twice a second.
        local busy, idle = false, 0
        LoopAsync(100, function()
            idle = idle + 1
            if busy or idle >= 5 then
                idle = 0
                local fine, shown = pcall(boss.tick)
                busy = fine and shown == true
                if not fine then boss.trace("error", tostring(shown)) end
            end
            return false
        end)
    end
    -- Keyed on the save's own state, so it does nothing on a save that was not affected. Writes its log only when it acts.
    if settings.repair then
        local repair = require("repair")
        repair.trace = trace_to("repair-log.txt")
        LoopAsync(2000, function()
            local fine, err = pcall(repair.tick)
            if not fine then repair.trace("error", tostring(err)) end
            return false
        end)
    end
    print("boss fight start " .. (settings.boss_start and "on" or "off") .. ", repair of earlier versions' saves " .. (settings.repair and "on" or "off"))
end)
