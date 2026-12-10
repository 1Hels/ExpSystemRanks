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
 unsigned long long ref[]={1,2,42,4},clone[]={1,2,42,4};
 assert(tick_clone_matches(ref,clone,4,2));
 clone[2]=43;assert(!tick_clone_matches(ref,clone,4,2));
 clone[2]=42;clone[0]=0;assert(!tick_clone_matches(ref,clone,4,2));
 assert(!tick_clone_matches(ref,clone,0,0));
 assert(!tick_clone_matches(ref,clone,4,4));
 TickCache c={.engine=10,.cls=11,.item=12,.vt=13,.entry=42,.expires=1000,.serial=7,.count=4,.index=2,.slots={1,2,42,4}};
 unsigned long long live[]={1,2,42,4};
 assert(tick_cache_identity(&c,10,11,12,7,13,42,999));
 assert(!tick_cache_identity(&c,10,11,12,7,13,42,1000));
 assert(!tick_cache_identity(&c,10,11,12,8,13,42,999));
 assert(!tick_cache_identity(&c,10,11,12,7,14,42,999));
 assert(!tick_cache_identity(&c,10,11,99,7,13,42,999));
 assert(!tick_cache_identity(&c,10,99,12,7,13,42,999));
 assert(!tick_cache_identity(&c,99,11,12,7,13,42,999));
 assert(tick_cache_values(&c,live,4));
 live[0]=42;assert(!tick_cache_values(&c,live,4));
 live[0]=1;live[2]=43;assert(!tick_cache_values(&c,live,4));
 live[2]=42;assert(!tick_cache_values(&c,live,3));
 c.index=4;assert(!tick_cache_values(&c,live,4));
 puts("PASS dynamic Tick slot selection, relocation, ambiguity and bounded search");
}
