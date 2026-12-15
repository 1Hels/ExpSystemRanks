#!/usr/bin/env python3
"""Actual old waiting branch and candidate raw overrun sampling with mocked read boundaries.
No claim of engine recovery, FName/ProcessEvent safety, or game timing."""
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).parent
s=(root/"probe.c").read_text()
body=s[s.index("static void worker_overrun_sample("):s.index("static D worker_body(")]
assert "if(!dispatch_worker_idle(hook_installed)){worker_overrun_sample(&load,GetTickCount64());Sleep(100);continue;}" in s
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
static U bound=17,boundcls=1,bounditem=2;
static D boundserial=3,boundindex=4,pending_count;
static unsigned samples,deaths,holds,context_lost_after_death;
static void str(const char*s){(void)s;}
static void settings_status_publish(int v){assert(!v);}
static int load_player_ready(void){return context;}
static int valid_binding(Binding b){return b.obj==bound&&b.serial==boundserial&&binding_valid;}
static void hold_xp(const char*s){(void)s;hold=1;holds++;exported=1;pending_count=0;}
static void death_poll_worker(void){deaths++;if(context_lost_after_death)context=0;}
static U perf_clock(void){return 1;}
enum{PERF_DEATH,PERF_STATS};
static void perf_finish(unsigned i,U x){(void)i;(void)x;}
static void stats(U o,D serial){assert(o==bound&&serial==boundserial&&auto_mode);samples++;exported=2;}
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
candidate=mock+body+r'''
int main(void){
 LoadSchedule load={0};worker_overrun_sample(&load,2999);assert(!samples&&!dispatch_degraded);
 request_ticket=TICKET_QUEUED;worker_overrun_sample(&load,4000);assert(!samples&&!dispatch_degraded);
 request_ticket=TICKET_RUNNING;worker_overrun_sample(&load,4000);
 assert(samples==1&&deaths==1&&dispatch_degraded&&last_actual_rank==-1&&exported==2&&!auto_mode);
 worker_overrun_sample(&load,5999);assert(samples==1);
 worker_overrun_sample(&load,6000);assert(samples==2);
 binding_valid=0;worker_overrun_sample(&load,8000);assert(samples==2&&holds==1&&hold&&!death_binding.ready);
 binding_valid=1;context=0;worker_overrun_sample(&load,10000);assert(samples==2&&holds==2);
 context=1;context_lost_after_death=1;worker_overrun_sample(&load,12000);assert(samples==2&&holds==3);
 request_ticket=TICKET_DONE;context=1;worker_overrun_sample(&load,20000);assert(samples==2);
 assert(ticket_state(request_ticket)==TICKET_DONE&&hook_installed==DISPATCH_IN_FLIGHT);
 puts("PASS actual overrun sampling: deadline, pacing, invalid context/binding, no cancel or claim, completion boundary");
}
'''
with tempfile.TemporaryDirectory() as tmp:
 for label,code in (("baseline",baseline),("candidate",candidate)):
  c=Path(tmp)/(label+".c");exe=Path(tmp)/label;c.write_text(code)
  subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined","-I",str(root),str(c),"-o",str(exe)],check=True)
  subprocess.run([str(exe)],check=True)
