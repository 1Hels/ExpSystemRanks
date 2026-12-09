#include <assert.h>
#include <stdio.h>
#include "partial_layout_policy.h"
int main(void){
 assert(esr_partial_mode(2,0,0,0,0)==2); /* empty known save */
 assert(!esr_partial_mode(2,0,1,0,0));
 assert(!esr_partial_mode(2,0,0,1,0));
 assert(!esr_partial_mode(1,1,1,1,0));
 assert(esr_partial_mode(1,1,1,1,1)==1);
 assert(!esr_partial_mode(0,1,1,1,1)); /* unknown manager ABI */
 puts("PASS partial layout gate");
}
