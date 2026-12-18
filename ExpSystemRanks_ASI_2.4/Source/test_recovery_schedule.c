#include <assert.h>
#include <stdio.h>
#include "recovery_schedule.h"
int main(void){
 RecoverySchedule s={0};
 assert(recovery_due(&s,100,1,0));assert(s.next==5100);
 assert(!recovery_due(&s,5099,1,0));
 assert(recovery_due(&s,5100,1,0));assert(s.next==15100);
 assert(recovery_due(&s,6000,1,1));assert(s.next==9000);
 assert(!recovery_due(&s,8999,1,1));assert(recovery_due(&s,9000,1,1));
 assert(manager_recovery_cause(0,0,8)==4);
 assert(recovery_due(&s,10000,4,1));assert(s.next==13000);
 assert(recovery_due(&s,13000,4,1));assert(s.next==19000);
 assert(recovery_due(&s,19000,4,1));assert(s.next==31000);
 assert(recovery_due(&s,31000,4,1));assert(s.next==55000);
 assert(recovery_due(&s,55000,4,1));assert(s.next==85000);
 assert(recovery_due(&s,85000,4,1));assert(s.next==115000);
 assert(!recovery_due(&s,86000,0,1));assert(!s.next);
 assert(recovery_due(&s,86001,manager_recovery_cause(0,3,0),1));
 RecoverySchedule m={0};assert(recovery_due(&m,100,1,1));assert(!recovery_due(&m,101,1,1));
 assert(!recovery_due(&m,200,0,1));assert(recovery_due(&m,201,1,1));
 RecoverySchedule e={0};
 assert(recovery_expedite(&e,100,1,0));assert(e.next==100&&e.wake_after==3100);
 assert(!recovery_expedite(&e,200,1,0));assert(e.next==100);
 assert(recovery_due(&e,100,1,0));assert(e.next==5100);
 assert(recovery_due(&e,5100,1,0));assert(e.next==15100);
 assert(recovery_expedite(&e,9000,1,0));assert(e.next==9000&&e.delay==0&&e.wake_after==12000);
 assert(!recovery_expedite(&e,10000,1,0));assert(e.next==9000);
 assert(recovery_due(&e,9000,1,0));assert(e.next==14000);
 assert(!recovery_expedite(&e,10000,0,0));
 puts("PASS independent manager/MCM recovery, context wake, bounded backoff and rate-limited expedite");
}
