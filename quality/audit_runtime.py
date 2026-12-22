#!/usr/bin/env python3
"""Independent acceptance tests on extracted *production* functions.
No game process, no game writes, no release packaging. FAIL is deliberate
evidence of an unmet contract, not an expected-pass regression test.
"""
from pathlib import Path
from audit_coverage import verify_coverage
from verify_build_marker import read_provenance
import tempfile, subprocess, re, json, os, sys
root=Path(__file__).resolve().parents[1]
src=root/"ExpSystemRanks_ASI_2.4"/"Source"
runtime_version, build_stage = read_provenance(src/"adapter_provenance.h")
def c_string(value):
    return value.replace("\\", "\\\\").replace('"', '\\"')
export_version = c_string(runtime_version)
export_stage = c_string(build_stage)
p=(src/"probe.c").read_text()
results=[]
def section(a,b):
    i=p.index(a)
    return p[i:p.index(b,i)]
def line(a):
    rows=[m.start() for m in re.finditer(r"^"+re.escape(a)+r"[^\n]*\{",p,re.M)]
    if len(rows)!=1: raise RuntimeError(f"anchor {a}: {len(rows)}")
    # These C helpers use balanced braces and have no brace characters in
    # their string literals or comments. Extract the entire function body.
    start=rows[0]
    opening=p.index("{",start)
    depth=1
    for i in range(opening+1,len(p)):
        if p[i]=="{": depth+=1
        elif p[i]=="}":
            depth-=1
            if depth==0: return p[start:i+1]
    raise RuntimeError(f"unclosed function {a}")
base=r'''
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
typedef uint32_t D; typedef uint64_t U; typedef uint16_t W;
static void check(const char *id,int ok,const char *detail){
 printf("%s\t%s\t%s\n",ok?"PASS":"FAIL",id,detail);
}
'''
def run(name, code):
    with tempfile.TemporaryDirectory() as tmp:
        c=Path(tmp)/"test.c"; exe=Path(tmp)/"test"; c.write_text(base+code)
        try:
            subprocess.run(["clang","-std=c11","-O1","-g","-fsanitize=address,undefined","-fno-sanitize-recover=all","-I",str(src),str(c),"-o",str(exe)],check=True,capture_output=True,text=True,timeout=60)
            q=subprocess.run([str(exe)],capture_output=True,text=True,timeout=30)
            before=len(results)
            for s in q.stdout.splitlines():
                parts=s.split("\t",2)
                if len(parts)==3 and parts[0] in ("PASS","FAIL"):
                    results.append(dict(status=parts[0],id=parts[1],detail=parts[2],suite=name))
                    print(s,flush=True)
            if q.returncode: raise RuntimeError(f"runtime exit {q.returncode}: {q.stderr[:4000]}")
            if len(results)==before: raise RuntimeError("suite emitted no recognized case results")
        except (subprocess.CalledProcessError,subprocess.TimeoutExpired,RuntimeError) as e:
            detail=(getattr(e,"stderr",None) or str(e))[:4000]
            print("ERROR",name,detail,flush=True)
            results.append(dict(status="ERROR",id=name,detail=detail,suite=name))

# Actual snapmap, with deterministic mock memory. Two valid consecutive engine
# states can produce a third, torn frame without a changed TMap header.
run("sparse-map",r'''
static unsigned char header[80],oldrows[32],newrows[32],external_bits[4];
static int mode,hr,dr;
static unsigned char entries[65536],bitmap[512];static D slots;
static void w32(unsigned char*p,D x){memcpy(p,&x,4);}
static void w64(unsigned char*p,U x){memcpy(p,&x,8);}
static int rd(U a,void*out,U n){
 if(a==0x10100&&n==80){
  memcpy(out,header,80);if(mode==1&&hr>0)((unsigned char*)out)[79]^=1;hr++;return 1;
 }
 if(a==0x30000&&n==4){memcpy(out,external_bits,4);if(mode==4&&dr>=2)((unsigned char*)out)[0]^=1;return 1;}
 if(a==0x20000&&(n==32||n==24)){
  if(mode==3)return 0;
  if(mode==2&&!dr&&n==32){memcpy(out,oldrows,16);memcpy((unsigned char*)out+16,newrows+16,16);}
  else memcpy(out,mode==2?newrows:oldrows,n);
  dr++;return 1;
 }
 return 0;
}
static void fixture(int stride){
 memset(header,0,sizeof(header));memset(oldrows,0,sizeof(oldrows));
 w64(header,0x20000);w32(header+8,2);w32(header+12,2);header[16]=3;
 w32(header+40,2);w32(header+72,4);
 for(int i=0;i<2;i++){unsigned char*r=oldrows+i*stride;w32(r,i+1);if(stride==16)w32(r+4,(i+1)*10);w32(r+stride-8,0xffffffff);w32(r+stride-4,i+1);}
 memcpy(newrows,oldrows,sizeof(oldrows));if(stride==16){w32(newrows+4,11);w32(newrows+20,21);}
 mode=hr=dr=0;
}
'''+ "\n".join(line(s) for s in ["static U from(","static D u32(","static int active(","static int snapmap("])+r'''
int main(void){
 D count=0;
 fixture(16);check("MAP-01",snapmap(0x10000,0x100,16,&count)&&count==2,"stable valid sparse map");
 fixture(16);mode=1;check("MAP-02",!snapmap(0x10000,0x100,16,&count),"changed header rejected");
 fixture(16);mode=3;check("MAP-03",!snapmap(0x10000,0x100,16,&count),"unreadable payload rejected");
 fixture(16);w32(oldrows+12,3);check("MAP-04",!snapmap(0x10000,0x100,16,&count),"invalid bucket rejected");
 fixture(16);mode=2;int ok=snapmap(0x10000,0x100,16,&count);
 check("ESR-021",!ok,"torn payload with unchanged header: before=(10,20), after=(11,21), mixed=(10,21)");
 fixture(12);w32(oldrows+12,1);w32(oldrows+20,1);
 check("ESR-022",!snapmap(0x10000,0x100,12,&count),"duplicate keys in artifact-like TSet must not inflate count");
 fixture(12);check("MAP-05",snapmap(0x10000,0x100,12,&count)&&count==2,"two distinct TSet entries");
 fixture(16);w64(header+32,0x30000);external_bits[0]=3;mode=4;
 check("MAP-06",!snapmap(0x10000,0x100,16,&count),"external bitmap changed without header change");
 fixture(16);w32(header+8,0);w32(header+40,0);
 check("MAP-07",snapmap(0x10000,0x100,16,&count)&&count==0&&slots==0,"valid empty map");
 fixture(16);check("MAP-08",!snapmap(0x10000,0x100,0,&count),"invalid stride rejected without division by zero");
 return 0;
}
''')

# Actual binding predicate. A stale GUObject item is still readable after
# chunk replacement; checking only the old item is not a registry lookup.
run("binding",r'''
typedef struct {U obj,cls,item;D serial,index,size;} Binding;
static U image=0x100000;
static struct {D gobj;} profile_value={0x1000},*profile=&profile_value;
enum {OBJ=0x200000,CLS=0x300000,OLD=0x400000,NEW=0x500000,CHUNKS=0x600000};
static U current_item=OLD;static D serial=7,flags=0,readfail=0;
static U q(U a){
 if(a==OLD||a==NEW)return OBJ;
 if(a==OBJ+16)return CLS;
 if(a==image+profile->gobj+0x10)return CHUNKS;
 if(a==CHUNKS)return current_item;
 return 0;
}
static D d(U a){
 if(a==OLD+0x10||a==NEW+0x10)return serial;
 if(a==OBJ+0xc)return 0;
 if(a==CLS+0x58)return 0x830;
 if(a==OBJ+8)return flags;
 if(a==image+profile->gobj+0x24||a==image+profile->gobj+0x2c)return 1;
 return 0;
}
static int rd(U a,void*out,U n){
 if(readfail&&a==OBJ+8)return 0;
 if(n==32&&a==image+profile->gobj+0x10){unsigned char h[32]={0};U chunks=CHUNKS;D one=1;memcpy(h,&chunks,8);memcpy(h+16,&one,4);memcpy(h+20,&one,4);memcpy(h+24,&one,4);memcpy(h+28,&one,4);memcpy(out,h,32);return 1;}
 if(n==8&&(a==OLD||a==NEW||a==OBJ+16||a==image+profile->gobj+0x10||a==CHUNKS)){U v=q(a);memcpy(out,&v,8);return 1;}
 if(n==4&&(a==OLD+0x10||a==NEW+0x10||a==OBJ+0xc||a==CLS+0x58||a==OBJ+8||a==image+profile->gobj+0x24||a==image+profile->gobj+0x2c)){D v=d(a);memcpy(out,&v,4);return 1;}
 return 0;
}
'''+line("static U from(")+line("static D u32(")+line("static int object_registry_header(")+line("static int valid_binding(")+r'''
int main(void){
 Binding b={OBJ,CLS,OLD,7,0,0x830};
 check("BIND-01",valid_binding(b),"matching object/class/index/serial");
 serial=8;check("BIND-02",!valid_binding(b),"serial changed");serial=7;
 flags=0x30;check("BIND-03",!valid_binding(b),"excluded object flags");flags=0;
 current_item=NEW;check("ESR-023",!valid_binding(b),"old GUObject item still readable but current registry chunk changed");
 b.item=NEW;check("BIND-04",valid_binding(b),"fresh registry item accepted after relocation");
 readfail=1;check("BIND-05",!valid_binding(b),"failed flag read cannot pass as zero");readfail=0;
 serial=0;b.serial=0;check("BIND-06",valid_binding(b),"zero serial remains accepted if actual checked reads match");
 return 0;
}
''')

