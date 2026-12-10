#include <assert.h>
#include <stdio.h>
#include "perf_policy.h"
int main(void){
 assert(perf_elapsed_us(100,250,1000000)==150);
 assert(perf_elapsed_us(100,1100,1000)==1000000);
 assert(perf_elapsed_us(100,101,3000000)==0);
 assert(perf_elapsed_us(100,99,1000)==0);
 assert(perf_elapsed_us(0,100,1000)==0);
 assert(perf_elapsed_us(100,1000,0)==0);
 assert(perf_elapsed_us(100,1000000100,1000000)==1000000000);
 PerfSample s={0};perf_add(&s,5);perf_add(&s,20);perf_add(&s,0);
 assert(s.count==3&&s.total==25&&s.max==20);
 puts("PASS profiler clock conversion and aggregation");
 return 0;
}
