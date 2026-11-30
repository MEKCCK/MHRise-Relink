R"lua(
local original, owner, previous
return function(action, playing)
    if not playing then return false end
    if action == 0 and original == nil then return false end
    local camera = sdk.get_managed_singleton('snow.CameraManager')
    local target = camera and camera:call('get_RefTargetCameraManager()')
    if not target then original, owner, previous = nil, nil, nil; return false end
    local address = target:get_address()
    if owner ~= address then original, previous, owner = nil, nil, address end
    local function unlock()
        if original ~= nil then
            target:call('UnlockTargetEnemy()')
            target:call('ChangeTargetCamera(snow.camera.TargetCameraManager.TargetCameraType)', original)
        end
        original, previous = nil, nil
        return false
    end
    if action == 2 then return unlock() end
    local current = target:call('GetTargetEnemy()')
    if action == 1 then
        local list = target:call('GetTargetEnemyList()')
        local count = list and list:call('get_Count()') or 0
        if count < 1 or count > 16 then return unlock() end
        local choices = {}
        for i = 0, count - 1 do
            local entry = list:call('get_Item(System.Int32)', i)
            local enemy = entry and entry:get_field('_RefEnemy')
            if enemy and entry:get_field('_TargetPossibleType') == 2
                    and enemy:call('get_isBossEnemy()') and not enemy:call('isDieBehaviorActive()') then
                choices[#choices + 1] = enemy
            end
        end
        local nextIndex = 1
        if original ~= nil and current then
            for i, enemy in ipairs(choices) do
                if enemy:get_address() == current:get_address() then nextIndex = i + 1; break end
            end
        end
        if original ~= nil and nextIndex == 1 and previous then
            for i, enemy in ipairs(choices) do
                if enemy:get_address() == previous then nextIndex = i + 1; break end
            end
        end
        if nextIndex > #choices then return unlock() end
        local enemy = choices[nextIndex]
        if not enemy then return unlock() end
        if original == nil then original = target:call('GetTargetCameraType()') end
        target:call('ChangeTargetEnemy(snow.enemy.EnemyCharacterBase)', enemy)
        target:call('ChangeTargetCamera(snow.camera.TargetCameraManager.TargetCameraType)', 2) -- Continue: native focus camera.
        previous = enemy:get_address()
        return true
    end
    if not current then return unlock() end
    return original ~= nil
end
)lua"
