#include <assert.h>
#include <stdio.h>
#include "opaque_semantic_policy.h"
int main(void){
 unsigned char a[]={0x4c,0x8d,0x86,0x88,5,0,0,0x48,0x8b,0x4f,0x28,0x48,0x8d,0x15,0xdc,0x9a,0x76,3,0xe8,0xf3,0x36,0,0};
 unsigned out=0;
 assert(opaque_semantic_match(a,sizeof a));
 assert(!opaque_semantic_match(a,22));
 assert(opaque_semantic_u32(a+3)==0x588);
 assert(opaque_semantic_target(0x7a43d62,18,opaque_semantic_u32(a+14),0xb972000,&out));
 assert(out==0xb1ad850);
 assert(opaque_semantic_target(0x2000,18,0xfffffff0,0x10000,&out)&&out==0x2002);
 assert(!opaque_semantic_target(0x1000,18,0xffff0000,0x10000,&out));
 a[10]=0x30;assert(!opaque_semantic_match(a,sizeof a));
 puts("PASS opaque semantic candidate");
}
