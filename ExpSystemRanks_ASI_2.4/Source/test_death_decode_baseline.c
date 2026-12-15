#include <assert.h>
#include <stdio.h>
#include <string.h>
#define decode_campaign candidate_decode_campaign
#include "death_reader.c"
#undef decode_campaign
#include "test_death_decode_baseline.inc"
static void p32(U8*p,U32 n){for(int i=0;i<4;i++)p[i]=(U8)(n>>(8*i));}
int main(void){
 U8 packed[20]={0},decoded[16];p32(packed,11);packed[4]=0x8c;packed[5]=6;selected.known=1;selected.deaths=99;
 assert(!decode_campaign(packed,sizeof(packed),decoded)&&selected.known&&selected.deaths==99);
 puts("BASELINE NEGATIVE REPRO: failed CRC retains previous selected death sample");
}
