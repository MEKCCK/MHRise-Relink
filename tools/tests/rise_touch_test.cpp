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
        local function object(t)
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
        hunter = object{drawn=false, input=true,
            isWeaponOn=function(s) return s.drawn end, isInput=function(s) return s.input end}
        manager = object{findMasterPlayer=function() return hunter end}
        gui = object{blocked=false, menu=false, hud=true,
            IsPlayerAllInputDisable=function(s) return s.blocked end,
            isMenuFullOpen=function(s) return s.menu end, isOpenHud=function(s) return s.hud end}
        enemies = {object{address=10}, object{address=20}, object{address=30}}
        list = object{get_Count=function() return #enemies end, get_Item=function(_,i)
            return object{_RefEnemy=enemies[i+1], _TargetPossibleType=2}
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
        hunter.drawn=true; assert(read_state()==2)
        gui.menu=true; assert(read_state()==1)
        gui.menu=false; gui.blocked=true; assert(read_state()==1)
        gui.blocked=false; hunter.input=false; assert(read_state()==0)
        hunter.input=true; gui.hud=false; assert(read_state()==0)
        gui.hud=true; hunter.drawn=false
        assert(target_lock(1,true) and target.current==enemies[1] and target.mode==2)
        assert(target_lock(1,true) and target.current==enemies[2])
        assert(target_lock(1,true) and target.current==enemies[3])
        assert(not target_lock(1,true) and target.current==nil and target.mode==1)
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
    lua_close(L);
    puts("rise_touch_test OK");
}
