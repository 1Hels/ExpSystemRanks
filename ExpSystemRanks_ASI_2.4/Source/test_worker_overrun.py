#!/usr/bin/env python3
"""Actual old waiting branch and candidate raw overrun sampling with mocked read boundaries.
No claim of engine recovery, FName/ProcessEvent safety, or game timing."""
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).parent
s=(root/"probe.c").read_text()
body=s[s.index("static void worker_overrun_sample("):s.index("static D worker_body(")]
assert "if(!dispatch_worker_idle(hook_installed)){worker_overrun_sample(&load,&pending_export_next,GetTickCount64());Sleep(100);continue;}" in s
mock=r'''
#include <assert.h>
#include <stdio.h>
typedef unsigned long long U;typedef unsigned D;
#include "load_schedule.h"
#include "dispatch_recovery.h"
#include "dispatch_ticket.h"
typedef struct {U obj,cls,item;D serial,index,size;} Binding;
typedef struct {int ready;} DeathBinding;
static DeathBinding death_binding={1};
static int hook_installed=DISPATCH_IN_FLIGHT,dispatch_degraded,last_actual_rank=3,exported=2;
static U request_ticket=TICKET_RUNNING,dispatch_deadline=3000;
static int xp_have=1,hold,context=1,binding_valid=1,auto_mode;
static D settings_generation,committed_generation;
static U bound=17,boundcls=1,bounditem=2;
static D boundserial=3,boundindex=4,pending_count;
static unsigned samples,deaths,holds,context_lost_after_death,pending_attempts,write_failure,pending_only;
static unsigned binding_lost_after_death;
static U pending_export_next;
static unsigned short statepath[2]={1};
static void export_state(const U*f,int ready){assert(!f&&!ready);pending_attempts++;exported=write_failure?0:1;}
static void str(const char*s){(void)s;}
static void settings_status_publish(int v){assert(!v);}
static int load_player_ready(void){return context;}
static int valid_binding(Binding b){return b.obj==bound&&b.serial==boundserial&&binding_valid;}
static void hold_xp(const char*s){(void)s;hold=1;holds++;exported=1;pending_count=0;}
static void death_poll_worker(void){deaths++;if(context_lost_after_death)context=0;if(binding_lost_after_death)binding_valid=0;}
static U perf_clock(void){return 1;}
enum{PERF_DEATH,PERF_STATS};
static void perf_finish(unsigned i,U x){(void)i;(void)x;}
static void stats(U o,D serial){assert(o==bound&&serial==boundserial&&auto_mode);samples++;if(!pending_only)exported=2;}
'''
baseline=mock+r'''
static void Sleep(unsigned ms){assert(ms==100);}
int main(void){
 for(int i=0;i<5;i++){
'''+(root/"test_overrun_wait_baseline.inc").read_text()+r'''
  samples++;
 }
 assert(samples==0&&exported==2&&last_actual_rank==3);
 puts("BASELINE NEGATIVE REPRO: running callback prevents every XP worker iteration");
}
'''
helper=s[s.index("static void pending_export_retry("):s.index("static int new_player_context(void);")]
candidate=mock+helper+body+r'''
int main(void){
 LoadSchedule load={0};worker_overrun_sample(&load,&pending_export_next,2999);assert(!samples&&!dispatch_degraded);
 request_ticket=TICKET_QUEUED;worker_overrun_sample(&load,&pending_export_next,4000);assert(!samples&&!dispatch_degraded);
 request_ticket=TICKET_RUNNING;worker_overrun_sample(&load,&pending_export_next,4000);
 assert(samples==1&&deaths==1&&dispatch_degraded&&last_actual_rank==-1&&exported==2&&!auto_mode);
 worker_overrun_sample(&load,&pending_export_next,5999);assert(samples==1);
 worker_overrun_sample(&load,&pending_export_next,6000);assert(samples==2);
 binding_valid=0;worker_overrun_sample(&load,&pending_export_next,8000);assert(samples==2&&holds==1&&hold&&!death_binding.ready);
 binding_valid=1;context=0;worker_overrun_sample(&load,&pending_export_next,10000);assert(samples==2&&holds==2);
 context=1;context_lost_after_death=1;worker_overrun_sample(&load,&pending_export_next,12000);assert(samples==2&&holds==3);
 request_ticket=TICKET_DONE;context=1;worker_overrun_sample(&load,&pending_export_next,20000);assert(samples==2);
 assert(ticket_state(request_ticket)==TICKET_DONE&&hook_installed==DISPATCH_IN_FLIGHT);
 puts("PASS actual overrun sampling: deadline, pacing, invalid context/binding, no cancel or claim, completion boundary");
}
'''
with tempfile.TemporaryDirectory() as tmp:
 for label,code in (("baseline",baseline),("candidate",candidate)):
  c=Path(tmp)/(label+".c");exe=Path(tmp)/label;c.write_text(code)
  subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined","-I",str(root),str(c),"-o",str(exe)],check=True)
  subprocess.run([str(exe)],check=True)

