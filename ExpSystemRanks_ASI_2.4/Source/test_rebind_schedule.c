#include <assert.h>
#include <stdio.h>
#include "rebind_schedule.h"
int main(void){
 RebindSchedule s={0};
 assert(!rebind_wake(&s,1,0));
 assert(rebind_wake(&s,0,0));
 assert(rebind_delay(&s,0,1)==300);
 assert(rebind_wake(&s,0,1));
 assert(rebind_delay(&s,0,0)==20);
 assert(!rebind_wake(&s,0,0));
 assert(rebind_delay(&s,0,0)==20);
 assert(rebind_delay(&s,0,0)==20);
 assert(rebind_delay(&s,0,0)==300);
 assert(rebind_delay(&s,1,0)==300&&!s.attempts);
 assert(!rebind_wake(&s,1,0));
 assert(rebind_wake(&s,0,0));
 assert(rebind_delay(&s,0,0)==20);
 puts("rebind scheduling OK");return 0;
}
