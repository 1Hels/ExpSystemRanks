#include <assert.h>
#include <stdio.h>
int main(void){unsigned long long xp=11056,f[9]={0,1077,11056,10,66,43,88,9,14};f[0]=xp+f[3]*100+f[4]*40+f[5]*2+f[6]*20+f[7]*40+f[8]*80;assert(f[0]==18022);puts("PASS combined reference frame: 18022 XP");}
