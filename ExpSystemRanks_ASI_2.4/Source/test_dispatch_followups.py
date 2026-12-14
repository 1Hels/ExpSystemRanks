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
