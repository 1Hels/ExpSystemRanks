#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "layout_activation.h"
int main(void){
 assert(layout_activation(1));
 assert(!layout_activation(0));
 assert(!layout_dynamic_activation(0,0));
 assert(!layout_dynamic_activation(0,1));
 assert(!layout_dynamic_activation(1,0));
 assert(layout_dynamic_activation(1,1));
 unsigned char f[16],p[16];
 memcpy(f,layout_fname_head,16);memcpy(p,layout_process_head,16);
 assert(layout_heads(f,p));assert(layout_fname_head_ok(f));
 f[0]=0xe9;assert(!layout_heads(f,p)&&!layout_fname_head_ok(f));
 memcpy(f,layout_fname_head,16);p[15]^=1;assert(!layout_heads(f,p)&&layout_fname_head_ok(f));
 puts("PASS layout activation: known regression, explicit dynamic opt-in requires ABI preflight, strict FName/ProcessEvent heads");
}
