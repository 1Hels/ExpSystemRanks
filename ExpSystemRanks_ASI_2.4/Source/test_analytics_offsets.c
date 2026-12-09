#include <assert.h>
#include <stdio.h>
#include "analytics_layout_policy.h"
int main(void){
 AnalyticsOffsets a=analytics_reference(),b={0x290,0x1a0,0x300,0x350};
 assert(analytics_offsets_ok(a,0x830));
 assert(analytics_offsets_ok(b,0x830));
 assert(!analytics_offsets_equal(a,b));
 assert(analytics_offsets_equal(a,analytics_reference()));
 b.kills=b.general+8;assert(!analytics_offsets_ok(b,0x830));
 b.kills=0x800;assert(!analytics_offsets_ok(b,0x830));
 b.kills=0xffffffffu;assert(!analytics_offsets_ok(b,0x830));
 b.kills=0x351;assert(!analytics_offsets_ok(b,0x830));
 assert(analytics_weight_index(5)==0);
 unsigned seen=0;assert(analytics_unique(&seen,1,18));assert(!analytics_unique(&seen,1,18));
 assert(analytics_pair(1192,1192,11,183));
 puts("PASS analytics offsets bounds and distinctness");
}
