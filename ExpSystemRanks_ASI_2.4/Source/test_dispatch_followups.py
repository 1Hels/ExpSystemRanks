#!/usr/bin/env python3
"""Actual old/current follow-up execution with deterministic clock and context.
No mock proves an already-hung ProcessEvent can be safely interrupted.
"""
from pathlib import Path
import tempfile, subprocess
root=Path(__file__).parent
s=(root/"dispatch.inc").read_text()
body=s[s.index("static int dispatch_followup_ready(void){"):s.index("static void rank_tick(")]
mock=r'''
#include <assert.h>
#include <stdio.h>
typedef unsigned long long U;
#define __try if(1)
#define __except(x) else
static U clock_ms,dispatch_deadline,dispatch_job_us[4];
static int queued_mcm,queued_language,queued_ui,context_ok;
static unsigned action,mcm_calls,language_calls,ui_calls,mcm_cancels;
#ifndef BASELINE
static unsigned ui_cancels,deferred;
#endif
#ifndef BASELINE
static U GetTickCount64(void){return clock_ms;}
#endif
static U perf_clock(void){return clock_ms*1000;}
static U perf_elapsed(U a,U b){return b-a;}
static int dispatch_context_ready(void){return context_ok;}
#ifndef BASELINE
static int dispatch_rank_context_ready(void){return context_ok;}
static void metric(const char*s,U v){(void)s;deferred=(unsigned)v;}
static void ui_cancel_job(void){ui_cancels++;}
#endif
static void str(const char*s){(void)s;}
static void mcm_execute(void){mcm_calls++;if(action==1)clock_ms=dispatch_deadline;if(action==2)context_ok=0;}
static void mcm_exception(void){assert(0);}
static void mcm_cancel_job(void){mcm_cancels++;}
static void ui_language(void){language_calls++;}
static void ui_execute(void){ui_calls++;}
static void ui_exception(void){assert(0);}
'''
check=r'''
static void reset(void){
 clock_ms=100;dispatch_deadline=3000;
 queued_mcm=queued_language=queued_ui=context_ok=1;
 action=mcm_calls=language_calls=ui_calls=mcm_cancels=0;
#ifndef BASELINE
 ui_cancels=deferred=0;
#endif
}
int main(void){
 reset();dispatch_followups(perf_clock());
 assert(mcm_calls==1&&language_calls==1&&ui_calls==1&&mcm_cancels==0);
 assert(queued_mcm&&queued_language&&queued_ui);
 reset();action=1;dispatch_followups(perf_clock());
#ifdef BASELINE
 assert(mcm_calls==1&&language_calls==1&&ui_calls==1);
 puts("BASELINE NEGATIVE REPRO: MCM overruns lease but subsequent language/UI work still begins");
#else
 assert(mcm_calls==1&&!language_calls&&!ui_calls&&deferred==6);
 assert(queued_mcm&&!queued_language&&!queued_ui&&ui_cancels==1&&!mcm_cancels);
 reset();clock_ms=dispatch_deadline;dispatch_followups(perf_clock());
 assert(!mcm_calls&&!language_calls&&!ui_calls&&deferred==7);
 assert(mcm_cancels==1&&ui_cancels==1&&!queued_mcm&&!queued_language&&!queued_ui);
 assert(!dispatch_rank_followup_ready());
 reset();action=2;dispatch_followups(perf_clock());
 assert(mcm_calls==1&&!language_calls&&!ui_calls&&deferred==6);
 assert(!queued_language&&!queued_ui&&ui_cancels==1);
 reset();context_ok=0;dispatch_followups(perf_clock());
 assert(mcm_cancels==1&&ui_cancels==1&&deferred==7&&!dispatch_rank_followup_ready());
 reset();assert(dispatch_rank_followup_ready());
 puts("PASS healthy follow-ups, expired lease, MCM overrun, lost context and requeue without false execution");
#endif
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
    for label, src in (("baseline",(root/"test_dispatch_followup_baseline.inc").read_text()),("candidate",body)):
        c=Path(tmp)/(label+".c")
        exe=Path(tmp)/label
        c.write_text(mock+src+check)
        flags=["-DBASELINE"] if label=="baseline" else []
        subprocess.run(["clang","-Wall","-Wextra","-Werror","-fsanitize=address,undefined",*flags,str(c),"-o",str(exe)],check=True)
        subprocess.run([str(exe)],check=True)


# Full actual rank_tick callback and follow-ups, with a stubbed native
# ProcessEvent boundary and original Tick. Not an Unreal ABI proof.
callback=s[s.index("static void rank_tick("):s.index("static int change_slot(")]
callback_args=s[s.index("typedef struct {U context; FString command; U player;} RankCommand;"):s.index("static D desired_rank(void){")]
callback_mock=r'''
#include <assert.h>
#include <stdio.h>
typedef unsigned long long U;
typedef unsigned D;
typedef unsigned short W;
typedef struct {W* data;int num,cap;} FString;
typedef struct {U obj;} Binding;
#define __try if(1)
#define __except(x) else
#include "dispatch_ticket.h"
static volatile U request_ticket;
static U tick_original,clock_ms,dispatch_deadline,dispatch_queue_deadline,dispatch_finished_at,dispatch_job_us[4];
static int queued_mcm,queued_language,queued_ui,queued_rank_probe,queued_rank_allowed,dispatch_job_timed;
static D queued_target,tick_calls,result_thread;
static int result_rank,result_before,result_command,result_code;
static Binding rank_engine={10},rank_pc={20},rank_pawn={30},rank_fn={40},command_fn={50},sync_analytics={60},sync_managers[3]={{70},{71},{72}};
static U command_cdo=51,image=100;
static D rank_pawn_offset=16,pc_matches=1,fn_matches=1;
static struct {U process;} profile_value={200},*profile=&profile_value;
static D thresholds[]={0,2000,3000,5000,8000,12000,17000,24000};
#include "rank_policy.inc"
static int context_ok,rank_ok,read_ok,command_ok_value,command_success,source_ok,valid_engine,current_rank,action;
static unsigned originals,reads,commands_sent,ends,mcm_calls,language_calls,ui_calls,mcm_cancels,ui_cancels,deferred;
static U expected_engine;
static U GetTickCount64(void){return clock_ms;}
static U perf_clock(void){return clock_ms*1000;}
static U perf_elapsed(U a,U b){return b-a;}
static D GetCurrentThreadId(void){return 123;}
static int dispatch_context_ready(void){return context_ok;}
static int dispatch_rank_context_ready(void){return context_ok&&rank_ok;}
static int valid_binding(Binding b){return b.obj&&((b.obj==rank_engine.obj)?valid_engine:1)&&((b.obj==sync_analytics.obj)?source_ok:1);}
static U q(U a){assert(a==rank_pc.obj+rank_pawn_offset);return rank_pawn.obj;}
static int rank_function_ok(void){return rank_ok;}
static int command_ok(void){return command_ok_value;}
static int code_page(U a){assert(a==image+profile->process);return 1;}
static void str(const char*s){(void)s;}
static void metric(const char*s,U v){(void)s;deferred=(unsigned)v;}
static void game_log_end(void){ends++;}
static void mcm_execute(void){mcm_calls++;if(action==6)clock_ms=dispatch_deadline;}
static void mcm_exception(void){assert(0);}
static void mcm_cancel_job(void){mcm_cancels++;}
static void ui_language(void){language_calls++;}
static void ui_execute(void){ui_calls++;}
static void ui_exception(void){assert(0);}
static void ui_cancel_job(void){ui_cancels++;}
static int native_process_call(U owner,U fn,void*args);
static void original_tick(U engine,float dt,unsigned char idle){
 assert(engine==expected_engine&&dt==0.25f&&idle==7);originals++;
 if(action==1)request_ticket=ticket_next(request_ticket); /* replace ticket while original runs */
 if(action==2)clock_ms=dispatch_queue_deadline;
 if(action==3)context_ok=0;
}
'''
callback_checks=r'''
static int native_process_call(U owner,U fn,void*args){
 assert(ticket_state(request_ticket)==TICKET_RUNNING&&originals==1);
 if(owner==rank_pawn.obj&&fn==rank_fn.obj){
  reads++;*(unsigned char*)args=(unsigned char)current_rank;
  if(action==4&&reads==1)clock_ms=dispatch_deadline;
  return read_ok;
 }
 assert(owner==command_cdo&&fn==command_fn.obj);
 RankCommand*a=(RankCommand*)args;
 assert(a->context==rank_pc.obj&&!a->player&&a->command.num==a->command.cap&&a->command.num>1&&a->command.num<=40);
 for(int i=0;i<a->command.num;i++)assert(a->command.data[i]==commands[queued_target][i]);
 commands_sent++;
 if(command_success)current_rank=queued_target;
 if(action==5)context_ok=0;
 return command_success;
}
static void reset_callback(void){
 request_ticket=ticket_next(0);tick_original=(U)&original_tick;
 clock_ms=100;dispatch_deadline=dispatch_queue_deadline=3000;
 queued_mcm=queued_language=queued_ui=queued_rank_probe=queued_rank_allowed=1;queued_target=3;
 context_ok=rank_ok=read_ok=command_ok_value=command_success=source_ok=valid_engine=1;current_rank=1;action=0;
 originals=reads=commands_sent=ends=mcm_calls=language_calls=ui_calls=mcm_cancels=ui_cancels=deferred=0;
 result_rank=result_before=result_code=-99;result_command=tick_calls=result_thread=0;dispatch_finished_at=0;expected_engine=rank_engine.obj;
}
static void call(void){rank_tick(expected_engine,0.25f,7);assert(originals==1);}
static void completed(void){assert(ticket_state(request_ticket)==TICKET_DONE&&ends==1&&tick_calls==1&&result_thread==123&&dispatch_finished_at==clock_ms);}
int main(void){
 reset_callback();call();completed();
 assert(result_code==0&&result_rank==3&&result_before==1&&result_command==1&&reads==2&&commands_sent==1&&mcm_calls==1&&language_calls==1&&ui_calls==1);
 reset_callback();queued_rank_allowed=0;call();completed();
 assert(result_code==0&&result_rank==1&&reads==1&&!commands_sent&&mcm_calls==1);
 reset_callback();action=1;U old=request_ticket;call();
 assert(request_ticket==ticket_next(old)&&!reads&&!ends&&!tick_calls&&!mcm_calls);
 reset_callback();request_ticket=ticket_phase(request_ticket,TICKET_IDLE);call();
 assert(!reads&&!ends&&!mcm_calls&&ticket_state(request_ticket)==TICKET_IDLE);
 reset_callback();expected_engine=11;call();
 assert(ticket_state(request_ticket)==TICKET_QUEUED&&!reads&&!ends&&!mcm_calls);
 for(int f=2;f<=3;f++){reset_callback();action=f;call();assert(ticket_state(request_ticket)==TICKET_ABORTED&&ends==1&&!reads&&!tick_calls&&!mcm_calls);}
 reset_callback();valid_engine=0;call();assert(ticket_state(request_ticket)==TICKET_ABORTED&&ends==1&&!reads);
 reset_callback();source_ok=0;call();completed();assert(result_code==0&&result_rank==1&&!commands_sent&&reads==1);
 reset_callback();current_rank=255;call();completed();assert(result_code==2&&!commands_sent&&reads==1);
 reset_callback();read_ok=0;call();completed();assert(result_code==2&&!commands_sent&&reads==1);
 reset_callback();command_success=0;call();completed();assert(result_code==2&&commands_sent==1&&reads==1);
 reset_callback();action=4;call();completed();assert(!commands_sent&&reads==1&&!mcm_calls&&!language_calls&&!ui_calls&&deferred==7);
 reset_callback();action=5;call();completed();assert(commands_sent==1&&reads==1&&result_code==2&&!mcm_calls&&!ui_calls&&deferred==7);
 reset_callback();action=6;call();completed();assert(mcm_calls==1&&!language_calls&&!ui_calls&&deferred==6);
 puts("PASS actual rank_tick: original arguments, stale generation, wrong engine, abort, read/query/command confirmation, deadline and follow-up gates");
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
 c=Path(tmp)/"callback.c";exe=Path(tmp)/"callback"
 c.write_text(callback_mock+callback_args+body+callback+callback_checks)
 subprocess.run(["clang","-O1","-g","-fshort-wchar","-fsanitize=address,undefined","-I",str(root),str(c),"-o",str(exe)],check=True)
 subprocess.run([str(exe)],check=True)
