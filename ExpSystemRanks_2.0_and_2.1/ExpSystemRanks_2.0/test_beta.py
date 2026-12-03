from pathlib import Path
import ctypes as C, subprocess, tempfile, re, zipfile, hashlib
root=Path(__file__).parent
s=(root/'native.c').read_text(); main=next((root/'Stalker2').rglob('main.lua')).read_text()
lua=C.CDLL('liblua5.4.so.0');lua.luaL_newstate.restype=C.c_void_p
for n,types in [('luaL_openlibs',[C.c_void_p]),('lua_close',[C.c_void_p]),('luaL_loadstring',[C.c_void_p,C.c_char_p]),('lua_pcallk',[C.c_void_p,C.c_int,C.c_int,C.c_int,C.c_longlong,C.c_void_p]),('lua_tolstring',[C.c_void_p,C.c_int,C.c_void_p])]:getattr(lua,n).argtypes=types
lua.lua_tolstring.restype=C.c_char_p
def runlua(code,execute=True):
 L=lua.luaL_newstate();lua.luaL_openlibs(L)
 try:
  status=lua.luaL_loadstring(L,code.encode());assert not status,lua.lua_tolstring(L,-1,None)
  if execute:
   status=lua.lua_pcallk(L,0,0,0,0,None);assert not status,lua.lua_tolstring(L,-1,None)
 finally:lua.lua_close(L)
runlua(main,False);print('PASS full Lua syntax')
# execute actual reward formula and actual bridge decoder with synthetic snapshots
with tempfile.TemporaryDirectory() as d:
 d=Path(d); defs=s[s.index('#define ESR_FIELDS'):s.index('static int esr_map_bind')];publish=s[s.index('static int esr_publish'):s.index('__declspec(dllexport) int luaopen_esr_tick')];bridge=s[s.index('__declspec(dllexport) int luaopen_esr_begin'):s.index('static U64 phase_start')]
 h='''#define __declspec(x)\ntypedef unsigned long long U64;\nstatic void ls(const char*s){} static void field(const char*s,U64 v){}\n'''
 code='''int luaopen_test_step(void*L){static unsigned step;U64 v[51]={1064,326,738,1221,412,1,3,51,14,1703868,28,168,0,1,3854,10840,10,65,43,89,9,13,0,0,0,83,243,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,287,451,0,0,0,0,0,0,0};unsigned i=step++;if(i>=4){v[19]=93;v[20]=10;v[21]=14;}if(i>=5){v[19]=89;v[20]=9;v[21]=13;}if(i==5){v[19]=0;v[20]=0;v[21]=0;}return esr_publish(v);}\n'''
 (d/'bridge.c').write_text(h+defs+publish+bridge+code);subprocess.run(['cc','-shared','-fPIC','-O2',str(d/'bridge.c'),'-o',str(d/'bridge.so')],check=True)
 rewards=main[main.index('local XP_REWARDS = {'):main.index('-- Read-only autonomous reader.')]
 xp=main[main.index('local function xpFromStats'):main.index('local function tierFor')]
 reader=main[main.index('    local function readFrame()'):main.index('    local function tick()')]
 script=f'''local LIVE_FRAME,LIVE_READY;local penalty=0;local function deathPenalty() return penalty end;local function log(s) end
{rewards}{xp}
local dummy={{1,2,3,4,5,6,7,8,9,10,11,12,13,14,15}};local function count(fn) return select('#',fn(table.unpack(dummy))) end
local function bind(n) return assert(package.loadlib("{d/'bridge.so'}","luaopen_esr_"..n)) end
local bindings={{begin=bind('begin'),next=bind('next'),['end']=bind('end')}}
{reader}
local step=assert(package.loadlib("{d/'bridge.so'}","luaopen_test_step"));local expected={{false,false,false,17706,17906,false,false,false,false,17706}}
for i=1,#expected do LIVE_READY=step(true)==true;readFrame();local x=xpFromStats(nil);if expected[i] then assert(x==expected[i],i..':'..tostring(x)) else assert(x==nil,i..':'..tostring(x)) end end
penalty=18000;assert(xpFromStats(nil)==0);penalty=nil;assert(xpFromStats(nil)==nil);penalty=0;XP_REWARDS.location=0;assert(xpFromStats(nil)==15926);XP_REWARDS.location=20;XP_REWARDS.mutants_Flesh=0;assert(xpFromStats(nil)==17457);print('PASS real Lua 5.4 bridge, XP, rollback, map XP, MCM scale and death clamp')'''
 runlua(script)
