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