# Actual progression and XP gate, real reward policy and catalog, injected
# engine reads and file-export failure. Test does not pretend to emulate UE.
progression=section("static void progression(U o,","#include \"analytics_layout_policy.h\"")
export_fn=section("typedef struct {H file;int failed;} StateWriter;","static const char* xp_wait_reason;")
progression_mock=r'''
#include "mcm_policy.inc"
typedef struct {U obj,cls,item;D serial,index,size;} Binding;
static U image=1,bound=1,boundcls=2,bounditem=3;
static D boundserial=7,boundindex=8;
static Binding managers[3]={{1,2,3,7,8,0x260},{1,2,3,7,8,0x138},{1,2,3,7,8,0x2a8}};
static D ids[18],keys[4096],vals[4096],thresholds[]={0,2000,3000,5000,8000,12000,17000,24000};
static struct {D artifacts,anomalies,blueprints;} table_live={0x4e0,0x588,0x5d8};
static U lastxp,lastkills,pending_xp,pending_kills,lastframe[9],pendingframe[9],death_base,death_total,last_death_base,last_death_total;
static struct {struct {unsigned char id[16];} sample;} death_binding;
static unsigned char last_death_id[16];
static D settings_generation,committed_generation,pending_count;
#include "settings_status.h"
#include "adapter_state.inc"
static SettingsStatus settings_status;
static int dispatch_degraded;
static int xp_have,hold,exported,last_death_enabled,last_actual_rank=-1;
static D locale_index,locale_generation,last_export_lang;
typedef void* H;
static W statepath[16]={1},temppath[16]={2};static H logf=(H)1;
static const W dummy[]={0};static struct {const char*code;const W*tier[8];} locales[2]={{"en",{dummy,dummy,dummy,dummy,dummy,dummy,dummy,dummy}},{"ru",{dummy,dummy,dummy,dummy,dummy,dummy,dummy,dummy}}};
static const char*xp_wait_reason;
static unsigned source_failure;
static unsigned exports,export_ready,fail_export,artifact_count=2;
static int valid_context=1,mask=7,broken_map=0,new_context=0,death_ready=1,frame_match=1;
static unsigned frame_checks;
static U deaths=0,emitted,temp_xp;static int temp_ready;static char temp_text[4096];static unsigned temp_len,fail_write,log_isolation;
static int samebytes(const unsigned char*a,const unsigned char*b,D n){return !memcmp(a,b,n);}
static void str(const char*s){(void)s;if(logf!=(H)1)log_isolation=1;}
static void metric(const char*s,U x){(void)s;(void)x;}
static void field(const char*s,U x){(void)s;(void)x;}static void dec(U x){(void)x;}
static H CreateFileW(const W*a,D b,D c,void*d,D e,D f,H g){(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;(void)g;exports++;temp_ready=0;temp_xp=0;temp_len=0;temp_text[0]=0;return (H)2;}
static int WriteFile(H h,const void*p,D n,D*written,void*ov){(void)ov;assert(h==(H)2);str("concurrent callback diagnostic");if(fail_write){*written=0;return 0;}assert(temp_len+n<sizeof(temp_text));memcpy(temp_text+temp_len,p,n);temp_len+=n;temp_text[temp_len]=0;*written=n;return 1;}
static int CloseHandle(H h){if(h!=(H)2)return 0;temp_ready=strstr(temp_text,"status=ready\r\n")!=0;const char*s=strstr(temp_text,"\r\nexperience=");if(s)temp_xp=strtoull(s+13,0,10);return 1;}
static int MoveFileExW(const W*a,const W*b,D flags){(void)a;(void)b;(void)flags;if(fail_export)return 0;if(temp_ready){emitted=temp_xp;export_ready++;}return 1;}
static U GetTickCount64(void){return 1;}
static int valid_binding(Binding b){return b.obj!=0;}
static int load_player_ready(void){return valid_context;}
static int validate_sid_anchors(void){return 1;}
static int source_failure_note(unsigned x){int c=source_failure!=x;source_failure=x;return c;}
/* ACTUAL_EXPORT_INSERT */
static void hold_xp(const char*s){xp_wait_reason=s;hold=1;pending_count=0;if(exported!=1)export_state(0,0);}
static int new_player_context(void){return new_context;}
static int commit_player_context(void){return 1;}
static int sid(U base,D id,char*s){(void)base;if(id==999){strcpy(s,"Uncatalogued_Test_NPC");return 1;}return 0;}
static int snapmap(U o,D off,D stride,D*n){(void)o;(void)stride;if(broken_map&&off==table_live.artifacts)return 0;*n=off==table_live.artifacts?artifact_count:off==table_live.anomalies?3:1;return 1;}
static int extras(U*e){U x[]={1,2,3,4,1,1};memcpy(e,x,sizeof(x));return mask;}
static int frame_recheck(U o,const U*g,D n,D a,D b,D c,const U*e){(void)o;(void)g;(void)n;(void)a;(void)b;(void)c;(void)e;frame_checks++;return frame_match;}
static int death_adjust(U base,D rate,U*out){if(rate&&!death_ready)return 0;death_total=deaths*rate;*out=base>death_total?base-death_total:0;return 1;}
'''
progression_mock=progression_mock.replace("/* ACTUAL_EXPORT_INSERT */",'#include "rank_policy.inc"\n'+export_fn)
progression_code=(progression_mock+"\n".join([line("static int eq("),line("static int prefix("),line("static int suffix("),line("static D mutant_reward("),'#include "named_catalog.inc"',line("static D npc_reward("),'#include "xp_gate.inc"',progression])+r'''
static void sample(void){
 U g[14]={0},counts[18]={0};g[1]=2;g[10]=2;g[8]=1;g[9]=1;g[12]=1;g[11]=2;g[3]=5000;
 for(D i=0;i<18;i++)ids[i]=100+i;counts[3]=1;keys[0]=ids[3];keys[1]=999;vals[0]=vals[1]=1;
 progression(bound,g,counts,2);
}
int main(void){
 sample();sample();sample();check("XP-01",!xp_have&&pending_count==3,"initial three samples cannot commit");
 sample();check("XP-02",xp_have&&!hold&&lastxp==615&&lastframe[2]==229&&emitted==615,"actual reward and combined XP formula");
 broken_map=1;sample();check("XP-03",hold&&lastxp==615&&exported==1,"bad artifact source holds XP without zeroing committed value");
 broken_map=0;sample();sample();sample();check("XP-04",hold&&pending_count==3,"recovery requires four paced calls (clock supplied by caller)");
 sample();check("XP-05",!hold&&lastxp==615,"fourth complete frame restores XP");
 mask=3;sample();check("XP-06",hold&&source_failure!=0&&lastxp==615,"missing region source rejected");
 mask=7;for(int i=0;i<4;i++)sample();
 valid_context=0;artifact_count=3;sample();check("XP-07",hold&&lastxp==615,"no commit without valid player");
 valid_context=1;for(int i=0;i<4;i++)sample();check("XP-08",!hold&&lastxp==675,"new artifact counted exactly once");
 rates[39]=100;settings_generation++;death_ready=0;sample();check("XP-09",hold&&lastxp==675,"death reader pending cannot silently waive penalty");
 death_ready=1;deaths=2;for(int i=0;i<4;i++)sample();check("XP-10",!hold&&lastxp==475&&death_total==200,"exact death penalty and restored XP");
 unsigned before=exports;artifact_count=4;fail_export=1;sample();fail_export=0;sample();
 check("ESR-024",exports>=before+2&&emitted==535,"failed ready-state publication must retry even when next frame unchanged");
 before=exports;sample();check("XP-11",exports==before&&emitted==535,"successful unchanged frame does not rewrite state");
 check("EXP-01",!log_isolation&&logf==(H)1,"state writer never redirects the shared diagnostic handle");
 before=exports;artifact_count=5;fail_write=1;sample();fail_write=0;sample();
 check("EXP-02",exports>=before+2&&emitted==595,"failed actual state WriteFile retries unchanged candidate");
 check("EXP-03",strstr(temp_text,"concurrent callback diagnostic")==0,"diagnostic writes never enter state payload");
 check("META-01",strstr(temp_text,"edition=unknown\r\n" "version=__ESR_EXPORT_VERSION__\r\n" "build_stage=__ESR_EXPORT_STAGE__\r\n")!=0&&strstr(temp_text,"format_version=1\r\n"),"export explicitly distinguishes unknown adapter and source version/stage without changing format");
 check("META-02",adapter_claim(ESR_ADAPTER_UE4SS)&&!adapter_claim(ESR_ADAPTER_ASI),"adapter provenance cannot change after first admission");export_state(lastframe,1);
 check("META-03",strstr(temp_text,"edition=UE4SS\r\n" "version=__ESR_EXPORT_VERSION__\r\n")!=0,"actual export reports UE4SS instead of hardcoded ASI");
 unsigned prior_checks=frame_checks;sample();check("FRAME-01",frame_checks==prior_checks,"unchanged committed XP avoids second frame-wide read");
 artifact_count=6;frame_match=0;sample();check("FRAME-02",hold&&lastxp==595&&source_failure==0x400,"changed frame cannot commit when cross-source recheck rejects");
 frame_match=1;for(int i=0;i<4;i++)sample();check("FRAME-03",!hold&&lastxp==655,"four stable frames restore correct XP after incoherent read");
 return 0;
}
''')
progression_code=progression_code.replace("__ESR_EXPORT_VERSION__",export_version).replace("__ESR_EXPORT_STAGE__",export_stage)
run("progression",progression_code)


# Actual pre-recheck progression under a frame mismatch; no candidate helper substituted.
old_progression=(root/"quality/fixtures/progression_before_frame_recheck.c").read_text()
run("progression-frame-baseline",progression_mock+"\n".join([line("static int eq("),line("static int prefix("),line("static int suffix("),line("static D mutant_reward("),'#include "named_catalog.inc"',line("static D npc_reward("),'#include "test_progress_gate_baseline.inc"',old_progression])+r'''
static void sample(void){
 U g[14]={0},counts[18]={0};g[1]=2;g[10]=2;g[8]=1;g[9]=1;g[12]=1;g[11]=2;g[3]=5000;
 for(D i=0;i<18;i++)ids[i]=100+i;counts[3]=1;keys[0]=ids[3];keys[1]=999;vals[0]=vals[1]=1;
 progression(bound,g,counts,2);
}
int main(void){
 for(int i=0;i<4;i++)sample();artifact_count=3;frame_match=0;sample();
 check("FRAME-BASELINE",lastxp==675&&!hold,"actual old progression commits changed frame without cross-source recheck (expected historical defect)");return 0;
}
''')



# Cross-version execution on identical valid, synthetic inputs. Historical
# functions are exact extracted code, not reimplemented formulas.
# Shared headers used by all three revisions must match their historical blobs.
import hashlib
historical_blobs={
    "mcm_policy.inc":"5db96579b52a7857fb02db8571862448087c9f43",
    "rank_policy.inc":"5d4461cc78dcc098929cf7698a8b1b85e5b0cf96",
    "test_progress_gate_baseline.inc":"d5f7927a68e89a7ae3f6d3448fb2a03653e6ac6e",
    "test_death_policy_count_baseline.inc":"ecfcd00b552bc87f742236857bc77cc8b4175fab",
    "named_catalog.inc":"065d0279db2b1957b6f5aa501c96e3f29e41d159",
    "locale_table.inc":"6311b67461451e1b3ca35b8f3b36d9d76cea5263",
}
for path,sha in historical_blobs.items():
    data=(src/path).read_bytes()
    if hashlib.sha1(("blob "+str(len(data))+"\0").encode()+data).hexdigest()!=sha:
        raise RuntimeError("Historical differential policy changed: "+path)
