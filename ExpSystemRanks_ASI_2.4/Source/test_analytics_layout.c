#include <assert.h>
#include <stdio.h>
#include "analytics_layout_policy.h"
int main(void){
 unsigned seen=0;
 assert(analytics_weight_index(5)==0);
 assert(analytics_weight_index(90)==17);
 assert(analytics_weight_index(26)==-1);
 assert(analytics_unique(&seen,13,14));
 assert(!analytics_unique(&seen,13,14));
 assert(!analytics_unique(&seen,14,14));
 assert(analytics_pair(231,231,11,183));
 assert(!analytics_pair(231,230,11,183));
 assert(!analytics_pair(0,0,0,0));
 puts("PASS analytics semantic candidates");
}
