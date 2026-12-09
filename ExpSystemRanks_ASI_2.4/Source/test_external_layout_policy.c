#include <assert.h>
#include <stdio.h>
#include "external_layout_policy.h"
int main(void){
 ExternalLayout p={0};
 assert(external_offset(&p,0,0,1)==0x398);
 assert(external_offset(&p,1,0,0)==0);
 assert(!external_observe(&p,1,0x398,1,0x180,1));
 assert(external_observe(&p,1,0x398,1,0x180,1));
 assert(p.active&&external_offset(&p,1,1,1)==0x180);
 assert(external_offset(&p,0,0,1)==0x398);
 assert(!external_observe(&p,2,0x398,1,0x180,1)&&!p.active);
 assert(!external_observe(&p,1,0x390,1,0x180,1));
 assert(!external_observe(&p,1,0x398,1,0x180,0));
 assert(!external_observe(&p,1,0x398,1,0x180,1));
 external_reset(&p);assert(!p.active&&!p.confirmations);
 puts("external layout policy OK");return 0;
}
