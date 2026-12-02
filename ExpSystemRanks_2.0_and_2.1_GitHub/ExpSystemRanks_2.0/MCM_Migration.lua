-- ESR MCM Cleaner 0.1: manual, guarded migration
local old, current = {}, {}
old["Death_Penalty"]=true
old["Rank_Experienced"]=true
old["Rank_Expert"]=true
old["Rank_Legend"]=true
old["Rank_Master"]=true
old["Rank_Professional"]=true
old["Rank_Trainee"]=true
old["Rank_Veteran"]=true
old["XP_Anomaly"]=true
old["XP_Artifact"]=true
old["XP_Blueprint"]=true
old["XP_EquipmentRepair"]=true
old["XP_GrenadeThrown"]=true
old["XP_Headshot"]=true
old["XP_KillMutant"]=true
old["XP_KillStalker"]=true
old["XP_KnifeKill"]=true
old["XP_MainQuest"]=true
old["XP_MoneyEarnedPer2500"]=true
old["XP_Region"]=true
old["XP_SideQuest"]=true
old["XP_StealthKill"]=true
old["XP_TimeInZonePerHour"]=true
old["XP_UnknownKill"]=true
current["Rat"]=true
current["Tushkano"]=true
current["Blind Dog"]=true
current["Flesh"]=true
current["Boar"]=true
current["Snork"]=true
current["Pseudodog"]=true
current["Bayun"]=true
current["Bloodsucker"]=true
current["Poltergeist"]=true
current["Burer"]=true
current["Controller"]=true
current["Chimera"]=true
current["Pseudogiant"]=true
current["Deer"]=true
current["Fallback Stalker"]=true
current["Soft Stalker"]=true
current["Standard Stalker"]=true
current["Reinforced Stalker"]=true
current["Heavy Stalker"]=true
current["Extreme Stalker"]=true
current["Named NPC"]=true
current["Unclassified NPC"]=true
current["Zombified Stalker"]=true
current["Headshot"]=true
current["Stealth Kill"]=true
current["Knife Kill"]=true
current["Grenade Throw"]=true
current["Main Quest"]=true
current["Side Quest"]=true
current["Artifact Found"]=true
current["Anomaly Discovery"]=true
current["Region Discovery"]=true
current["Location Discovery"]=true
current["Hub Discovery"]=true
current["Blueprint Discovery"]=true
current["Equipment Repair"]=true
current["Coupons Earned (per 2500)"]=true
current["Time in Zone (per Hour)"]=true
current["Death Penalty"]=true
current["Trainee"]=true
current["Experienced"]=true
current["Professional"]=true
current["Veteran"]=true
current["Expert"]=true
current["Master"]=true
current["Legend"]=true
local fields={
{"ModID_19_16F2EB904B3610C78A68FE94C1064C9B","StrProperty"},
{"SettingID_20_5CDB958A4AF1113D73FA76BF15153E78","StrProperty"},
{"SettingHoverText_49_D70C549A49F21031F72C20A2897412B5","StrProperty"},
{"AuthorName_46_43C738034EF7062D6409F693394C94DE","StrProperty"},
{"ModHeaderTexture_42_C01538A843C60BE6C47FADBFB6BB34F1","ObjectProperty"},
{"Category_22_574B9CD64DB2C582A76FF0B3931B7C75","StrProperty"},
{"CategoryHeaderTexture_43_30703B2641BF6F0194D7BFA044B78A7B","ObjectProperty"},
{"SettingType_23_629A87B04F265CA7EDD1F4AB00AAEE7B","ByteProperty"},
{"BoolValue_18_561E7B474E51CDC6C657A89251AA5995","BoolProperty"},
{"IntValue_17_0D2F1A424DF2F1BD9AA5E18762523F12","IntProperty"},
{"FloatValue_16_E0EA58D748E2B9B186FCED891767F185","DoubleProperty"},
{"FloatControllerStepValue_70_D5976EB44F6BED76812D9D8C25252961","DoubleProperty"},
{"StringValue_26_B78D47C643D5E3E436C23D80FA592A41","StrProperty"},
{"TransformValue_29_CFF54D14442AC9794F0459B4926FC79B","StructProperty"},
{"VectorValue_32_C00B547D4EC00C3F81D3418BB9D9AD60","StructProperty"},
{"RotatorValue_35_8E8EE5974F468D44BFDEDFBAF8F60C78","StructProperty"},
{"ComboBoxOptions_53_5EBDFEA044448AAD292EC981AA43310D","ArrayProperty"},
{"ComboBoxSelectedOption_57_D7B948B548CA91D7BF231A96A185553A","IntProperty"},
{"Keybind_62_CF901DBB4A4DAA21E77F54AD4ED29C34","StrProperty"},
{"ButtonText_67_21D8F572484BED8668FD0380085B5437","StrProperty"},
}
local modkey=fields[1][1]
local idkey=fields[2][1]
local savekey='AllSettings_12_4E52E2454EBD01BFA33E28B2D4A0A40C'
local busy=false
local function valid(o) return o~=nil and o:IsValid() end
local function text(v)
 if type(v)=='string' then return v end
 assert(v~=nil,'missing string'); local s=v:ToString(); assert(type(s)=='string','invalid string'); return s