# ESR-058 preserves the historical death-policy blob above. Allow only the
# documented campaign-count reconfirmation change, not a blanket repin.
old_death=(src/"test_death_policy_count_baseline.inc").read_bytes()
old_death_comment=b"/* Selected campaign binding, independently testable. A new pawn/campaign or\n   rollback requires two consecutive successful reads (one for a single slot,\n   like 2.1). Never apply a stale or unknown death count. */"
new_death_comment=b"/* Selected campaign binding, independently testable. A new pawn/campaign,\n   changed campaign count or rollback requires two consecutive successful\n   reads (one for a single slot, like 2.1). Never apply a stale or unknown\n   death count. */"
old_death_condition=b"||!death_id_equal(&b->sample,s)"
new_death_condition=b"||b->sample.count!=s->count||!death_id_equal(&b->sample,s)"
if old_death.count(old_death_comment)!=1 or old_death.count(old_death_condition)!=1:
    raise RuntimeError("Historical death policy anchors changed")
if (src/"death_policy.inc").read_bytes()!=old_death.replace(old_death_comment,new_death_comment,1).replace(old_death_condition,new_death_condition,1):
    raise RuntimeError("Current death policy changed beyond reviewed ESR-058 reconfirmation")
print("PASS historical death policy identity and exact ESR-058 change",flush=True)
# The archived gate retains its exact historical Git blob. The reviewed
# current change removes only the premature commit diagnostic; all other
# bytes must remain identical. Do not waive this policy check by repinning.
old_gate=(src/"test_progress_gate_baseline.inc").read_bytes()
old_marker=b'str("XP_STABLE_COMMIT\\r\\n");'
if old_gate.count(old_marker)!=1 or (src/"xp_gate.inc").read_bytes()!=old_gate.replace(old_marker,b"",1):
    raise RuntimeError("Current XP gate changed beyond reviewed diagnostic relocation")
differential_mock=progression_mock.replace(
    'static int sid(U base,D id,char*s){(void)base;if(id==999){strcpy(s,"Uncatalogued_Test_NPC");return 1;}return 0;}',
    r'''
static const int game_profiles[]={1,2};
static const int *profile=&game_profiles[1];
static const char *test_npc[]={"Test_BandFallback","Test_BandSoft","Test_BandStandard","Test_BandReinforced","Test_BandHeavy","Test_BandExtreme","Agata","Uncatalogued_Test_NPC","GeneralZombie_Test","PhantomNPC_Test","Pseudogigant_Collar","PseudoDogCombatSummon","JadedChimeraPhantom"};
static int sid(U base,D id,char*s){
 (void)base;
 if(id==103||id==104||id==107){strcpy(s,id==103?"Flesh":id==104?"Boar":"Bloodsucker");return 1;}
 if(id>=900&&id<900+sizeof(test_npc)/sizeof(*test_npc)){strcpy(s,test_npc[id-900]);return 1;}
 return 0;
}
''')
differential_mock=differential_mock.replace(
    'static int snapmap(U o,D off,D stride,D*n){(void)o;(void)stride;if(broken_map&&off==table_live.artifacts)return 0;*n=off==table_live.artifacts?artifact_count:off==table_live.anomalies?3:1;return 1;}',
    'static D anomaly_count,blueprint_count;\nstatic int snapmap(U o,D off,D stride,D*n){(void)o;(void)stride;if(broken_map&&off==table_live.artifacts)return 0;*n=off==table_live.artifacts?artifact_count:off==table_live.anomalies?anomaly_count:blueprint_count;return 1;}')
differential_mock=differential_mock.replace(
    'static int extras(U*e){U x[]={1,2,3,4,1,1};memcpy(e,x,sizeof(x));return mask;}',
    'static U ext[6];static int extras(U*e){memcpy(e,ext,sizeof(ext));return mask;}')
differential_main=r'''
static U g[14],counts[18];static D n;
static void sample(void){progression(bound,g,counts,n);}
static void observe(const char*category,unsigned index,U delta){
 char id[64];snprintf(id,sizeof(id),"DIFF-%s-%u",category,index);U before=lastxp;
 sample();check(id,!hold&&lastxp==before+delta&&emitted==lastxp,"historical/current actual progression agrees with fixed XP oracle");
}
int main(void){
 artifact_count=anomaly_count=blueprint_count=0;for(unsigned i=0;i<18;i++)ids[i]=100+i;
 for(int i=0;i<4;i++)sample();
 check("DIFF-ZERO",xp_have&&!hold&&!lastxp&&emitted==0,"valid new zero-stat campaign");
 /* T04: cumulative coupons must use complete 2500-coupon units.
    Preserve fractional remainder through repeated samples and restore
    the original fixture before exercising the other rewards. */
 g[3]=2499;observe("COUPON-BOUNDARY",0,0);
 g[3]=2500;observe("COUPON-BOUNDARY",1,1);
 g[3]=2501;observe("COUPON-BOUNDARY",2,0);
 g[3]=4999;observe("COUPON-BOUNDARY",3,0);
 g[3]=5000;observe("COUPON-BOUNDARY",4,1);
 g[3]=5001;observe("COUPON-BOUNDARY",5,0);
 D coupon_rate=rates[37];rates[37]=0;settings_generation++;
 int coupon_zero_ok=mcm_policy(rates);
 for(int i=0;i<3;i++){sample();coupon_zero_ok=coupon_zero_ok&&hold&&lastxp==2;}
 sample();check("DIFF-COUPON-RATE-ZERO",coupon_zero_ok&&!hold&&!lastxp&&!emitted,"zero reward is valid and removes only coupon XP after stable rebase");
 rates[37]=100000;settings_generation++;
 sample();check("DIFF-COUPON-RATE-MAX",mcm_policy(rates)&&!hold&&lastxp==200000&&emitted==200000,"maximum allowed coupon rate applies to complete units");
 rates[37]=coupon_rate;g[3]=0;settings_generation++;
 int coupon_restore_ok=1;
 for(int i=0;i<3;i++){sample();coupon_restore_ok=coupon_restore_ok&&hold&&lastxp==200000;}
 sample();check("DIFF-COUPON-RESTORE",coupon_restore_ok&&!hold&&!lastxp&&!emitted,"rollback restores original reward and zero-stat fixture");
 const D mutant[]={1,1,2,3,4,4,5,10,10,6,8,50,20,25,50,100,40,100};
 for(unsigned i=0;i<18;i++){
  counts[i]++;keys[n]=ids[i];vals[n++]=1;g[1]++;
  observe("MUTANT",i,mutant[i]);
 }
 const D npc[]={2,4,6,8,10,12,8,8,4,0,50,0,0};
 for(unsigned i=0;i<sizeof(npc)/sizeof(*npc);i++){keys[n]=900+i;vals[n++]=1;g[1]++;observe("NPC",i,npc[i]);}
 const D gi[]={10,8,9,12,11,3},increments[]={1,1,1,1,1,2500},deltas[]={4,6,6,6,3,1};
 for(unsigned i=0;i<6;i++){g[gi[i]]+=increments[i];observe("GENERAL",i,deltas[i]);}
 artifact_count++;observe("ARTIFACT",0,60);anomaly_count++;observe("ANOMALY",0,8);blueprint_count++;observe("BLUEPRINT",0,40);
 const D extd[]={100,40,2,20,40,80};
 for(unsigned i=0;i<6;i++){ext[i]++;observe("EXTERNAL",i,extd[i]);}
 const U rank_xp[]={0,1999,2000,2999,3000,4999,5000,7999,8000,11999,12000,16999,17000,23999,24000,100000000};
 const D ranks[]={0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3};
 for(unsigned i=0;i<16;i++){char id[64];snprintf(id,sizeof(id),"DIFF-RANK-%u",i);check(id,rank_for_xp(rank_xp[i])==ranks[i],"actual historical shared rank mapping at boundaries");}

 /* Exercise each mutable reward with exactly one contributing event in
    the existing differential frame. Distinct increments make swapped,
    ignored, or duplicated weights visible even when default rates match.
    This is the committed-rate boundary, not a cooked Blueprint invocation. */
 D initial_rates[47];memcpy(initial_rates,rates,sizeof(initial_rates));
 U initial_xp=lastxp;
 for(unsigned i=0;i<39;i++){
  D increment=101+i;
  rates[i]+=increment;settings_generation++;
  observe("CUSTOM-RATE",i,increment);
 }
 /* Every adjustable threshold is transferred by actual progression even
    when numeric XP does not change. Check both sides of the boundary. */
 for(unsigned i=40;i<47;i++){
  U previous=lastxp;rates[i]+=17+(i-40);settings_generation++;sample();
  char id[64];snprintf(id,sizeof(id),"DIFF-CUSTOM-THRESHOLD-%u",i);
  check(id,!hold&&lastxp==previous&&emitted==previous&&thresholds[i-39]==rates[i]&&
        rank_for_xp((U)rates[i]-1)==(i-40)/2&&rank_for_xp(rates[i])==(i-39)/2,
        "actual committed thresholds and rank mapping agree across revisions");
 }
 /* Restore the exact approved rates before the original MCM/death tests.
    A decreasing reward total must require a stable four-sample rebase. */
 U custom_xp=lastxp;memcpy(rates,initial_rates,sizeof(initial_rates));settings_generation++;
 int restore_ok=custom_xp>initial_xp;
 for(int i=0;i<3;i++){sample();restore_ok=restore_ok&&hold&&lastxp==custom_xp;}
 sample();restore_ok=restore_ok&&!hold&&lastxp==initial_xp&&emitted==initial_xp;
 for(unsigned i=40;i<47;i++)restore_ok=restore_ok&&thresholds[i-39]==initial_rates[i];
 check("DIFF-CUSTOM-RESTORE",restore_ok,"restore all approved rewards/thresholds after four matching frames");
 U before=lastxp;rates[30]+=7;settings_generation++;observe("MCM",30,7);
 before=lastxp;rates[39]=25;deaths=2;settings_generation++;
 for(int i=0;i<4;i++)sample();
 check("DIFF-DEATH",!hold&&lastxp==before-50&&emitted==lastxp,"same penalty and stable rebase");
 before=lastxp;broken_map=1;sample();check("DIFF-MISSING",hold&&lastxp==before,"source failure does not erase committed total");
 broken_map=0;for(int i=0;i<4;i++)sample();check("DIFF-RECOVER",!hold&&lastxp==before,"same valid frame restores total");
 return 0;
}
'''
current_parts="\n".join(line(s) for s in ["static int eq(","static int prefix(","static int suffix(","static D mutant_reward(","static D npc_reward(","static void progression("])
for version,parts in [
    ("2.4-asi",(root/"quality/fixtures/progression_2.4-asi.inc").read_text()),
    ("2.6-shared",(root/"quality/fixtures/progression_2.6-shared.inc").read_text()),
    ("2.6.1-audit",current_parts),
]:
    # Named catalog depends on eq; insert it immediately before npc_reward.
    parts=parts.replace("static D npc_reward(",'#include "named_catalog.inc"\nstatic D npc_reward(',1)
    gate="xp_gate.inc" if version=="2.6.1-audit" else "test_progress_gate_baseline.inc"
    parts=parts.replace("static void progression(",f'#include "{gate}"\nstatic void progression(',1)
    run("differential-"+version,differential_mock+parts+"\n"+differential_main)


