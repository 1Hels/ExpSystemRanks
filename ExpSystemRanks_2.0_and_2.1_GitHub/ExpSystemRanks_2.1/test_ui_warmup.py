"""Exercise the actual UI scheduling block with hidden and lazily created pages."""
from pathlib import Path
import ctypes as C
s=next(Path(__file__).parent.joinpath('Stalker2').rglob('main.lua')).read_text()
a=s.index('        -- Preparation uses the existing game-thread tick.');b=s.index('\n    end\n    local function saveReport',a)
script=r'''
local step=0
local uiSource,uiPanel,uiView,uiRetry=nil,nil,nil,0
local uiAttempts,uiWasOpen,uiLayoutBudget=0,false,0
local open,exists,mounted=false,false,false
local page={};local panel={};local view={};local rows={panel=panel}
local STATE={title='Master',xp_display='18000 / 24000'};local displayState=STATE
local scans,builds,adjusts=0,0,0
local function valid(o) return o~=nil end
local function sameWidget(a,b) return a~=nil and a==b end
local function pdaOpen() return open,view end
local function mountedRows() return mounted end
local function resetOriginalPanels() end
local function readStatistics() scans=scans+1;return exists,{} end
local function nativePageRow(slots,hidden) if exists and (open or hidden) then return page,panel end end
local function detectDisplayLanguage() end
local function recalc() return STATE end
local function updateStatsUI() if not mounted then builds=builds+1;mounted=true end;return true end
local function adjustOriginalPanels() adjusts=adjusts+1 end
local function measured(name,fn) fn() end
local function log() end
local function tick() step=step+1
'''+s[a:b]+r'''
end
local function advance(n) for i=1,n do tick() end end
-- Hidden page exists at startup: mount before opening; no further search.
exists=true;tick();assert(mounted and builds==1 and scans==1 and adjusts==1)
advance(100);assert(scans==1 and builds==1 and adjusts==12)
open=true;tick();assert(scans==1 and builds==1)
open=false;advance(10);open=true;tick();assert(builds==1 and scans==1)
-- Game destroys page and creates a new one lazily. Immediate search on reopen.
open=false;mounted=false;exists=false;tick();local before=scans
open=true;exists=true;tick();assert(mounted and scans==before+1 and builds==2)
-- Closed page never created: bounded search, first open rearms immediately.
open=false;mounted=false;exists=false;local n=scans;advance(300);assert(scans-n==16)
local n=scans;advance(300);assert(scans==n)
exists=true;open=true;tick();assert(mounted and scans==n+1 and builds==3)
print('PASS hidden-page warmup, immediate open fallback, cached reopen, bounded discovery and detached row recovery')
'''
lua=C.CDLL('liblua5.4.so.0');lua.luaL_newstate.restype=C.c_void_p
for n,types in [('luaL_openlibs',[C.c_void_p]),('lua_close',[C.c_void_p]),('luaL_loadstring',[C.c_void_p,C.c_char_p]),('lua_pcallk',[C.c_void_p,C.c_int,C.c_int,C.c_int,C.c_longlong,C.c_void_p]),('lua_tolstring',[C.c_void_p,C.c_int,C.c_void_p])]:getattr(lua,n).argtypes=types
lua.lua_tolstring.restype=C.c_char_p
L=lua.luaL_newstate();lua.luaL_openlibs(L)
try:
 assert lua.luaL_loadstring(L,script.encode())==0,lua.lua_tolstring(L,-1,None)
 assert lua.lua_pcallk(L,0,0,0,0,None)==0,lua.lua_tolstring(L,-1,None)
finally:lua.lua_close(L)
