#include <assert.h>
#include <stdio.h>
#include "tick_slot_policy.h"
int main(void){
 unsigned long long t[256]={0};
 t[97]=42;assert(tick_unique_index(t,256,42)==97);
 t[97]=0;t[111]=42;assert(tick_unique_index(t,256,42)==111);
 t[20]=42;assert(tick_unique_index(t,256,42)==-2);
 assert(tick_unique_index(t,256,43)==-1);
 assert(tick_unique_index(t,256,0)==-1);
 assert(tick_unique_index(t,20,42)==-1);
 puts("PASS dynamic Tick slot selection, relocation, ambiguity and bounded search");
}
