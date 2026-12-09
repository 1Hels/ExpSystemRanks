#include <assert.h>
#include <stdio.h>
#include "descriptor_policy.h"
int main(void){
 unsigned char b[20]={0x28,0x2c,2,0,0,0,0,0,0,0,0,0,255,255,255,255,2,0,0,0};
 unsigned id=0;
 assert(descriptor20(b,20,&id)&&id==0x22c28);
 assert(!descriptor20(b,19,&id));
 b[8]=1;assert(!descriptor20(b,20,&id));b[8]=0;
 b[16]=3;assert(!descriptor20(b,20,&id));b[16]=2;
 b[0]=b[1]=b[2]=0;assert(!descriptor20(b,20,&id));
 puts("PASS static descriptor shape");
}
