/* Actual portable parser and bridge under sanitizers. Deterministic corpus,
   not a proof of fuzz-safety or a substitute for a game save. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "death_reader.c"
static void put32(U8*p,U32 v){for(int i=0;i<4;i++)p[i]=(U8)(v>>(8*i));}
static void put16(U8*p,U32 v){p[0]=(U8)v;p[1]=(U8)(v>>8);}
static void slot(U8*b,U32 slot,U32 id,U32 deaths){memcpy(b,"\x06\x00Slot_0",8);b[7]=(U8)('0'+slot);for(int i=0;i<16;i++)b[14+i]=(U8)(id+i);memcpy(b+37,"\x09\x00" "Analytics" "\xbe\x00\x00\x00",15);put32(b+56,190);put16(b+61,1);put32(b+63,2);put32(b+67,deaths);}
static U32 pack(U8*p,const U8*raw,U32 n){U32 sz=n+13;memset(p,0,sz);put32(p,n);p[4]=0x8c;p[5]=6;p[8]=(U8)(n-1);memcpy(p+9,raw,n);put32(p+sz-4,crc(p,sz-4));return sz;}
static U32 rnd=0x791b34a2;
static U32 random32(void){rnd^=rnd<<13;rnd^=rnd>>17;rnd^=rnd<<5;return rnd;}
int main(void){
 U8 raw[224]={0},save[237],decoded[224],mut[224];
 put32(raw,190);put32(raw+5,0);put16(raw+9,2);slot(raw+11,0,1,3);slot(raw+82,1,40,7);
 U32 n=pack(save,raw,153);assert(decode_campaign(save,n,decoded)&&selected.known&&selected.deaths==3);
 save[20]^=1;assert(!decode_campaign(save,n,decoded)&&!selected.known);save[20]^=1;
 assert(decode_campaign(save,n,decoded)&&selected.known);
 slot(raw+82,1,1,7);n=pack(save,raw,153);
 assert(!decode_campaign(save,n,decoded)&&!selected.known);slot(raw+82,1,40,7);
 assert(!decode_campaign(0,n,decoded)&&!selected.known);
 for(unsigned len=0;len<=153;len++){
  memcpy(mut,raw,len);int ok=parse(mut,len);if(!ok)clear_selected();
  /* Also exercise the actual packed parser at every plausible raw length. */
  if(len>=11){n=pack(save,mut,len);ok=decode_campaign(save,n,decoded);if(!ok)assert(!selected.known);}
 }
 for(unsigned i=0;i<4096;i++){
  unsigned len=11+random32()%143;memcpy(mut,raw,len);
  for(unsigned j=0;j<1+random32()%8;j++)mut[random32()%len]^=(U8)(1u<<(random32()%8));
  n=pack(save,mut,len);int ok=decode_campaign(save,n,decoded);
  if(!ok)assert(!selected.known);
 }
 puts("PASS actual save decoder: stale output cleared on CRC/late parse failure; 154 truncations and 4096 deterministic CRC-valid raw mutations");
}
