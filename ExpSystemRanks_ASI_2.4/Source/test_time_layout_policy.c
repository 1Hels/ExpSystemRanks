#include <assert.h>
#include <stdio.h>
#include <math.h>
#include "time_layout_policy.h"
int main(void){
 TimeLayout p={0};
 assert(time_field_bounds(0x260,0x190));
 assert(time_field_bounds(0x138,0xa8));
 assert(!time_field_bounds(0,0)&&!time_field_bounds(0x138,0x138));
 assert(!time_field_bounds(0x138,0xa9));
 assert(time_float_valid(0)&&time_float_valid(170000));
 assert(!time_float_valid(NAN)&&!time_float_valid(INFINITY)&&!time_float_valid(-1));
 assert(!time_observe(&p,0x190,1,0x190,1));
 assert(time_observe(&p,0x190,1,0x190,1));
 assert(time_offset(&p,0x190,1,1)==0x190);
 assert(time_offset(&p,0x190,0,1)==0);
 assert(time_offset_ex(&p,0x190,1,1,0)==0x190);
 assert(time_offset_ex(&p,0x190,0,1,1)==0x190);
 assert(time_offset_ex(&p,0x190,0,0,1)==0);
 assert(!time_observe(&p,0x190,2,0x190,1)&&!p.active);
 assert(time_offset_ex(&p,0x190,0,1,1)==0&&time_offset_ex(&p,0x190,1,1,0)==0x190);
 assert(!time_observe(&p,0x190,1,0x194,1));
 assert(!time_observe(&p,0x190,1,0x190,0));
 puts("time layout policy OK");return 0;
}
