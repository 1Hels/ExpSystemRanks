#!/usr/bin/env python3
"""Actual prior/current dispatch_poll at DONE and cancellation, mock engine
boundaries. The actual UI stale-completion marker and MCM report are used."""
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).parent
d=(root/"dispatch.inc").read_text()
r=(root/"reflection.inc").read_text()
m=(root/"mcm.inc").read_text()
body=d[d.index("static void dispatch_poll(void){"):]
marker=next(l for l in r.splitlines() if l.startswith("static void ui_mark_stale_completion("))
report=next(l for l in m.splitlines() if l.startswith("static void mcm_report("))
mock=r'''
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef unsigned long long U;
typedef unsigned D;
typedef struct {U obj,item;D serial;} Binding;
#include "dispatch_recovery.h"
#include "dispatch_ticket.h"
#include "dispatch_schedule.h"
#include "rank_retry_policy.h"
#include "perf_policy.h"
#include "mcm_policy.inc"
static volatile U request_ticket;
static U dispatch_deadline,dispatch_queue_deadline,dispatch_finished_at,clock_ms,dispatch_retry_at;
static unsigned dispatch_failures;
static int hook_installed,dispatch_running_warned,dispatch_verbose,dispatch_degraded,exported;
static U tick_slot=32,tick_original=17,slot_value=17;
static int queued_rank_probe,queued_rank_allowed,queued_mcm,queued_language,queued_ui;
static D queued_target,queued_generation,tick_calls,result_thread;
static int result_code,result_rank,result_before,result_command;
static RankRetry rank_retry;
static DispatchRankSchedule rank_schedule;
static Binding rank_pawn,rank_engine,mcm_manager={1};
static unsigned sync_cooldown,locale_generation,last_export_lang,committed_generation,settings_generation;
static int last_actual_rank=-1,xp_have,hold,dispatch_job_timed;
static U lastframe[9],language_next,dispatch_job_us[4];
enum {PERF_RANK=0};
static PerfSample perf_samples[4];
static int context_ok,rank_ok,ui_job,ui_result,ui_rebind_requested,mcm_job,mcm_result,loss_stage;static unsigned rank_checks;
static D mcm_candidate_values[47];
static unsigned mcm_cancels,ui_cancels,ui_reports,settings_verified,settings_invalid,ready_exports,pending_exports;
static void rank_tick(void){}
static void str(const char*s){(void)s;}
static void metric(const char*s,U v){(void)s;(void)v;}
static void dec(U x){(void)x;}
static void game_log_drain(void){}
static void tick_cache_clear(void){}
static void mcm_cancel_job(void){mcm_cancels++;mcm_job=mcm_result=0;}
static void ui_cancel_job(void){ui_cancels++;ui_job=0;}
static void ui_report(void){if(ui_job)ui_reports++;ui_job=0;if(loss_stage==1)context_ok=0;if(loss_stage==3)rank_ok=0;}
static int valid_binding(Binding b){return b.obj!=0;}
static U q(U a){return a;}
static int executable(U a){return a==tick_slot;}
static U GetTickCount64(void){return clock_ms;}
static int dispatch_context_ready(void){return context_ok;}
static int dispatch_rank_context_ready(void){rank_checks++;if(loss_stage==4&&rank_checks==2)context_ok=0;return context_ok&&rank_ok;}
static void settings_status_publish(int v){if(v){settings_verified++;if(loss_stage==2)context_ok=0;}else settings_invalid++;}
static void export_state(const U*f,int ready){(void)f;if(ready){ready_exports++;exported=2;}else{pending_exports++;exported=1;}}
static void hold_xp(const char*s){(void)s;hold=1;export_state(0,0);}
static int change_slot(U expected,U replacement){if(slot_value!=expected)return 0;slot_value=replacement;return 1;}
static void dispatch_backoff(U now){dispatch_retry_at=now+2000;}
'''
setup=r'''
static D original;
static void reset(void){
 rates[0]=original;memcpy(mcm_candidate_values,rates,sizeof(rates));mcm_candidate_values[0]=original+1;
 request_ticket=ticket_phase(ticket_next(0),TICKET_DONE);hook_installed=DISPATCH_IN_FLIGHT;slot_value=(U)&rank_tick;
 dispatch_deadline=3000;dispatch_queue_deadline=3000;dispatch_finished_at=clock_ms=1000;
 dispatch_running_warned=dispatch_degraded=0;exported=2;last_actual_rank=1;xp_have=1;hold=0;
 queued_rank_probe=queued_rank_allowed=queued_mcm=queued_ui=1;queued_language=0;queued_target=result_rank=3;result_code=0;
 queued_generation=committed_generation=settings_generation=0;rank_retry=(RankRetry){0};rank_schedule=(DispatchRankSchedule){0};
 context_ok=rank_ok=ui_job=mcm_job=mcm_result=1;ui_result=ui_rebind_requested=loss_stage=0;rank_checks=0;
 mcm_cancels=ui_cancels=ui_reports=settings_verified=settings_invalid=ready_exports=pending_exports=0;
}
'''
old=mock+report+"\n"+(root/"test_dispatch_completion_baseline.inc").read_text()+setup+r'''
int main(void){
 original=rates[0];reset();context_ok=0;dispatch_poll();
 assert(last_actual_rank==3&&rates[0]==original+1&&settings_generation==1&&!hold&&ui_reports==1&&!ui_rebind_requested);
 puts("BASELINE NEGATIVE REPRO: completed callback publishes rank and MCM after player context is lost");
}
'''
new=mock+report+"\n"+marker+"\n"+body+setup+r'''
int main(void){
 original=rates[0];reset();dispatch_poll();
 assert(last_actual_rank==3&&rates[0]==original+1&&settings_generation==1&&settings_verified==1&&ui_reports==1&&!hold);
 reset();context_ok=0;dispatch_poll();
 assert(last_actual_rank==-1&&rates[0]==original&&!settings_generation&&hold&&pending_exports==1&&!ready_exports&&mcm_cancels==1&&settings_invalid==1&&ui_reports==1&&ui_rebind_requested&&ui_result==8);
 reset();rank_ok=0;dispatch_poll();
 assert(last_actual_rank==-1&&settings_generation==1&&settings_verified==1&&!hold&&!ui_rebind_requested);
 reset();dispatch_finished_at=3001;clock_ms=3001;dispatch_poll();
 assert(last_actual_rank==-1&&rates[0]==original&&!settings_generation&&mcm_cancels==1&&settings_invalid==1&&!hold);
 reset();request_ticket=ticket_phase(request_ticket,TICKET_QUEUED);clock_ms=3000;dispatch_poll();
 assert(!ui_job&&!mcm_job&&ui_cancels==1&&mcm_cancels==1&&!ui_reports&&!settings_generation&&hook_installed==DISPATCH_IDLE);
 puts("PASS actual completion handoff: healthy MCM report, lost context rejects rank/MCM and holds XP, stale rank isolated, late completion provenance invalidated, queued UI cancelled");
}
'''
with tempfile.TemporaryDirectory() as tmp:
 for label,code in (("baseline",old),("candidate",new)):
  c=Path(tmp)/(label+".c");exe=Path(tmp)/label;c.write_text(code)
  subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined","-I",str(root),str(c),"-o",str(exe)],check=True)
  subprocess.run([str(exe)],check=True)