# End-to-end production analytics path: real snapmap -> stats -> frame_recheck
# -> progression -> confirm_xp -> state writer, with only external game-memory,
# layout discovery, quest/map/time and death-reader boundaries mocked.
# Run the identical fixed oracle in a fresh process for each loader identity.
stats_mock=progression_mock.replace(
    "static struct {D artifacts,anomalies,blueprints;} table_live={0x4e0,0x588,0x5d8};",
    "static struct {D weight,species,general,kills,artifacts,anomalies,blueprints;} table_live={0x100,0x180,0x200,0x280,0x300,0x380,0x400};")
s1=stats_mock.index("static int snapmap(")
s2=stats_mock.index("static int extras(",s1)
stats_mock=stats_mock[:s1]+r'''
static unsigned char entries[65536],bitmap[512];static D slots;
static unsigned char headers[7][80],rows[7][4096];
static D values[14],external[6]={1,2,3,4,1,1},npcs=1,mutants=1,anomaly_count=3,blueprint_count=1;
static int fault,art_reads,anchor_ok=1;
static void w32(unsigned char*p,D x){memcpy(p,&x,4);}
static void w64(unsigned char*p,U x){memcpy(p,&x,8);}
static const D offsets[]={0x100,0x180,0x200,0x280,0x300,0x380,0x400};
static const D strides[]={16,12,16,16,12,12,12};
static void map_init(unsigned m,D n){
 unsigned char*h=headers[m];memset(h,0,80);memset(rows[m],0,sizeof(rows[m]));
 w64(h,0x10000ULL*(m+1));w32(h+8,n);w32(h+12,n);w32(h+40,n);w32(h+72,64);
 for(D i=0;i<n;i++)h[16+i/8]|=1u<<(i%8);
}
static void row(unsigned m,D i,D key,D value){
 D stride=strides[m];unsigned char*r=rows[m]+i*stride;
 w32(r,key);if(stride==16)w32(r+4,value);
 w32(r+stride-8,0xffffffff);w32(r+stride-4,key&63);
}
static void fixture(void){
 static const D fixture_weights[]={5,10,15,20,25,27,30,35,40,50,55,60,65,70,75,80,85,90};
 art_reads=0;map_init(0,18);map_init(1,18);map_init(2,14);map_init(3,2);
 for(D i=0;i<18;i++){row(0,i,100+i,fixture_weights[i]);row(1,i,100+i,0);}
 for(D i=0;i<14;i++)row(2,i,i,values[i]);
 row(3,0,103,mutants);row(3,1,999,npcs);
 map_init(4,artifact_count);for(D i=0;i<artifact_count;i++)row(4,i,1000+i,0);
 map_init(5,anomaly_count);for(D i=0;i<anomaly_count;i++)row(5,i,2000+i,0);
 map_init(6,blueprint_count);for(D i=0;i<blueprint_count;i++)row(6,i,3000+i,0);
 if(fault==1)row(0,1,100,10); /* duplicate weight-map SID */
 if(fault==2)row(1,17,888,0); /* missing species identity */
 if(fault==3)row(2,0,14,0); /* general ID outside schema */
 if(fault==4)row(3,1,999,0x80000000u); /* invalid signed counter */
 if(fault==5)row(3,1,999,npcs+1); /* mismatch analytics total */
 if(fault==6)row(4,1,1000,0); /* duplicate artifact identity */
 if(fault==7)row(3,1,998,npcs); /* unresolved non-mutant SID */
}
static int rd(U address,void*out,U n){
 for(unsigned m=0;m<7;m++){
  if(address==bound+offsets[m]&&n==80){
   if(m==4&&fault==8&&art_reads++==3){map_init(4,artifact_count+1);for(D i=0;i<artifact_count+1;i++)row(4,i,1000+i,0);}
   memcpy(out,headers[m],80);return 1;
  }
  if(address==0x10000ULL*(m+1)&&n<=sizeof(rows[m])){memcpy(out,rows[m],n);return 1;}
 }
 return 0;
}
'''+"\n".join(line(s) for s in ["static U from(","static D u32(","static int active(","static int snapmap("])+"\n"+stats_mock[s2:]
stats_mock=stats_mock.replace("static int validate_sid_anchors(void){return 1;}","static int validate_sid_anchors(void);")
stats_mock=stats_mock.replace("U x[]={1,2,3,4,1,1};memcpy(e,x,sizeof(x));","for(int i=0;i<6;i++)e[i]=external[i];")
stats_mock=stats_mock.replace("static int frame_recheck(U o,const U*g,D n,D a,D b,D c,const U*e){(void)o;(void)g;(void)n;(void)a;(void)b;(void)c;(void)e;frame_checks++;return frame_match;}","")
stats_mock+=r'''
static int validate_sid_anchors(void){return anchor_ok;}
static D oldkeys[4096],oldvals[4096],oldn,oldserial,bp_serial,reject_count;
static U oldobj,oldtotal,bp_owner;
static int have,auto_mode=1,analytics_layout_mode,analytics_layout_done,analytics_confirmations,analytics_retry,analytics_misses;
static unsigned opaque_done,opaque_confirm,opaque_retry,table_mode=1;
static void*layout_profile=(void*)1;
static void bp_reset(U o,D serial){bp_owner=o;bp_serial=serial;}
static void analytics_layout_probe(U o,D serial){(void)o;(void)serial;}
static void table_select(U o,D serial){(void)o;(void)serial;table_mode=1;}
static void table_reset(void){table_mode=0;}
'''
stats_code=stats_mock+section("static const D weights[]=","static int sid(")+"\n"+"\n".join([
    line("static int eq("),line("static int prefix("),line("static int suffix("),line("static D mutant_reward("),
    '#include "named_catalog.inc"',line("static D npc_reward("),'#include "xp_gate.inc"',
    line("static int frame_recheck("),progression,line("static void stats(")])
stats_main=r'''
static void sample(void){fixture();stats(bound,boundserial);}
static void recover(void){for(int i=0;i<4;i++)sample();}
static void verify_delta(const char *id,U before,U delta){sample();check(id,!hold&&lastxp==before+delta&&emitted==lastxp,"actual raw statistics delta and committed export match fixed oracle");}
int main(void){
 assert(adapter_claim(TEST_EDITION));
 values[1]=2;values[10]=2;values[8]=1;values[9]=1;values[12]=1;values[11]=2;values[3]=5000;
 for(int i=0;i<3;i++)sample();
 check("STATS-01",!xp_have&&pending_count==3,"three complete real sparse-map frames cannot commit");
 sample();check("STATS-02",xp_have&&!hold&&lastxp==615&&lastframe[2]==229&&emitted==615,"actual full raw analytics path equals fixed oracle");
 check("STATS-03",strstr(temp_text,TEST_EDITION==1?"edition=ASI\r\n":"edition=UE4SS\r\n")!=0,"same actual state writer identifies selected adapter");
 const unsigned delta_id[]={10,8,9,12,11,3};
 const unsigned delta_step[]={1,1,1,1,1,2500};
 const unsigned delta_expected[]={4,6,6,6,3,1};
 const char *names[]={"STATS-HEAD","STATS-STEALTH","STATS-KNIFE","STATS-REPAIR","STATS-GRENADE","STATS-COUPONS"};
 for(int i=0;i<6;i++){U before=lastxp;values[delta_id[i]]+=delta_step[i];verify_delta(names[i],before,delta_expected[i]);}
 U before=lastxp;mutants++;values[1]++;verify_delta("STATS-MUTANT",before,3);
 before=lastxp;npcs++;values[1]++;verify_delta("STATS-NPC",before,8);
 before=lastxp;artifact_count++;verify_delta("STATS-ARTIFACT",before,60);
 before=lastxp;anomaly_count++;verify_delta("STATS-ANOMALY",before,8);
 before=lastxp;blueprint_count++;verify_delta("STATS-BLUEPRINT",before,40);
 const unsigned ext_expected[]={100,40,2,20,40,80};
 const char *ext_ids[]={"STATS-MAIN","STATS-SIDE","STATS-HOURS","STATS-LOCATION","STATS-HUB","STATS-REGION"};
 for(int i=0;i<6;i++){before=lastxp;external[i]++;verify_delta(ext_ids[i],before,ext_expected[i]);}
 before=lastxp;rates[30]+=5;settings_generation++;
 verify_delta("STATS-MCM",before,artifact_count*5);
 before=lastxp;rates[39]=25;deaths=2;settings_generation++;
 recover();check("STATS-DEATH",!hold&&lastxp==before-50&&emitted==lastxp,"changed penalty rebases after stable observations");
 const char *bad_ids[]={"STATS-DUP-SID","STATS-SPECIES","STATS-GENERAL","STATS-NEGATIVE","STATS-TOTAL","STATS-DUP-ARTIFACT","STATS-UNKNOWN-SID","STATS-TORN-FRAME"};
 before=lastxp;
 for(int f=1;f<=8;f++){
  fault=f;if(f==8)artifact_count++;
  sample();check(bad_ids[f-1],hold&&lastxp==before&&exported==1,"invalid or changed source does not overwrite committed XP");
  fault=0;if(f==8)artifact_count--;
  recover();check("STATS-RECOVER",!hold&&lastxp==before&&emitted==before,"same valid raw frame restores previous committed XP");
 }
 return 0;
}
'''
for edition,name in ((1,"stats-asi"),(2,"stats-ue4ss")):
    run(name,stats_code+"\n#define TEST_EDITION "+str(edition)+"\n"+stats_main)

