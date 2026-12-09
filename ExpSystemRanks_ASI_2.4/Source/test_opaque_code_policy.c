#include <assert.h>
#include <stdio.h>
#include "opaque_code_policy.h"
int main(void){
 unsigned char a[]={0x48,0x8d,0x81,0xe0,4,0,0};
 assert(opaque_member(a,7)==0x4e0);
 assert(!opaque_member(a,6));
 a[2]=0x84;assert(!opaque_member(a,7));
 a[2]=0x05;assert(!opaque_member(a,7));
 assert(opaque_mask(0x4e0)==1);
 assert(opaque_mask(0x588)==4);
 assert(opaque_interesting(3));assert(opaque_interesting(12));
 assert(opaque_interesting(5));assert(!opaque_interesting(1));
 assert(!opaque_interesting(16));assert(!opaque_interesting(17));
 puts("PASS opaque member candidate policy");
}
