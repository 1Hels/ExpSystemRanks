#!/usr/bin/env python3
"""Replay actual old and new F7 worker scheduling blocks. External discovery
is mocked here; real staged discovery has its own existing old/new test."""
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).parent
probe=(root/"probe.c").read_text()
body=probe[probe.index("  /* F7 requests one normal staged discovery;"):probe.index("  /* Rebind before calculation")]
mock=r'''
#include <assert.h>
#include <stdio.h>
typedef unsigned long long U;typedef unsigned D;
typedef struct {U obj,cls,item;D serial,index,size;} Binding;
typedef struct {U next,delay;} RecoverySchedule;
static RecoverySchedule metadata_recovery={0,100},rank_recovery={0,100},load;
static struct {int active;} metadata_scan;
static int manual_pending=1,manual_audit,context=1,names_ok=1,rank_due,force_dispatch,previous_context=1,opaque_diagnosed,manual_reflection,diagnostic_verbose;
static int ui_attempted,icon_attempts,icon_tier,icon_xp_done,layout_attempts,layout_cooldown,sync_cooldown;
static U now=100,base=1,bound,boundcls,bounditem,metadata_auto_next;
static D pe,boundserial,boundindex,metadata_cause;
static unsigned staged,old_calls,legacy_mutations,force_result,mode,reports,context_invalidations;
enum {PERF_REFLECTION,PERF_UI_SEARCH};
static void str(const char*s){(void)s;}static void metric(const char*s,U x){(void)s;(void)x;}
static void perf_report(int x){(void)x;reports++;}
static U perf_clock(void){return now;}static void perf_finish(int x,U t){(void)x;(void)t;}
static U GetTickCount64(void){return now;}
static int valid_binding(Binding b){return b.obj!=0;}
static void snapshot(U o,U c,D s){(void)o;(void)c;(void)s;}
static void opaque_code_probe(U b,D p){(void)b;(void)p;old_calls++;}
static void reflection_probe(void){old_calls++;legacy_mutations++;}
static void analytics_extra_probe(U b,D s){(void)b;(void)s;}
static void blueprint_probe(U b,D s){(void)b;(void)s;}
static void opaque_set_probe(U b,D s){(void)b;(void)s;}
static void external_layout_probe(void){}
static void time_layout_probe(void){}
static int recovery_due(RecoverySchedule*s,U n,unsigned c,int ctx){(void)s;(void)n;(void)c;(void)ctx;return 0;}
static int recovery_expedite(RecoverySchedule*s,U n,unsigned c,int ctx){(void)s;(void)n;(void)c;(void)ctx;return 0;}
static int metadata_registry_changed(void){return 0;}
static unsigned metadata_reject_streak;
static int metadata_scan_step(U n){(void)n;staged++;if(mode==2)context=0;if(mode==1){metadata_scan.active=0;return -1;}if(staged%3==0){metadata_scan.active=0;return 1;}metadata_scan.active=1;return 0;}
static void load_context_poll(void){}
static int load_player_ready(void){return context;}
static void worker_context_unavailable(void){assert(!context);context_invalidations++;}
'''
old=mock+"static void step(void){\n"+(root/"test_f7_baseline.inc").read_text()+"\n}\n"+r'''
int main(void){
 metadata_scan.active=1;step();assert(old_calls==2&&legacy_mutations==1&&!metadata_scan.active&&force_dispatch);
 puts("BASELINE NEGATIVE REPRO: F7 cancels staged discovery and invokes legacy live-mutating full walk");
}
'''
new=mock+"static void step(void){\n"+body+"\n}\n"+r'''
int main(void){
 metadata_scan.active=1;step();assert(staged==1&&metadata_scan.active&&manual_audit&&!old_calls&&!force_dispatch);
 step();assert(staged==2&&manual_audit&&!force_dispatch);
 step();assert(staged==3&&!manual_audit&&!metadata_scan.active&&force_dispatch&&!legacy_mutations);
 force_dispatch=0;step();assert(staged==3&&!force_dispatch);
 manual_pending=1;mode=1;step();assert(staged==4&&!manual_audit&&!force_dispatch);
 mode=0;manual_pending=1;context=0;step();assert(manual_pending&&!manual_audit&&staged==4);
 context=1;step();assert(!manual_pending&&manual_audit&&staged==5);
 names_ok=0;step();assert(!manual_audit&&!metadata_scan.active&&staged==5&&!force_dispatch);
 names_ok=1;context=1;manual_pending=1;mode=2;step();
 assert(context_invalidations==1&&!context); /* post-discovery readiness loss */
 puts("PASS actual F7 scheduling: staged pass continuation, no separate live-mutating walk, complete/reject/name loss and delayed context");
}
'''
with tempfile.TemporaryDirectory() as tmp:
 for label,code in (("baseline",old),("candidate",new)):
  c=Path(tmp)/(label+".c");exe=Path(tmp)/label;c.write_text(code)
  subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined",str(c),"-o",str(exe)],check=True)
  subprocess.run([str(exe)],check=True)