# T03: true empty raw kill map, not a progression-only zero counter.
# Use a fresh process for both adapter identities. Only the game-memory
# fixture changes; production snapmap/stats/recheck/progression/export run.
zero_stats_code=stats_code.replace(
    "map_init(3,2);",
    "map_init(3,(mutants!=0)+(npcs!=0));",1).replace(
    "row(3,0,103,mutants);row(3,1,999,npcs);",
    "if(mutants)row(3,0,103,mutants);if(npcs)row(3,mutants?1:0,999,npcs);",1)
assert zero_stats_code!=stats_code and "map_init(3,(mutants!=0)+(npcs!=0));" in zero_stats_code
zero_stats_main=r'''
static void sample(void){fixture();stats(bound,boundserial);}
int main(void){
 assert(adapter_claim(TEST_EDITION));
 mutants=npcs=artifact_count=anomaly_count=blueprint_count=0;
 memset(values,0,sizeof(values));memset(external,0,sizeof(external));
 for(int i=0;i<3;i++)sample();
 check("COLD-RAW-PENDING",!xp_have&&pending_count==3&&!export_ready,"empty kill map requires four actual samples");
 sample();
 check("COLD-RAW-ZERO",xp_have&&!hold&&!lastxp&&!lastkills&&export_ready==1&&emitted==0,"valid empty map commits zero XP, not indefinite pending");
 const unsigned steps[]={1,2,6,10};
 const char*ids[]={"COLD-RAW-K1","COLD-RAW-K2","COLD-RAW-K6","COLD-RAW-K10"};
 for(int i=0;i<4;i++){
  mutants=values[1]=steps[i];sample();
  check(ids[i],!hold&&lastkills==steps[i]&&lastxp==3*steps[i]&&emitted==lastxp,"actual first kill deltas from fresh zero campaign");
 }
 mutants=values[1]=0;
 for(int i=0;i<5;i++)sample();
 check("COLD-RAW-TRANSIENT",hold&&lastxp==30&&lastkills==10&&exported==1&&!pending_count,"empty same-context world cannot overwrite accumulated XP");
 mutants=values[1]=10;
 for(int i=0;i<4;i++)sample();
 check("COLD-RAW-RECOVERY",!hold&&lastxp==30&&lastkills==10&&emitted==30,"four consistent restored raw samples recover old XP");
 mutants=values[1]=0;new_context=1;
 for(int i=0;i<3;i++)sample();
 check("COLD-RAW-NEW-PENDING",hold&&lastxp==30&&pending_count==3,"new context needs four samples, not instant reset");
 sample();
 check("COLD-RAW-NEW-ZERO",!hold&&!lastxp&&!lastkills&&emitted==0,"confirmed new context permits zero; context authority itself is mocked");
 return 0;
}
'''
for edition,name in ((1,"cold-raw-asi"),(2,"cold-raw-ue4ss")):
    run(name,zero_stats_code+"\n#define TEST_EDITION "+str(edition)+"\n"+zero_stats_main)


# ESR-002/011: use the actual table-selection functions in the existing raw
# statistics fixture. Model the historical symptom (two coherent pairs)
# without copying a user's memory dump, log or actual runtime addresses.
# The historical probe is from release 2.6, not a reconstruction.
layout_mock=stats_mock
def layout_replace(a,b):
    global layout_mock
    if layout_mock.count(a)!=1:
        raise RuntimeError("layout replay fixture anchor: "+a)
    layout_mock=layout_mock.replace(a,b)
layout_replace("static struct {D weight,species,general,kills,artifacts,anomalies,blueprints;} table_live={0x100,0x180,0x200,0x280,0x300,0x380,0x400};",
               '#include "table_activation.h"\n#include "partial_layout_policy.h"\nstatic ESRTableLayout table_live;')
layout_replace("static void*layout_profile=(void*)1;",
               "static void*layout_profile=(void*)1;static int layout_known_mode(void){return layout_profile!=0;}")
layout_replace("headers[7][80],rows[7][4096]","headers[9][80],rows[9][4096]")
layout_replace("static const D offsets[]={0x100,0x180,0x200,0x280,0x300,0x380,0x400};",
               "static const D offsets[]={0x280,0x190,0x2f0,0x340,0x4e0,0x588,0x5d8,0x648,0x698};")
layout_replace("static const D strides[]={16,12,16,16,12,12,12};","static const D strides[]={16,12,16,16,12,12,12,16,16};")
layout_replace("static int rd(U address,void*out,U n){\n for(unsigned m=0;m<7;m++){",
               "static unsigned layout_reads;\nstatic int rd(U address,void*out,U n){\n layout_reads++;for(unsigned m=0;m<9;m++){")
layout_replace(" if(fault==1)row(0,1,100,10);",
               " map_init(7,14);for(D i=0;i<14;i++)row(7,i,i,i==1?51:0);\n map_init(8,2);row(8,0,103,50);row(8,1,999,1);\n if(fault==1)row(0,1,100,10);")
layout_replace('static int sid(U base,D id,char*s){(void)base;if(id==999){strcpy(s,"Uncatalogued_Test_NPC");return 1;}return 0;}',
               'static int sid(U base,D id,char*s){(void)base;if(id>=100&&id<118){strcpy(s,"Fixture_Mutant");return 1;}if(id==999){strcpy(s,"Uncatalogued_Test_NPC");return 1;}return 0;}')
layout_replace("static U GetTickCount64(void){return 1;}","static U layout_clock=1;static U GetTickCount64(void){return layout_clock;}")
layout_replace('static void str(const char*s){(void)s;if(logf!=(H)1)log_isolation=1;}',
               r'''static unsigned ambiguous,pinned;
static void str(const char*s){if(!strcmp(s,"ANALYTICS_LAYOUT_AMBIGUOUS\r\n"))ambiguous++;if(!strcmp(s,"ANALYTICS_KNOWN_REFERENCE_PINNED\r\n"))pinned++;if(logf!=(H)1)log_isolation=1;}''')
layout_replace("static void metric(const char*s,U x){(void)s;(void)x;}",
               'static U last_pairs;static void metric(const char*s,U x){if(!strcmp(s,"ANALYTICS_KILL_PAIR_COUNT="))last_pairs=x;}')
layout_replace("static int have,auto_mode=1,analytics_layout_mode,analytics_layout_done,analytics_confirmations,analytics_retry,analytics_misses;",
               "static int have,auto_mode=1;")
layout_replace("static void analytics_layout_probe(U o,D serial){(void)o;(void)serial;}\nstatic void table_select(U o,D serial){(void)o;(void)serial;table_mode=1;}\nstatic void table_reset(void){table_mode=0;}",
               r'''
#include "analytics_layout_policy.h"
#include "analytics_probe_schedule.h"
static U opaque_owner,table_owner;
static D opaque_serial,table_serial,opaque_pending_a,opaque_pending_b,bp_live=0x5d8,bp_catalog;
static int bp_active;
static int sid_anchors(D a,D b,D c){return a==103&&b==104&&c==107;}
static void hex(U x){(void)x;}
'''+line("static void table_reset(")+section("static U analytics_layout_obj;","static void analytics_layout_probe("))
layout_main=r'''
static void sample_layout(void){fixture();stats(bound,boundserial);layout_clock+=30001;}
int main(void){
 assert(adapter_claim(1));
 mutants=35;npcs=1;values[1]=36;values[10]=2;values[8]=1;values[9]=1;values[12]=1;values[11]=2;values[3]=5000;
 fixture();layout_reads=0;analytics_layout_probe(bound,boundserial);unsigned first_reads=layout_reads;
#ifdef OLD_LAYOUT
 check("LAYOUT-REFERENCE-AMBIGUOUS",ambiguous==1&&last_pairs==2&&first_reads>0&&analytics_layout_mode==2&&!analytics_layout_done,
       "actual historical probe scans and reports ambiguity before using known reference");
#else
 check("LAYOUT-REFERENCE-AMBIGUOUS",!ambiguous&&pinned==1&&!first_reads&&analytics_layout_mode==2&&analytics_layout_done,
       "actual current known reference needs no candidate scan, refuses relocation by equal totals");
#endif
 for(int i=0;i<4;i++)sample_layout();
 check("LAYOUT-REFERENCE-COMMIT",!hold&&xp_have&&lastxp==717&&emitted==717&&lastkills==36&&table_mode==2,
       "actual raw statistics commit the reference pair, not the unrelated 51-kill fixture");
 mutants++;values[1]++;sample_layout();
 check("LAYOUT-REFERENCE-DELTA",!hold&&lastxp==720&&emitted==720&&lastkills==37,
       "reference kills advance XP despite a second valid historical pair");
 fault=5;sample_layout();
 check("LAYOUT-REFERENCE-INVALID",hold&&lastxp==720&&exported==1,
       "mismatched reference counters hold XP instead of substituting an unrelated pair");
 fault=0;for(int i=0;i<4;i++)sample_layout();
 check("LAYOUT-REFERENCE-RECOVERY",!hold&&lastxp==720&&emitted==720&&table_mode==2,
       "restored reference pair resumes correct XP without losing the previous total");
 return 0;
}
'''
for label,probe,flag in (
    ("2.6",(root/"quality/fixtures/analytics_probe_2.6.inc").read_text(),"#define OLD_LAYOUT 1\n"),
    ("2.6.1",line("static void analytics_layout_probe("),""),
):
    run("layout-reference-"+label,layout_mock+"\n"+probe+"\n"+line("static void table_select(")+
        stats_code[len(stats_mock):]+"\n"+flag+layout_main)




# Cross-component host replay: actual MCM report, actual raw analytics
# progression/state publication, and actual UI snapshot/update functions.
# Unreal setter, reflected MCM scan (covered separately), and game-memory
# discovery remain synthetic boundaries.
ui_src=(src/"ui.inc").read_text()
mcm_src=(src/"mcm.inc").read_text()
def ui_slice(a,b):
    return ui_src[ui_src.index(a):ui_src.index(b,ui_src.index(a))]
