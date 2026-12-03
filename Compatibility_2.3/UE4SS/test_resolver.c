#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned char pe[0x90000],heap[0x30000];
static int mock_read(unsigned long long a,void*out,unsigned long long n){uintptr_t p=(uintptr_t)a; if((p>=(uintptr_t)pe&&p-(uintptr_t)pe<=sizeof(pe)&&n<=sizeof(pe)-(p-(uintptr_t)pe))||(p>=(uintptr_t)heap&&p-(uintptr_t)heap<=sizeof(heap)&&n<=sizeof(heap)-(p-(uintptr_t)heap))){memcpy(out,(void*)p,(size_t)n);return 1;}return 0;}
#define ESR_READ mock_read
#include "resolver.h"
static void w16(void*p,unsigned v){unsigned char*b=p;b[0]=v;b[1]=v>>8;}
static void w32(void*p,unsigned v){unsigned char*b=p;for(int i=0;i<4;i++)b[i]=v>>(8*i);}
static void w64(void*p,unsigned long long v){unsigned char*b=p;for(int i=0;i<8;i++)b[i]=v>>(8*i);}
static void section(unsigned char*s,unsigned v,unsigned z,unsigned flags){w32(s+8,z);w32(s+12,v);w32(s+16,z);w32(s+36,flags);}
static void sid_entry(unsigned id,const char*name,int k){unsigned char*chunk=heap+(id/1024)*0x8000,*e=chunk+(id%1024)*32,*txt=heap+0x20000+k*256;unsigned n=(unsigned)strlen(name)+1;w64(e,(uintptr_t)txt);w32(e+8,n);for(unsigned i=0;i<n;i++)w16(txt+2*i,name[i]);}
static void pattern(unsigned at,unsigned slot){for(int i=0;i<4;i++){unsigned a=at+i*0x5c;pe[a]=0x48;pe[a+1]=0x8b;pe[a+2]=0x0d;w32(pe+a+3,slot-(a+7));}}
static void setup(void){memset(pe,0,sizeof(pe));memset(heap,0,sizeof(heap));memset(&r_img,0,sizeof(r_img));r_reset();w16(pe,0x5a4d);w32(pe+60,0x80);unsigned char*p=pe+0x80;w32(p,0x4550);w16(p+4,0x8664);w16(p+6,2);w16(p+20,0xf0);w16(p+24,0x20b);w32(p+80,sizeof(pe));w32(p+8,123);w32(p+88,456);section(p+24+0xf0,0x1000,0x40000,0x60000000);section(p+24+0xf0+40,0x50000,0x30000,0xc0000000);unsigned tab=0x5c108;w64(pe+tab,(uintptr_t)heap);w64(pe+tab+8,(uintptr_t)heap+0x8000);sid_entry(337,"Flesh",0);sid_entry(1040,"Boar",1);sid_entry(1200,"Bloodsucker",2);unsigned q=0x65008;w64(pe+q,(uintptr_t)heap+0x22000);w64(heap+0x22000+16,(uintptr_t)heap+0x23000);w32(heap+0x23000+0x58,0x680);pattern(0x10ff0,q);}
static int resolve(void){for(int i=0;i<100;i++)if(r_resolve((uintptr_t)pe,337,1040,1200))return 1;return 0;}
int main(void){setup();assert(resolve());assert(r_sid_base==(uintptr_t)pe+0x5c108);assert(r_quest_global==(uintptr_t)pe+0x65008);char name[128];assert(r_sid_at(r_sid_base,1040,name)&&!strcmp(name,"Boar"));assert(r_img.size==sizeof(pe)&&r_img.stamp==123&&r_img.checksum==456);setup();w64(pe+0x6a100,(uintptr_t)heap);w64(pe+0x6a108,(uintptr_t)heap+0x8000);assert(!resolve());assert(r_sid_hits==2);setup();pe[0x10ff0+0x5c]=0x90;assert(!resolve());setup();pattern(0x21000,0x65008);assert(resolve());setup();w64(pe+0x65010,(uintptr_t)heap+0x22000);pattern(0x21000,0x65010);assert(!resolve());assert(r_quest_hits==2);setup();w32(heap+0x23000+0x58,0x679);assert(!resolve());setup();w16(pe+0x80+6,100);assert(!resolve());puts("PASS: relocated PE, dynamic SID IDs, section checks, cross-chunk pattern, duplicate slots, wrong layout, malformed PE");return 0;}
