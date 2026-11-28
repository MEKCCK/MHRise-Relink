R"lua(
local apply = create_hud_transform()
return function(dx, dy)
    local ui = sdk.get_managed_singleton('snow.gui.QuestUIManager')
    local map = ui and ui:get_field('refMapBehavior')
    return apply(map and map:get_field('_view'), dx, dy)
end
)lua"
