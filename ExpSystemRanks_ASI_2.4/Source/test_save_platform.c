#include <assert.h>
#include <stdio.h>
#include "save_platform_policy.h"
int main(void){
 assert(choose_platform(0,1,3)==0);
 assert(choose_platform(0,2,3)==1);
 assert(choose_platform(0,3,7)==2);
 assert(choose_platform(0,0,1)==0);
 assert(choose_platform(0,0,2)==1);
 assert(choose_platform(0,0,4)==2);
 assert(choose_platform(0,0,3)==-3);
 assert(choose_platform(0,0,0)==-1);
 assert(choose_platform(1,2,3)==-4);
 assert(choose_platform(2,2,3)==1);
 assert(choose_platform(2,0,3)==1);
 assert(choose_platform(0,2,1)==-1);
 assert(choose_platform(-2,1,1)==-2);
 assert(choose_platform(0,-1,1)==-5);
 assert(choose_platform(0,-1,3)==-5);
 assert(choose_platform(2,-1,3)==1);
 assert(choose_platform(2,-1,1)==-1);
 puts("PASS save routing: discovered platform, explicit choice, ambiguity and conflict");
}
