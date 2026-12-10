#include <assert.h>
#include <stdio.h>
#include "dispatch_schedule.h"
int main(void){
 DispatchRankSchedule s={0};
 assert(dispatch_rank_due(&s,100,10,20,1,2,3,0));
 dispatch_rank_note(&s,100,10,20,1,2,3,1);
 assert(!dispatch_rank_due(&s,101,10,20,1,2,3,0));
 assert(dispatch_rank_due(&s,101,10,20,2,2,3,0));
 assert(dispatch_rank_due(&s,101,10,20,1,3,3,0));
 assert(dispatch_rank_due(&s,101,10,20,1,2,4,0));
 assert(dispatch_rank_due(&s,101,10,21,1,2,3,0));
 assert(dispatch_rank_due(&s,101,11,20,1,2,3,0));
 assert(dispatch_rank_due(&s,101,10,20,1,2,3,1));
 assert(dispatch_rank_due(&s,30100,10,20,1,2,3,0));
 for(unsigned i=0;i<4;i++){dispatch_rank_note(&s,40000,10,20,1,2,3,0);assert(s.deadline==(i<3?42000:70000));}
 dispatch_rank_note(&s,40000,10,20,1,3,3,0);assert(s.failures==1&&s.deadline==42000);
 dispatch_rank_note(&s,40000,10,20,1,3,3,1);assert(s.failures==0&&s.deadline==70000);
 assert(dispatch_language_delay(0)==2000&&dispatch_language_delay(1)==10000);
 puts("PASS dispatch cadence, rebind, change detection and failure recovery");return 0;
}
