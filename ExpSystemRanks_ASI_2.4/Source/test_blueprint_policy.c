#include <assert.h>
#include <stdio.h>
#include "blueprint_policy.h"
int main(void){
 unsigned cat[]={203,290,202,200},found[]={202,203},bad[]={202,9},dup[]={202,202};
 assert(bp_subset(found,2,cat,4));
 assert(!bp_subset(bad,2,cat,4));
 assert(!bp_subset(dup,2,cat,4));
 assert(!bp_subset(cat,4,cat,4));
 assert(!bp_subset(found,0,cat,4));
 assert(bp_offset_valid(0x5d8,0x830));
 assert(!bp_offset_valid(0x5d9,0x830));
 assert(!bp_offset_valid(0x820,0x830));
 puts("PASS blueprint strict subset policy");
}
