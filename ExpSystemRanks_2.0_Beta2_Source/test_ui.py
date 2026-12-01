# Exercise actual card recovery code in real Lua with mock Unreal widgets.
from pathlib import Path
import ctypes as C
s=next(Path('Stalker2').rglob('main.lua')).read_text()
a=s.index('local rows =');b=s.index('local function ftext',a)
c=s.index('local function safeRemove');d=s.index('-- Live originals:',c)
script=r'''
local nextid=0;local builds=0;local writes=0
local function objname(o) return o and o.name or '' end
local function describe(o) return objname(o) end
local function valid(o) return o and o:IsValid() end
local function safeRead(o,fn) if valid(o) then return fn(o) end end
local function log(s) end
local function widget(name)
 nextid=nextid+1;local w={id=nextid,name=name,ok=true,children={}}
 function w:IsValid() return self.ok end
 function w:GetAddress() return self.id end
 function w:GetParent() return self.parent end
 function w:GetVisibility() return self.visibility or 0 end
 function w:RemoveChild(c) for i,x in ipairs(self.children) do if x==c then table.remove(self.children,i);break end end;c.parent=nil end
 function w:AddChild(c) self.children[#self.children+1]=c;c.parent=self;return widget('slot') end
 w.AddChildToHorizontalBox=w.AddChild
 function w:SetPadding(x) end;function w:SetHorizontalAlignment(x) end
 return w
end
local UI_TEXT={en={'Rank','XP'}};local displayLanguage='en'
local function setWidgetText(w,s) writes=writes+1;w.text=s;return true end
local function makeNativeCard(source,label,value) builds=builds+1;return {widget=widget('card'),label=widget('label'),value=widget('value')} end
local function makeHorizontalContainer(source) return widget('horizontal') end
local function setHalfWidth(s) end
local function nativePageRow(s) error('unexpected fallback') end
'''+s[a:b]+s[c:d]+r'''
local source=widget('source');local panel=widget('same-panel-name');local st={title='Master',xp_display='17706 / 24000'}
assert(updateStatsUI(nil,st,source,panel));assert(mountedRows());assert(#panel.children==1 and builds==2)
assert(updateStatsUI(nil,st,source,panel));assert(builds==2 and writes==0)
st.xp_display='17726 / 24000';assert(updateStatsUI(nil,st,source,panel));assert(writes==1)
-- Game detached the still-valid container. Same panel name/address.
panel:RemoveChild(rows.container);assert(not mountedRows());assert(updateStatsUI(nil,st,source,panel));assert(builds==4 and #panel.children==1)
-- One child removed, parent still mounted. Remove only our old container.
rows.container:RemoveChild(rows.rank.widget);assert(not mountedRows());assert(updateStatsUI(nil,st,source,panel));assert(builds==6 and #panel.children==1)
-- Another live panel with same name but new identity.
local other=widget('same-panel-name');assert(updateStatsUI(nil,st,source,other));assert(builds==8 and #other.children==1 and #panel.children==0)
-- Failure must be retriable, not permanently blacklisted.
local good=makeNativeCard;local fail=true;makeNativeCard=function(...) if fail then fail=false;return nil,'temporary' end;return good(...) end
other:RemoveChild(rows.container);assert(not updateStatsUI(nil,st,source,other));assert(updateStatsUI(nil,st,source,other));assert(#other.children==1)
source.visibility=2;assert(not visibleChain(source));source.visibility=0;assert(visibleChain(source));print('PASS UI detach, child loss, same-name replacement, transient creation failure, unchanged-text cache')
'''
lua=C.CDLL('liblua5.4.so.0');lua.luaL_newstate.restype=C.c_void_p
for n,types in [('luaL_openlibs',[C.c_void_p]),('lua_close',[C.c_void_p]),('luaL_loadstring',[C.c_void_p,C.c_char_p]),('lua_pcallk',[C.c_void_p,C.c_int,C.c_int,C.c_int,C.c_longlong,C.c_void_p]),('lua_tolstring',[C.c_void_p,C.c_int,C.c_void_p])]:getattr(lua,n).argtypes=types
lua.lua_tolstring.restype=C.c_char_p
L=lua.luaL_newstate();lua.luaL_openlibs(L)
try:
 assert lua.luaL_loadstring(L,script.encode())==0,lua.lua_tolstring(L,-1,None)
 assert lua.lua_pcallk(L,0,0,0,0,None)==0,lua.lua_tolstring(L,-1,None)
finally:lua.lua_close(L)
