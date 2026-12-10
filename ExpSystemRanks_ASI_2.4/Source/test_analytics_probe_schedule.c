#include <assert.h>
#include <stdio.h>
#include "analytics_probe_schedule.h"
int main(void){
 assert(analytics_probe_ready(1,0,0));
 assert(!analytics_probe_ready(1,2,0));
 assert(analytics_probe_ready(1,2,1));
 assert(analytics_probe_ready(0,0,0));
 assert(analytics_extra_ready(1,1,0,0));
 assert(!analytics_extra_ready(2,1,0,0));
 assert(!analytics_extra_ready(1,0,0,0));
 assert(!analytics_extra_ready(1,1,1,0));
 assert(!analytics_extra_ready(1,1,0,1));
 unsigned misses=0;
 assert(analytics_retry_ms(&misses,0)==2000);
 assert(analytics_retry_ms(&misses,0)==4000);
 assert(analytics_retry_ms(&misses,0)==8000);
 assert(analytics_retry_ms(&misses,0)==16000);
 assert(analytics_retry_ms(&misses,0)==30000);
 assert(analytics_retry_ms(&misses,0)==30000);
 assert(analytics_retry_ms(&misses,1)==2000&&misses==0);
 assert(analytics_retry_ms(&misses,0)==2000);
 puts("PASS analytics probe scheduling");
}