def source_line(src_text,anchor):
    rows=[l for l in src_text.splitlines() if l.startswith(anchor)]
    if len(rows)!=1: raise RuntimeError(anchor)
    return rows[0]
integration=stats_code.replace(
    'static const W dummy[]={0};static struct {const char*code;const W*tier[8];} locales[2]={{"en",{dummy,dummy,dummy,dummy,dummy,dummy,dummy,dummy}},{"ru",{dummy,dummy,dummy,dummy,dummy,dummy,dummy,dummy}}};',
    'static const W dummy[]={65,0};static struct {const char*code;const W*tier[8];const W*rank,*xp;} locales[2]={{"en",{dummy,dummy,dummy,dummy,dummy,dummy,dummy,dummy},dummy,dummy},{"ru",{dummy,dummy,dummy,dummy,dummy,dummy,dummy,dummy},dummy,dummy}};')
integration=integration.replace('static U GetTickCount64(void){return 1;}','static U fixture_clock=1;static U GetTickCount64(void){return fixture_clock;}')
if 'static U fixture_clock=1;' not in integration: raise RuntimeError('pipeline fixture clock anchor')
integration+=r'''
static Binding mcm_manager={1},utext[4]={{1},{2},{3},{4}};
static int mcm_job,mcm_result;
static D mcm_candidate_values[47],sync_cooldown;
static D ui_job_thresholds[8],ui_job_generation,ui_locale_index,ui_locale_generation,ui_lasttier,ui_lastgen,ui_lastlang;
static U ui_lastxp,ui_jobxp;
static int ui_job_ready,ui_last_ready=-1;
static W text[4][64];
static int ui_set(int index,U o,const W*s){(void)o;unsigned i=0;while(s[i]&&i<63){text[index][i]=s[i];i++;}text[index][i]=0;return 1;}
static int eqascii(const W*s,const char*t){while(*s&&*t)if(*s++!=(unsigned char)*t++)return 0;return !*s&&!*t;}
'''
integration+="\n"+line("static void settings_status_publish(")+"\n"+source_line(mcm_src,"static void mcm_report(")+"\n"
integration+='#include "ui_policy.h"\n'+source_line(ui_src,"static int ui_data_ready(")+"\n"+ui_slice("static void ui_capture_job_data(","static int ui_bound(")+source_line(ui_src,"static void ui_num(")+"\n"+ui_slice("static int ui_update(","/* Walk the native WidgetTree")
integration_main=r'''
static void sample(void){fixture();stats(bound,boundserial);}
static void recover(void){for(int i=0;i<4;i++)sample();}
static void show(void){ui_capture_job_data();assert(ui_update(ui_jobxp,0));}
static void setting(unsigned index,D value){
 memcpy(mcm_candidate_values,rates,sizeof(rates));mcm_candidate_values[index]=value;mcm_job=mcm_result=1;mcm_report();
}
int main(void){
 assert(adapter_claim(TEST_EDITION));
 values[1]=2;values[10]=2;values[8]=1;values[9]=1;values[12]=1;values[11]=2;values[3]=5000;
 show();check("PIPE-01",!ui_last_ready&&text[3][0]==0x2014,"same PDA card starts pending before XP commit");
 recover();show();check("PIPE-02",ui_last_ready&&lastxp==615&&eqascii(text[3],"615 / 2000"),"actual analytics commit refreshes existing text bindings");
 check("PIPE-MCM-01",settings_status.source==SETTINGS_DEFAULTS_UNVERIFIED&&!settings_rank_sync_ready(&settings_status,fixture_clock)&&ui_last_ready&&eqascii(text[3],"615 / 2000"),"before first MCM read actual UI update renders confirmed default XP");
 setting(30,70);show();check("PIPE-03",settings_generation==1&&committed_generation==0&&!ui_last_ready&&text[3][0]==0x2014,"new MCM generation blocks old confirmed display until recalculation");
 sample();show();check("PIPE-04",committed_generation==1&&ui_lastgen==1&&lastxp==635&&eqascii(text[3],"635 / 2000"),"actual MCM rate applies to cumulative analytics without double counting");
 setting(40,600);show();check("PIPE-05",!ui_last_ready&&lastxp==635,"threshold-only change also invalidates old display generation");
 sample();show();check("PIPE-06",ui_last_ready&&ui_lasttier==2&&lastxp==635&&eqascii(text[3],"635 / 3000"),"new rank threshold updates PDA at constant XP");
 values[3]+=2500;sample();show();check("PIPE-07",lastxp==636&&eqascii(text[3],"636 / 3000"),"coupon update on same open card");
 blueprint_count++;sample();show();check("PIPE-08",lastxp==676&&eqascii(text[3],"676 / 3000"),"blueprint update on same open card");
 fault=6;sample();show();check("PIPE-09",hold&&lastxp==676&&!ui_last_ready&&text[3][0]==0x2014,"invalid source hides stale XP, not card");
 fault=0;recover();show();check("PIPE-10",!hold&&lastxp==676&&ui_last_ready&&eqascii(text[3],"676 / 3000"),"restored source refreshes same bindings");
 setting(39,25);deaths=2;sample();show();check("PIPE-11",hold&&!ui_last_ready&&lastxp==676,"penalty decrease requires stable rebase");
 for(int i=0;i<3;i++)sample();show();check("PIPE-12",!hold&&lastxp==626&&eqascii(text[3],"626 / 3000"),"confirmed death penalty reflected on existing card");
 blueprint_count--;sample();show();check("PIPE-13",hold&&!ui_last_ready&&lastxp==626,"rollback cannot flash unconfirmed XP");
 for(int i=0;i<3;i++)sample();show();check("PIPE-14",!hold&&lastxp==586&&ui_lasttier==1&&eqascii(text[3],"586 / 600"),"confirmed rollback updates XP and tier without new widget");
 /* A09 regression: actual UI rendering rather than data readiness alone.
    No game calls: only the existing synthetic text setter and statistics. */
 D prior_generation=settings_generation;
 settings_status_publish(0);show();
 check("PIPE-MCM-02",settings_status.source==SETTINGS_LAST_VERIFIED&&!settings_rank_sync_ready(&settings_status,fixture_clock)&&ui_last_ready&&lastxp==586&&eqascii(text[3],"586 / 600"),"lost MCM retains confirmed XP and custom threshold on the same display");
 values[3]+=2500;sample();show();
 check("PIPE-MCM-03",lastxp==587&&ui_last_ready&&eqascii(text[3],"587 / 600")&&settings_generation==prior_generation,"ordinary XP and display continue during MCM unavailability");
 setting(30,rates[30]);show();
 check("PIPE-MCM-04",settings_rank_sync_ready(&settings_status,fixture_clock)&&settings_generation==prior_generation&&committed_generation==prior_generation&&ui_last_ready&&eqascii(text[3],"587 / 600"),"unchanged settings verification restores eligibility without resetting XP or generation");
 fixture_clock=12001;assert(settings_expire(&settings_status,fixture_clock));artifact_count++;sample();show();
 check("PIPE-MCM-05",settings_status.source==SETTINGS_LAST_VERIFIED&&!settings_rank_sync_ready(&settings_status,fixture_clock)&&lastxp==657&&ui_lasttier==2&&eqascii(text[3],"657 / 3000"),"expired verification retains custom reward and displayed tier progression");
 fixture_clock++;setting(30,80);show();
 check("PIPE-MCM-06",settings_rank_sync_ready(&settings_status,fixture_clock)&&settings_generation==prior_generation+1&&committed_generation==prior_generation&&!ui_last_ready&&text[3][0]==0x2014,"late changed settings preserve pending-display generation rule");
 sample();show();
 check("PIPE-MCM-07",lastxp==687&&committed_generation==prior_generation+1&&ui_last_ready&&eqascii(text[3],"687 / 3000"),"reverified changed reward recalculates and repaints without resetting the display");

 /* T06: verify presentation at each rank boundary in both directions.
    Inject only committed XP and the approved/default or custom thresholds
    into the existing text-model fixture; this is not gameplay sampling. */
 static const D standard[8]={0,2000,3000,5000,8000,12000,17000,24000};
 static const D custom[8]={0,600,3000,5000,8000,12000,17000,24000};
 for(unsigned mode=0;mode<2;mode++){
  const D*expected=mode?custom:standard;
  memcpy(thresholds,expected,sizeof(standard));
  settings_generation++;committed_generation=settings_generation;
  for(unsigned direction=0;direction<2;direction++){
   for(unsigned step=0;step<7;step++){
    unsigned boundary=direction?7-step:step+1;
    char id[64],want[64];
    int ok=1;
    for(unsigned pos=0;pos<3;pos++){
     int delta=direction?1-(int)pos:(int)pos-1;
     U xp=(U)((long long)expected[boundary]+delta);
     unsigned tier=boundary+(delta>=0);
     lastxp=xp;show();
     if(tier==8)snprintf(want,sizeof(want),"%llu / MAX",(unsigned long long)xp);
     else snprintf(want,sizeof(want),"%llu / %u",(unsigned long long)xp,expected[tier]);
     ok=ok&&ui_last_ready&&ui_lasttier==tier&&eqascii(text[3],want)&&rank_for_xp(xp)==(tier-1)/2;
    }
    snprintf(id,sizeof(id),"PIPE-TIER-%u-%u-%u",mode,direction,boundary);
    check(id,ok,"actual XP display and rank mapping before/at/after threshold, upward or downward");
   }
  }
 }
 lastxp=0;show();
 check("PIPE-TIER-ZERO",ui_last_ready&&ui_lasttier==1&&eqascii(text[3],"0 / 600")&&rank_for_xp(0)==0,"confirmed zero is a value, not pending");
 lastxp=UINT64_MAX;show();
 check("PIPE-TIER-MAX",ui_last_ready&&ui_lasttier==8&&eqascii(text[3],"18446744073709551615 / MAX")&&rank_for_xp(lastxp)==3,"maximum numeric formatting in isolated UI fixture, not a live game XP claim");

 check("PIPE-15",utext[0].obj==1&&utext[1].obj==2&&utext[2].obj==3&&utext[3].obj==4,"text identities preserved throughout model boundary");
 return 0;
}
'''
for edition,name in ((1,"pipeline-asi"),(2,"pipeline-ue4ss")):
    run(name,integration+"\n#define TEST_EDITION "+str(edition)+"\n"+integration_main)


