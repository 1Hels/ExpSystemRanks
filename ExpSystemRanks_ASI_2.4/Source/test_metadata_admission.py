#!/usr/bin/env python3
"""Replay exact worker admission block, with synthetic clock and discovery boundary.
The rank-due input models an independent ready hint, not actual Unreal state."""
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).parent
probe=(root/"probe.c").read_text()
body=probe[probe.index("  /* F7 requests one normal staged discovery;"):probe.index("  /* Rebind before calculation")]
mock=r'''
#include <assert.h>
#include <stdio.h>
typedef unsigned long long U;
#include "recovery_schedule.h"
static RecoverySchedule metadata_recovery,rank_recovery;
static struct {U next;} load;
static struct {int active;} metadata_scan;
static int manual_pending,manual_audit,context=1,names_ok=1,rank_due,force_dispatch,previous_context=1;
static int ui_attempted,icon_attempts,layout_cooldown,sync_cooldown;
static U now,metadata_auto_next;
static unsigned metadata_cause=1,passes,slices,mode;
enum {PERF_UI_SEARCH};
static void str(const char*s){(void)s;}
static void metric(const char*s,U x){(void)s;(void)x;}
static void perf_report(int x){(void)x;}
static U perf_clock(void){return now;}
static void perf_finish(int x,U t){(void)x;(void)t;}
static U GetTickCount64(void){return now;}
static int extent_changed;
static int metadata_scan_step(U n){
 (void)n;if(!metadata_scan.active){passes++;extent_changed=0;}
 slices++;
 if(mode==1&&slices%3){metadata_scan.active=1;return 0;}
 metadata_scan.active=0;return mode==2?-1:1;
}
static void load_context_poll(void){}
static int load_player_ready(void){return context;}
static void worker_context_unavailable(void){assert(!context);} /* publication effects covered by test_pending_export */
static unsigned metadata_reject_streak;
static int metadata_registry_changed(void){return extent_changed;}
static void reset(void){
 metadata_recovery=(RecoverySchedule){0};rank_recovery=(RecoverySchedule){0};
 metadata_scan.active=0;load.next=0;manual_pending=manual_audit=rank_due=force_dispatch=0;
 context=names_ok=previous_context=1;now=metadata_auto_next=0;metadata_cause=1;passes=slices=mode=0;
 extent_changed=0;metadata_reject_streak=0;
}
'''
checks=r'''
int main(void){
 reset();
 for(unsigned i=0;i<36000;i++){now=100ULL*i;rank_due=(i&1)!=0;metadata_cause=(i&1)?1:4;step();}
#ifdef PRIOR
 assert(passes>18000);
#else
 assert(passes==1200);
#endif
 printf("combined discovery admission: %u starts per 36000 polls\n",passes);
#ifndef PRIOR
 reset();mode=1;rank_due=1;now=100;step();assert(passes==1&&slices==1&&metadata_scan.active);
 rank_due=0;now=200;step();assert(passes==1&&slices==2);
 now=300;step();assert(passes==1&&slices==3&&!metadata_scan.active&&metadata_auto_next==3300);
 rank_due=1;now=400;step();assert(passes==1);
 manual_pending=1;now=500;step();assert(passes==2&&manual_audit);
 now=600;step();now=700;step();assert(!manual_audit&&force_dispatch&&metadata_auto_next==3700);
 now=3699;step();assert(passes==2);
 mode=2;now=3700;step();assert(passes==3&&metadata_auto_next==6700);
 now=3800;step();assert(passes==3);
 names_ok=0;manual_pending=1;now=7000;step();assert(passes==3&&manual_pending);
 names_ok=1;now=7100;step();assert(passes==4&&!manual_pending&&!manual_audit);
#endif
 /* ESR-078: reject during a load transition must not inherit the 30s
    stable-menu backoff; three consecutive rejects stay fast, then back off. */
 reset();context=0;previous_context=0;metadata_cause=1;
 for(unsigned i=0;i<2000;i++){now=100ULL+i*100;step();}
 mode=2;
 {
  unsigned before=passes;
  for(int i=0;i<400&&passes==before;i++){now+=100;step();}
  assert(passes==before+1);
  U reject_at=now;
  for(int r=0;r<4;r++){
   before=passes;
   for(int i=0;i<400&&passes==before;i++){now+=100;step();}
   assert(passes==before+1);
   U delay=now-reject_at;reject_at=now;
#ifdef PRIOR
   assert(delay>=29000);
#else
   if(r<3)assert(delay<=3200);else assert(delay>=29000);
#endif
  }
 }
 /* ESR-078: a material registry-extent change while waiting in stable menu
    wakes metadata discovery early without waiting for the 30s backoff. */
 reset();context=0;previous_context=0;metadata_cause=1;mode=0;
 for(unsigned i=0;i<2000;i++){now=100ULL+i*100;step();}
 {
  unsigned before=passes;
  for(int i=0;i<400&&passes==before;i++){now+=100;step();}
  assert(passes==before+1); /* a completed pass marks the current extent */
  for(int i=0;i<10;i++){now+=100;step();} /* 1s into normal backoff */
  before=passes;extent_changed=1;U change_at=now;
  for(int i=0;i<400&&passes==before;i++){now+=100;step();}
  assert(passes==before+1);
  U delay=now-change_at;
#ifdef PRIOR
  assert(delay>=28000);
#else
  assert(delay<=3200);
#endif
 }
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
 for label,block in (("prior",(root/"test_metadata_admission_baseline.inc").read_text()),("candidate",body)):
  c=Path(tmp)/(label+".c");exe=Path(tmp)/label
  c.write_text(mock+"\nstatic void step(void){\n"+block+"\n}\n"+checks)
  subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined","-I",str(root),*(["-DPRIOR"] if label=="prior" else []),str(c),"-o",str(exe)],check=True)
  subprocess.run([str(exe)],check=True)
