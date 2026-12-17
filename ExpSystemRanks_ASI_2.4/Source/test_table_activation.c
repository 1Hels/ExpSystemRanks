#include <assert.h>
#include <stdio.h>
#include "table_activation.h"
int main(void){
 ESRTableLayout a={0x280,0x190,0x2f0,0x340,0x4e0,0x530,0x588,0x5d8,0x140};
 assert(esr_tables_valid(a,0x830));
 assert(esr_tables_mode(1,1,a,0x830)==1);
 assert(esr_tables_mode(1,0,a,0x830)==2);
 assert(esr_tables_mode(0,1,a,0x830)==0);
 assert(esr_tables_mode_ex(0,1,1,a,0x830)==1);
 assert(esr_tables_mode_ex(0,1,0,a,0x830)==0);
 assert(esr_tables_mode_ex(1,0,0,a,0x830)==2);
 a.artifacts+=8;assert(!esr_tables_valid(a,0x830));assert(esr_tables_mode(1,1,a,0x830)==2);assert(esr_tables_mode_ex(0,1,1,a,0x830)==0);
 a.artifacts=0x4e0;a.blueprints=0x830;assert(!esr_tables_valid(a,0x830));assert(esr_tables_mode_ex(0,1,1,a,0x830)==0);
 a=(ESRTableLayout){0x2a0,0x1b0,0x310,0x360,0x500,0x550,0x5a8,0x5f8,0x160};
 assert(esr_tables_valid(a,0x830));
 puts("PASS atomic table activation policy: known reference fallback and confirmed dynamic-only mode");
}
