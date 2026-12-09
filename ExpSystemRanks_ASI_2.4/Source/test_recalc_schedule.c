#include <assert.h>
#include <stdio.h>
#include "recalc_schedule.h"
int main(void){
 RecalcSchedule s={0};
 assert(recalc_interval(&s,0,0)==20);
 assert(recalc_interval(&s,1,0)==3);
 for(unsigned i=0;i<12;i++){assert(recalc_interval(&s,1,0)==3);recalc_attempt(&s,1,0);}
 assert(recalc_interval(&s,1,0)==20);
 assert(recalc_interval(&s,2,1)==3);
 recalc_attempt(&s,2,1);
 assert(recalc_interval(&s,2,2)==20);
 assert(recalc_interval(&s,3,2)==3);
 puts("PASS MCM expedited recalculation, bounded retries, generation reset and normal cadence");
}
