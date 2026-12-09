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
 puts("PASS analytics probe scheduling");
}
