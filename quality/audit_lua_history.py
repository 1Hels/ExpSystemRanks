#!/usr/bin/env python3
"""Replay exact archived UE4SS 2.4 Lua progression on the historical
fixed reward corpus. No UE4SS runtime, reader or widget ABI is simulated."""
from pathlib import Path
import hashlib, subprocess, tempfile, json
from audit_coverage import coverage_errors
root=Path(__file__).resolve().parents[1]
path=root/"ExpSystemRanks_UE4SS_2.4/Stalker2/Binaries/Win64/ue4ss/Mods/ExpSystemRanks/Scripts/main.lua"
data=path.read_bytes()
assert hashlib.sha1(("blob "+str(len(data))+"\0").encode()+data).hexdigest()=="8fef0fc0113e3f92736dd9a6ad58ca4b33127640"
s=data.decode("utf-8")
def section(a,b):
    start=s.index(a)
    return s[start:s.index(b,start)]
body=section("local XP_THRESHOLDS","local NAMES =")+section("local GAME_RANK","local COMMANDS")+section("local XP_REWARDS =","-- Read-only autonomous reader.")+section("local function xpFromStats(s)","local function titleFor(tier)")
commands=section("local ESR_MCM_XP_KEYS = {}","local function deathSetRate(")+section("if type(RegisterConsoleCommandHandler)=='function' then","if type(LoopAsync)=='function'")
mock=r'''
local LIVE_READY=true
local LIVE_FRAME={}
local penalty=0
local function deathPenalty() return penalty end
local handlers={}
local messages={}
local function log(s) messages[#messages+1]=s end
local function RegisterConsoleCommandHandler(name,handler) handlers[name]=handler end
'''
tests=r'''
local passed=0
local function check(id,ok)
    assert(ok,id)
    passed=passed+1
    print("LUA-HIST-PASS "..id)
end
for i=1,51 do LIVE_FRAME[i]=0 end
local function observe(id,idx,step,delta)
    local before=xpFromStats()
    LIVE_FRAME[idx]=LIVE_FRAME[idx]+step
    local actual,base,p=xpFromStats()
    check(id,actual==before+delta and base==actual and p==0)
end
check("ZERO",xpFromStats()==0)
-- Exact historical native-frame positions. Fixed values intentionally
-- independent of the historical Lua reward table.
local expected={1,1,2,3,4,5,6,8,10,10,20,25,40,50,50,4,100,100,50,2,4,6,8,10,12,8,8,4,0}
for i,delta in ipairs(expected) do observe("KILL-"..i,22+i,1,delta) end
local general={{5,1,4},{6,1,6},{7,1,6},{8,1,6},{9,1,3},{10,2500,1},{11,1,60},{12,1,8},{14,1,40},{17,1,100},{18,1,40},{19,1,2},{20,1,20},{21,1,40},{22,1,80}}
for i,v in ipairs(general) do observe("SOURCE-"..i,v[1],v[2],v[3]) end
local xp={0,1999,2000,2999,3000,4999,5000,7999,8000,11999,12000,16999,17000,23999,24000,100000000}
local expectedTier={1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8}
local expectedGame={0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3}
for i,v in ipairs(xp) do check("RANK-"..i,tierFor(v)==expectedTier[i] and GAME_RANK[tierFor(v)]==expectedGame[i]) end
local before=xpFromStats()
XP_REWARDS.artifact=67
check("MCM-RATE",xpFromStats()==before+7)
before=xpFromStats()
penalty=50
local actual,base,p=xpFromStats()
check("DEATH",actual==before-50 and base==before and p==50)
penalty=nil
actual,base,p=xpFromStats()
check("DEATH-PENDING",actual==nil and base==before and p==nil)
penalty=before+1
check("DEATH-FLOOR",xpFromStats()==0)
penalty=0
LIVE_READY=false
check("MISSING",xpFromStats()==nil)
LIVE_READY=true
check("RECOVERY",xpFromStats()==before)

-- Execute the actual historical console registration/XP/threshold handlers
-- against a synthetic console. The unrelated death callbacks are registered
-- but deliberately not invoked (their engine/reader dependencies are absent).
local function send(name,a,b)
    assert(handlers[name])
    assert(handlers[name](name,{a,b},nil)==true)
end
XP_REWARDS.artifact=60
send("ESRSetXP","artifact","0")
check("COMMAND-VALID-MIN",XP_REWARDS.artifact==0)
send("ESRSetXP","artifact","100000")
check("COMMAND-VALID-MAX",XP_REWARDS.artifact==100000)
for i,v in ipairs({"-1","1.5","100001","not-a-number"}) do
    send("ESRSetXP","artifact",v)
    check("COMMAND-REJECT-"..i,XP_REWARDS.artifact==100000)
end
send("ESRSetXP","FIXED_MOLDY","100000")
check("COMMAND-FIXED-REJECT",XP_REWARDS.FIXED_MOLDY==nil)
send("ESRSetXP","artifact","60")
check("COMMAND-RESTORE",XP_REWARDS.artifact==60)
-- Old per-command policy cannot admit a valid simultaneous batch when
-- intermediate thresholds cross. This is historical negative evidence.
-- ESR-006: replay the precise command/value and diagnostic reported on
-- 13/15 Dec. The old shipped defaults are 2000/3000; the origin of the
-- reported 3000 for tier 2 is not established by this synthetic console.
local original={}
for i=1,8 do original[i]=XP_THRESHOLDS[i] end
send("ESRSetRankThreshold","2","3000")
assert(messages[#messages]=="[MCM] rejected rank 2 threshold 3000: must be >0 and <3000")
for i=1,8 do assert(XP_THRESHOLDS[i]==original[i]) end
-- The actual archived defaults must still be accepted in their own slots.
for i=2,8 do
    local count=#messages
    send("ESRSetRankThreshold",tostring(i),tostring(original[i]))
    for j=count+1,#messages do assert(not messages[j]:find("rejected",1,true)) end
    assert(XP_THRESHOLDS[i]==original[i])
end
print("PASS ESR-006 exact reported diagnostic; archived default ladder accepted in its own slots")
-- ESR-006: synthetic ladder, in the order verified in audit_mcm_asset.py.
-- Record the historical failure without changing the shipped handler.
do
    local target={0,3000,5000,8000,12000,17000,24000,30000}
    local function submit(values,first,last,step)
        local before=#messages
        for i=first,last,step do
            send("ESRSetRankThreshold",tostring(i),tostring(values[i]))
        end
        local rejected=0
        for i=before+1,#messages do
            if messages[i]:find("rejected rank ",1,true) then rejected=rejected+1 end
        end
        return rejected
    end
    local function restore()
        assert(submit(original,2,8,1)==0)
        for i=1,8 do assert(XP_THRESHOLDS[i]==original[i]) end
    end
    for pass=1,7 do
        assert(submit(target,2,8,1)==7-pass)
        for i=1,8 do
            assert(XP_THRESHOLDS[i]==(i>=9-pass and target[i] or original[i]))
        end
    end
    restore()
    assert(submit(target,8,2,-1)==0)
    for i=1,8 do assert(XP_THRESHOLDS[i]==target[i]) end
    restore()
    print("PASS ESR-006 historical order dependence reproduced: 6 initial rejections, 7 forward passes, 1 reverse pass")
end
send("ESRSetRankThreshold","2","3500")
check("COMMAND-HIST-INTERMEDIATE-REJECT",XP_THRESHOLDS[2]==2000)
send("ESRSetRankThreshold","3","4500")
check("COMMAND-THIRD",XP_THRESHOLDS[3]==4500)
send("ESRSetRankThreshold","2","3500")
check("COMMAND-SECOND-RETRY",XP_THRESHOLDS[2]==3500)
send("ESRSetRankThreshold","1","1")
check("COMMAND-ROOKIE-FIXED",XP_THRESHOLDS[1]==0)
send("ESRSetRankThreshold","3","3500")
check("COMMAND-EQUAL-REJECT",XP_THRESHOLDS[3]==4500)

print("PASS historical UE4SS 2.4 actual Lua formula/tier and console corpus: "..passed.." cases")
'''
with tempfile.TemporaryDirectory() as tmp:
    f=Path(tmp)/"history.lua"
    f.write_text(mock+body+commands+tests)
    replay=subprocess.run(["lua5.4",str(f)],capture_output=True,text=True,timeout=30)
    print(replay.stdout,end="",flush=True)
    if replay.stderr:
        print(replay.stderr,end="",flush=True)
    contract=json.loads((root/"quality/lua_history_case_manifest.json").read_text())
    expected={case:1 for case in contract["cases"]}
    if len(expected)!=len(contract["cases"]):
        raise RuntimeError("duplicate IDs in historical case manifest")
    observed=[{"status":"PASS","id":line.split(" ",1)[1]} for line in replay.stdout.splitlines()
              if line.startswith("LUA-HIST-PASS ")]
    errors=coverage_errors(observed,expected)
    controls=[observed[1:],observed[1:]+observed[1:2],observed+observed[:1],[]]
    controls_pass=all(coverage_errors(v,expected) for v in controls)
    report={"commit":subprocess.check_output(["git","rev-parse","HEAD"],cwd=root,text=True).strip(),
            "observed":observed,"returncode":replay.returncode,"coverage_errors":errors,
            "negative_controls_pass":controls_pass}
    (root/"quality/lua-history-report.json").write_text(json.dumps(report,indent=2)+"\n")
    if replay.returncode or errors or not controls_pass:
        raise RuntimeError("historical Lua replay or reviewed case inventory failed")
    print(f"PASS historical Lua case inventory: {len(observed)} cases; omission/replacement/duplicate/empty rejected",flush=True)
