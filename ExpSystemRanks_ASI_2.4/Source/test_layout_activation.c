#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "layout_activation.h"
int main(void){
 assert(layout_activation(1));
 assert(!layout_activation(0));
 unsigned char f[16],p[16];
 memcpy(f,layout_fname_head,16);memcpy(p,layout_process_head,16);
 assert(layout_heads(f,p));f[0]=0xe9;assert(!layout_heads(f,p));
 memcpy(f,layout_fname_head,16);p[15]^=1;assert(!layout_heads(f,p));
 puts("PASS layout activation: known regression, unknown read-only, strict native ABI heads");
}
