R"lua(
return function()
    local manager = sdk.get_managed_singleton('snow.player.PlayerManager')
    local hunter = manager and manager:call('findMasterPlayer()')
    local gui = sdk.get_managed_singleton('snow.gui.GuiManager')
    if not hunter or not gui then return 1 end
    if gui:call('IsPlayerAllInputDisable()') or gui:call('isMenuFullOpen()') then return 1 end
    if not gui:call('isOpenHud()') or not hunter:call('isInput()') then return 0 end
    return hunter:call('isWeaponOn()') and 2 or 6
end
)lua"
