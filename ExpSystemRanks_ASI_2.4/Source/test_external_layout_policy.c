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
 /* Dynamic mode: moved candidates need uniqueness, alignment and two stable confirmations; no reference fallback. */
 assert(external_offset_ex(&p,0,1,0,1)==0);
 assert(!external_observe_ex(&p,2,0x3a0,1,0x190,0,0)&&!p.active);
 assert(!external_observe_ex(&p,1,0x3a1,1,0x190,0,0)&&!p.active);
 assert(!external_observe_ex(&p,1,0x3a0,1,0x190,0,0)&&!p.active);
 assert(external_observe_ex(&p,1,0x3a0,1,0x190,0,0));
 assert(p.active&&p.quest==0x3a0&&p.map==0x190);
 assert(external_offset_ex(&p,0,1,0,1)==0x3a0&&external_offset_ex(&p,1,1,0,1)==0x190);
 assert(external_offset_ex(&p,0,0,0,1)==0);
 assert(!external_observe_ex(&p,1,0x3a8,1,0x190,1,0)&&!p.active);
 puts("external layout policy OK: known reference and confirmed dynamic-only offsets");return 0;
}
