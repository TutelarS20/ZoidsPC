local frames_since_explosion = 15
local explosions_spawned = 0

function on_battle_start()
    local game = zoids.is_vs3() and "VS III" or "Battle Legends"
    zoids.log("Example script started for " .. game)
end

function on_frame(dt)
    frames_since_explosion = frames_since_explosion + 1
end

function on_hit(attacker, target, damage)
    if damage <= 0 or frames_since_explosion < 15 then
        return
    end

    local t = zoids.zoid(target)
    if t == nil then
        return
    end

    -- Effect 105 is used for the Zoid destruction explosion.
    zoids.spawn_effect_at(105, t.x, t.y + 10, t.z)
    frames_since_explosion = 0
    explosions_spawned = explosions_spawned + 1
end

function on_battle_end(result)
    zoids.log("Example script spawned " .. explosions_spawned .. " explosions")
end
