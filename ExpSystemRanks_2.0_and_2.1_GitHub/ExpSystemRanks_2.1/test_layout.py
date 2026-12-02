"""Run actual Lua layout functions with deferred mock Slate sizing."""
from pathlib import Path
import ctypes as C
s=next(Path(__file__).parent.joinpath('Stalker2').rglob('main.lua')).read_text()
a=s.index('local function panelXY('); b=s.index('local cachedUI',a)
script=r'''
local id=0;local scans=0;local writes=0
local function valid(w) return w and w.ok end
local function objname(w) return valid(w) and w.name or '' end
local function sameWidget(a,b) return valid(a) and valid(b) and a.id==b.id end
local function visibleChain(w) return w.visible~=false end
local root='/Engine/Transient.World.StatisticPage'
local function widget(name,x,y)
 id=id+1;local w={name=name,id=id,ok=true,x=x,y=y,override=0,writes=0}
 function w:GetAddress() return self.id end
 function w:GetDesiredSize() return {X=self.x,Y=self.y} end
 function w:GetHeightOverride() if self.noGetter then error('unavailable') end;return self.override end
 function w:SetHeightOverride(h)
  writes=writes+1;self.writes=self.writes+1
  if self.fail then self.fail=false;error('temporary setter failure') end
  self.override=h;self.pending=h
 end
 function w:InvalidateLayoutAndVolatility() end
 return w
end
local source=widget(root..'.WidgetTree.Coupons',600,80)
local panel=widget(root..'.WidgetTree.RightColumn',600,700)
local rows={panel=panel,container=widget('ESR row',600,80)}
local function mountedRows() return rows.container.ok end
local function target(label,x,y) return widget(root..'.WidgetTree.'..label..'.WidgetTree.SizeBox_85',x,y) end
local weapon=target('StatsWeapon',0,0);local mutant=target('StatsMutants',610,410)
local unrelated=widget(root..'.WidgetTree.StatsOther.WidgetTree.SizeBox_85',600,400)
local list={weapon,mutant,unrelated}
function FindAllOf(name) assert(name=='SizeBox');scans=scans+1;return list end
local function frame() for _,w in ipairs(list) do if w.pending then w.y=w.pending;w.pending=nil end end end
'''+s[a:b]+r'''
local function tick(n) for _=1,n do adjustOriginalPanels(source,panel);frame() end end
-- Not ready: zero size; no partial mutation, no permanent blacklist.
tick(8);assert(writes==0 and scans==1)
weapon.x=600;weapon.y=420;mutant.fail=true
tick(8);assert(weapon.y==510 and mutant.y==500 and unrelated.writes==0)
assert(layoutStatus():match('weapon=420%->510 true mutants=410%->500 true'))
local w0,s0=writes,scans;tick(100);assert(writes==w0 and scans==s0)
-- Normal reopen: no extra height and no extra full scan.
resetOriginalPanels();tick(6);assert(weapon.y==510 and mutant.y==500 and writes==w0 and scans==s0)
-- Engine resets height on reopen: restore stored target, not target +90.
weapon.y=420;weapon.override=0;mutant.y=410;mutant.override=0
resetOriginalPanels();tick(6);assert(weapon.y==510 and mutant.y==500)
-- Same-name new objects and new page instance: independent original heights.
weapon.ok=false;mutant.ok=false;source.ok=false;panel.ok=false
source=widget(root..'.WidgetTree.Coupons',600,80);panel=widget(root..'.WidgetTree.RightColumn',600,700)
rows.panel=panel;rows.container=widget('ESR row',600,80)
weapon=target('StatsWeapon',670,430);mutant=target('StatsMutants',670,390);mutant.noGetter=true
list={weapon,mutant,unrelated};tick(8);assert(weapon.y==520 and mutant.y==480)
assert(layoutStatus():match('weapon=430%->520 true mutants=390%->480 true'))
-- Ambiguous targets must never be edited. After resolving them, retry works.
local other=target('StatsWeapon',600,430);local old=weapon;weapon=target('StatsWeapon',600,430)
old.ok=false;mutant.ok=false;mutant=target('StatsMutants',600,390)
list={other,weapon,mutant};resetOriginalPanels();local w1=writes;tick(6);assert(writes==w1)
other.ok=false;tick(8);assert(weapon.y==520 and mutant.y==480 and other.writes==0)
-- Missing target and exhausted attempt budget: stop full scans, retry on reopen.
weapon.ok=false;mutant.ok=false;list={};resetOriginalPanels();local s1=scans;tick(100);assert(scans-s1==12)
local s2=scans;tick(100);assert(scans==s2)
print('PASS layout deferred sizing, partial failure, verified Slate result, no cumulative growth, same-name replacement, absent getter, ambiguity, retry cap, cached reopen')
'''
lua=C.CDLL('liblua5.4.so.0');lua.luaL_newstate.restype=C.c_void_p
for n,types in [('luaL_openlibs',[C.c_void_p]),('lua_close',[C.c_void_p]),('luaL_loadstring',[C.c_void_p,C.c_char_p]),('lua_pcallk',[C.c_void_p,C.c_int,C.c_int,C.c_int,C.c_longlong,C.c_void_p]),('lua_tolstring',[C.c_void_p,C.c_int,C.c_void_p])]:getattr(lua,n).argtypes=types
lua.lua_tolstring.restype=C.c_char_p
L=lua.luaL_newstate();lua.luaL_openlibs(L)
try:
 assert lua.luaL_loadstring(L,script.encode())==0,lua.lua_tolstring(L,-1,None)
 assert lua.lua_pcallk(L,0,0,0,0,None)==0,lua.lua_tolstring(L,-1,None)
finally:lua.lua_close(L)
