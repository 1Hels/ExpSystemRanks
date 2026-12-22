#!/usr/bin/env python3
"""Replay real worker initialization before/after moving pending-state export.
File export and UE boundary are mocked here; real export failure tests remain
in quality/audit_runtime.py. No game executable is launched by this test.
"""
from pathlib import Path
import tempfile, subprocess
root=Path(__file__).parent
s=(root/"probe.c").read_text()
body=s[s.index("static void state_path_init(void){"):s.index("enum {CORE_COLD")]
mock=r'''
#include <assert.h>
#include <stdio.h>
typedef void* H; typedef unsigned long long U; typedef unsigned long D; typedef unsigned short W;
typedef struct {U fname,process;} GameProfile;
static GameProfile game_profiles[2],dynamic_profile;
static const GameProfile *layout_profile,*profile;
static H self,logf;
#ifndef BASELINE
static D worker_log_thread;
static D GetCurrentThreadId(void){return 123;}
#include "adapter_provenance.h"
static const char*adapter_name(void){return "unknown";}
#endif
static U image;
static W path[1024],statepath[1024],temppath[1024];
static unsigned scenario, exports, closes, resolves, array_calls, sleeps, seq, export_at, resolve_at;
static unsigned known_calls;
static int platform_set=-1;
static int weq(const W*a,const W*b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static H GetCurrentProcess(void){return (H)1;}
static H CreateFileW(const W*file,D a,D b,void*c,D d,D e,H f){
 assert(file==path&&a==0x40000000&&b==1&&!c&&d==2&&e==0x80&&!f);return (H)2;
}
static void str(const char*s){(void)s;}
static void field(const char*s,U x){(void)s;(void)x;}
static void perf_init(void){}
static H GetModuleHandleW(const W*s){assert(!s);return (H)0x100000;}
static D d(U a){
 if(a==0x100000+0x3c)return scenario==1?0:0x100;
 if(a==0x100100)return 0x4550;
 return 0;
}
static int CloseHandle(H h){assert(h==(H)2);closes++;return 1;}
static D GetEnvironmentVariableW(const W*key,W*out,D n){
 assert(weq(key,L"LOCALAPPDATA")&&n==900);
 if(scenario==6)return 900;
 const W v[]=L"C:\\Users\\Tester\\AppData\\Local";
 for(unsigned i=0;i<sizeof(v)/sizeof(W);i++)out[i]=v[i];
 return sizeof(v)/sizeof(W)-1;
}
static void export_state(const U*f,int ready){
 assert(!f&&!ready);
 assert(weq(statepath,L"C:\\Users\\Tester\\AppData\\Local\\Stalker2\\Saved\\ExpSystemRanks_State.txt"));
 assert(weq(temppath,L"C:\\Users\\Tester\\AppData\\Local\\Stalker2\\Saved\\ExpSystemRanks_State.txt.tmp"));
 exports++;export_at=++seq;
}
static __attribute__((unused)) const GameProfile*select_profile(D a,D b,D c){(void)a;(void)b;(void)c;return &game_profiles[0];}
static int ed_resolve(U base,D pe,GameProfile*out){
 assert(base==0x100000&&pe==0x100&&out==&dynamic_profile);
 resolves++;resolve_at=++seq;return scenario!=2;
}
static __attribute__((unused)) const GameProfile*ed_known_layout(const GameProfile*p){assert(p==&dynamic_profile);known_calls++;return (scenario==4||scenario==8||scenario==9||scenario==11)?0:&game_profiles[0];}
static int ed_array_layout(void){
 array_calls++;if(scenario==3)return -1;
 if(scenario==5&&array_calls<=2)return 0;
 return 1;
}
static void Sleep(D ms){assert(ms==100);sleeps++;}
static unsigned preflight_calls;
static int ed_abi_preflight(void){preflight_calls++;if(scenario==11&&preflight_calls<=2)return 0;return scenario!=7&&scenario!=9;}
static __attribute__((unused)) int layout_activation(int known){return known;}
#ifndef BASELINE
static __attribute__((unused)) int profile_platform(const GameProfile*p){return p?1:0;}
static int ed_dynamic_allowed(void){return scenario!=10;}
static int layout_dynamic_activation(int allow,int preflight){return allow&&preflight;}
#endif
static void esr_death_set_platform(int p){assert(p==1||p==0);platform_set=p;}
#ifdef BASELINE
static void core_mark_ready(void){}
#endif
'''
check=r'''
static int initialize(unsigned test){
 scenario=test;exports=closes=resolves=array_calls=sleeps=seq=export_at=resolve_at=preflight_calls=known_calls=0;platform_set=-1;
 statepath[0]=temppath[0]=0;
#ifdef BASELINE
 worker_body(0);return !closes;
#else
 U base=0;D pe=0;
 int ok=worker_initialize(&base,&pe);
 if(ok)assert(base==0x100000&&pe==0x100);
 return ok;
#endif
}
int main(void){
 assert(!initialize(1)&&!exports&&!resolves&&closes==1);
 for(unsigned test=2;test<=3;test++){
  assert(!initialize(test)&&closes==1&&resolves==1);
#ifdef BASELINE
  assert(exports==0);
#else
  assert(exports==1&&export_at<resolve_at);
#endif
 }
#ifdef BASELINE
 assert(!initialize(4)&&closes==1&&resolves==1&&exports==0);
 puts("BASELINE NEGATIVE REPRO: rejected worker never publishes pending state, previous ready file can remain");
#else
 assert(initialize(4)&&closes==0&&resolves==1&&exports==1&&export_at<resolve_at&&platform_set==0&&known_calls==0&&layout_profile==&dynamic_profile);
 puts("PASS pending state before discovery/layout rejection, invalid PE does not write, unknown vector activates via dynamic preflight without known-profile lookup");
#endif
 assert(initialize(0)&&exports==1&&!closes);
#ifdef BASELINE
 assert(resolve_at<export_at&&platform_set==1&&known_calls==1);
#else
 assert(export_at<resolve_at&&platform_set==0&&known_calls==0&&layout_profile==&dynamic_profile);
#endif
 assert(initialize(5)&&exports==1&&sleeps==2&&array_calls==3);
 assert(initialize(6)&&exports==0&&!statepath[0]);
#ifdef BASELINE
 assert(initialize(7)&&exports==1); /* historical known-layout preflight policy */
 assert(!initialize(11)); /* old startup accepted or rejected only one transient preflight read */
#else
 assert(!initialize(7)&&exports==1&&closes==1&&platform_set==-1&&preflight_calls==10); /* strict fail-closed after bounded retries */
 assert(initialize(8)&&exports==1&&platform_set==0&&known_calls==0&&layout_profile==&dynamic_profile);
 assert(!initialize(9)&&exports==1&&closes==1&&preflight_calls==10&&known_calls==0);
 assert(!initialize(10)&&exports==1&&closes==1); /* explicit dynamic kill switch remains fail-closed */
 assert(initialize(11)&&exports==1&&closes==0&&platform_set==0&&known_calls==0&&layout_profile==&dynamic_profile&&preflight_calls==3);
#endif
 puts("PASS successful, delayed-array, missing path, dynamic-only activation, no known-profile lookup/platform hint, transient preflight retry and fail-closed paths");
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
    for label, src in (("baseline",(root/"test_worker_init_baseline.inc").read_text()),("candidate",body)):
        c=Path(tmp)/(label+".c")
        exe=Path(tmp)/label
        c.write_text(mock+src+check)
        flags=["-DBASELINE"] if label=="baseline" else []
        subprocess.run(["clang","-fshort-wchar","-Wall","-Wextra","-Werror","-fsanitize=address,undefined",*flags,"-I",str(root),str(c),"-o",str(exe)],check=True)
        subprocess.run([str(exe)],check=True)
