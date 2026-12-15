#!/usr/bin/env python3
"""Compile the actual publish helper with a late-callback injection on slot swap."""
from pathlib import Path
import tempfile, subprocess
root=Path(__file__).parent
s=(root/"dispatch.inc").read_text()
body=s[s.index("static int dispatch_install_prepared("):s.index("static void dispatch_start(void){")]
mock=r'''
#include <assert.h>
#include <stdio.h>
#include "dispatch_recovery.h"
typedef unsigned long long U;
#include "dispatch_ticket.h"
static volatile U request_ticket;
static int hook_installed,dispatch_running_warned,dispatch_verbose;
static unsigned dispatch_failures,dispatch_queued,cancels,backoffs,attempts,early_claims;
static U dispatch_deadline,dispatch_queue_deadline,dispatch_queue_limit,dispatch_retry_at,clock_ms,dispatch_finished_at;
static int swap_ok;
static void rank_tick(void){}
static void str(const char*s){(void)s;}
static unsigned ui_cancels;
static void mcm_cancel_job(void){cancels++;}
static void ui_cancel_job(void){ui_cancels++;}
static void dispatch_backoff(U now){backoffs++;dispatch_retry_at=now+2000;}
static U GetTickCount64(void){return clock_ms;}
static int change_slot(U old,U replacement){
 assert(old==17&&replacement==(U)&rank_tick);attempts++;
 U observed=__atomic_load_n(&request_ticket,__ATOMIC_ACQUIRE);if(ticket_claim(&request_ticket,observed))early_claims++;
 return swap_ok;
}
'''
check=r'''
int main(void){
 clock_ms=100;swap_ok=0;
 assert(!dispatch_install_prepared(17,clock_ms));
 assert(ticket_state(request_ticket)==TICKET_IDLE&&hook_installed==DISPATCH_IDLE&&cancels==1&&ui_cancels==1&&backoffs==1&&!early_claims);
 clock_ms=5000;swap_ok=1;dispatch_failures=2;
 assert(dispatch_install_prepared(17,clock_ms));
 assert(dispatch_failures==2);
 assert(ticket_state(request_ticket)==TICKET_QUEUED&&hook_installed==DISPATCH_IN_FLIGHT&&dispatch_deadline==8000&&dispatch_queue_deadline==8000&&dispatch_queued==1&&!early_claims);
 U old=request_ticket;assert(ticket_claim(&request_ticket,old));
 assert(dispatch_poll_action(ticket_state(request_ticket),99999,dispatch_deadline)==JOB_RUNNING);
 request_ticket=ticket_phase(old,TICKET_IDLE);hook_installed=DISPATCH_IDLE;clock_ms=10000;
 assert(dispatch_install_prepared(17,clock_ms));assert(request_ticket!=old);
 assert(!ticket_claim(&request_ticket,old));assert(ticket_claim(&request_ticket,request_ticket));
 puts("PASS actual dispatch publication: failed swap and early callback cannot claim unpublished job");
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
    c=Path(tmp)/"test.c"; exe=Path(tmp)/"test"
    c.write_text(mock+"\n"+body+"\n"+check)
    subprocess.run(["clang","-Wall","-Wextra","-Werror","-fsanitize=address,undefined","-I",str(root.resolve()),str(c),"-o",str(exe)],check=True)
    subprocess.run([str(exe)],check=True)


# Replay the real page protection / CAS operation with the actual admission
# function. A successful CAS must not conceal a failed protection restoration.
# On uncertainty the pointer may still be installed; no job may be published.
slot_body=s[s.index("static int change_slot("):s.index("static __attribute__((unused)) void dispatch_reset_candidates(")]
protect_mock=mock[:mock.index("static int change_slot(")]+r'''
typedef unsigned D;
static U slot_value,tick_slot;
static unsigned protect_calls,protect_fail,inject_conflict;
static U q(U a){assert(a==(U)&slot_value);return slot_value;}
static int VirtualProtect(void*p,U n,D mode,D*old){
 assert(p==(void*)&slot_value&&n==8);
 protect_calls++;
 if(protect_calls==1){assert(mode==4);*old=0x20;if(inject_conflict)slot_value=19;}
 else {assert(protect_calls==2&&mode==0x20);*old=4;}
 return protect_calls!=protect_fail;
}
static void reset_protection(unsigned f,int conflict){
 request_ticket=0;hook_installed=DISPATCH_IDLE;dispatch_failures=dispatch_queued=cancels=ui_cancels=backoffs=0;
 tick_slot=(U)&slot_value;slot_value=17;protect_calls=0;protect_fail=f;inject_conflict=conflict;clock_ms=1000;
}
'''
protect_checks=r'''
int main(void){
 reset_protection(2,0);
#ifdef PRIOR_PROTECT
 assert(dispatch_install_prepared(17,clock_ms));
 assert(slot_value==(U)&rank_tick&&ticket_state(request_ticket)==TICKET_QUEUED);
 assert(hook_installed==DISPATCH_IN_FLIGHT&&protect_calls==2);
 reset_protection(2,1);assert(!dispatch_install_prepared(17,clock_ms));
 assert(hook_installed==DISPATCH_IDLE&&slot_value==19);
 puts("BASELINE NEGATIVE REPRO: failed page-protection restoration still publishes or permits another dispatch");
#else
 assert(!dispatch_install_prepared(17,clock_ms));
 assert(slot_value==(U)&rank_tick&&ticket_state(request_ticket)==TICKET_IDLE&&!ticket_claim(&request_ticket,request_ticket));
 assert(hook_installed==DISPATCH_QUARANTINED&&protect_calls==2&&cancels==1&&ui_cancels==1&&!dispatch_queued);
 reset_protection(2,1);assert(!dispatch_install_prepared(17,clock_ms));
 assert(hook_installed==DISPATCH_QUARANTINED&&slot_value==19&&ticket_state(request_ticket)==TICKET_IDLE);
 reset_protection(1,0);assert(!dispatch_install_prepared(17,clock_ms));
 assert(hook_installed==DISPATCH_IDLE&&slot_value==17&&protect_calls==1&&backoffs==1);
 reset_protection(0,1);assert(!dispatch_install_prepared(17,clock_ms));
 assert(hook_installed==DISPATCH_IDLE&&slot_value==19&&protect_calls==2);
 reset_protection(0,0);assert(dispatch_install_prepared(17,clock_ms));
 assert(hook_installed==DISPATCH_IN_FLIGHT&&slot_value==(U)&rank_tick&&ticket_state(request_ticket)==TICKET_QUEUED);
 puts("PASS actual slot protection/CAS/admission: uncertain protection quarantined, ordinary failure retries, healthy publication");
#endif
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
 for label,source,flags in (("prior_protect",(root/"test_slot_protection_baseline.inc").read_text(),["-DPRIOR_PROTECT"]),("protect_candidate",slot_body+body,[])):
  c=Path(tmp)/(label+".c");exe=Path(tmp)/label
  c.write_text(protect_mock+source+protect_checks)
  subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined","-I",str(root),*flags,str(c),"-o",str(exe)],check=True)
  subprocess.run([str(exe)],check=True)
