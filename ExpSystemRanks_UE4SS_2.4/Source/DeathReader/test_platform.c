#include <assert.h>
#include <stdio.h>
#include "platform_profile.h"
static int choose_platform(int choice,unsigned mask){
 if(choice<0||choice>3)return -2;
 if(choice)return (mask&(1u<<(choice-1)))?choice-1:-1;
 if(!mask)return -1;
 if(mask&(mask-1))return -3;
 return mask==1?0:mask==2?1:2;
}

int main(void){
assert(dcr_profile(0xb954000,0x2b1aeebf,0xa6b31ee)==2);
assert(dcr_profile(0xb972000,0x669e7755,0xa6ccd68)==1);
assert(dcr_profile(0xb954000,0x2b1aeebf,0)==0); for(int p=1;p<=2;p++)for(unsigned m=0;m<8;m++)assert(choose_platform(p,m)==((m&(1u<<(p-1)))?p-1:-1)); assert(choose_platform(0,3)==-3);assert(choose_platform(0,4)==2);puts("platform tests PASS");}
