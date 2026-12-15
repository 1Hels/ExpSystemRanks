/* Exact production helpers with the worker's context-wake assignment.
   Synthetic time; not a measured runtime performance test. */
#include <assert.h>
#include <stdio.h>
#ifdef PRIOR
#include "test_load_flap_baseline.h"
#else
#include "load_schedule.h"
#endif
int main(void){
 LoadSchedule s={0};
 unsigned count=0,late_fast=0;
 int previous_context=0;
 for(unsigned i=0;i<36000;i++){
  unsigned long long now=100ULL*i;int context=(i&1)!=0;
  if(context&&!previous_context)s.next=0; /* worker's explicit wake */
  previous_context=context;
  unsigned interval=load_interval(&s,now,1,context,1,20);
  if(now>=15100&&interval==500)late_fast++;
  if(context&&load_due(&s,now,interval))count++;
 }
#ifdef PRIOR
 assert(count==18000&&late_fast>17000);
#else
 assert(count>=1700&&count<=1900&&!late_fast);
#endif
 printf("continuous pending + context flapping: %u samples, %u late fast polls\n",count,late_fast);
#ifndef PRIOR
 s=(LoadSchedule){0};
 assert(load_interval(&s,100,1,0,0,20)==2000);
 assert(load_interval(&s,200,1,1,0,20)==500);
 assert(load_due(&s,200,500));
 s.next=0;assert(!load_due(&s,300,500)&&s.next==700);
 assert(load_due(&s,700,500));
 assert(load_interval(&s,12200,1,1,1,20)==500);
 assert(load_interval(&s,15200,1,1,1,20)==2000);
 assert(load_interval(&s,15300,0,1,0,20)==2000);
 assert(load_interval(&s,15400,1,1,0,20)==500); /* committed -> fresh pending */
 assert(load_due(&s,15400,500));
 s.next=0;assert(!load_due(&s,15401,300)&&s.next==15700);
 assert(load_due(&s,15700,300)); /* expedited MCM cadence preserved */
#endif
 return 0;
}