end
local function enc(s) s=tostring(s); return #s..':'..s end
local function scalar(v)
 local t=type(v)
 if t=='string' or t=='boolean' then return t..enc(v) end
 if t=='number' then return t..enc(string.format('%.17g',v)) end
 return 'string'..enc(text(v))
end
local function components(v,names)
 local r={}; for _,n in ipairs(names) do local x=v[n]; assert(type(x)=='number','invalid component '..n); r[#r+1]=scalar(x) end; return table.concat(r)
end
local function fingerprint(row)
 local r={}
 for _,f in ipairs(fields) do
  local name,kind=f[1],f[2]; local v=row[name]; local s
  if kind=='ObjectProperty' then
   s=valid(v) and v:GetFullName() or '<null>'
  elseif kind=='ArrayProperty' then
   local n=#v; assert(n>=0 and n<=10000,'invalid nested array'); local parts={enc(n)}; for i=1,n do parts[#parts+1]=scalar(v[i]) end; s=table.concat(parts)
  elseif kind=='StructProperty' then
   if name:find('TransformValue_',1,true)==1 then
    s=components(v.Rotation,{'X','Y','Z','W'})..components(v.Translation,{'X','Y','Z'})..components(v.Scale3D,{'X','Y','Z'})
   elseif name:find('VectorValue_',1,true)==1 then s=components(v,{'X','Y','Z'})
   elseif name:find('RotatorValue_',1,true)==1 then s=components(v,{'Pitch','Yaw','Roll'})
   else error('unknown struct '..name) end
  else s=scalar(v) end
  r[#r+1]=enc(s)
 end
 return table.concat(r)
end
local function unique(name)
 local found={}; for _,o in ipairs(FindAllOf(name) or {}) do
  if valid(o) then local n=o:GetFullName(); if n:find('WorldMap_WP',1,true) and not n:find('Default__',1,true) and not n:find('REINST_',1,true) then found[#found+1]=o end end
 end
 assert(#found==1,'expected one live '..name..', got '..#found); return found[1]
end
local function scan(a,filter)
 local n=#a; assert(n>=0 and n<=10000,'invalid array size'); local rows,sigs,removed,seen={},{},{},{}
 for i=1,n do
  local row=a[i]; local m,k=text(row[modkey]),text(row[idkey]); local sig=fingerprint(row)
  if m=='ExpSystemRanks' then seen[k]=(seen[k] or 0)+1 end
  if filter and m=='ExpSystemRanks' and old[k] then removed[#removed+1]=k else rows[#rows+1]=row; sigs[#sigs+1]=sig end
 end
 return {rows=rows,sigs=sigs,removed=removed,seen=seen,n=n}
end
local function verify(a,expected)
 assert(#a==#expected,'array length mismatch '..#a..' / '..#expected)
 for i=1,#expected do assert(fingerprint(a[i])==expected[i],'row verification failed at '..i) end
end
local function clscheck(c)
 return valid(c) and c:GetFullName():find('BlueprintGeneratedClass /ModConfigurationMenu/SG_MCM_Settings.SG_MCM_Settings_C',1,true)==1
end
local function scratchclass()
 local path='/ModConfigurationMenu/SG_MCM_Settings.SG_MCM_Settings_C'
 local c=StaticFindObject(path)
 if not clscheck(c) and type(LoadAsset)=='function' then
  pcall(LoadAsset,path); c=StaticFindObject(path)
 end
 assert(clscheck(c),'scratch SaveGame class not available; no live changes'); return c
end
local function run(apply,put)
 local manager=unique('BP_MCM_Manager_C'); local subsystem=unique('MWS_MCM_C'); unique('BP_ExpSystemRanksMCM_C')
 assert(manager['UI Visible?']==false,'close MCM before running')
 local defaults=scan(manager.DefaultSettings,false)
 for id in pairs(current) do assert(defaults.seen[id]==1,'current default missing/duplicate: '..id) end
 for id in pairs(old) do assert(not defaults.seen[id],'legacy default still registered: '..id) end
 local defaultBefore=defaults.sigs
 local st=subsystem.MCMSetting
 local targets={{owner=manager,key='AllSettings',label='AllSettings'},{owner=manager,key='PendingSettings',label='PendingSettings'},{owner=st,key=savekey,label='MWS.MCMSetting.AllSettings'}}
 local total=0
 for _,t in ipairs(targets) do
  local a=t.owner[t.key]; t.before=scan(a,false); t.after=scan(a,true)
  assert(#t.after.removed<=24,'unexpected duplicate legacy records')
  for id,count in pairs(t.before.seen) do assert(count==1,'duplicate ESR ID: '..id) end
  if t.label=='AllSettings' then for id in pairs(current) do assert(t.before.seen[id]==1,'current setting missing: '..id) end end
  total=total+#t.after.removed
  put('PLAN',t.label,t.before.n,#t.after.rows,#t.after.removed)
  for _,id in ipairs(t.after.removed) do put('REMOVE',t.label,id) end
 end
 if total==0 then put('NO_LEGACY_ROWS'); return end
 if not apply then put('PREVIEW_ONLY'); return end
 local cls=scratchclass()
 local function make()
  local o=StaticConstructObject(cls,manager,0,0x40)
  assert(valid(o),'scratch allocation failed')
  assert(#o.AllSettings==0,'scratch not empty')
  return o
 end
 -- Build independent copies and test both table->array and array->array conversion
 -- on scratch SaveGame objects before any live property is assigned.
 for _,t in ipairs(targets) do if #t.after.removed>0 then
  t.backup=make(); t.clean=make(); t.probe=make()
  t.backup.AllSettings=t.before.rows; verify(t.backup.AllSettings,t.before.sigs)
  t.clean.AllSettings=t.after.rows; verify(t.clean.AllSettings,t.after.sigs)
  local src=t.owner[t.key]
  local ba,ca=t.backup.AllSettings:GetArrayDataAddress(),t.clean.AllSettings:GetArrayDataAddress()
  assert(ba~=ca and ba~=src:GetArrayDataAddress() and ca~=src:GetArrayDataAddress(),'array alias')
  t.probe.AllSettings=t.backup.AllSettings; verify(t.probe.AllSettings,t.before.sigs)
  t.probe.AllSettings=t.clean.AllSettings; verify(t.probe.AllSettings,t.after.sigs)
  verify(t.backup.AllSettings,t.before.sigs); verify(t.clean.AllSettings,t.after.sigs); verify(src,t.before.sigs)
  put('SCRATCH_OK',t.label)
 end end
 local attempted={}
 local ok,err=pcall(function()
  for _,t in ipairs(targets) do if #t.after.removed>0 then
   verify(t.owner[t.key],t.before.sigs)
   attempted[#attempted+1]=t
   t.owner[t.key]=t.clean.AllSettings
   verify(t.owner[t.key],t.after.sigs)
   put('CLEANED',t.label,#t.owner[t.key])
  end end
  verify(manager.DefaultSettings,defaultBefore)
  for _,t in ipairs(targets) do verify(t.owner[t.key],t.after.sigs) end
 end)
 if not ok then
  put('COMMIT_FAILED',err)
  local all=true
  for i=#attempted,1,-1 do local t=attempted[i]; local good,e=pcall(function() t.owner[t.key]=t.backup.AllSettings; verify(t.owner[t.key],t.before.sigs) end); put('ROLLBACK',t.label,good,e or ''); all=all and good end
  put('ROLLBACK_COMPLETE',all); error('cleanup failed; do not save; restart game')
 end
 put('SUCCESS_IN_MEMORY','Use normal game save only after verifying MCM. No save callback called.')
end

-- Bounded readiness retries, independent of opening the menu.
local done,failed=false,false
local attempts,nextTry=0,0
local hooks={}
local managerBase='/ModConfigurationMenu/BP_MCM_Manager.BP_MCM_Manager_C:'
local subsystemBase='/ModConfigurationMenu/MWS_MCM.MWS_MCM_C:'
local paths={managerBase..'RegisterMCMSettings',managerBase..'RegisterMCMDefaultSettings',managerBase..'UIDown',subsystemBase..'OnSaveDataLoaded'}
local function reset() done=false;failed=false;attempts=0;nextTry=0 end
local function signal() if not done and not failed then attempts=0;nextTry=0 end end
local function install()
 if type(RegisterHook)~='function' then return end
 for _,path in ipairs(paths) do if not hooks[path] then
  local ok,fn=pcall(StaticFindObject,path)
  if ok and valid(fn) then
   local good,a,b=pcall(RegisterHook,path,path==paths[4] and reset or signal)
   if good and type(a)=='number' and type(b)=='number' then hooks[path]={a,b} end
  end
 end end
end
local function quick(a)
 local seen,legacy={},0;local n=#a;assert(n>=0 and n<=10000,'invalid array size')
 for i=1,n do local r=a[i];if text(r[modkey])=='ExpSystemRanks' then local k=text(r[idkey]);seen[k]=(seen[k] or 0)+1;if old[k] then legacy=legacy+1 end end end
 return seen,legacy
end
local function ready()
 local m=unique('BP_MCM_Manager_C');local s=unique('MWS_MCM_C');unique('BP_ExpSystemRanksMCM_C')
 if m['UI Visible?']~=false then return nil,'UI open' end
 local d=quick(m.DefaultSettings);local a,al=quick(m.AllSettings);local _,pl=quick(m.PendingSettings)
 for id in pairs(current) do if d[id]~=1 or a[id]~=1 then return nil,'missing current/default '..id end end
 for id in pairs(old) do if d[id] then return nil,'legacy default '..id end end
 local _,sl=quick(s.MCMSetting[savekey]);return al+pl+sl
end
local function report(lines)
 pcall(function() local f=assert(io.open(assert(os.getenv('LOCALAPPDATA'))..'\\Stalker2\\Saved\\ESR_MCM_Migration.log','a'));f:write(table.concat(lines,'\n'),'\n');f:close() end)
end
local function tick()
 if done or failed or attempts>=90 or os.time()<nextTry then return end
 attempts=attempts+1;nextTry=os.time()+2;install()
 local ok,n,why=pcall(ready)
 if not ok or n==nil then
  if attempts==1 or attempts==90 then report({'ESR_MCM_MIGRATION 2.0 WAIT '..tostring(ok and why or n)}) end
  return
 end
 if n==0 then done=true;return end
 local lines={}
 local function put(...) local x={};for i=1,select('#',...) do x[i]=tostring(select(i,...)):gsub('[\r\n\t]',' ') end;lines[#lines+1]=table.concat(x,'\t') end
 put('ESR_MCM_MIGRATION','2.0',os.date('%Y-%m-%d %H:%M:%S'))
 local good,err=pcall(run,true,put);put('END',good,err or '')
 done=good;failed=not good;report(lines)
end
if type(NotifyOnNewObject)=='function' then
 for _,path in ipairs({managerBase:sub(1,-2),subsystemBase:sub(1,-2)}) do pcall(NotifyOnNewObject,path,reset) end
end
if type(RegisterConsoleCommandHandler)=='function' then
 pcall(RegisterConsoleCommandHandler,'ESRMCMClean',function() reset();return true end)
end
return {tick=tick,reset=reset}
