#include <lua.hpp>
#include <cstdio>
#include <cstdlib>

static void run(lua_State *L, const char *code, int results = 0) {
    if (luaL_loadstring(L, code) || lua_pcall(L, 0, results, 0)) {
        fprintf(stderr, "%s\n", lua_tostring(L, -1));
        exit(1);
    }
}
int main() {
    auto *L = luaL_newstate();
    luaL_openlibs(L);
    run(L, R"lua(
        function object(t)
            function t:call(method, ...)
                local name = method:match('^[^(]+')
                return assert(self[name], 'unknown method '..method)(self, ...)
            end
            function t:get_address() return self.address end
            function t:get_field(name) return self[name] end
            function t:get_isBossEnemy() return self.large ~= false end
            function t:isDieBehaviorActive() return self.dead == true end
            return t
        end
        function collection(items)
            return object{get_Count=function() return #items end,
                get_Item=function(_,i) return items[i+1] end}
        end
        hunter = object{drawn=false, input=true,
            isWeaponOn=function(s) return s.drawn end, isInput=function(s) return s.input end}
        manager = object{findMasterPlayer=function() return hunter end}
        gui = object{blocked=false, menu=false, hud=true, pouch={open=false}, _guiFsmManagerBehaviorList=collection({}),
            IsPlayerAllInputDisable=function(s) return s.blocked end,
            isMenuFullOpen=function(s) return s.menu end, isOpenHud=function(s) return s.hud end,
            get_refGuiItemPouchWindow=function(s) return object{isOpen=function() return s.pouch.open end} end}
        enemies = {object{address=10}, object{address=20}, object{address=30}, object{address=40, targetPossible=1}}
        list = object{get_Count=function() return #enemies end, get_Item=function(_,i)
            local enemy = enemies[i+1]
            return object{_RefEnemy=enemy, _TargetPossibleType=enemy.targetPossible or 2}
        end}
        target = object{address=100, mode=1, current=nil,
            GetTargetEnemy=function(s) return s.current end,
            GetTargetEnemyList=function() return list end,
            ChangeTargetEnemy=function(s,e) s.current=e end,
            UnlockTargetEnemy=function(s) s.current=nil end,
            GetTargetCameraType=function(s) return s.mode end,
            ChangeTargetCamera=function(s,m) s.mode=m end}
        camera = object{get_RefTargetCameraManager=function() return target end}
        sdk = {get_managed_singleton=function(name)
            return ({['snow.player.PlayerManager']=manager, ['snow.gui.GuiManager']=gui,
                      ['snow.CameraManager']=camera})[name]
        end}
    )lua");
    run(L,
#include "loader/rise_game_state.lua.h"
        , 1);
    lua_setglobal(L, "read_state");
    run(L,
#include "loader/rise_target_lock.lua.h"
        , 1);
    lua_setglobal(L, "target_lock");
    run(L, R"lua(
        assert(read_state()==6)
        hunter.drawn=true; assert(read_state()==2) -- Keep HUD touch active, but never synthesize run while drawn.
        gui.menu=true; assert(read_state()==1)
        gui.menu=false; gui.pouch.open=true; assert(read_state()==16); gui.pouch.open=false
        gui.menu=true; assert(read_state()==1)
        gui.menu=false; gui.blocked=true; assert(read_state()==1)
        gui.blocked=false; hunter.input=false; assert(read_state()==0)
        hunter.input=true; hunter.drawn=false; gui.hud=false; assert(read_state()==4)
        hunter.input=false; assert(read_state()==0)
        hunter.input=true; gui.hud=true; hunter.drawn=false
        local view=object{visible=true,get_ActualVisible=function(s) return s.visible end}
        local behavior=object{view_root=view,isOpen=function() return true end,
            get_pauseSelfUpdate=function() return false end}
        local fsm=object{isOpenFsmGUI=function() return true end,
            get_pauseSelfUpdate=function() return false end, getGuiFsmBehavior=function() return behavior end}
        gui._guiFsmManagerBehaviorList=collection({fsm})
        assert(read_state()==1) -- An open visible game page is a menu even outside isMenuFullOpen().
        view.visible=false
        assert(read_state()==6) -- Hidden GUI roots do not block hunt input.
        gui._guiFsmManagerBehaviorList=collection({})
        assert(target_lock(1,true) and target.current==enemies[1] and target.mode==2)
        target.current=nil -- Some game builds update the target getter one frame later.
        assert(target_lock(1,true) and target.current==enemies[2])
        target.current={get_address=function() return 99 end} -- A stale non-null getter must also use our last selection.
        assert(target_lock(1,true) and target.current==enemies[3])
        assert(not target_lock(1,true) and target.current==nil and target.mode==1)
        enemies[4]=nil -- The non-targetable entry was skipped; keep later fixtures contiguous.
        assert(target_lock(1,true))
        assert(not target_lock(2,true) and target.current==nil and target.mode==1)
        assert(not target_lock(1,false) and target.current==nil)
        enemies[2].large=false; enemies[3].dead=true
        assert(target_lock(1,true) and target.current==enemies[1])
        assert(not target_lock(1,true) and target.current==nil) -- Small/dead monsters skipped.
        enemies[3]=nil; enemies[2]=nil
        assert(target_lock(1,true) and target.current==enemies[1])
        assert(not target_lock(1,true) and target.current==nil)
        assert(target_lock(1,true))
        target.current=nil
        assert(not target_lock(0,true) and target.mode==1)
        enemies[1]=nil
        assert(not target_lock(1,true))
        assert(read_state()==6) -- Target module state never changes run/menu state.
    )lua");
    run(L,
#include "loader/rise_hud_transform.lua.h"
        , 1);
    lua_setglobal(L, "create_hud_transform");
    run(L, R"lua(
        function hudObject(t)
            function t:call(method, ...)
                return assert(self[method:match('^[^(]+')], method)(self, ...)
            end
            function t:get_address() return self.address end
            function t:get_field(name) return self[name] end
            return t
        end
        Vector3f = {new=function(x,y,z) return {x=x,y=y,z=z} end}
        function makeView(address)
            return hudObject{address=address, pos={x=10,y=20,z=3}, writes=0,
                size=hudObject{w=1000,h=500},
                get_Position=function(s) return s.pos end,
                get_ScreenSize=function(s) return s.size end,
                set_Position=function(s,p) s.pos=p; s.writes=s.writes+1 end}
        end
        mapView, itemView, scrollView, radialView, shortcutView = makeView(1), makeView(2), makeView(8), makeView(9), makeView(10)
        quest = hudObject{refMapBehavior=hudObject{_view=mapView}}
        wirebugView = makeView(6)
        itemPanel = hudObject{address=2, pos={x=10,y=20,z=3}, writes=0,
            get_Position=function(s) return s.pos end,
            set_Position=function(s,p) s.pos=p; s.writes=s.writes+1 end,
            get_Component=function() return hudObject{get_View=function() return itemView end} end}
        actionPanel = hudObject{address=3, pos={x=10,y=20,z=3}, writes=0,
            get_Position=function(s) return s.pos end,
            set_Position=function(s,p) s.pos=p; s.writes=s.writes+1 end,
            get_Component=function() return hudObject{get_View=function() return itemView end} end}
        slider = hudObject{_ItemPanel=itemPanel, _ActionPanel=actionPanel}
        gui.guiHudItemActionSliderUIObject = hudObject{getComponent=function(_,t)
            assert(t=='snow.gui.GuiHud_ItemActionSlider')
            return slider
        end}
        scrollPanel = hudObject{address=7, pos={x=10,y=20,z=3}, writes=0,
            get_Position=function(s) return s.pos end,
            set_Position=function(s,p) s.pos=p; s.writes=s.writes+1 end,
            get_Component=function() return hudObject{get_View=function() return scrollView end} end}
        gui.get_refGuiHud_WeaponTechniqueMySet=function()
            return hudObject{pnl_WeaponTechniqueMyset=scrollPanel}
        end
        gui.get_refGuiHud_HunterWire=function() return hudObject{root_HunterWire=wirebugView} end
        radialPanel = hudObject{address=11, pos={x=10,y=20,z=3}, writes=0,
            get_Position=function(s) return s.pos end,
            get_ScreenSize=function(s) return s.size end,
            set_Position=function(s,p) s.pos=p; s.writes=s.writes+1 end,
            get_Component=function() return hudObject{get_View=function() return radialView end} end}
        shortcutPanel = hudObject{address=12, pos={x=10,y=20,z=3}, writes=0,
            get_Position=function(s) return s.pos end,
            get_ScreenSize=function(s) return s.size end,
            set_Position=function(s,p) s.pos=p; s.writes=s.writes+1 end,
            get_Component=function() return hudObject{get_View=function() return shortcutView end} end}
        gui.get_refGuiQuestHudCustomShortCircle=function()
            return hudObject{_CustomShortCirclePanel=radialPanel, _CustomShortPalette=shortcutPanel}
        end
        local previous = sdk.get_managed_singleton
        sdk.get_managed_singleton=function(n)
            if n=='snow.gui.QuestUIManager' then return quest end
            return previous(n)
        end
        sdk.typeof=function(n) return n end
    )lua");
    run(L,
#include "loader/rise_map_layout.lua.h"
        , 1);
    lua_setglobal(L, "move_map");
    run(L,
#include "loader/rise_item_layout.lua.h"
        , 1);
    lua_setglobal(L, "move_items");
    run(L,
#include "loader/rise_wirebug_layout.lua.h"
        , 1);
    lua_setglobal(L, "move_wirebug");
    run(L,
#include "loader/rise_weapon_scroll_layout.lua.h"
        , 1);
    lua_setglobal(L, "move_weapon_scroll");
    run(L,
#include "loader/rise_radial_layout.lua.h"
        , 1);
    lua_setglobal(L, "move_radial");
    run(L,
#include "loader/rise_shortcut_layout.lua.h"
        , 1);
    lua_setglobal(L, "move_shortcut");
    run(L, R"lua(
        assert(not move_map(0,0) and mapView.writes==0)
        assert(move_map(.1,.2) and mapView.pos.x==110 and mapView.pos.y==120 and mapView.pos.z==3)
        assert(itemView.writes==0) -- Separate transform state.
        for i=1,100 do assert(move_map(.1,.2)) end
        assert(mapView.writes==1 and mapView.pos.x==110) -- Never accumulates offsets.
        assert(move_items(-.2,-.1) and itemPanel.pos.x==-190 and itemPanel.pos.y==-30)
        local slider = gui.guiHudItemActionSliderUIObject
        gui.guiHudItemActionSliderUIObject=nil
        assert(not move_items(-.2,-.1)) -- Keep the item layout baseline while its UI is temporarily absent.
        gui.guiHudItemActionSliderUIObject=slider
        assert(move_items(-.2,-.1) and itemPanel.pos.x==-190 and itemPanel.pos.y==-30)
        assert(actionPanel.pos.x==10 and actionPanel.pos.y==20) -- Item layout leaves the action prompt alone.
        assert(mapView.pos.x==110)
        assert(move_wirebug(.1,.2) and wirebugView.pos.x==110 and wirebugView.pos.y==120)
        assert(move_weapon_scroll(-.1,.05) and scrollPanel.pos.x==-90 and scrollPanel.pos.y==45)
        assert(move_radial(.1,.2) and radialPanel.pos.x==110 and radialPanel.pos.y==120)
        assert(move_shortcut(-.2,-.1) and shortcutPanel.pos.x==-190 and shortcutPanel.pos.y==-30)
        assert(radialPanel.pos.x==110 and radialPanel.pos.y==120) -- Independent radial transform.
        assert(shortcutPanel.pos.x==-190 and shortcutPanel.pos.y==-30) -- Independent shortcut transform.
        assert(itemPanel.pos.x==-190 and mapView.pos.x==110 and wirebugView.pos.x==110)
        assert(actionPanel.pos.x==10 and actionPanel.pos.y==20) -- Neither action prompt nor quest panel moves.
        mapView.pos={x=30,y=40,z=5} -- Game relayout supplies a new base.
        assert(move_map(.1,.2) and mapView.pos.x==130 and mapView.pos.y==140)
        assert(not move_map(0,0) and mapView.pos.x==30 and mapView.pos.y==40 and mapView.pos.z==5)
        assert(not move_map(0,0) and mapView.writes==3)
        mapView=makeView(3); quest.refMapBehavior._view=mapView
        assert(move_map(.1,0) and mapView.pos.x==110)
        quest.refMapBehavior=nil; assert(not move_map(.1,0))
        mapView=makeView(4); quest.refMapBehavior=hudObject{_view=mapView}
        assert(move_map(.2,0) and mapView.pos.x==210)
        local writes=mapView.writes
        mapView.size.w=0/0; assert(move_map(.2,0) and mapView.writes==writes)
        mapView.size.w=1000; assert(move_map(0/0,0) and mapView.writes==writes)
        mapView.pos.x=math.huge; assert(move_map(.2,0) and mapView.writes==writes)
        mapView.pos={x=210,y=20,z=3}
        gui.guiHudItemActionSliderUIObject=nil
        assert(not move_items(.1,0))
        assert(not move_map(0,0) and mapView.pos.x==10)
        itemView=makeView(5)
        gui.guiHudItemActionSliderUIObject=hudObject{getComponent=function() error('action slider unavailable') end}
        assert(not pcall(move_items,.1,0))
        assert(move_map(.1,0) and mapView.pos.x==110) -- Item failure cannot block map.
        local scrollOk, scrollActive=pcall(move_weapon_scroll,0,0)
        assert(scrollOk and not scrollActive and scrollPanel.pos.x==10 and scrollPanel.pos.y==20)
        assert(not move_radial(0,0) and radialPanel.pos.x==10 and radialPanel.pos.y==20)
        assert(not move_shortcut(0,0) and shortcutPanel.pos.x==10 and shortcutPanel.pos.y==20)
    )lua");
    lua_close(L);
    puts("rise_touch_test OK");
}
