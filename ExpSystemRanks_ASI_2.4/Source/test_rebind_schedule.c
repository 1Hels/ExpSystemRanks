#include <assert.h>
#include <stdio.h>
#include "rebind_schedule.h"
int main(void){
 RebindSchedule s={0};
 assert(!rebind_wake(&s,1,0,0));
 assert(rebind_wake(&s,0,1,0));
 /* Regression: pawn absent, death reader pending, XP held. */
 assert(rebind_delay(&s,0,1)==20);
 assert(!rebind_wake(&s,0,1,0));
 assert(rebind_delay(&s,0,1)==20);
 assert(rebind_delay(&s,0,1)==20);
 for(int i=0;i<100;i++)assert(rebind_delay(&s,0,1)==50);
 assert(rebind_delay(&s,1,1)==50&&!s.attempts);
 assert(rebind_wake(&s,1,0,1));
 assert(rebind_delay(&s,1,0)==300);
 /* Enter hold even when the previous controller is still valid. */
 assert(rebind_wake(&s,1,1,0));
 assert(!rebind_wake(&s,1,1,0));
 assert(rebind_delay(&s,0,1)==20);
 assert(rebind_wake(&s,1,0,1));
 assert(rebind_wake(&s,0,0,0));
 assert(rebind_delay(&s,0,0)==20);
 assert(rebind_delay(&s,0,0)==20);
 assert(rebind_delay(&s,0,0)==20);
 assert(rebind_delay(&s,0,0)==300);
 puts("rebind scheduling OK");return 0;
}