# T08 localization: actual labels and rank titles, actual text update and
# committed XP snapshot, synthetic text setter only. On this Linux host,
# use C11 UTF-16 literals for the Windows UTF-16 source strings. The locale
# table itself remains protected by the existing historical source hash.
locale_source=(src/"locale_table.inc").read_text().replace('L"', 'u"')
locale_fixture=r'''
static int eq(const char*a,const char*b){return !strcmp(a,b);}
static int prefix(const char*a,const char*b){return !strncmp(a,b,strlen(b));}
'''+locale_source+r'''
#include "ui_policy.h"
typedef struct {U obj;} Binding;
static Binding utext[4]={{1},{2},{3},{4}};
static D thresholds[8]={0,2000,3000,5000,8000,12000,17000,24000};
static D settings_generation,committed_generation,ui_job_thresholds[8];
static D ui_job_generation,ui_locale_index,ui_locale_generation,ui_lasttier,ui_lastgen,ui_lastlang;
static U ui_lastxp,ui_jobxp,lastxp;
static int xp_have=1,hold,ui_job_ready,ui_last_ready=-1;
static unsigned sets[4];
static W text[4][64];
static int valid_binding(Binding b){return b.obj!=0;}
static void str(const char*s){(void)s;}
static void metric(const char*s,U x){(void)s;(void)x;}
static U GetTickCount64(void){return 1;}
static int ui_set(int i,U obj,const W*s){
 assert(i>=0&&i<4&&obj==utext[i].obj);
 unsigned j=0;while(s[j]){assert(j<63);text[i][j]=s[j];j++;}text[i][j]=0;sets[i]++;return 1;
}
static int eqw(const W*a,const W*b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static int eqascii(const W*a,const char*b){while(*a&&*b){if(*a++!=(unsigned char)*b++)return 0;}return !*a&&!*b;}
static int pending_text(const W*a){return a[0]==0x2014&&!a[1];}
'''+source_line(ui_src,"static int ui_data_ready(")+"\n"+ui_slice("static void ui_capture_job_data(","static int ui_bound(")+source_line(ui_src,"static void ui_num(")+"\n"+ui_slice("static int ui_update(","/* Walk the native WidgetTree")+r'''
static void show_locale(void){ui_capture_job_data();assert(ui_update(ui_jobxp,0));}
int main(void){
 assert(sizeof(locales)/sizeof(*locales)==18);
 for(unsigned l=0;l<18;l++){
  unsigned before[4],after[4];char id[64],want[64];int ok=1;
  /* Switch at constant committed XP, including from a different language. */
  lastxp=0;show_locale();memcpy(before,sets,sizeof(sets));
  ui_locale_index=l;ui_locale_generation++;ui_publish_locale();show_locale();
  ok=ok&&locale_index==l&&locale_generation==ui_locale_generation;
  ok=ok&&sets[0]==before[0]+1&&sets[1]==before[1]+1&&sets[2]==before[2]+1&&sets[3]==before[3];
  for(unsigned t=1;t<=8;t++){
   lastxp=thresholds[t-1];show_locale();
   if(t==8)snprintf(want,sizeof(want),"%llu / MAX",(unsigned long long)lastxp);
   else snprintf(want,sizeof(want),"%llu / %u",(unsigned long long)lastxp,thresholds[t]);
   ok=ok&&ui_last_ready&&ui_lasttier==t&&eqw(text[0],locales[l].rank)&&eqw(text[1],locales[l].tier[t-1])&&eqw(text[2],locales[l].xp)&&eqascii(text[3],want);
   memcpy(after,sets,sizeof(sets));show_locale();ok=ok&&!memcmp(after,sets,sizeof(sets));
  }
  hold=1;show_locale();
  ok=ok&&!ui_last_ready&&pending_text(text[1])&&pending_text(text[3])&&eqw(text[0],locales[l].rank)&&eqw(text[2],locales[l].xp);
  hold=0;show_locale();
  ok=ok&&ui_last_ready&&ui_lasttier==8&&eqw(text[1],locales[l].tier[7])&&eqascii(text[3],"24000 / MAX");
  snprintf(id,sizeof(id),"PDA-LOCALE-%02u",l);
  check(id,ok,"exact localized labels and all eight titles, constant-XP language switch, pending/recovery, unchanged repaint suppression");
 }
 return 0;
}
'''
run("pda-locale-presentation",locale_fixture)


# Production species/weight validation against archived live map.
ref=json.loads((root/"quality/fixtures/mutant_sid_weights.json").read_text())["rows"]
species_line=next(line for line in p.splitlines() if line.startswith("static const char* species[]="))
weights_line=next(line for line in p.splitlines() if line.startswith("static const D weights[]="))
ref_ids=",".join(str(x["id"]) for x in ref)
ref_names=",".join(json.dumps(x["name"]) for x in ref)
ref_weights=",".join(str(x["weight"]) for x in ref)
run("sid-anchors",r'''
static D ids[18];static U image=1;
static int game_profiles[2];static const int*layout_profile=&game_profiles[1];
static int missing=-1;static D relocation;
'''+species_line+"\n"+weights_line+"\n"+f"static const D ref_ids[]={{ {ref_ids} }},ref_weights[]={{ {ref_weights} }};\nstatic const char* ref_names[]={{ {ref_names} }};\n"+r'''
static int sid(U base,D id,char*out){
 (void)base;for(int i=0;i<18;i++)if(id==ref_ids[i]+relocation&&i!=missing){strcpy(out,ref_names[i]);return 1;}return 0;
}
static void str(const char*s){(void)s;}static void metric(const char*s,U x){(void)s;(void)x;}
'''+line("static int eq(")+ "\n"+section("static int sid_anchors(","#include \"blueprint_policy.h\"")+r'''
int main(void){
 int fixture_ok=1;
 for(D i=0;i<18;i++){ids[i]=ref_ids[i];if(strcmp(species[i],ref_names[i])||weights[i]!=ref_weights[i])fixture_ok=0;}
 check("SID-00",fixture_ok,"all 18 species/weight pairs match archived live fixture");
 check("SID-01",validate_sid_anchors(),"reference SID map accepted");
 ids[3]=ids[0];check("SID-02",!validate_sid_anchors(),"wrong Flesh anchor rejected");ids[3]=ref_ids[3];
 ids[1]=ref_ids[16];ids[16]=ref_ids[1];check("ESR-025",!validate_sid_anchors(),"Rat/Chimera exchanged, all three current anchors still correct");
 layout_profile=&game_profiles[0];
 check("SID-03",!validate_sid_anchors(),"GOG legacy anchor triple cannot bypass a wrong map");
 ids[1]=ref_ids[1];ids[16]=ref_ids[16];
 int all_rejected=1;
 for(int i=0;i<18;i++)for(int j=i+1;j<18;j++){D a=ids[i],b=ids[j];ids[i]=b;ids[j]=a;if(validate_sid_anchors())all_rejected=0;ids[i]=a;ids[j]=b;}
 check("SID-04",all_rejected,"all 153 pairwise species swaps rejected");
 for(int i=0;i<18;i++){missing=i;if(validate_sid_anchors())all_rejected=0;}missing=-1;
 check("SID-05",all_rejected,"every unreadable species SID rejected");
 relocation=5000;for(int i=0;i<18;i++)ids[i]=ref_ids[i]+relocation;
 check("SID-06",validate_sid_anchors(),"same semantic table with relocated numeric SIDs accepted");
 ids[17]=ref_ids[17];check("SID-07",!validate_sid_anchors(),"stale numeric SID from previous mapping rejected");
 return 0;
}
''')

run("scheduling",r'''
#include "load_schedule.h"
#include "recovery_schedule.h"
#include "dispatch_recovery.h"
int main(void){
 LoadSchedule l={0};check("SCHED-01",load_interval(&l,1000,1,1,0,20)==500,"startup fast sampling");
 check("SCHED-02",load_interval(&l,13001,1,1,0,20)==2000,"ordinary idle pending exits fast mode");
 check("ESR-026",load_interval(&l,3601000,1,1,1,20)==2000,"continuously changing pending candidate must have hard fast-mode ceiling");
 LoadSchedule g={0};load_interval(&g,1000,1,1,0,20);
 check("SCHED-03",load_interval(&g,15999,1,1,1,20)==500&&load_interval(&g,16000,1,1,1,20)==2000,"late candidate gets bounded confirmation grace");
 check("DISP-01",dispatch_worker_idle(DISPATCH_QUARANTINED)&&!dispatch_can_install(DISPATCH_QUARANTINED),"quarantined dispatch cannot freeze worker or reinstall");
 check("DISP-02",dispatch_poll_action(1,3000,3000)==JOB_CANCEL,"queued job cancels at deadline");
 check("DISP-03",dispatch_poll_action(2,99999,3000)==JOB_RUNNING,"already-running game-thread call not forcibly cancelled");
 return 0;
}
''')