boundary_checks=r'''
int main(void){
 original=rates[0];
 reset();loss_stage=1;dispatch_poll();
#ifdef PRIOR_BOUNDARY
 assert(last_actual_rank==3&&rates[0]==original+1&&settings_verified==1&&!hold);
#else
 assert(last_actual_rank==-1&&rates[0]==original&&!settings_verified&&settings_invalid==1&&hold&&mcm_cancels==1&&!ready_exports);
#endif
 reset();loss_stage=2;dispatch_poll();
#ifdef PRIOR_BOUNDARY
 assert(last_actual_rank==3&&settings_verified==1&&!hold);
#else
 assert(last_actual_rank==-1&&settings_verified==1&&settings_invalid==1&&hold&&!ready_exports);
 /* Already-applied rates are preserved, not silently reverted. */
 assert(rates[0]==original+1&&settings_generation==1);
#endif
 reset();loss_stage=3;dispatch_poll();
#ifdef PRIOR_BOUNDARY
 assert(last_actual_rank==3&&settings_verified==1&&!hold);
 puts("BASELINE NEGATIVE REPRO: context/rank lost during UI or MCM reporting still publishes completed result");
#else
 assert(last_actual_rank==-1&&settings_verified==1&&!hold&&!ready_exports);
 reset();loss_stage=4;dispatch_poll();
 assert(rank_checks==2&&last_actual_rank==-1&&settings_invalid==1&&hold&&!ready_exports);
 reset();memcpy(mcm_candidate_values,rates,sizeof(rates));dispatch_poll();
 assert(last_actual_rank==3&&settings_verified==1&&!hold&&ready_exports==1);
 puts("PASS actual completion publication boundaries: context loss before MCM or after report holds XP, rank-only loss isolated, healthy ready export");
#endif
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
 for label,source in (("prior_boundary",(root/"test_dispatch_publication_baseline.inc").read_text()),("boundary_candidate",body)):
  c=Path(tmp)/(label+".c");exe=Path(tmp)/label
  c.write_text(mock+report+"\n"+marker+"\n"+source+setup+boundary_checks)
  subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined","-I",str(root),*(["-DPRIOR_BOUNDARY"] if label=="prior_boundary" else []),str(c),"-o",str(exe)],check=True)
  subprocess.run([str(exe)],check=True)
