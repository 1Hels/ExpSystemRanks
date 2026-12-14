#include <assert.h>
#include <stdio.h>
#include "load_schedule.h"
int main(void){
 LoadSchedule s={0};
 assert(load_interval(&s,100,1,0,0,20)==2000);
 assert(load_interval(&s,1000,1,1,0,20)==500);
 assert(load_due(&s,1000,500));assert(!load_due(&s,1499,500));assert(load_due(&s,1500,500));assert(load_due(&s,2000,500));assert(load_due(&s,2500,500));
 assert(load_interval(&s,13001,1,1,0,20)==2000);
 assert(load_interval(&s,14000,1,1,1,20)==500);
 assert(load_interval(&s,15999,1,1,1,20)==500);
 assert(load_interval(&s,16000,1,1,1,20)==2000);
 assert(load_interval(&s,3601000,1,1,1,20)==2000);
 assert(load_interval(&s,14500,0,1,0,20)==2000);
 assert(load_interval(&s,15000,0,1,0,3)==300);
 assert(load_interval(&s,16000,1,0,0,20)==2000);
 assert(load_interval(&s,17000,1,1,0,20)==500);
 assert(load_interval(&s,29001,1,1,0,20)==2000);
 assert(load_scan_interval(1,1,1)==3000);assert(load_scan_interval(0,1,1)==5000);assert(load_scan_interval(0,0,1)==16000);
 puts("PASS load-aware bounded fast XP scheduling, four paced samples, reload and normal cadence");
}
