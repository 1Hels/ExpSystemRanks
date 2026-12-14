#include <assert.h>
#include <stdio.h>
#include "dispatch_recovery.h"
#include "recovery_schedule.h"
int main(void){
 assert(dispatch_worker_idle(DISPATCH_IDLE));
 assert(!dispatch_worker_idle(DISPATCH_IN_FLIGHT));
 assert(dispatch_worker_idle(DISPATCH_QUARANTINED));
 assert(!dispatch_can_install(DISPATCH_QUARANTINED));
 assert(dispatch_original_compatible(0,17));assert(dispatch_original_compatible(17,17));
 assert(!dispatch_original_compatible(17,18));assert(!dispatch_original_compatible(0,0));
 assert(dispatch_poll_action(1,2999,3000)==JOB_WAIT);
 assert(dispatch_poll_action(1,3000,3000)==JOB_CANCEL);
 assert(dispatch_poll_action(2,30000,3000)==JOB_RUNNING);
 assert(dispatch_poll_action(3,10,3000)==JOB_FINISHED);
 RecoverySchedule s={0};
 assert(dispatch_worker_idle(DISPATCH_QUARANTINED)&&recovery_due(&s,100,1,1));
 assert(!recovery_due(&s,101,1,1));
 puts("PASS dispatch quarantine, immutable original, wall-clock timeout, running job protection and independent recovery");
}
