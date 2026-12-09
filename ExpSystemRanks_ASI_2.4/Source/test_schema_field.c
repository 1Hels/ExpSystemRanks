#include <assert.h>
#include <stdio.h>
#include "schema_field_policy.h"
int main(void){
 assert(schema_field_valid(0x830,0x280,80,1));
 assert(schema_field_valid(0x830,0x828,4,2));
 assert(!schema_field_valid(0x830,0x828,4,3));
 assert(!schema_field_valid(0x830,0x830,1,1));
 assert(!schema_field_valid(0x830,0x280,0xffffffffu,2));
 assert(!schema_field_valid(0x830,0x280,4,0));
 puts("PASS reflected field bounds");
}
