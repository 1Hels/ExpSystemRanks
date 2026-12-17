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
 assert(analytics_pair(0,0,11,0));
 assert(!analytics_pair(0,0,0,0));
 assert(!analytics_pair(0,0,11,1));
 assert(!analytics_pair(0,1,11,0));
 assert(!analytics_pair(1,1,11,0));
 AnalyticsOffsets chosen={0};
 b=(AnalyticsOffsets){0x290,0x1a0,0x300,0x350};
 assert(analytics_choose_pair(1,0,1,b,a,&chosen)==1&&analytics_offsets_equal(chosen,b));
 assert(analytics_choose_pair(4,1,1,b,a,&chosen)==2&&analytics_offsets_equal(chosen,a));
 assert(analytics_choose_pair(4,0,1,b,a,&chosen)==0);
 assert(analytics_choose_pair(4,1,0,b,a,&chosen)==0);
 assert(analytics_choose_pair(0,1,1,b,a,&chosen)==0);
 assert(analytics_choose_pair(2,1,1,b,a,&chosen)==2&&analytics_offsets_equal(chosen,a));
 puts("PASS analytics offsets bounds, distinctness, empty-kill zero-total pair and dynamic pair disambiguation");
}
