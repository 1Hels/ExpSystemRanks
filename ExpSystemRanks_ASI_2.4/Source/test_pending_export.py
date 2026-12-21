#!/usr/bin/env python3
"""Replay actual worker pending publication admission, with synthetic clock
and writer result. Actual writer failure/retry is covered separately by audit_runtime."""
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).parent
s=(root/"probe.c").read_text()
body=s[s.index("  int context=load_player_ready();if(!context)worker_context_unavailable();"):s.index("  int force_dispatch=0;")]
helper=s[s.index("static void pending_export_retry("):s.index("static int new_player_context(void);")]
context_helper=s[s.index("static void worker_context_unavailable("):s.index("/* Only raw, validated sources")]
mock=r'''
#include <assert.h>
#include <stdio.h>
typedef unsigned long long U;
static U pending_export_next,now;
static unsigned attempts,fail,invalidations,pending_count,holds;
typedef struct {int ready;} DeathBinding;
static DeathBinding death_binding;
static int last_actual_rank=-1;
static int xp_have,hold,exported,player;
static unsigned settings_generation,committed_generation;
static unsigned short statepath[2]={1};
static int load_player_ready(void){return player;}
static void settings_status_publish(int v){assert(!v);invalidations++;}
static void export_state(const U*f,int ready){assert(!f&&!ready);attempts++;exported=fail?0:1;}
static void hold_xp(const char*s){(void)s;holds++;hold=1;pending_count=0;if(exported!=1)export_state(0,0);}
static void reset(void){pending_export_next=now=attempts=invalidations=fail=pending_count=holds=0;xp_have=hold=player=settings_generation=committed_generation=0;exported=0;statepath[0]=1;death_binding.ready=0;last_actual_rank=-1;}
'''
checks=r'''
int main(void){
 reset();xp_have=hold=1;fail=1;export_state(0,0); /* failed pending write on context loss */
 fail=0;now=100;step();
#ifdef PRIOR
 assert(attempts==1&&exported==0); /* old ready file may remain indefinitely */
 puts("BASELINE NEGATIVE REPRO: failed pending publication never retried while XP sampling is idle");
#else
 assert(attempts==2&&exported==1);
 now=200;step();assert(attempts==2);
 reset();fail=1;
 for(unsigned i=0;i<36000;i++){now=100ULL*i;step();}
 assert(attempts==1800&&exported==0);
 fail=0;now=3600000;step();assert(attempts==1801&&exported==1);
 reset();xp_have=1;player=1;hold=0;exported=0;step();assert(!attempts); /* no pending overwrite of ready data */
 hold=1;statepath[0]=0;step();assert(!attempts);
 statepath[0]=1;step();assert(attempts==1&&exported==1);
 puts("PASS actual pending export retry: no-context recovery, 1800 attempts per 36000 persistent-failure polls, no ready overwrite");
#endif
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
 for label,block in (("prior",(root/"test_pending_export_baseline.inc").read_text()),("candidate",body)):
  c=Path(tmp)/(label+".c");exe=Path(tmp)/label
  c.write_text(mock+((helper+context_helper) if label=="candidate" else "")+"\nstatic void step(void){\n"+block+"\n}\n"+checks)
  subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined",*(["-DPRIOR"] if label=="prior" else []),str(c),"-o",str(exe)],check=True)
  subprocess.run([str(exe)],check=True)


# A new settings generation requires pending publication even when XP has
# a last confirmed value and the rebase hold flag has not been raised.
generation_checks=r'''
int main(void){
 reset();xp_have=player=1;exported=2;settings_generation=1;committed_generation=0;
 fail=1;export_state(0,0);now=100;step();
#ifdef PRIOR_GENERATION
 assert(attempts==1&&exported==0);
 now=2100;step();assert(attempts==1);
 puts("BASELINE NEGATIVE REPRO: failed MCM pending write not retried until XP recalculates");
#else
 assert(attempts==2&&exported==0);
 now=200;step();assert(attempts==2);
 fail=0;now=2100;step();assert(attempts==3&&exported==1);
 now=4100;step();assert(attempts==3);
 committed_generation=settings_generation;exported=2;now=4200;step();
 assert(attempts==3&&exported==2&&!pending_export_next);
 /* A fresh dirty generation must retry independently of the rebase flag. */
 settings_generation++;exported=0;now=4300;step();
 assert(attempts==4&&exported==1);
 puts("PASS actual pending export retry for uncommitted settings generation, bounded retry and ready recovery");
#endif
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
 for label,source in (("prior_generation",(root/"test_pending_generation_baseline.inc").read_text()),("generation_candidate",helper)):
  c=Path(tmp)/(label+".c");exe=Path(tmp)/label
  c.write_text(mock+source+context_helper+"\nstatic void step(void){\n"+body+"\n}\n"+generation_checks)
  subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined",*(["-DPRIOR_GENERATION"] if label=="prior_generation" else []),str(c),"-o",str(exe)],check=True)
  subprocess.run([str(exe)],check=True)


# Actual initial ordinary-worker observation. A prior load_context_poll
# can have succeeded, then a later readiness observation can fail.
context_checks=r'''
int main(void){
 reset();xp_have=1;last_actual_rank=3;exported=2;death_binding.ready=1;
 step();
#ifdef PRIOR_CONTEXT
 assert(!hold&&exported==2&&last_actual_rank==3&&death_binding.ready&&!attempts);
#else
 assert(hold&&exported==1&&last_actual_rank==-1&&!death_binding.ready&&holds==1&&attempts==1);
 now=100;step();assert(holds==1&&attempts==1);
 player=1;now=200;step();assert(holds==1&&hold);
#endif
 reset();xp_have=hold=1;pending_count=2;exported=1;death_binding.ready=1;
 step();
#ifdef PRIOR_CONTEXT
 assert(pending_count==2&&death_binding.ready&&!holds);
 puts("BASELINE NEGATIVE REPRO: ordinary worker ignores failed readiness observation after earlier selection");
#else
 assert(!pending_count&&!death_binding.ready&&holds==1&&hold);
 puts("PASS actual ordinary worker context invalidation: ready rank/XP and partial confirmation, no repeated hold");
#endif
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
 for label,block in (("prior_context",(root/"test_worker_context_baseline.inc").read_text()),("context_candidate",body)):
  c=Path(tmp)/(label+".c");exe=Path(tmp)/label
  c.write_text(mock+helper+(context_helper if label=="context_candidate" else "")+"\nstatic void step(void){\n"+block+"\n}\n"+context_checks)
  subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined",*(["-DPRIOR_CONTEXT"] if label=="prior_context" else []),str(c),"-o",str(exe)],check=True)
  subprocess.run([str(exe)],check=True)


# Actual ordinary worker tail, from recovery completion through dispatch.
# External engine/reader calls are mocked to inject a context loss at
# each boundary. Scheduling uses the production load policy.
worker_tail=s[s.index("  /* Re-observe context after recovery"):s.index("  Sleep((manager_scan.active||metadata_scan.active)?1u:100u);\n }\n return 0;",s.index("  /* Re-observe context after recovery"))]
tail_mock=mock+r'''
typedef unsigned D;
#include "load_schedule.h"
typedef struct {U obj,cls,item;D serial,index,size;} Binding;
typedef struct {unsigned attempts;} RecalcSchedule;
static LoadSchedule load;
static RecalcSchedule recalc;
static U bound=17,boundcls=1,bounditem=2,opaque_owner,analytics_layout_obj,analytics_extra_obj;
static D boundserial=3,boundindex=4;
static int opaque_done,opaque_confirm,opaque_retry,analytics_layout_done,analytics_layout_mode,analytics_extra_done;
static int context,game_jobs=1,previous_fast=-1,auto_mode,sync_cooldown,ui_attempted,engine_matches=1;
static int force_dispatch,diagnostic_verbose;
static D ui_ticks;
static U dispatch_queue_limit;
static Binding rank_engine={42,1,2,1,1,64};
static struct {int initialized;} rank_schedule;
static unsigned fault,metadata_calls,mcm_calls,death_calls,stats_calls,ui_calls,dispatch_calls;
enum {PERF_DEATH,PERF_STATS,PERF_UI_SEARCH,PERF_SCAN};
static U GetTickCount64(void){return now;}
static U perf_clock(void){return now;}
static void perf_finish(int kind,U started){(void)kind;(void)started;}
static void metric(const char*s,U x){(void)s;(void)x;}
static void str(const char*s){(void)s;}
static void load_metadata_poll(void){metadata_calls++;if(fault==2)player=0;}
static int mcm_poll_scheduled(U time){(void)time;mcm_calls++;if(fault==3)player=0;return 0;}
static unsigned recalc_interval(RecalcSchedule*r,D a,D b){(void)r;(void)a;(void)b;return 0;}
static void recalc_attempt(RecalcSchedule*r,D a,D b){(void)r;(void)a;(void)b;}
static void death_poll_worker(void){death_calls++;if(fault==4)player=0;}
static int valid_binding(Binding b){return b.obj!=0;}
static void bp_reset(U o,D serial){(void)o;(void)serial;}
static void table_reset(void){}
static void *layout_profile;static int layout_known_mode(void){return 1;}
static void opaque_code_probe(U b,D p){(void)b;(void)p;}
static void blueprint_probe(U b,D s){(void)b;(void)s;}
static void opaque_set_probe(U b,D s){(void)b;(void)s;}
static void external_layout_probe(void){}
static void time_layout_probe(void){}
static void stats(U o,D serial){assert(o==bound&&serial==boundserial&&auto_mode);stats_calls++;if(fault==5)player=0;}
static U ui_owner_controller(void){return player?1:0;}
static int ui_creation_ready(void){return 1;}
static void ui_check_active_view(void){ui_calls++;if(fault==6)player=0;}
static int ui_bound(void){return 1;}
static int ui_auto_discover(void){return 1;}
static void ui_report_page(void){}
static void perf_report(int x){(void)x;if(fault==7)player=0;}
static void dispatch_start(void){dispatch_calls++;}
static void tail_reset(unsigned f){
 reset();fault=f;now=10000;xp_have=player=context=1;exported=2;last_actual_rank=3;death_binding.ready=1;
 load=(LoadSchedule){0};recalc=(RecalcSchedule){0};ui_ticks=1;rank_schedule.initialized=1;
 metadata_calls=mcm_calls=death_calls=stats_calls=ui_calls=dispatch_calls=0;
 if(f==1)player=0;
}
'''
tail_checks=r'''
int main(void){
 tail_reset(0);step();
 assert(metadata_calls==1&&mcm_calls==1&&death_calls==1&&stats_calls==1&&ui_calls==1&&dispatch_calls==1&&!hold&&!holds);
 for(unsigned f=1;f<=7;f++){
  tail_reset(f);step();
#ifdef PRIOR_TAIL
  assert(dispatch_calls==1&&!hold&&last_actual_rank==3&&exported==2);
  assert(stats_calls==1&&death_calls==1);
#else
  assert(!dispatch_calls&&hold&&holds==1&&exported==1&&last_actual_rank==-1&&!death_binding.ready&&!context);
  if(f<=3)assert(!death_calls&&!stats_calls);
  if(f==4)assert(death_calls==1&&!stats_calls);
  if(f>=5)assert(death_calls==1&&stats_calls==1);
  if(f==1)assert(!metadata_calls&&!mcm_calls);
  if(f==2)assert(metadata_calls==1&&!mcm_calls);
  if(f<=5)assert(!ui_calls);
#endif
  assert(!auto_mode);
 }
#ifdef PRIOR_TAIL
 puts("BASELINE NEGATIVE REPRO: stale ordinary worker context admits stats or dispatch after boundary loss");
#else
 puts("PASS actual ordinary worker tail: seven context loss boundaries, healthy path and paced sampling");
#endif
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
 for label,block in (("prior_tail",(root/"test_worker_tail_baseline.inc").read_text()),("tail_candidate",worker_tail)):
  c=Path(tmp)/(label+".c");exe=Path(tmp)/label
  c.write_text(tail_mock+context_helper+"\nstatic void step(void){\n"+block+"\n}\n"+tail_checks)
  subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined","-I",str(root),*(["-DPRIOR_TAIL"] if label=="prior_tail" else []),str(c),"-o",str(exe)],check=True)
  subprocess.run([str(exe)],check=True)


# Entire actual ordinary worker loop, with a finite mocked process lifetime.
# Individual engine calls, dispatcher completion and XP source reads are
# injected boundaries; the real load/recovery/recalc policy is included.
worker_body=s[s.index("static D worker_body(void*p){"):s.index("/* Every exit, including permanent",s.index("static D worker_body(void*p){"))]
loop_overrun=s[s.index("static void worker_overrun_sample("):s.index("static D worker_body(void*p){")].replace("static void worker_overrun_sample(","static void actual_worker_overrun_sample(",1)
loop_mock=tail_mock.replace("typedef struct {unsigned attempts;} RecalcSchedule;",'#include "recalc_schedule.h"').replace("static unsigned recalc_interval(RecalcSchedule*r,D a,D b){(void)r;(void)a;(void)b;return 0;}","").replace("static void recalc_attempt(RecalcSchedule*r,D a,D b){(void)r;(void)a;(void)b;}","")+r'''
#include <setjmp.h>
#include "dispatch_recovery.h"
#include "dispatch_ticket.h"
#include "recovery_schedule.h"
static U request_ticket,dispatch_deadline;
static int dispatch_degraded;
static int hook_installed,init_ok,ready_calls,loop_count,limit,scenario;
static unsigned logs_drained,polls,overrun_calls,scans,meta_slices;
static jmp_buf finish;
static int names_ok=1,pc_matches=1,fn_matches=1,ui_manager_matches=1,mcm_matches=1,mcm_sub_matches=1,mcm_actor_matches=1;
static int metadata_page_requested,ui_active_view_conflict,scan_incomplete,icon_attempts,layout_cooldown;
static unsigned reject_count,xp_source_failure;
static D rank_pawn_offset=16;
static Binding rank_pc={21,1,2,1,1,64},rank_pawn={22,1,2,1,1,64};
static Binding ui_manager={31,1,2,1,1,64},mcm_manager={32,1,2,1,1,64},mcm_subsystem={33,1,2,1,1,64},mcm_actor={34,1,2,1,1,64};
static Binding managers[3]={{1,1,2,1,1,64},{2,1,2,1,1,64},{3,1,2,1,1,64}};
static struct {int active;} metadata_scan,manager_scan;
static int worker_initialize(U*b,D*p){*b=1;*p=2;return init_ok;}
static void core_mark_ready(void){ready_calls++;}
static int GetAsyncKeyState(int key){assert(key==0x76);return 0;}
static void game_log_drain(void){logs_drained++;}
static void dispatch_poll(void){polls++;}
static void actual_worker_overrun_sample(LoadSchedule*l,U*n,U time);
static void worker_overrun_sample(LoadSchedule*l,U*n,U time){overrun_calls++;actual_worker_overrun_sample(l,n,time);}
static void settings_status_tick(U time){(void)time;}
static void load_context_poll(void){}
static U q(U a){assert(a==rank_pc.obj+rank_pawn_offset);return rank_pawn.obj;}
static int rank_function_ok(void){return 1;}
static int command_ok(void){return 1;}
static int rebind_pawn_ready(void){return 0;}
static int metadata_scan_step(U time){(void)time;meta_slices++;return 1;}
static int metadata_registry_changed(void){return 0;}
static int scan(U b){assert(b==1);scans++;return 0;}
static void Sleep(unsigned ms){
 assert(ms==100||ms==1);
 loop_count++;now+=ms;
 if((scenario==3||scenario==6)&&loop_count==3){hook_installed=DISPATCH_QUARANTINED;request_ticket=TICKET_IDLE;dispatch_degraded=0;}
 if(scenario==7&&loop_count==1){settings_generation=1;exported=0;}
 if(scenario==4&&loop_count==1)player=0;
 if(scenario==4&&loop_count==4)player=1;
 if(loop_count>=limit)longjmp(finish,1);
}
static void loop_reset(int mode,int phase,int count){
 tail_reset(0);scenario=mode;hook_installed=phase;limit=count;
 init_ok=1;ready_calls=loop_count=0;logs_drained=polls=overrun_calls=scans=meta_slices=0;
 request_ticket=(mode==5||mode==6)?TICKET_RUNNING:TICKET_QUEUED;dispatch_deadline=now;dispatch_degraded=0;
 metadata_scan.active=manager_scan.active=0;sync_cooldown=ui_attempted=layout_cooldown=0;
}
'''
loop_checks=r'''
static void run(void){
 if(!setjmp(finish)){worker_body(0);assert(!"worker unexpectedly returned");}
 assert(loop_count==limit&&ready_calls==1&&logs_drained==(unsigned)limit);
}
int main(void){
 loop_reset(0,DISPATCH_IDLE,25);init_ok=0;
 assert(worker_body(0)==0&&!ready_calls&&!logs_drained&&!stats_calls);
 loop_reset(0,DISPATCH_IDLE,25);run();
 assert(stats_calls==2&&death_calls==2&&dispatch_calls==25&&!overrun_calls&&!polls&&!scans&&!meta_slices);
 loop_reset(1,DISPATCH_IN_FLIGHT,25);run();
 assert(polls==25&&overrun_calls==25&&!stats_calls&&!metadata_calls&&!mcm_calls&&!dispatch_calls);
 loop_reset(2,DISPATCH_QUARANTINED,25);run();
 assert(stats_calls==2&&death_calls==2&&!dispatch_calls&&!mcm_calls&&!ui_calls&&!overrun_calls);
 loop_reset(3,DISPATCH_IN_FLIGHT,25);run();
 assert(polls==3&&overrun_calls==3&&stats_calls==2&&death_calls==2&&!dispatch_calls&&!mcm_calls);
 loop_reset(4,DISPATCH_IDLE,8);run();
 assert(hold&&holds==1&&exported==1&&last_actual_rank==-1&&!death_binding.ready);
 assert(dispatch_calls==5&&stats_calls==2&&death_calls==2); /* recovery at 500ms floor, not at reacquisition */
 loop_reset(5,DISPATCH_IN_FLIGHT,25);run();
 assert(polls==25&&overrun_calls==25&&stats_calls==2&&death_calls==2&&!metadata_calls&&!mcm_calls&&!dispatch_calls&&dispatch_degraded&&last_actual_rank==-1&&request_ticket==TICKET_RUNNING);
 loop_reset(6,DISPATCH_IN_FLIGHT,25);run();
 assert(polls==3&&overrun_calls==3&&stats_calls==2&&death_calls==2&&!dispatch_calls&&!mcm_calls&&!dispatch_degraded);
 loop_reset(7,DISPATCH_IDLE,40);run();
 assert(stats_calls==13&&death_calls==13&&settings_generation==1&&!committed_generation&&attempts==1&&exported==1);
 puts("PASS actual worker_body and overrun orchestration: startup, idle, queued/running, quarantine transition, context recovery and MCM retry ceiling");
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
 c=Path(tmp)/"worker_loop.c";exe=Path(tmp)/"worker_loop"
 c.write_text(loop_mock+helper+context_helper+loop_overrun+worker_body+loop_checks)
 subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined","-I",str(root),str(c),"-o",str(exe)],check=True)
 subprocess.run([str(exe)],check=True)


# Actual dispatcher completion and admission integrated into the worker loop.
# UE calls, slot memory, writer and confirmed XP read are explicit boundaries.
# Reuse the previously tested worker mocks, not the mocked dispatch decisions.
d=(root/"dispatch.inc").read_text()
m=(root/"mcm.inc").read_text()
reflection=(root/"reflection.inc").read_text()
poll_body=d[d.index("static void dispatch_poll(void){"):]
install_body=d[d.index("static void dispatch_backoff("):d.index("static void dispatch_start(void){")]
rank_due_body=d[d.index("static int rank_poll_due("):d.index("/* A claimed job")]
mcm_poll_body=m[m.index("static int mcm_poll(void){"):m.index("static void mcm_execute(void){")]
mcm_report_body=next(l for l in m.splitlines() if l.startswith("static void mcm_report("))
ui_cancel_body=next(l for l in reflection.splitlines() if l.startswith("static void ui_cancel_job("))
ui_stale_body=next(l for l in reflection.splitlines() if l.startswith("static void ui_mark_stale_completion("))
integrated=loop_mock
def replace_once(a,b):
 global integrated
 assert integrated.count(a)==1,a
 integrated=integrated.replace(a,b)
replace_once("static struct {int initialized;} rank_schedule;",'#include "dispatch_schedule.h"\nstatic DispatchRankSchedule rank_schedule;')
replace_once("static void settings_status_publish(int v){assert(!v);invalidations++;}",'''
static unsigned verified,ready_writes,pending_writes,failed_writes,file_generation,write_failures_left;
static int file_status,file_rank;
static void settings_status_publish(int v);
''')
replace_once("static void export_state(const U*f,int ready){assert(!f&&!ready);attempts++;exported=fail?0:1;}",'''
static void export_state(const U*f,int ready){
 attempts++;exported=0;
 if(write_failures_left){write_failures_left--;failed_writes++;return;}
 assert(!ready||f);if(ready)ready_writes++;else pending_writes++;
 exported=file_status=ready?2:1;file_generation=settings_generation;
}
''')
replace_once("static int mcm_poll_scheduled(U time){(void)time;mcm_calls++;if(fault==3)player=0;return 0;}","static int mcm_poll_scheduled(U time);")
replace_once("static void stats(U o,D serial){assert(o==bound&&serial==boundserial&&auto_mode);stats_calls++;if(fault==5)player=0;}",'''
static unsigned commit_on_sample;
static U lastframe[9];
static void stats(U o,D serial){
 assert(o==bound&&serial==boundserial&&auto_mode);stats_calls++;
 if(commit_on_sample&&stats_calls==commit_on_sample){
  committed_generation=settings_generation;hold=0;export_state(lastframe,1);
 }
}
''')
replace_once("static void dispatch_start(void){dispatch_calls++;}","static void dispatch_start(void);")
replace_once("static void dispatch_poll(void){polls++;}","static void dispatch_poll(void);")
replace_once("static U q(U a){assert(a==rank_pc.obj+rank_pawn_offset);return rank_pawn.obj;}","static U q(U a){if(a==rank_pc.obj+rank_pawn_offset)return rank_pawn.obj;assert(a==rank_engine.obj);return 64;}")
replace_once("static void settings_status_tick(U time){(void)time;}","static void settings_status_tick(U time);")
replace_once(" if((scenario==3||scenario==6)&&loop_count==3){hook_installed=DISPATCH_QUARANTINED;request_ticket=TICKET_IDLE;dispatch_degraded=0;}"," if(scenario==6&&loop_count==3){request_ticket=ticket_phase(request_ticket,TICKET_DONE);}")
replace_once(" if(scenario==7&&loop_count==1){settings_generation=1;exported=0;}","")
integrated+=r'''
#include <string.h>
#include "rank_retry_policy.h"
#include "perf_policy.h"
#include "mcm_policy.inc"
#include "settings_status.h"
static SettingsStatus settings_status;
static U dispatch_queue_deadline,dispatch_finished_at,dispatch_retry_at;
static unsigned dispatch_failures,dispatch_queued;
static int dispatch_running_warned,dispatch_verbose,dispatch_job_timed;
static U tick_slot=64,tick_original=17,slot_value;
static int queued_rank_probe,queued_rank_allowed,queued_mcm,queued_language,queued_ui;
static D queued_target,queued_generation,tick_calls,result_thread;
static int result_code,result_rank,result_before,result_command;
static RankRetry rank_retry;
static unsigned locale_generation,last_export_lang;
static U language_next,dispatch_job_us[4];
enum {PERF_RANK=0};static PerfSample perf_samples[4];
static int ui_job,ui_result,ui_rebind_requested,mcm_job,mcm_result,mcm_requested;
static D mcm_candidate_values[47];
static unsigned installs,ui_reports,restore_conflict,uncertain_protection;
static void rank_tick(void){}
static void dec(U x){(void)x;}
static void tick_cache_clear(void){}
static void ui_report(void){if(ui_job)ui_reports++;ui_job=0;}
static int executable(U a){return a==tick_slot;}
static int change_slot(U expected,U replacement){
 if(slot_value!=expected||restore_conflict)return SLOT_SWAP_REJECT;
 slot_value=replacement;
 if(uncertain_protection==(expected==tick_original?1u:2u))return SLOT_PROTECTION_UNCERTAIN;
 return SLOT_SWAP_OK;
}
static int dispatch_context_ready(void){return player;}
static int dispatch_rank_context_ready(void){return player;}
static D desired_rank(void){return 3;}
static void settings_status_publish(int v){
 if(v)verified++;else invalidations++;
 if(settings_note(&settings_status,v,now))exported=0;
}
static void settings_status_tick(U time){if(settings_expire(&settings_status,time))exported=0;}
static void mcm_status(int n,const char*s){(void)n;(void)s;}
'''
# Keep the real poll, backoff, install, rank gate and MCM request/report.
integration_admit=r'''
static void dispatch_start(void){
 dispatch_calls++;
 if(!dispatch_can_install(hook_installed)||now<dispatch_retry_at)return;
 queued_rank_probe=rank_poll_due(now,0);
 queued_mcm=mcm_job_pending();
 if(!queued_rank_probe&&!queued_mcm)return;
 queued_target=desired_rank();queued_generation=committed_generation;
 queued_mcm=mcm_prepare_job();queued_rank_allowed=queued_rank_probe&&!queued_mcm;
 queued_ui=queued_language=0;result_code=-1;
 if(dispatch_install_prepared(tick_original,now))installs++;
}
static void init_dispatch(int mode,int phase,unsigned count){
 loop_reset(mode,DISPATCH_IN_FLIGHT,count);
 settings_status=(SettingsStatus){0};settings_note(&settings_status,1,now);
 verified=ready_writes=pending_writes=failed_writes=write_failures_left=0;
 file_status=2;file_generation=0;file_rank=1;commit_on_sample=0;
 request_ticket=ticket_phase(ticket_next(0),phase);
 dispatch_deadline=now+3000;dispatch_queue_deadline=now;dispatch_finished_at=now;
 dispatch_retry_at=0;dispatch_failures=dispatch_queued=0;
 dispatch_running_warned=dispatch_verbose=dispatch_job_timed=0;dispatch_degraded=0;
 slot_value=(U)&rank_tick;restore_conflict=uncertain_protection=installs=ui_reports=0;
 queued_rank_probe=queued_mcm=queued_ui=1;queued_rank_allowed=queued_language=0;
 queued_target=result_rank=3;queued_generation=0;result_code=0;
 ui_job=mcm_job=mcm_result=1;ui_result=ui_rebind_requested=mcm_requested=0;
 locale_generation=last_export_lang=0;rank_retry=(RankRetry){0};rank_schedule=(DispatchRankSchedule){0};
 rates[0]=1;memcpy(mcm_candidate_values,rates,sizeof(rates));mcm_candidate_values[0]=2;
 mcm_poll_owner=mcm_manager;mcm_poll_next=now+10000;
}
static void run_integrated(void){
 if(!setjmp(finish)){worker_body(0);assert(!"worker unexpectedly returned");}
 assert(loop_count==limit&&ready_calls==1);
}
int main(void){
#ifdef INTEGRATION_PRIOR_PENDING
 init_dispatch(0,TICKET_DONE,1);write_failures_left=1;run_integrated();
 assert(settings_generation==1&&!committed_generation&&failed_writes==1&&!pending_writes&&!ready_writes);
 assert(file_status==2&&file_generation==0&&!installs);
 puts("BASELINE NEGATIVE REPRO: integrated MCM completion leaves old ready file after failed pending publication");
 return 0;
#elif defined(INTEGRATION_PRIOR_COMPLETION)
 init_dispatch(0,TICKET_DONE,1);player=0;run_integrated();
 assert(settings_generation==1&&rates[0]==2&&verified==1&&hold);
 init_dispatch(0,TICKET_QUEUED,1);run_integrated();
 assert(ui_job&&mcm_requested&&!mcm_job&&!installs);
 puts("BASELINE NEGATIVE REPRO: integrated stale completion applies settings and queued cancellation retains UI job");
 return 0;
#endif
 /* Healthy completion changes the settings, failed pending write is retried
    before sampling; old generation cannot launch a rank command. */
 init_dispatch(0,TICKET_DONE,1);write_failures_left=1;run_integrated();
 assert(settings_generation==1&&!committed_generation&&rates[0]==2&&verified==1);
 assert(failed_writes==1&&pending_writes==1&&!ready_writes&&file_status==1&&file_generation==1);
 assert(!installs&&!mcm_job&&!ui_job&&ui_reports==1&&hook_installed==DISPATCH_IDLE);
 init_dispatch(0,TICKET_DONE,10);commit_on_sample=4;run_integrated();
 assert(settings_generation==1&&committed_generation==1&&ready_writes==1&&file_status==2&&file_generation==1);
 assert(installs==1&&queued_rank_allowed&&queued_generation==1&&request_ticket==ticket_phase(ticket_next(ticket_next(0)),TICKET_QUEUED));
 /* Expired queued job must requeue MCM, not publish or immediately reinstall. */
 init_dispatch(0,TICKET_QUEUED,1);run_integrated();
 assert(mcm_requested&&!mcm_job&&!ui_job&&!verified&&!ready_writes&&!pending_writes);
 assert(dispatch_failures==1&&dispatch_retry_at==12000&&!installs&&hook_installed==DISPATCH_IDLE);
 init_dispatch(0,TICKET_QUEUED,21);run_integrated();
 assert(installs==1&&queued_mcm&&!queued_rank_allowed&&hook_installed==DISPATCH_IN_FLIGHT);
 assert(ticket_state(request_ticket)==TICKET_QUEUED&&(request_ticket&~7ULL)==16);
 /* ABORTED uses cancellation too. */
 init_dispatch(0,TICKET_ABORTED,1);run_integrated();
 assert(mcm_requested&&!mcm_job&&!ui_job&&dispatch_failures==1&&!installs);
 /* A stale completion cannot publish or apply the candidate settings. */
 init_dispatch(0,TICKET_DONE,1);player=0;run_integrated();
 assert(hold&&file_status==1&&!ready_writes&&!settings_generation&&rates[0]==1);
 assert(mcm_requested&&ui_rebind_requested&&last_actual_rank==-1&&!installs);
 /* Restore conflict quarantines the dispatcher while raw XP remains active. */
 init_dispatch(0,TICKET_QUEUED,25);restore_conflict=1;run_integrated();
 assert(hook_installed==DISPATCH_QUARANTINED&&ticket_state(request_ticket)==TICKET_IDLE);
 assert(stats_calls==2&&death_calls==2&&!installs&&mcm_requested&&!mcm_job);
 /* Running callback cannot be cancelled even at the deadline. */
 init_dispatch(0,TICKET_RUNNING,25);dispatch_deadline=now;run_integrated();
 assert(hook_installed==DISPATCH_IN_FLIGHT&&ticket_state(request_ticket)==TICKET_RUNNING&&dispatch_degraded);
 assert(mcm_job&&!mcm_requested&&!installs&&stats_calls==2&&!verified);
 /* Protection failure after installing the next job must quarantine
    without publishing the ticket or consuming its pending MCM request. */
 init_dispatch(0,TICKET_QUEUED,25);uncertain_protection=1;run_integrated();
 assert(hook_installed==DISPATCH_QUARANTINED&&ticket_state(request_ticket)==TICKET_IDLE);
 assert((request_ticket&~7ULL)==8&&slot_value==(U)&rank_tick&&!installs&&mcm_requested&&!mcm_job);
 assert(stats_calls==2&&death_calls==2);
 /* Restore CAS succeeds but protection cannot be restored. */
 init_dispatch(0,TICKET_QUEUED,25);uncertain_protection=2;run_integrated();
 assert(hook_installed==DISPATCH_QUARANTINED&&ticket_state(request_ticket)==TICKET_IDLE&&slot_value==tick_original);
 assert(stats_calls==2&&death_calls==2&&!installs&&mcm_requested);
 /* Running owner finishes after the worker enters read-only mode. */
 init_dispatch(6,TICKET_RUNNING,15);dispatch_deadline=now;run_integrated();
 assert(hook_installed==DISPATCH_IDLE&&ticket_state(request_ticket)==TICKET_IDLE&&!dispatch_degraded);
 assert(!settings_generation&&rates[0]==1&&!verified&&mcm_requested&&!mcm_job&&!installs);
 assert(dispatch_failures==1&&dispatch_retry_at==12300&&stats_calls==1&&death_calls==1);
 puts("PASS actual worker/dispatch/MCM integration: generation gate, failed pending retry, cancellation/requeue, stale completion, restore quarantine and running ownership");
 puts("PASS integrated protection uncertainty and late running completion: no new ticket, raw XP continues, stale MCM rejected");
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
 for label,writer_policy,completion,flags in (
  ("prior_pending",(root/"test_pending_generation_baseline.inc").read_text(),poll_body,["-DINTEGRATION_PRIOR_PENDING"]),
  ("prior_completion",helper,(root/"test_dispatch_completion_baseline.inc").read_text(),["-DINTEGRATION_PRIOR_COMPLETION"]),
  ("worker_dispatch",helper,poll_body,[])):
  c=Path(tmp)/(label+".c");exe=Path(tmp)/label
  code=integrated+writer_policy+context_helper+loop_overrun+ui_cancel_body+"\n"+ui_stale_body+"\n"+mcm_poll_body+mcm_report_body+"\n"+rank_due_body+install_body+completion+worker_body+integration_admit
  c.write_text(code)
  subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined","-I",str(root),*flags,str(c),"-o",str(exe)],check=True)
  subprocess.run([str(exe)],check=True)


# Replace the injected commit with the actual arithmetic/confirmation and
# player-commit helper. Use the same worker, dispatcher and MCM code.
# Only source reads, clock, slot, writer and engine callback result are mocked.
import re
def c_function(name):
 matches=list(re.finditer(r"^static [^\n;]*\b"+re.escape(name)+r"\([^\n]*?\)\s*\{",s,re.M))
 assert len(matches)==1,name
 i=matches[0].start();j=matches[0].end();depth=1
 while depth:
  if s[j]=="{":depth+=1
  if s[j]=="}":depth-=1
  j+=1
 return s[i:j]+"\n"
actual_progress=s[s.index("static void progression(U o,"):s.index('#include "analytics_layout_policy.h"')]
actual_context=reflection[reflection.index("static U committed_pawn;"):]
ui_source=(root/"ui.inc").read_text()
ui_capture=ui_source[ui_source.index("static void ui_capture_job_data(void){"):ui_source.index("static int ui_job_values_dirty(")]
ui_ready=next(l for l in ui_source.splitlines() if l.startswith("static int ui_data_ready("))
progress_mock=integrated
def xp_replace(a,b):
 global progress_mock
 assert progress_mock.count(a)==1,a
 progress_mock=progress_mock.replace(a,b)
xp_replace("typedef struct {int ready;} DeathBinding;","typedef struct {int ready;struct {unsigned char id[16];} sample;} DeathBinding;")
xp_replace("static unsigned commit_on_sample;", "static unsigned commit_on_sample;\nstatic U lastxp,lastkills,pending_xp,pending_kills,pendingframe[9];")
# The writer is a fault-injection boundary, not the actual Win32 writer.
# The writer is declared before the old stats mock.
xp_replace("static int file_status,file_rank;","static int file_status,file_rank;\nstatic unsigned ready_failure;static U file_xp;")
xp_replace(" if(write_failures_left){write_failures_left--;failed_writes++;return;}"," if(write_failures_left){write_failures_left--;failed_writes++;return;}\n if(ready&&ready_failure){ready_failure--;failed_writes++;return;}")
xp_replace(" exported=file_status=ready?2:1;file_generation=settings_generation;"," exported=file_status=ready?2:1;file_generation=settings_generation;if(ready)file_xp=f[0];")
a=progress_mock.index("static void stats(U o,D serial){")
b=progress_mock.index("static U ui_owner_controller",a)
progress_mock=progress_mock[:a]+"static void stats(U o,D serial);\n"+progress_mock[b:]
xp_replace("static D desired_rank(void){return 3;}","static D thresholds[]={0,2000,3000,5000,8000,12000,17000,24000};\n#include \"rank_policy.inc\"\nstatic D desired_rank(void){return rank_for_xp(lastxp);}")
xp_replace("enum {PERF_DEATH,PERF_STATS,PERF_UI_SEARCH,PERF_SCAN};","enum {PERF_DEATH,PERF_STATS,PERF_UI_SEARCH,PERF_SCAN,PERF_TICK_SEARCH};")
xp_replace("static void Sleep(unsigned ms){","static void inject_second_mcm(void);\nstatic void Sleep(unsigned ms){")
xp_replace(" loop_count++;now+=ms;"," loop_count++;now+=ms;\n if(scenario==8&&loop_count==11)inject_second_mcm();")
progress_mock+=r'''
static void inject_second_mcm(void){
 assert(hook_installed==DISPATCH_IN_FLIGHT&&ticket_state(request_ticket)==TICKET_QUEUED);
 assert(queued_mcm&&mcm_job&&!queued_rank_allowed&&pending_count==3);
 mcm_candidate_values[42]=4500;
 mcm_result=1;dispatch_finished_at=now;
 request_ticket=ticket_phase(request_ticket,TICKET_DONE);
}
static U image,death_base,death_total,last_death_base,last_death_total;
static int last_death_enabled;
static unsigned char last_death_id[16];
static unsigned ids[18],keys[18],vals[18],artifact_count=100;
static Binding load_pawn={22,1,2,1,1,64};
static const char*xp_wait_reason;
static struct {D artifacts,anomalies,blueprints;} table_live={1,2,3};
static void field(const char*s,U x){(void)s;(void)x;}
static int validate_sid_anchors(void){return 1;}
static int sid(U base,D id,char*a){(void)base;(void)id;(void)a;return 0;}
static int snapmap(U o,D off,D size,D*out){assert(o==bound&&size==12);*out=off==table_live.artifacts?artifact_count:0;return 1;}
static int extras(U*f){for(int i=0;i<6;i++)f[i]=0;return 7;}
static int death_adjust(U xp,D rate,U*out){assert(!rate);*out=xp;death_total=0;return 1;}
static int samebytes(const unsigned char*a,const unsigned char*b,D n){return !memcmp(a,b,n);}
static int frame_recheck(U o,U*g,D n,D a,D z,D b,U*f){(void)g;(void)f;return o==bound&&!n&&a==artifact_count&&!z&&!b;}
static int source_failure_note(unsigned mask){unsigned old=xp_source_failure;xp_source_failure=mask;return old!=mask;}
static U ui_jobxp;static D ui_job_generation,ui_job_thresholds[8];static int ui_job_ready;
#include "ui_policy.h"
/* Real dispatch_start runs against a deterministic, valid native
   signature and slot. The engine is not executed by this replay. */
typedef void* H;
typedef unsigned short W;
static struct {U tick;} profile_storage={17},*profile=&profile_storage;
static U dispatch_failed_engine,dispatch_failed_vt;
static unsigned dispatch_no_work;
static Binding sync_analytics,sync_managers[3];
static int ui_language_ready(void){return 0;}
static int ui_needs_job(void){return 0;}
static int resolve_tick_slot(U vt,U entry,U now,int force,U*slot,U*original){
 (void)now;(void)force;assert(vt==64&&entry==17);*slot=64;*original=entry;return 1;
}
static int code_page(U a){return a==17;}
static D u32(const unsigned char*p){return (D)p[0]|((D)p[1]<<8)|((D)p[2]<<16)|((D)p[3]<<24);}
static int rd(U a,void*out,U n){
 static const unsigned char valid[32]={0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x81,0xec,0xe8,0,0,0};
 assert(a==17&&n==32);memcpy(out,valid,32);return 1;
}
static void tick_diagnose(U a,U b){(void)a;(void)b;assert(!"unexpected signature rejection");}
static int tick_direct_thunk(U a,U b){(void)a;(void)b;return 0;}
static int tick_entry_ready(U entry,const unsigned char*b,int read_ok){
 static const unsigned char tail[]={0x55,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x81,0xec,0xe8,0,0,0};
 (void)entry;return read_ok&&samebytes(b+5,tail,sizeof(tail));
}
static int GetModuleHandleExW(D flags,const W*address,H*p){assert(flags==5&&address==(const W*)(U)&rank_tick);*p=(H)1;return 1;}
'''
xp_policy="".join(c_function(n) for n in ("eq","prefix","suffix","mutant_reward"))+'#include "named_catalog.inc"\n'+c_function("npc_reward")+'#include "xp_gate.inc"\n'
xp_stats=r'''
static void stats(U o,D serial){
 assert(o==bound&&serial==boundserial&&auto_mode);stats_calls++;
 U g[14]={0},counts[18]={0};
 if(scenario==9&&stats_calls==5){
  assert(xp_have&&!hold&&lastxp==6000&&file_xp==6000&&ready_writes==1);
  artifact_count++;
 }
 progression(o,g,counts,0);
 if(scenario==9&&stats_calls<4)assert(!xp_have&&hold&&pending_count==stats_calls&&!ready_writes);
}
'''
xp_admit=integration_admit[:integration_admit.index("int main(void){")]
# Replace the earlier simplified admission with the actual production
# dispatch_start and ui_prepare_job. Mock only engine validation and UI
# discovery; count admission without changing its decision.
ui_prepare_body=next(l for l in reflection.splitlines() if l.startswith("static int ui_prepare_job("))
actual_dispatch_start=d[d.index("static void dispatch_start(void){"):d.index("static void dispatch_poll(void){")].replace("static void dispatch_start(void){","static void actual_dispatch_start(void){",1)
xp_admit=ui_prepare_body+"\n"+actual_dispatch_start+r'''
static void dispatch_start(void){
 dispatch_calls++;unsigned before=dispatch_queued;actual_dispatch_start();
 installs+=dispatch_queued-before;
}
'''+xp_admit[xp_admit.index("static void init_dispatch("):]
# A09: exact prior eligibility function from ced6e3e, with only its name changed.
rank_due_prior=r'''static int rank_poll_due_prior(U now,int force){
 if(!xp_have||hold||committed_generation!=settings_generation){rank_schedule.initialized=0;return 0;}
 return dispatch_rank_context_ready()&&pc_matches==1&&fn_matches==1&&valid_binding(rank_pc)&&valid_binding(rank_pawn)&&
  q(rank_pc.obj+rank_pawn_offset)==rank_pawn.obj&&
  dispatch_rank_due(&rank_schedule,now,rank_pawn.obj,rank_pawn.item,rank_pawn.serial,desired_rank(),committed_generation,force);
}
'''
xp_checks=r'''
static void setup_xp(unsigned new_rate,unsigned count){
 init_dispatch(0,TICKET_DONE,count);dispatch_failed_engine=rank_engine.obj;dispatch_failed_vt=64;dispatch_no_work=0;
 rates[30]=60;mcm_candidate_values[0]=rates[0];mcm_candidate_values[30]=new_rate;
 for(unsigned i=1;i<8;i++)thresholds[i]=rates[39+i];
 memset(lastframe,0,sizeof(lastframe));memset(pendingframe,0,sizeof(pendingframe));
 lastframe[0]=lastframe[2]=lastxp=last_death_base=6000;lastkills=0;last_death_total=death_total=0;
 last_death_enabled=0;memset(last_death_id,0,16);pending_count=0;committed_pawn=load_pawn.obj;committed_pawn_serial=load_pawn.serial;
 last_actual_rank=queued_target=result_rank=1;file_xp=lastxp;ready_failure=0;ui_job_ready=0;
 rates[42]=5000;mcm_candidate_values[42]=5000;thresholds[3]=5000;
}
int main(void){
 /* Actual second MCM completion arrives after three matching rebase
    samples. The unchanged XP cannot confirm a different generation. */
 setup_xp(10,16);scenario=8;mcm_poll_next=11000;run_integrated();
#ifdef PRIOR_XP_CONTINUITY
 assert(settings_generation==2&&committed_generation==2&&!hold&&lastxp==1000&&ready_writes==1);
 puts("BASELINE NEGATIVE REPRO: integrated rebase confirms across second MCM generation at equal XP");
 return 0;
#else
 assert(settings_generation==2&&!committed_generation&&hold&&pending_count==1&&lastxp==6000&&!ready_writes);
 assert(file_status==1&&!ui_job_ready&&installs==1&&!queued_rank_allowed);
 setup_xp(10,31);scenario=8;mcm_poll_next=11000;run_integrated();
 assert(settings_generation==2&&committed_generation==2&&!hold&&!pending_count&&lastxp==1000&&ready_writes==1);
 assert(installs==2&&queued_rank_allowed&&queued_generation==2&&ui_job_generation==2&&ui_job_ready);
 puts("PASS actual integrated rebase restarts four-frame confirmation after second MCM generation");
#endif
 /* Increased reward needs no artificial four-frame rebase. */
 setup_xp(100,1);run_integrated();
 assert(stats_calls==1&&lastxp==10000&&committed_generation==1&&!hold);
 assert(file_status==2&&file_xp==10000&&file_generation==1&&pending_writes==1&&ready_writes==1);
 assert(installs==1&&queued_rank_allowed&&queued_target==2&&queued_generation==1);
 assert(ui_job_ready&&ui_jobxp==10000&&ui_job_generation==1&&ui_job_thresholds[5]==12000);
 /* Decreased reward must have four matching actual samples. */
 setup_xp(10,15);run_integrated();
 assert(stats_calls==3&&pending_count==3&&hold&&lastxp==6000&&!committed_generation);
 assert(file_status==1&&!ready_writes&&!installs&&!ui_job_ready&&!ui_data_ready());
 setup_xp(10,16);run_integrated();
 assert(stats_calls==4&&!hold&&!pending_count&&lastxp==1000&&committed_generation==1);
 assert(file_xp==1000&&file_generation==1&&ready_writes==1&&installs==1&&queued_target==0&&queued_generation==1);
 assert(ui_job_ready&&ui_jobxp==1000&&ui_job_generation==1);
 /* A failed pending write is retried by worker even before a rebase. */
 setup_xp(10,1);write_failures_left=1;run_integrated();
 assert(failed_writes==1&&pending_writes==1&&file_status==1&&hold&&pending_count==1&&!installs);
 /* A failed ready write must not erase the confirmed in-memory XP.
    Disable dispatch by an injected restore conflict to exercise the
    next actual identical source frame instead of a rank completion. */
 setup_xp(100,1);restore_conflict=1;ready_failure=1;run_integrated();
 assert(hook_installed==DISPATCH_QUARANTINED&&lastxp==10000&&committed_generation==1&&!exported&&file_status==1&&failed_writes==1);
 setup_xp(100,21);restore_conflict=1;ready_failure=1;run_integrated();
 assert(stats_calls==2&&lastxp==10000&&committed_generation==1&&exported==2&&file_xp==10000&&ready_writes==1&&failed_writes==1&&!installs);
 /* Threshold-only update has unchanged XP but a new committed generation. */
 setup_xp(60,1);mcm_candidate_values[42]=4500;mcm_candidate_values[43]=5500;run_integrated();
 assert(lastxp==6000&&committed_generation==1&&thresholds[3]==4500&&thresholds[4]==5500);
 assert(installs==1&&queued_target==2&&queued_generation==1&&ui_job_ready&&ui_job_thresholds[4]==5500);
 /* A09 owner policy: an unverified settings source must not admit a
    new rank synchronization. XP and the ESR display remain available.
    The former condition is exercised as an explicit negative control. */
 setup_xp(60,1);
 settings_status=(SettingsStatus){0};
 rank_schedule.initialized=1;
 assert(rank_poll_due_prior(now,1));
 puts("BASELINE NEGATIVE REPRO: prior rank admission allows unverified defaults");
 assert(!rank_poll_due(now,1)&&!rank_schedule.initialized);
 assert(xp_have&&!hold&&lastxp==6000&&ui_data_ready());
 ui_capture_job_data();
 assert(ui_job_ready&&ui_jobxp==6000);
 assert(settings_note(&settings_status,1,now));
 assert(rank_poll_due(now,0));
 assert(rank_poll_due(now+11999,1));
 assert(!rank_poll_due(now+12000,1));
 assert(settings_note(&settings_status,0,now+12000));
 assert(!rank_poll_due(now+12000,1)&&ui_data_ready());
 assert(settings_note(&settings_status,1,now+12001));
 assert(rank_poll_due(now+12001,0));
 settings_generation++;
 assert(!rank_poll_due(now+12001,1)&&!ui_data_ready());
 committed_generation=settings_generation;
 assert(rank_poll_due(now+12001,0)&&ui_data_ready());
 puts("PASS A09 actual rank admission: unverified and expired defer, fresh and committed resume, ESR UI ready with fallback");
 /* Original failure family: no dispatcher or MCM manager at startup.
    Preserve the XP fallback; the source/context reads are
    fixtures, not a proof of live local-player authority. */
 setup_xp(60,40);scenario=9;
 hook_installed=DISPATCH_IDLE;request_ticket=TICKET_IDLE;
 queued_rank_probe=queued_mcm=queued_ui=queued_rank_allowed=0;
 mcm_job=mcm_result=mcm_requested=ui_job=0;
 engine_matches=mcm_matches=0;rank_engine=(Binding){0};mcm_manager=(Binding){0};
 settings_status=(SettingsStatus){0};rates[43]=8000;
 xp_have=hold=pending_count=0;lastxp=lastkills=last_death_base=0;
 committed_pawn=committed_pawn_serial=0;
 memset(lastframe,0,sizeof(lastframe));memset(pendingframe,0,sizeof(pendingframe));
 last_actual_rank=-1;file_xp=0;file_status=exported=1;artifact_count=100;
 run_integrated();
 assert(stats_calls==5&&xp_have&&!hold&&lastxp==6060&&file_xp==6060&&file_status==2&&ready_writes==2);
 assert(!settings_generation&&!committed_generation&&!verified&&settings_status.source==SETTINGS_DEFAULTS_UNVERIFIED);
 assert(!installs&&!dispatch_calls&&!mcm_job&&!mcm_requested&&!ui_job_ready&&hook_installed==DISPATCH_IDLE);
 puts("PASS cold worker with absent engine dispatcher and MCM: four-frame XP startup, subsequent gain, explicit unverified defaults, no native jobs");
 puts("PASS actual worker/dispatch/MCM/progression integration: immediate increase, four-frame decrease, pending and ready writer retry, rank and UI generation handoff");
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
 for label,progress,flags in (("prior_xp",(root/"test_progress_continuity_baseline.inc").read_text(),["-DPRIOR_XP_CONTINUITY"]),("worker_progress",actual_progress,[])):
  c=Path(tmp)/(label+".c");exe=Path(tmp)/label
  c.write_text(progress_mock+helper+context_helper+loop_overrun+actual_context+xp_policy+progress+xp_stats+ui_ready+"\n"+ui_capture+ui_cancel_body+"\n"+ui_stale_body+"\n"+mcm_poll_body+mcm_report_body+"\n"+rank_due_body+rank_due_prior+install_body+poll_body+worker_body+xp_admit+xp_checks)
  subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined","-I",str(root),*flags,str(c),"-o",str(exe)],check=True)
  subprocess.run([str(exe)],check=True)
