-- Optional helper mission script for sim-char-anim-nathan-walk.
-- Requests the "Walk Cycle" animation registered by the plugin.
-- To use: bind this as the entity's mission script (same slot as human_animation_loop.lua),
-- after adding "Walk Cycle" to the AnimationModelNathanHuman supportedAnimationList.

local walkCode = "Walk Cycle"

local function requestWalk(entityId)
    if animation == nil or animation.setAnimation == nil then
        return false
    end
    return animation.setAnimation(entityId, walkCode, true, 1.0)
end

function onInit(entityId)
    requestWalk(entityId)
end

function onTick(entityId, simulationTimeSeconds, deltaTimeSeconds)
    -- Re-assert once in case another script changed the active animation.
    if animation ~= nil and animation.getActiveAnimation ~= nil then
        if animation.getActiveAnimation(entityId) ~= walkCode then
            requestWalk(entityId)
        end
    end
end

function onShutdown(entityId)
end