# Actual known marker cases, including exclusions and type guard.
a=s.index('static const struct {const char*name; B mask;} marker_catalog');b=s.index('static void map_line',a)
h='''#include <string.h>\n#include <assert.h>\ntypedef unsigned char B; typedef unsigned int U32; typedef unsigned long long U64;\n#define MS_MAX 4096\nstatic int sid_anchored=1;static int eq(const char*a,const char*b){return !strcmp(a,b);}static int prefix(const char*a,const char*b){return !strncmp(a,b,strlen(b));}\nstatic int read_sid(U32 id,char*out){const char*s=0;switch(id){case 12656:s="sid_locations_loc_08_burning_fire_depot_name";break;case 12684:s="sid_locations_loc_08_material_assets_storage_name";break;case 12157:s="sid_locations_hub_shevchenko_name";break;case 745:s="sid_locations_region_cement_factory_name";break;case 9508:s="cooling_towers";break;case 9292:s="sid_locations_archanomaly_poppy_field_name";break;case 9420:s="BaseRegion";break;default:return 0;}strcpy(out,s);return 1;}\n'''
t='''int main(){assert(map_kind(12656,25,0)==1);assert(map_kind(12684,25,0)==1);assert(map_kind(12157,25,0)==1);assert(map_kind(12157,13,0)==2);assert(map_kind(745,25,0)==1);assert(map_kind(745,13,0)==2);assert(map_kind(9508,26,0)==3);assert(map_kind(9508,25,0)==4);assert(map_kind(9292,25,0)==4);assert(map_kind(9420,26,0)==4);return 0;}'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'map.c';p.write_text(h+s[a:b]+t);subprocess.run(['cc',str(p),'-o',str(p.with_suffix(''))],check=True);subprocess.run([str(p.with_suffix(''))],check=True)
print('PASS marker class and exclusions')
# Byte-identical death DLL and original MCM assets
with zipfile.ZipFile('/mnt/data/ExpSystemRanks_1.0.16_Vortex_TEST.zip') as z:
 for n in z.namelist():
  if n.startswith('Stalker2/') and not n.endswith('main.lua') and '/Paks/' not in n: assert z.read(n)==(root/n).read_bytes(),n
print('PASS unchanged death reader and platform configuration')
# Execute the actual main Lua with UE4SS/Windows APIs stubbed, PDA never opened.
stub=r'''
local handlers,loops={},{};local statefile='';local ready=true;local revision=1;local ack=0;local cursor=0
local values={1064,326,738,1221,412,1,3,51,14,1703868,28,168,0,1,3854,10840,10,65,43,89,9,13,0,0,0,83,243,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,287,451,0,0,0,0,0,0,0}
local obj={};function obj:IsValid() return true end;function obj:GetFullName() return '/Engine/Transient.Stalker2GameEngine.BP_Global.AnalyticsManager' end;function obj:GetAddress() return 123456 end;function obj:GetRank() return 3 end
local pc={Pawn=obj};function pc:IsValid() return true end;function pc:GetFullName() return '/Engine/Transient.PlayerController' end
local ui={OpenViews={}};function ui:IsValid() return true end
function FindFirstOf(n) if n=='PlayerController' then return pc elseif n=='UIManagerEx' then return ui else return obj end end
function FindAllOf(n) error('PDA scan with closed UI') end
function StaticFindObject(n) error('unexpected rank or UI command') end
function RegisterConsoleCommandHandler(n,f) handlers[n]=f end
function ExecuteInGameThread(f) return f() end
function LoopAsync(t,f) loops[t]=f end
os.getenv=function() return 'TEST' end;os.remove=function() return true end
io.open=function(p,m) if p:find('DeathPenalty.txt',1,true) and m=='rb' then return nil end;local f={};function f:close() return true end;function f:write(...) if p:find('ExpSystemRanks_State.txt',1,true) then statefile=statefile..table.concat({...}) end;return self end;return f end
package.loadlib=function(_,n) return function(...)
 local a={...};if n=='luaopen_amp_bridge' then return table.unpack(a,1,7) elseif n=='luaopen_amp_bridge_zero' or n:find('callback_') or n:match('luaopen_esr_%a+_begin') or n:match('luaopen_esr_%a+_end') then return elseif n=='luaopen_esr_start' then ack=0;return true elseif n=='luaopen_esr_tick' then if ready then return true end elseif n=='luaopen_esr_begin' then if ready and ack~=revision then cursor=0;return true end elseif n=='luaopen_esr_next' then local nib=(values[cursor//16+1]>>((cursor%16)*4))&15;cursor=cursor+1;return table.unpack(a,1,nib) elseif n=='luaopen_esr_end' then assert(cursor==816);ack=revision;return true elseif n=='luaopen_esr_report' then return true else error(n) end end end
local function advance(n) for i=1,n do assert(loops[250]()==false) end end
'''
post=r'''
local consoleWrites=0;local out={Log=function() consoleWrites=consoleWrites+1 end};handlers.ESRSetXP('ESRSetXP artifact 60',{'artifact','60'},out);handlers.ESRSetRankThreshold('ESRSetRankThreshold 2 2000',{'2','2000'},out);handlers.ESRSetXP('ESRSetXP artifact 61',{'artifact','61'},out);handlers.ESRSetXP('ESRSetXP artifact 60',{'artifact','60'},out);handlers.ESRSetRankThreshold('ESRSetRankThreshold 2 2001',{'2','2001'},out);handlers.ESRSetRankThreshold('ESRSetRankThreshold 2 2000',{'2','2000'},out);assert(consoleWrites==0);handlers.ESRSetXP('invalid',{'artifact','-1'},out);assert(consoleWrites==1);advance(5);assert(ExpSystemRanks.GetExperience()==17706, tostring(ExpSystemRanks.GetExperience()));assert(statefile:find('experience=17706',1,true));values[20]=93;values[21]=10;values[22]=14;revision=2;advance(4);assert(ExpSystemRanks.GetExperience()==17906);handlers.ESRSetXP('ESRSetXP location 0',{'location','0'});advance(4);assert(ExpSystemRanks.GetExperience()==16046);ready=false;advance(1);assert(ExpSystemRanks.GetExperience()==nil);assert(statefile:find('status=pending',1,true));handlers.ESRSetXP('ESRSetXP mutants_Flesh 9',{'mutants_Flesh','9'});ready=true;advance(4);assert(ExpSystemRanks.GetExperience()==16544);print('PASS actual Lua main loop, MCM, external API, closed PDA and pending state')
'''
runlua(stub+'\n'+main+'\n'+post)
