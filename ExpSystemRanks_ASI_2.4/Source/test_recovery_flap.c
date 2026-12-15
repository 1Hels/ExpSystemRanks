/* Exercise the exact historical and current production scheduling functions.
   No live-engine or wall-clock performance claim. */
#include <assert.h>
#include <stdio.h>
#ifdef PRIOR
#include "test_recovery_flap_baseline.h"
#else
#include "recovery_schedule.h"
#endif
int main(void){
 RecoverySchedule s={0};
 unsigned count=0;
 for(unsigned i=0;i<36000;i++){
  unsigned cause=(i&1)?1u:4u;
  if(recovery_due(&s,100ULL*i,cause,1))count++;
 }
#ifdef PRIOR
 assert(count==36000);
#else
 assert(count>=100&&count<=2402);
#endif
 printf("recovery cause flapping: %u admissions / 36000 polls\n",count);
 s=(RecoverySchedule){0};count=0;
 for(unsigned i=0;i<36000;i++){
  unsigned cause=(i&1)?1u:0u;
  if(recovery_due(&s,100ULL*i,cause,1))count++;
 }
#ifdef PRIOR
 assert(count==18000);
#else
 assert(count>=100&&count<=2402);
#endif
 printf("recovery cause clear/reappear: %u admissions / 36000 polls\n",count);
 s=(RecoverySchedule){0};count=0;
 for(unsigned i=0;i<36000;i++){
  if(recovery_due(&s,100ULL*i,1,i&1))count++;
 }
#ifdef PRIOR
 assert(count==36000);
#else
 assert(count>=100&&count<=2402);
#endif
 printf("recovery context flapping: %u admissions / 36000 polls\n",count);
#ifndef PRIOR
 s=(RecoverySchedule){0};
 assert(recovery_due(&s,100,1,1));
 assert(recovery_due(&s,200,2,1)); /* first useful expedited wake */
 assert(!recovery_due(&s,300,4,1));
 assert(!recovery_due(&s,400,0,1));
 assert(!recovery_due(&s,500,1,1)); /* no bypass after clear */
 assert(!recovery_due(&s,3199,1,1));
 assert(recovery_due(&s,3200,1,1)); /* deferred retry not lost */
 assert(!recovery_due(&s,3300,0,1));
 assert(recovery_due(&s,10000,1,1)); /* fresh failure after quiet */
 assert(!recovery_due(&s,10001,1,1));
#endif
 return 0;
}
