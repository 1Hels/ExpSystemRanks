#include <assert.h>
#include <stdio.h>
#include "analytics_leaf.h"
int main(void){
 unsigned off;unsigned char a[]={0x48,0x8d,0x81,0xe0,4,0,0,0xc3};
 assert(analytics_leaf(a,8,0x830,&off)&&off==0x4e0);
 assert(!analytics_leaf(a,7,0x830,&off));
 assert(!analytics_leaf(a,8,0x400,&off));
 a[7]=0x90;assert(!analytics_leaf(a,8,0x830,&off));
 a[7]=0xc3;a[2]=0x82;assert(!analytics_leaf(a,8,0x830,&off));
 puts("PASS exact leaf accessor diagnostic");
}
