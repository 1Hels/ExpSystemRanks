local oldids={"XP_KillStalker","XP_KillMutant","XP_Headshot","XP_StealthKill","XP_KnifeKill","XP_MainQuest","XP_SideQuest","XP_Artifact","XP_Anomaly","XP_Region","XP_Blueprint","XP_UnknownKill","XP_EquipmentRepair","XP_GrenadeThrown","XP_MoneyEarnedPer2500","XP_TimeInZonePerHour","Rank_Trainee","Rank_Experienced","Rank_Professional","Rank_Veteran","Rank_Expert","Rank_Master","Rank_Legend","Death_Penalty"}
local newids={"Rat","Tushkano","Blind Dog","Flesh","Boar","Snork","Pseudodog","Bayun","Bloodsucker","Poltergeist","Burer","Controller","Chimera","Pseudogiant","Deer","Fallback Stalker","Soft Stalker","Standard Stalker","Reinforced Stalker","Heavy Stalker","Extreme Stalker","Named NPC","Unclassified NPC","Zombified Stalker","Headshot","Stealth Kill","Knife Kill","Grenade Throw","Main Quest","Side Quest","Artifact Found","Anomaly Discovery","Region Discovery","Location Discovery","Hub Discovery","Blueprint Discovery","Equipment Repair","Coupons Earned (per 2500)","Time in Zone (per Hour)","Death Penalty","Trainee","Experienced","Professional","Veteran","Expert","Master","Legend"}
local specs={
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
local function copy(t) if type(t)~='table' then return t end; local o={};for k,v in pairs(t) do o[k]=copy(v) end; return setmetatable(o,getmetatable(t)) end
local nextaddr=0
local function arr(rows) nextaddr=nextaddr+1; local a=copy(rows or {}); local addr=nextaddr; return setmetatable(a,{__index={GetArrayDataAddress=function() return addr end}}) end
local function row(mod,id,i)
 local r={};for _,f in ipairs(specs) do local n,k=f[1],f[2];if k=='StrProperty' then r[n]='str'..i elseif k=='ObjectProperty' then r[n]={IsValid=function() return true end,GetFullName=function() return 'Texture'..i end} elseif k=='ArrayProperty' then r[n]=arr({'option1','option2'}) elseif k=='StructProperty' then r[n]={X=1,Y=2,Z=3,Pitch=4,Yaw=5,Roll=6,Rotation={X=1,Y=2,Z=3,W=4},Translation={X=5,Y=6,Z=7},Scale3D={X=1,Y=1,Z=1}} elseif k=='BoolProperty' then r[n]=false else r[n]=i end end
 r[specs[1][1]]=mod;r[specs[2][1]]=id;return r
end
local function obj(name,props) local x={};return setmetatable(x,{__index=function(_,k) if k=='IsValid' then return function() return true end elseif k=='GetFullName' then return function() return name end else return props[k] end end,__newindex=function(_,k,v) props[k]=arr(v) end}) end
local all,def,save={},{},{}
for i=1,242 do all[#all+1]=row('Other',i==1 and 'XP_KillStalker' or 'Other'..i,i);save[#save+1]=all[#all] end
for i,id in ipairs(oldids) do all[#all+1]=row('ExpSystemRanks',id,i); save[#save+1]=all[#all] end
for i,id in ipairs(newids) do all[#all+1]=row('ExpSystemRanks',id,i+100);def[#def+1]=all[#all] end
for i=1,160 do def[#def+1]=row('Other','Def'..i,i) end
local manager=obj('BP_MCM_Manager_C WorldMap_WP',{AllSettings=arr(all),PendingSettings=arr(all),DefaultSettings=arr(def),['UI Visible?']=false})
local sk='AllSettings_12_4E52E2454EBD01BFA33E28B2D4A0A40C'
local st=obj('struct',{[sk]=arr(save)})
local sub=obj('MWS_MCM_C WorldMap_WP',{MCMSetting=st})
local provider=obj('BP_ExpSystemRanksMCM_C WorldMap_WP',{})
local cls=obj('BlueprintGeneratedClass /ModConfigurationMenu/SG_MCM_Settings.SG_MCM_Settings_C',{})
function FindAllOf(n) return ({BP_MCM_Manager_C={manager},MWS_MCM_C={sub},BP_ExpSystemRanksMCM_C={provider}})[n] end
function StaticFindObject() return cls end
local hooks={};function RegisterHook(p,f) hooks[p]=f;return 1,2 end
local notify={};function NotifyOnNewObject(p,f) notify[p]=f end
function StaticConstructObject() return obj('scratch',{AllSettings=arr({})}) end
function ExecuteInGameThread(f) f() end
local cmds={};function RegisterConsoleCommandHandler(n,f) cmds[n]=f end
os.getenv=function() return '/tmp/esrclean/test' end
local logs={}; io.open=function() return {write=function(_,...) logs[#logs+1]=table.concat({...}) end,flush=function() end,close=function() end} end

local clock=100;os.time=function() return clock end
local m=assert(loadfile('MCM_Migration.lua'))()
local loaded='/ModConfigurationMenu/MWS_MCM.MWS_MCM_C:OnSaveDataLoaded'
manager.PendingSettings=arr({})
manager.AllSettings=arr(save)
m.tick();assert(#manager.AllSettings==266 and #st[sk]==266)
manager.AllSettings=arr(all)
clock=clock+2;m.tick()
assert(#manager.AllSettings==289 and #manager.PendingSettings==0 and #st[sk]==242 and #manager.DefaultSettings==207,table.concat(logs))
assert(table.concat(logs):find('SUCCESS_IN_MEMORY',1,true))
for i=1,242 do assert(manager.AllSettings[i][specs[1][1]]=='Other') end
local count=#logs
clock=clock+10;m.tick();assert(#logs==count)
hooks[loaded]();m.tick();assert(#logs==count)
manager.AllSettings=arr(all);manager.PendingSettings=arr(all);st[sk]=arr(save)
hooks[loaded]();m.tick();assert(#manager.AllSettings==289 and #manager.PendingSettings==289 and #st[sk]==242 and #logs>count)
print('Migration: no menu, delayed readiness, empty pending, clean and older reload OK')
