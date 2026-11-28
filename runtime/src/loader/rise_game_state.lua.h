R"lua(
return function()
    local manager = sdk.get_managed_singleton('snow.player.PlayerManager')
    local hunter = manager and manager:call('findMasterPlayer()')
    local gui = sdk.get_managed_singleton('snow.gui.GuiManager')
    if not hunter or not gui then return 1 end
    local pouch = gui:call('get_refGuiItemPouchWindow()')
    if pouch and pouch:call('isOpen()') then return 16 end
    if gui:call('IsPlayerAllInputDisable()') or gui:call('isMenuFullOpen()') then return 1 end
    if not hunter:call('isInput()') then return 0 end
    return gui:call('isOpenHud()') and 6 or 4
end
)lua"