retry_checks=r'''
int main(void){
 LoadSchedule load={0};xp_have=hold=pending_only=1;exported=0;write_failure=1;dispatch_degraded=1;
 for(unsigned i=0;i<36000;i++){
  U now=3000+100ULL*i;
#ifdef PRIOR_RETRY
  worker_overrun_sample(&load,now);
#else
  worker_overrun_sample(&load,&pending_export_next,now);
#endif
  assert(exported==0&&ticket_state(request_ticket)==TICKET_RUNNING);
 }
#ifdef PRIOR_RETRY
 assert(!pending_attempts&&samples>0);
 puts("BASELINE NEGATIVE REPRO: running overrun never retries failed pending export while samples remain pending");
#else
 assert(pending_attempts==1800&&samples>0);
 write_failure=0;worker_overrun_sample(&load,&pending_export_next,3603000);
 assert(exported==1&&pending_attempts==1801);
 worker_overrun_sample(&load,&pending_export_next,3605000);assert(pending_attempts==1801);
 xp_have=1;hold=0;exported=0;worker_overrun_sample(&load,&pending_export_next,3607000);assert(pending_attempts==1801);
 assert(ticket_state(request_ticket)==TICKET_RUNNING&&hook_installed==DISPATCH_IN_FLIGHT);
 puts("PASS actual overrun pending publication retry: bounded 1800/36000 polls, recovery, no ready overwrite or callback cancellation");
#endif
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
 for label,source in (("prior_retry",(root/"test_overrun_pending_baseline.inc").read_text()),("retry_candidate",body)):
  c=Path(tmp)/(label+".c");exe=Path(tmp)/label
  c.write_text(mock+(helper if label=="retry_candidate" else "")+source+retry_checks)
  subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined","-I",str(root),*(["-DPRIOR_RETRY"] if label=="prior_retry" else []),str(c),"-o",str(exe)],check=True)
  subprocess.run([str(exe)],check=True)


# Reproduce the analytics owner disappearing while the death reader runs.
# The historical prefix is copied verbatim from 98cbc520e15b9ea51e44e4ba3afe4e534d67b9b4.
binding_checks=r'''
int main(void){
 LoadSchedule load={0};binding_lost_after_death=1;
 worker_overrun_sample(&load,&pending_export_next,4000);
 assert(deaths==1&&ticket_state(request_ticket)==TICKET_RUNNING);
#ifdef PRIOR_BINDING
 assert(samples==1&&!holds&&!hold);
 puts("BASELINE NEGATIVE REPRO: overrun enters stats after analytics binding disappears during death read");
#else
 assert(samples==0&&holds==1&&hold&&!death_binding.ready&&!auto_mode);
 binding_lost_after_death=0;binding_valid=1;context=1;
 worker_overrun_sample(&load,&pending_export_next,6000);
 assert(deaths==2&&samples==1&&ticket_state(request_ticket)==TICKET_RUNNING&&!auto_mode);
 puts("PASS actual overrun analytics binding recheck after death read, healthy retry");
#endif
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
 for label,source in (("prior_binding",(root/"test_overrun_binding_baseline.inc").read_text()),("binding_candidate",body)):
  c=Path(tmp)/(label+".c");exe=Path(tmp)/label
  c.write_text(mock+helper+source+binding_checks)
  subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined","-I",str(root),*(["-DPRIOR_BINDING"] if label=="prior_binding" else []),str(c),"-o",str(exe)],check=True)
  subprocess.run([str(exe)],check=True)


# A transient context loss between due samples must not preserve a ready
# publication or a partial confirmation. Exact parent overrun function.
continuity_checks=r'''
int main(void){
 LoadSchedule load={0};
 worker_overrun_sample(&load,&pending_export_next,4000);
 assert(samples==1&&deaths==1&&!hold&&exported==2);
 context=0;worker_overrun_sample(&load,&pending_export_next,4100);
#ifdef PRIOR_CONTINUITY
 assert(!hold&&exported==2&&death_binding.ready&&!holds);
#else
 assert(hold&&exported==1&&!death_binding.ready&&holds==1);
#endif
 assert(samples==1&&deaths==1);
 context=1;worker_overrun_sample(&load,&pending_export_next,4200);
 assert(samples==1&&deaths==1);
 /* Independently inject an interrupted partial confirmation. */
 load=(LoadSchedule){0};load.sampled=1;load.last_sample=8000;load.next=8500;
 hold=1;pending_count=2;death_binding.ready=1;exported=1;holds=0;
 context=0;worker_overrun_sample(&load,&pending_export_next,8100);
#ifdef PRIOR_CONTINUITY
 assert(pending_count==2&&death_binding.ready&&!holds);
 puts("BASELINE NEGATIVE REPRO: inter-sample context loss preserves ready XP or partial confirmation");
#else
 assert(!pending_count&&!death_binding.ready&&holds==1&&hold);
 worker_overrun_sample(&load,&pending_export_next,8200);
 assert(holds==1); /* repeated unavailable polls do not repeat hold */
 context=1;worker_overrun_sample(&load,&pending_export_next,8500);
 assert(samples==1&&deaths==1); /* recovery cannot bypass the next paced deadline */
 worker_overrun_sample(&load,&pending_export_next,9000);
 assert(samples==2&&deaths==2&&!auto_mode);
 puts("PASS actual overrun inter-sample context loss invalidates publication and partial confirmation, paced recovery");
#endif
 assert(ticket_state(request_ticket)==TICKET_RUNNING&&hook_installed==DISPATCH_IN_FLIGHT);
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
 for label,source in (("prior_continuity",(root/"test_overrun_continuity_baseline.inc").read_text()),("continuity_candidate",body)):
  c=Path(tmp)/(label+".c");exe=Path(tmp)/label
  c.write_text(mock+helper+source+continuity_checks)
  subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined","-I",str(root),*(["-DPRIOR_CONTINUITY"] if label=="prior_continuity" else []),str(c),"-o",str(exe)],check=True)
  subprocess.run([str(exe)],check=True)
