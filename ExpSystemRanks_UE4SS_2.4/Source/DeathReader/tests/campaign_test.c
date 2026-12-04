#define main original_parser_main
#include "../Native_source.c"
#undef main
#include <string.h>
static void put32(U8 *p,U32 n){for(int i=0;i<4;i++)p[i]=(U8)(n>>(8*i));}
static void put16(U8 *p,U32 n){p[0]=(U8)n;p[1]=(U8)(n>>8);}
static void stamp(U8 *p,U32 n){put32(p+n-4,crc(p,n-4));}
int main(void){
 U8 raw[82]={0},save[95]={0},decoded[82]; U32 sz=sizeof(save);
 put32(raw,190);put16(raw+9,1);memcpy(raw+11,"\x06\x00Slot_0",8);
 for(U32 i=0;i<16;i++)raw[25+i]=(U8)(i+1);
 memcpy(raw+48,"\x09\x00" "Analytics" "\xbe\x00\x00\x00",15);
 put32(raw+67,190);put16(raw+72,1);put32(raw+74,2);
 put32(save,sizeof(raw));save[4]=0x8c;save[5]=6;save[8]=sizeof(raw)-1;
 U32 deaths[]={0,3,2147483647u,0x80000000u};
 for(int i=0;i<4;i++){
  put32(raw+78,deaths[i]);memcpy(save+9,raw,sizeof(raw));stamp(save,sz);
  int result=decode_campaign(save,sz,decoded);
  if(i==3){if(result||!strstr(out,"negative_deaths"))return 1;}
  else {if(!result||memcmp(decoded,raw,sizeof(raw)))return 2; char needle[64];snprintf(needle,sizeof(needle),"deaths=%u penalty=%llu",deaths[i],(unsigned long long)deaths[i]*25);if(!strstr(out,needle))return 3;}
  puts(out);
 }
 save[20]^=1;if(decode_campaign(save,sz,decoded)||!strstr(out,"crc_mismatch_retry"))return 4;
 save[5]=10;stamp(save,sz);if(decode_campaign(save,sz,decoded)||!strstr(out,"unsupported_kraken_header"))return 5;
 if(decode_campaign(save,3,decoded)||!strstr(out,"save_size"))return 6;
 puts("Synthetic campaign checks: PASS (7 cases)");return 0;
}
