#!/usr/bin/env python3
"""Replay actual dispatch admission, backoff and poll with mocked engine boundaries.
Baseline fixture is from 8b8427f2cd86; do not infer real engine latency from this test.
"""
from pathlib import Path
import tempfile, subprocess
root=Path(__file__).parent
s=(root/"dispatch.inc").read_text()
body=s[s.index("static void dispatch_backoff("):s.index("static void dispatch_start(void){")]+"\n"+s[s.index("static void dispatch_poll(void){"):]
mock=r'''
#include <assert.h>
#include <stdio.h>
typedef unsigned long long U;
typedef unsigned D;
typedef struct {U obj,item; D serial;} Binding;
#include "dispatch_recovery.h"
#include "dispatch_ticket.h"
#include "dispatch_schedule.h"
#include "rank_retry_policy.h"
#include "perf_policy.h"
static volatile U request_ticket;
static U dispatch_deadline,dispatch_retry_at,clock_ms;
#ifndef BASELINE
static U dispatch_queue_deadline,dispatch_queue_limit,dispatch_finished_at;
#endif
static unsigned dispatch_failures,dispatch_queued,cancels;
static int hook_installed,dispatch_running_warned,dispatch_verbose;
static U tick_slot=32,tick_original=17,slot_value=17;
static int fail_restore;
static int queued_rank_probe,queued_rank_allowed,queued_mcm,queued_language,queued_ui;
static D queued_target,queued_generation,tick_calls,result_thread;
static int result_code,result_rank,result_before,result_command;
static RankRetry rank_retry;
static DispatchRankSchedule rank_schedule;
static Binding rank_pawn,rank_engine;
static unsigned sync_cooldown,locale_generation,last_export_lang,committed_generation,settings_generation;
static int last_actual_rank=-1,xp_have,hold,dispatch_job_timed;
static U lastframe[9],language_next,dispatch_job_us[4];
enum {PERF_RANK=0};
static PerfSample perf_samples[4];
static void rank_tick(void){}
static void str(const char*s){(void)s;}
#ifndef BASELINE
static void game_log_drain(void){}
static int dispatch_degraded,exported;
static void ui_cancel_job(void){}
static void ui_mark_stale_completion(void){}
static int dispatch_context_ready(void){return 1;}
static int dispatch_rank_context_ready(void){return 1;}
static void settings_status_publish(int v){assert(!v);}
static void hold_xp(const char*s){(void)s;}
#endif
static void metric(const char*s,U v){(void)s;(void)v;}
static void tick_cache_clear(void){}
static void mcm_cancel_job(void){cancels++;}
static void mcm_report(void){}
static void ui_report(void){}
static void export_state(const U*f,int r){(void)f;(void)r;}
static int valid_binding(Binding b){return b.obj!=0;}
static U q(U a){return a;}
static int executable(U a){return a==tick_slot;}
static U GetTickCount64(void){return clock_ms;}
static int change_slot(U expected,U replacement){
 if(slot_value!=expected)return 0;
 if(fail_restore==1&&expected==(U)&rank_tick)return 0;
 slot_value=replacement;return fail_restore==2&&expected==(U)&rank_tick?SLOT_PROTECTION_UNCERTAIN:1;
}
'''
check=r'''
static void queue(void){
 assert(hook_installed==DISPATCH_IDLE&&slot_value==17);
 assert(dispatch_install_prepared(17,clock_ms));
 assert(ticket_state(request_ticket)==TICKET_QUEUED);
}
static U timeout(void){
 queue();
 #ifdef BASELINE
 clock_ms=dispatch_deadline-1;
 #else
 clock_ms=dispatch_queue_deadline-1;
 #endif
 dispatch_poll();
 assert(hook_installed==DISPATCH_IN_FLIGHT);
 clock_ms++;
 dispatch_poll();
 assert(hook_installed==DISPATCH_IDLE&&slot_value==17);
 assert(ticket_state(request_ticket)==TICKET_IDLE);
 assert(dispatch_retry_at>clock_ms);
 U delay=dispatch_retry_at-clock_ms;
 clock_ms=dispatch_retry_at;
 return delay;
}
int main(void){
 const U expected[]={2000,4000,8000,16000,16000};
 clock_ms=100;
 for(unsigned i=0;i<5;i++){
  U actual=timeout();
#ifdef BASELINE
  assert(actual==2000);
#else
  assert(actual==expected[i]);
#endif
  printf("timeout %u retry %llu ms\n",i+1,actual);
 }
#ifdef BASELINE
 (void)expected;
 puts("BASELINE NEGATIVE REPRO: successive timeouts never increase the retry interval");
#else
 assert(cancels==5&&dispatch_failures==4);
 /* A merely installed hook must not reset history. A running callback
    cannot be cancelled even beyond its deadline. */
 queue();
 assert(dispatch_failures==4);
 U old=request_ticket;
 assert(ticket_claim(&request_ticket,old));
 clock_ms=dispatch_deadline+50000;
 dispatch_poll();
 assert(hook_installed==DISPATCH_IN_FLIGHT&&ticket_state(request_ticket)==TICKET_RUNNING);
 assert(dispatch_running_warned&&cancels==5&&dispatch_failures==4);
 dispatch_degraded=1;exported=2;last_actual_rank=3;queued_rank_probe=queued_rank_allowed=1;result_rank=queued_target=3;result_code=0;
 __atomic_store_n(&request_ticket,ticket_phase(old,TICKET_DONE),__ATOMIC_RELEASE);
 dispatch_poll();
 assert(hook_installed==DISPATCH_IDLE&&slot_value==17&&dispatch_failures==4&&dispatch_retry_at==clock_ms+16000);
 assert(!dispatch_degraded&&!exported&&last_actual_rank==-1&&rank_retry.pending&&cancels==6);
 queued_rank_probe=queued_rank_allowed=0;
 clock_ms=dispatch_retry_at;
 queue();U late=request_ticket;assert(ticket_claim(&request_ticket,late));
 /* Worker never observed running: the completion timestamp still rejects stale results. */
 last_actual_rank=3;exported=2;queued_rank_probe=queued_rank_allowed=1;result_rank=queued_target=3;result_code=0;
 dispatch_finished_at=dispatch_deadline+1;clock_ms=dispatch_finished_at;
 assert(!dispatch_running_warned);__atomic_store_n(&request_ticket,ticket_phase(late,TICKET_DONE),__ATOMIC_RELEASE);dispatch_poll();
 assert(last_actual_rank==-1&&!exported&&rank_retry.pending&&cancels==7);
 assert(dispatch_failures==4&&dispatch_retry_at==clock_ms+16000);
 queued_rank_probe=queued_rank_allowed=0;
 clock_ms=dispatch_retry_at;
 assert(timeout()==16000);
 /* After one failed callback, queued timeout must not unnecessarily delay
    the next sampling deadline. Executing callbacks still own shared state. */
 dispatch_queue_limit=clock_ms+500;
 queue();
 assert(dispatch_queue_deadline==clock_ms+500&&dispatch_deadline==clock_ms+3000);
 clock_ms=dispatch_queue_deadline-1;dispatch_poll();
 assert(hook_installed==DISPATCH_IN_FLIGHT);
 clock_ms++;dispatch_poll();
 assert(hook_installed==DISPATCH_IDLE&&slot_value==17);
 clock_ms=dispatch_retry_at;
 dispatch_queue_limit=clock_ms-1;queue();
 assert(dispatch_queue_deadline==clock_ms+200&&dispatch_deadline==clock_ms+3000);
 U short_job=request_ticket;assert(ticket_claim(&request_ticket,short_job));
 clock_ms=dispatch_queue_deadline+1;dispatch_poll();
 assert(ticket_state(request_ticket)==TICKET_RUNNING&&hook_installed==DISPATCH_IN_FLIGHT);
 __atomic_store_n(&request_ticket,ticket_phase(short_job,TICKET_DONE),__ATOMIC_RELEASE);dispatch_poll();
 assert(dispatch_failures==0&&hook_installed==DISPATCH_IDLE);
 dispatch_queue_limit=clock_ms+500;queue();
 assert(dispatch_queue_deadline==dispatch_deadline); /* healthy first attempt unchanged */
 fail_restore=1;clock_ms=dispatch_deadline;
 dispatch_poll();
 assert(hook_installed==DISPATCH_QUARANTINED&&!dispatch_can_install(hook_installed));
 assert(slot_value==(U)&rank_tick&&ticket_state(request_ticket)==TICKET_IDLE);
 /* Inject an independent restoration protection failure. CAS has restored
    the original pointer, but the page's original protection is unproved. */
 hook_installed=DISPATCH_IDLE;slot_value=17;fail_restore=0;clock_ms=dispatch_retry_at;
 queue();fail_restore=2;clock_ms=dispatch_queue_deadline;dispatch_poll();
 assert(hook_installed==DISPATCH_QUARANTINED&&!dispatch_can_install(hook_installed));
 assert(slot_value==17&&ticket_state(request_ticket)==TICKET_IDLE);
 puts("PASS actual dispatcher quarantines uncertain page protection after restoration");
 puts("PASS bounded consecutive backoff, XP-aligned queued lease, 200ms floor, running job preserved, restore conflict quarantined");
#endif
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
    for label, src in (("baseline",(root/"test_dispatch_retry_baseline.inc").read_text()),("candidate",body)):
        c=Path(tmp)/(label+".c")
        exe=Path(tmp)/label
        c.write_text(mock+src+check)
        flags=["-DBASELINE"] if label=="baseline" else []
        subprocess.run(["clang","-Wall","-Wextra","-Werror","-fsanitize=address,undefined","-I",str(root.resolve()),*flags,str(c),"-o",str(exe)],check=True)
        subprocess.run([str(exe)],check=True)

late_checks=check[:check.index("int main(void){")]+r'''
static void complete(int late){
 queue();U old=request_ticket;assert(ticket_claim(&request_ticket,old));
 clock_ms=late?dispatch_deadline+1:clock_ms+10;
 dispatch_finished_at=clock_ms;
 __atomic_store_n(&request_ticket,ticket_phase(old,TICKET_DONE),__ATOMIC_RELEASE);dispatch_poll();
 assert(hook_installed==DISPATCH_IDLE&&slot_value==17&&ticket_state(request_ticket)==TICKET_IDLE);
}
int main(void){
 clock_ms=100;const U expected[]={2000,4000,8000,16000,16000};
 (void)expected;
 for(unsigned i=0;i<5;i++){
  complete(1);
#ifdef PRIOR_LATE
  assert(!dispatch_failures&&!dispatch_retry_at);
#else
  assert(dispatch_retry_at==clock_ms+expected[i]);
  clock_ms=dispatch_retry_at;
#endif
 }
 complete(0);assert(!dispatch_failures&&!dispatch_retry_at);
 assert(timeout()==2000);
#ifdef PRIOR_LATE
 puts("BASELINE NEGATIVE REPRO: every late rejected callback resets dispatch backoff");
#else
 puts("PASS actual late completion backoff: 2/4/8/16/16 seconds; timely completion restores normal retry");
#endif
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
    for label, src in (("prior_late",(root/"test_dispatch_late_baseline.inc").read_text()),("late_candidate",body)):
        c=Path(tmp)/(label+".c");exe=Path(tmp)/label
        c.write_text(mock+src+late_checks)
        subprocess.run(["clang","-Wall","-Wextra","-Werror","-fsanitize=address,undefined","-I",str(root),*(["-DPRIOR_LATE"] if label=="prior_late" else []),str(c),"-o",str(exe)],check=True)
        subprocess.run([str(exe)],check=True)