# Actual UI set function and slot allocator, with fake engine ownership.
# The static ABI guard is tested separately; mock callbacks cannot establish
# the real engine's ownership or Windows SEH behavior.
ui=(src/"ui.inc").read_text()
ui_set=ui[ui.index("static int ui_set(int index,"):ui.index("static int ui_bind_texts(")]
run("text-storage",r'''
#include <setjmp.h>
typedef struct {W* data;int num,cap;} FString;
#include "text_storage.inc"
typedef struct {U process;} MockProfile;
static MockProfile game;static MockProfile*profile=&game;static U image;
typedef struct {const void*abi;U prop,init,destroy,setter,cdo;} TextLifecycle;
enum {UF_TEXT=1};
static jmp_buf exception_frame;
#define __try if(setjmp(exception_frame)==0)
#define __except(x) else
static int mode,guard=1,release_ok=1;
static unsigned init_count,destroy_count,convert_count,set_count,refs,widget_refs;
static U next_ref=100,widget;
static void str(const char*s){(void)s;}
static void metric(const char*s,U v){(void)s;(void)v;}
static U q(U a){return a;}
static U ui_find_method(U cls,const char*s){(void)cls;(void)s;return 5;}
static void init(U prop,U dst){(void)prop;U*p=(U*)dst;init_count++;p[0]=++next_ref;p[1]=0;refs++;if(mode==1)longjmp(exception_frame,1);}
static void destroy(U prop,U dst){(void)prop;U*p=(U*)dst;destroy_count++;assert(p[0]);assert(refs);if(mode==4)longjmp(exception_frame,1);refs--;p[0]=0;}
static int text_lifecycle_prepare(U o,U f,TextLifecycle*l){(void)o;if(!guard)return 0;*l=(TextLifecycle){0,1,(U)&init,(U)&destroy,f,2};return 1;}
static int text_lifecycle_setter_ready(TextLifecycle*l){(void)l;return 1;}
static int text_lifecycle_release_ok(TextLifecycle*l,UIText*p){(void)l;(void)p;return release_ok;}
static int ui_call(int i,U o,UIText*p){(void)i;(void)o;if(mode==5)return 0;convert_count++;assert(p->s.data&&p->s.num==2);assert(p->text[0]);p->text[0]=++next_ref;if(mode==2)longjmp(exception_frame,1);return 1;}
static void setter(U o,U f,void*arg){(void)o;(void)f;U*p=arg;assert(p[0]);set_count++;if(mode==3)longjmp(exception_frame,1);if(mode==6){p[0]=++next_ref;return;}if(widget){assert(widget_refs==1);widget_refs--;}widget=p[0];widget_refs++;}
static int native_process_call(U o,U f,void *arg){if(mode==7)return 0;setter(o,f,arg);return 1;}
static unsigned occupied(void){unsigned n=0;for(unsigned i=0;i<UI_TEXT_SLOTS;i++)n+=ui_text_slots[i].occupied!=0;return n;}
'''+ui_set+r'''
int main(void){
 game.process=(U)&setter;W txt[]={65,0};int all_ok=1;unsigned half=0;
 for(unsigned i=0;i<8192;i++){if(!ui_set(3,10,txt))all_ok=0;if(i==4095)half=occupied();}
 check("ESR-027",all_ok&&occupied()<=half&&occupied()==0&&refs==0&&widget_refs==1&&init_count==8192&&destroy_count==8192&&set_count==8192,"8192 successful UI sets, no growing host slots or mock temporary refs, widget retains own ref");
 guard=0;unsigned before=init_count;
 check("TEXT-01",!ui_set(3,10,txt)&&init_count==before&&!occupied(),"unverified ABI refuses before allocation");guard=1;
 mode=5;before=destroy_count;check("TEXT-02",!ui_set(3,10,txt)&&destroy_count==before+1&&!occupied()&&!refs,"conversion refused before invocation: initialized value destroyed");
 mode=7;before=destroy_count;check("TEXT-ABI-REFUSE",!ui_set(3,10,txt)&&destroy_count==before+1&&!occupied(),"refused setter invocation releases initialized temporary without claiming success");
 mode=0;release_ok=0;before=destroy_count;check("TEXT-03",!ui_set(3,10,txt)&&destroy_count==before&&occupied()==1,"unverified release leaves slot quarantined");release_ok=1;
 mode=6;before=destroy_count;check("TEXT-04",!ui_set(3,10,txt)&&destroy_count==before&&occupied()==2,"modified input quarantined without destroying uncertain reference");
 int fault_ok=1;
 for(int m=1;m<=4;m++){mode=m;unsigned n=occupied();if(ui_set(3,10,txt)||occupied()!=n+1)fault_ok=0;}
 check("TEXT-05",fault_ok&&occupied()==6,"init/convert/set/destroy exceptions each quarantine exactly one slot (host longjmp model)");
 mode=0;U retained=ui_text_slots[0].value.text[0];
 check("TEXT-06",ui_set(3,10,txt)&&occupied()==6&&ui_text_slots[0].value.text[0]==retained,"normal updates after isolated faults preserve quarantined value");
 mode=2;ui_set(3,10,txt);ui_set(3,10,txt);before=init_count;mode=0;
 check("TEXT-07",occupied()==UI_TEXT_SLOTS&&!ui_set(3,10,txt)&&init_count==before,"fault capacity exhausted safely, no unbounded allocation or overwrite");
 return 0;
}
''')

# Exact property identity and full byte guard: no game calls.
run("text-abi",r'''
static U image=0x10000000;
#include "text_abi.h"
'''.replace('#include "text_abi.h"','')+r'''
static unsigned mutation;
static U q(U a);
static D d(U a);
static int rd(U a,void*out,U n);
static int code_page(U a){return a&&mutation!=5;}
#include "text_abi.h"
#include "test_known_text_profiles.h"
static const TextAbi*current;
static U prop=0x20000000;
static U q(U a){
 if(a==prop)return image+current->vt+(mutation==1);
 if(a==prop+8)return image+current->fieldclass+(mutation==2);
 if(a==image+current->vt+0x148)return image+current->destroy+(mutation==3);
 if(a==image+current->vt+0x160)return image+current->init;
 return 0;
}
static D d(U a){if(a==prop+0x30)return mutation==6?2:1;if(a==prop+0x34)return 16;if(a==prop+0x44)return 16;return 0;}
static int rd(U a,void*out,U n){
 if(n==8&&(a==prop||a==prop+8)){U value=q(a);memcpy(out,&value,8);return 1;}
 if(n==4&&(a==prop+0x30||a==prop+0x34||a==prop+0x44)){D value=d(a);memcpy(out,&value,4);return 1;}
 const unsigned char*data=0;
 if(a==image+current->init&&n==270)data=current->init_bytes;
 if(a==image+current->destroy&&n==67)data=current->destroy_bytes;
 if(a==image+current->convert&&n==192)data=current->convert_bytes;
 if(!data)return 0;memcpy(out,data,n);if(mutation==4)((unsigned char*)out)[n-1]^=1;return 1;
}
int main(void){
 int yes=1,no=1;
 for(int i=0;i<3;i++){
  current=&text_abis[i];mutation=0;
  if(!text_property_ok(current,prop,16)||!text_abi_ok(current))yes=0;
  for(unsigned m=1;m<=6;m++){mutation=m;if(text_property_ok(current,prop,16)&&text_abi_ok(current))no=0;}
 }
 check("TEXT-08",yes,"all archived exact FText ABI profiles accepted");
 check("TEXT-09",no,"wrong property type/vtable, slot, final body byte, non-code and array dimension rejected");
 return 0;
}
''')

# Reproduce the actual Alpha2 admission prefix and then execute the corrected
# production prefix. The old snapshot is retained in a fixture, not rewritten.
# Only the body after admission is replaced by a counter, no UE process calls.
dispatch=(src/"dispatch.inc").read_text()
prefix=dispatch[dispatch.index("static void rank_tick("):dispatch.index(" __atomic_add_fetch(&tick_calls")]
old=(root/"quality/fixtures/dispatch_alpha2_admission.c").read_text()
mock=r'''
#include "dispatch_ticket.h"
typedef struct {U obj;} Binding;
static Binding rank_engine={10};static U tick_original;
static volatile U request_ticket;static volatile int request_state;
static U dispatch_deadline __attribute__((unused))=3000,dispatch_queue_deadline __attribute__((unused))=3000,clock_ms=100;
static int admitted,mode,context=1,engine_ok=1;
static void str(const char*s){(void)s;}
static void game_log_end(void){}
static int valid_binding(Binding b){return b.obj&&engine_ok;}
static int dispatch_context_ready(void){return context;}
static U GetTickCount64(void){return clock_ms;}
static void original(U engine,float dt,unsigned char idle){
 (void)engine;(void)dt;(void)idle;
 if(mode==1){request_ticket=ticket_next(ticket_phase(request_ticket,TICKET_IDLE));request_state=1;}
 if(mode==2){clock_ms=4000;}
 if(mode==3){context=0;}
}
'''
run("dispatch-admission-old",mock+old+r'''
int main(void){
 tick_original=(U)&original;request_state=1;mode=1;
 rank_tick(10,0,0);
 check("DISP-04-BASELINE",admitted==1,"Alpha2 actual admission prefix wrongly claims successor after original Tick republished request; reproduced expected historical failure");
 return 0;
}
''')
run("dispatch-admission",mock+prefix+r'''
 admitted++;
 __atomic_store_n(&request_ticket,ticket_phase(observed,TICKET_DONE),__ATOMIC_RELEASE);
}
static void reset(int scenario){
 mode=scenario;admitted=0;context=engine_ok=1;clock_ms=100;dispatch_queue_deadline=3000;
 tick_original=(U)&original;request_ticket=ticket_next(ticket_phase(request_ticket,TICKET_IDLE));request_state=1;
}
int main(void){
 reset(0);rank_tick(10,0,0);check("DISP-04",admitted==1&&ticket_state(request_ticket)==TICKET_DONE,"ordinary current callback admitted once");
 reset(1);rank_tick(10,0,0);check("ESR-043",admitted==0&&ticket_state(request_ticket)==TICKET_QUEUED,"late original Tick cannot claim successor generation");
 reset(0);request_ticket=ticket_phase(request_ticket,TICKET_IDLE);mode=1;rank_tick(10,0,0);
 check("DISP-05",admitted==0&&ticket_state(request_ticket)==TICKET_QUEUED,"idle entry cannot claim task published during original call");
 reset(2);rank_tick(10,0,0);check("DISP-06",admitted==0&&ticket_state(request_ticket)==TICKET_ABORTED,"expired task aborted before any game mutation");
 reset(0);dispatch_queue_deadline=100;rank_tick(10,0,0);check("DISP-10",admitted==0&&ticket_state(request_ticket)==TICKET_ABORTED,"shortened queue lease rejects claim before execution deadline");
 reset(3);rank_tick(10,0,0);check("DISP-07",admitted==0&&ticket_state(request_ticket)==TICKET_ABORTED,"lost player context aborts claimed task");
 reset(0);engine_ok=0;rank_tick(10,0,0);check("DISP-08",admitted==0&&ticket_state(request_ticket)==TICKET_ABORTED,"invalid engine binding aborts task");
 reset(0);rank_tick(11,0,0);check("DISP-09",admitted==0&&ticket_state(request_ticket)==TICKET_QUEUED,"other engine instance cannot consume queued task");
 return 0;
}
''')

try:
    verify_coverage(results)
except (RuntimeError, ValueError, OSError) as exc:
    print("ERROR coverage-contract",str(exc),flush=True)
    results.append(dict(status="ERROR",id="coverage-contract",detail=str(exc),suite="coverage-contract"))
summary={s:sum(r["status"]==s for r in results) for s in ("PASS","FAIL","ERROR")}
report={"commit":os.environ.get("GITHUB_SHA","local"),"summary":summary,"results":results}
Path("quality/audit-result.json").write_text(json.dumps(report,indent=2)+"\n")
print("AUDIT SUMMARY",summary,flush=True)
sys.exit(1 if summary["FAIL"] or summary["ERROR"] else 0)
