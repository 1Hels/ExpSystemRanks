#!/usr/bin/env python3
"""Actual prior/current dispatch payload admission.
A fresh MCM observation in the same job must precede any rank write;
read-only rank probe and UI work remain admitted."""
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).parent
d=(root/"dispatch.inc").read_text()
body=d[d.index(" sync_analytics=(Binding){bound"):d.index("\n dispatch_install_prepared(original,now);")]
mock=r'''
#include <assert.h>
#include <stdio.h>
typedef unsigned long long U;typedef unsigned D;
typedef struct {U obj,cls,item;D serial,index,size;} Binding;
static U bound=1,boundcls=2,bounditem=3,tick_original,original=7;
static D boundserial=4,boundindex=5,queued_target,queued_generation,committed_generation=2,tick_calls;
static Binding sync_analytics,sync_managers[3],managers[3];
static int queued_rank_allowed,queued_rank_probe=1,queued_mcm,queued_ui,result_code,result_rank;
static int mcm_pending,rank_ok=1,command_valid=1,ui_pending=1;
static int rank_function_ok(void){return rank_ok;}
static int command_ok(void){return command_valid;}
static D desired_rank(void){return 3;}
static int mcm_prepare_job(void){return mcm_pending;}
static int ui_prepare_job(void){return ui_pending;}
'''
checks=r'''
int main(void){
 mcm_pending=1;prepare();
 assert(queued_rank_probe&&queued_mcm&&queued_ui&&queued_target==3&&queued_generation==2);
#ifdef BASELINE
 assert(queued_rank_allowed);
 puts("BASELINE NEGATIVE REPRO: rank write admitted before same-job MCM validation");
#else
 assert(!queued_rank_allowed);
 mcm_pending=0;prepare();assert(queued_rank_allowed&&!queued_mcm&&queued_ui);
 rank_ok=0;prepare();assert(!queued_rank_allowed);
 rank_ok=1;command_valid=0;prepare();assert(!queued_rank_allowed);
 command_valid=1;queued_rank_probe=0;prepare();assert(!queued_rank_allowed&&queued_ui);
 queued_rank_probe=1;mcm_pending=1;committed_generation=9;prepare();assert(!queued_rank_allowed&&queued_generation==9);
 mcm_pending=0;prepare();assert(queued_rank_allowed&&queued_generation==9);
 puts("PASS actual dispatch payload: defer rank mutation for same-job MCM validation, preserve query/UI and subsequent valid write admission");
#endif
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
    for label,source in (("baseline",(root/"test_rank_mcm_order_baseline.inc").read_text()),("candidate",body)):
        c=Path(tmp)/(label+".c");exe=Path(tmp)/label
        c.write_text(mock+"static void prepare(void){\n"+source+"\n}\n"+checks)
        subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined",*(["-DBASELINE"] if label=="baseline" else []),str(c),"-o",str(exe)],check=True)
        subprocess.run([str(exe)],check=True)
