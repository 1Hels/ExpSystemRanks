#include <assert.h>
#include <stdio.h>
#include "analytics_xref.h"
int main(void){
 unsigned off=0;unsigned char a[]={0x48,0x8d,0x81,0xe0,4,0,0};
 assert(analytics_disp_candidate(a,7,&off)&&off==0x4e0);
 assert(!analytics_disp_candidate(a,6,&off));
 a[2]=0x82;assert(!analytics_disp_candidate(a,7,&off));
 a[2]=0x89;a[0]=0x49;assert(!analytics_disp_candidate(a,7,&off));
 a[0]=0x4c;a[1]=0x8b;assert(analytics_disp_candidate(a,7,&off)&&off==0x4e0);
 puts("PASS analytics xref byte candidates");
}
