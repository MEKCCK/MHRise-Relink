#include <lua.hpp>
#include <cstdio>
#include <cstdlib>

static void run(lua_State *L, const char *code, int results = 0) {
    if (luaL_loadstring(L, code) || lua_pcall(L, 0, results, 0)) {
        fprintf(stderr, "%s\n", lua_tostring(L, -1)); exit(1);
    }
}
int main() {
    auto *L = luaL_newstate(); luaL_openlibs(L);
    run(L, R"lua(
        local types, nextAddress = {}, 0
        function td(name, parent)
            if types[name] then return types[name] end
            local t = {name=name, parent=parent, fields={}}
            function t:get_full_name() return self.name end
            function t:is_a(n) return self.name==n or (self.parent and self.parent:is_a(n)) or false end
            function t:is_array() return self.array==true end
            function t:is_enum() return self.enum==true end
            function t:get_parent_type() return self.parent end
            function t:get_fields() return self.fields end
            function t:get_field(n) return self.fields[n] end
            types[name]=t; return t
        end
        function obj(name, t)
            nextAddress=nextAddress+1; t=t or {}; t.address=nextAddress; t.td=td(name)
            function t:call(method, ...)
                return assert(self[method:match('^[^(]+')], method)(self, ...)
            end
            function t:get_field(n) return self[n] end
            function t:get_type_definition() return self.td end
            function t:get_address() return self.address end
            return t
        end
        function collection(items)
            return obj('System.Collections.Generic.List', {
                get_Count=function() return #items end, get_Item=function(_,i) return items[i+1] end})
        end
        function visible(s) return s.visible~=false end
        function makeList()
            return obj('via.gui.ScrollList', {selected=0, visible=true,
                get_ActualVisible=visible, get_SelectedIndex=function(s) return s.selected end,
                setSelectedIndex=function(s,i) s.selected=i end,
                getHitChild=function(s,p,t)
                    assert(t=='via.gui.SelectItem')
                    if p.x>=200 and p.x<400 and p.y>=0 and p.y<300 then return s.items[(p.y//100)+1] end
                end,
                items={}})
        end
        function makeCursor()
            return obj('snow.gui.SnowGuiCommonUtility.MenuListCursor', {index=0, origin=0,
                getIndex=function(s) return s.index end,
                getUseListItemNum=function() return 3 end,
                getUseListFirstIndex=function(s) return s.origin end,
                setIndex=function(s,i) s.index=i end})
        end
        function makeGrid()
            return obj('via.gui.ScrollGrid', {selected=0, index=0, visible=true,
                get_ActualVisible=visible, get_CursorIndex=function(s) return s.index end,
                get_SelectedIndex=function(s) return s.selected end,
                setCursorIndex=function(s,i) s.index=i end,
                setSelectedIndex=function(s,i) s.selected=i end,
                getHitChild=function(s,p,t)
                    assert(t=='via.gui.SelectItem')
                    if p.x>=200 and p.x<400 and p.y>=0 and p.y<300 then return s.items[(p.y//100)+1] end
                end, items={}})
        end
        list, cursor = makeList(), makeCursor()
        for i=1,3 do list.items[i]=obj('via.gui.SelectItem', {index=i-1, visible=true, enabled=true,
            get_ActualVisible=visible, get_CanSelect=function(s) return s.enabled end,
            get_CanDecide=function(s) return s.decide~=false end, get_Enabled=function(s) return s.enabled end,
            get_ListIndex=function(s) return s.index end}) end
        view=obj('via.gui.View', {priority=1, visible=true,
            get_ActualVisible=visible, get_Priority=function(s) return s.priority end,
            get_ScreenSize=function() return obj('via.Size',{w=1000,h=500}) end})
        behavior=obj('snow.gui.fsm.title.GuiTitleMenu', {view_root=view, _scrL_MenuList=list,
            isOpen=function(s) return s.open~=false end, get_pauseSelfUpdate=function(s) return s.paused==true end})
        manager=obj('snow.gui.fsm.title.GuiTitleMenuFsmManager', {open=true,
            isOpenFsmGUI=function(s) return s.open end, get_pauseSelfUpdate=function(s) return s.paused==true end,
            getGuiFsmBehavior=function() return behavior end, get_TitleMenuCursor=function() return cursor end})
        managers={manager}
        gui=obj('snow.gui.GuiManager',{_guiFsmManagerBehaviorList=collection(managers)})
        pouchGrid=makeGrid()
        for i=1,3 do pouchGrid.items[i]=obj('via.gui.SelectItem',{index=i-1,visible=true,enabled=true,
            get_ActualVisible=visible,get_CanSelect=function(s) return s.enabled end,
            get_CanDecide=function(s) return s.enabled end,get_Enabled=function(s) return s.enabled end,
            get_ListIndex=function(s) return s.index end}) end
        pouchView=obj('via.gui.View',{get_ActualVisible=visible,get_Priority=function() return 3 end,
            get_ScreenSize=function() return obj('via.Size',{w=1000,h=500}) end})
        pouch=obj('snow.gui.GuiItemPouchWindow',{view_root=pouchView,_NormalItemListGrid=pouchGrid,open=false,
            isOpen=function(s) return s.open end,get_pauseSelfUpdate=function() return false end})
        gui.get_refGuiItemPouchWindow=function() return pouch end
        sdk={get_managed_singleton=function(n) return n=='snow.gui.GuiManager' and gui or nil end,
            is_managed_object=function(o) return type(o)=='table' and o.td~=nil end,
            typeof=function(n) return n end, find_type_definition=function(n) return td(n) end}
        ValueType={new=function(t) return obj(t.name,{['.ctor']=function(s,x,y) s.x=x; s.y=y end}) end}
        function reset() cursor.index=0; cursor.origin=0; list.selected=0 end
    )lua");
    run(L,
#include "loader/rise_menu_pointer.lua.h"
        , 1);
    lua_getfield(L, -1, "menu"); lua_setglobal(L, "point");
    lua_getfield(L, -1, "pouch"); lua_setglobal(L, "pouchPoint");
    lua_pop(L, 1);
    run(L, R"lua(
        assert(not point(0,.3,.5))
        assert(point(1,.3,.5) and cursor.index==2 and list.selected==2)
        assert(point(3)) -- Correct row selected before native A, not the old cursor.
        assert(not point(3) and not point(1,.3,.5))
        reset(); point(0,.3,.1); assert(not point(1,.3,.5) and cursor.index==0)
        reset(); list.selected=1; cursor.index=0
        point(0,.3,.5); assert(point(1,.3,.5) and cursor.index==2 and list.selected==2)
        assert(point(3)) -- A touch can first move a stale GUI cursor, then confirms only after sync.
        reset(); list.selected=1; cursor.index=0
        point(0,.3,.1); assert(not point(4,.3,.5) and cursor.index==2 and list.selected==2)
        assert(not point(5)) -- Dragging selects even when keyboard focus was stale.
        reset()
        point(0,.3,.5); point(2); assert(not point(1,.3,.5))
        for _, prop in ipairs({'enabled','decide','visible'}) do
            point(0,.3,.5); list.items[3][prop]=false
            assert(not point(1,.3,.5) and cursor.index==0); list.items[3][prop]=true
        end
        point(0,.3,.5); manager.paused=true; assert(not point(1,.3,.5)); manager.paused=false
        point(0,.3,.5); behavior.open=false; assert(not point(1,.3,.5)); behavior.open=true
        point(0,.3,.5); list.address=list.address+1000; assert(not point(1,.3,.5))
        point(0,.3,.5); cursor.origin=3; assert(not point(1,.3,.5)); reset()
        point(0,.3,.5); assert(point(1,.3,.5)); list.items[3].decide=false
        assert(not point(3)); list.items[3].decide=true; reset()
        point(0,.3,.5); assert(point(1,.3,.5)); list.selected=0; cursor.index=0
        assert(not point(3)) -- Controller input changed selection during the delay.
        local overlayView=obj('via.gui.View',{get_ActualVisible=visible,get_Priority=function() return 2 end,
            get_ScreenSize=function() return obj('via.Size',{w=1000,h=500}) end})
        local overlay=obj('snow.gui.ConfirmationDialog',{view_root=overlayView,isOpen=function() return true end})
        managers[2]=obj('snow.gui.fsm.OverlayManager',{isOpenFsmGUI=function() return true end,
            getGuiFsmBehavior=function() return overlay end})
        point(0,.3,.5); assert(not point(1,.3,.5) and cursor.index==0) -- Unknown overlay blocks background.
        overlayView.get_Priority=function() return 1 end
        reset(); point(0,.3,.5); assert(point(1,.3,.5) and cursor.index==2) -- An unhit peer at the same layer does not block.
        local otherCursor, otherList=makeCursor(), makeList()
        for i=1,3 do otherList.items[i]=obj('via.gui.SelectItem',{index=i-1,visible=true,enabled=true,
            get_ActualVisible=visible,get_CanSelect=function(s) return s.enabled end,
            get_CanDecide=function() return true end,get_Enabled=function(s) return s.enabled end,
            get_ListIndex=function(s) return s.index end}) end
        local otherBehavior=obj('snow.gui.fsm.title.GuiTitleMenu',{view_root=overlayView,_scrL_MenuList=otherList,
            isOpen=function() return true end,get_pauseSelfUpdate=function() return false end})
        managers[2]=obj('snow.gui.fsm.title.GuiTitleMenuFsmManager',{open=true,
            isOpenFsmGUI=function(s) return s.open end,get_pauseSelfUpdate=function() return false end,
            getGuiFsmBehavior=function() return otherBehavior end,
            get_TitleMenuCursor=function() return otherCursor end})
        reset(); point(0,.3,.5); assert(not point(1,.3,.5) and cursor.index==0 and otherCursor.index==0)
        managers[2]=nil
        -- A menu drag changes the live hit-tested cursor but never schedules A on release.
        reset(); point(0,.3,.1); assert(not point(4,.3,.5) and cursor.index==2 and list.selected==2)
        assert(not point(5)); assert(not point(3)); reset()
        -- Main UI and facility lists reuse the same native hit test and logical cursor route.
        behavior.td=td('snow.gui.fsm.startmenu.GuiStartMenu'); behavior._MenuList=list
        manager.get_IsStartMenuTopUpdate=function() return true end
        manager.getStartMenuCurrentCursor=function() return cursor end
        point(0,.3,.3); assert(point(1,.3,.3) and cursor.index==1); assert(point(3)); reset()
        behavior.td=td('snow.gui.fsm.itemshop.GuiItemShop')
        behavior._FacilityMenu=obj('snow.gui.SnowGuiCommonBehavior.FacilityCommonMenu',{
            get_VisibleTopMenu=function() return true end, get_VisibleSubMenu=function() return false end,
            _TopMenuList=list})
        manager.get_TopMenuCursor=function() return cursor end
        point(0,.3,.5); assert(point(1,.3,.5) and cursor.index==2); assert(point(3)); reset()
        behavior.td=td('snow.gui.fsm.itembox.GuiItemBoxMenu'); behavior._ScrLTopMenuList=list
        point(0,.3,.3); assert(point(1,.3,.3) and cursor.index==1); assert(point(3)); reset()
        -- Other pages are discovered through actual MenuListCtrlBase fields; enum fields are ignored.
        behavior.td=td('snow.gui.OtherMenu')
        local ctrlType=td('snow.gui.SnowGuiCommonBehavior.MenuListCtrlBase')
        behavior.controller=obj(ctrlType.name,{_scrL_List=list,_Cursor=cursor,
            get_isKeyInput=function() return true end, get_IsDecideButtonEnable=function() return true end,
            updateDisp=function() list.selected=cursor.index end})
        local function descriptor(name,ft)
            return {is_static=function() return false end,is_literal=function() return false end,
                get_type=function() return ft end, get_data=function(_,o) return o[name] end}
        end
        local et=td('snow.gui.MenuEnum'); et.enum=true; behavior.enumValue=2
        behavior.td.fields={descriptor('controller',ctrlType),descriptor('enumValue',et)}
        point(0,.3,.5); assert(point(1,.3,.5) and cursor.index==2); assert(point(3)); reset()
        behavior.controller.get_isKeyInput=function() return false end
        behavior.controller.get_IsDecideButtonEnable=function() return false end
        reset(); point(0,.3,.5); assert(point(1,.3,.5) and cursor.index==2); assert(point(3)); reset()
        pouch.open=true
        pouchGrid.index=0; pouchGrid.selected=1
        pouchPoint(0,.3,.5); assert(pouchGrid.index==2 and pouchGrid.selected==2)
        pouchPoint(4)
        pouchPoint(0,.3,.1); assert(pouchGrid.index==0 and pouchGrid.selected==0)
        pouchPoint(1,.3,.5); assert(pouchGrid.index==2 and pouchGrid.selected==2)
        pouchPoint(4); assert(not pouchPoint(5) and pouchGrid.index==2) -- Drag selects; it does not consume.
        pouchGrid.index=0; pouchGrid.selected=0
        pouchPoint(0,.3,.5); assert(pouchPoint(3,.3,.5)) -- A short tap confirms the selected item.
        assert(pouchPoint(5)); pouchGrid.index=0; pouchGrid.selected=0
        pouchPoint(0,.3,.5); assert(pouchPoint(3,.3,.5)); pouchGrid.selected=0
        assert(not pouchPoint(5)) -- Selection changed before the delayed confirmation.
        pouch.open=false; assert(not pouchPoint(0,.3,.5))
        behavior.controller.td=td('snow.gui.SnowGuiCommonBehavior.ScrollListCtrlBase')
        behavior.controller.get_IsKeyInput=function() return false end
        cursor.index=10; cursor.origin=10
        cursor.get_cursorIndex=function(s) return s.index-s.origin end
        cursor.get_scrollIndex=function(s) return s.origin end
        cursor.get_dispMax=function() return 3 end
        point(0,.3,.5); assert(point(1,.3,.5) and cursor.index==12); assert(point(3)); reset()
        -- Item-box grid uses the active inventory's own BoxMenuCursor.
        behavior.controller.get_IsKeyInput=function() return false end
        manager.td=td('snow.gui.fsm.itembox.GuiItemBoxFsmManager')
        manager.inventory=1; manager.get_ActiveInventoryType=function(s) return s.inventory end
        manager.get_ItemMenuBoxCursor=function() return cursor end
        cursor.getListIndex=function(s) return s.index end
        local enum=td('snow.gui.fsm.itembox.GuiItemBoxFsmManager.ItemBoxActiveInventoryType')
        enum.fields.ITEMBOX={get_data=function() return 1 end}
        behavior._ScrLTopMenuList=nil
        behavior.controller=nil
        local boxWindow=obj('snow.gui.GuiItemBoxWindow',{view_root=view,_ItemBoxItemListGrid=list,
            isOpen=function() return true end})
        gui.get_refGuiItemBoxWindow=function() return boxWindow end
        point(0,.3,.5); assert(point(1,.3,.5) and cursor.index==2); assert(point(3)); reset()
        manager.inventory=0
        point(0,.3,.5); assert(not point(1,.3,.5) and cursor.index==0)
    )lua");
    lua_close(L); puts("rise_menu_pointer_test OK");
}
