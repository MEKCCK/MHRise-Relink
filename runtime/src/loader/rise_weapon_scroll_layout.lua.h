R"lua(
local apply = create_hud_transform()
return function(dx, dy)
    local gui = sdk.get_managed_singleton('snow.gui.GuiManager')
    local hud = gui and gui:call('get_refGuiHud_WeaponTechniqueMySet()')
    local panel = hud and hud:get_field('pnl_WeaponTechniqueMyset')
    local component = panel and panel:call('get_Component()')
    return apply(panel, dx, dy, component and component:call('get_View()'))
end
)lua"
