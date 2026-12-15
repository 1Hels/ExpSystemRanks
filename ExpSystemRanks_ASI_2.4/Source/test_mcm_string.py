#!/usr/bin/env python3
"""Actual old/current FString observation and MCM row classification.
Synthetic strings; no claim about engine ABI."""
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).parent
s=(root/"mcm.inc").read_text()
body=s[s.index("static int mcm_string("):s.index("static int mcm_scan(")]
mock=r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t D;typedef uint64_t U;typedef uint16_t W;
typedef struct {U addr,prop,inner,st;D stride,mo,io,vo;} McmArray;
typedef struct {U data;D num,cap;} Header;
#include "mcm_policy.inc"
static Header mod={1000,0,0},id={2000,0,0};
static W a[256],b[256];
static unsigned mode,payload_reads,header_reads;
static int eq(const char*a,const char*b){return !strcmp(a,b);}
static D u32(const unsigned char*p){D x;memcpy(&x,p,4);return x;}
static U from(const unsigned char*p){U x;memcpy(&x,p,8);return x;}
static int samebytes(const unsigned char*a,const unsigned char*b,D n){return !memcmp(a,b,n);}
static int rd(U at,void*out,U n){
 if(at==100||at==116){
  if(n!=16)return 0;Header h=at==100?mod:id;
  if(at==100&&mode==2&&++header_reads==2)h.cap++;
  memcpy(out,&h,16);return 1;
 }
 if(at!=1000&&at!=2000)return 0;
 if(n>512||mode==3)return 0;
 memcpy(out,at==1000?a:b,n);
 if(at==1000&&mode==1&&++payload_reads==2)((W*)out)[0]='X';
 return 1;
}
static void set(Header*h,W*w,const char*s){D n=(D)strlen(s)+1;for(D i=0;i<n;i++)w[i]=(unsigned char)s[i];h->num=h->cap=n;}
static void reset(void){mode=payload_reads=header_reads=0;mod.data=1000;id.data=2000;set(&mod,a,"ExpSystemRanks");set(&id,b,"Headshot");}
static void embedded(Header*h,W*w){D n=h->num;w[n]='X';w[n+1]=0;h->num=h->cap=n+2;}
'''
checks=r'''
int main(void){
 McmArray array={.mo=0,.io=16};D index=99;char out[256];
 reset();assert(mcm_row(array,100,&index)==1&&index==24);
 reset();embedded(&mod,a);
#ifdef BASELINE
 assert(mcm_row(array,100,&index)==1&&index==24);
 reset();embedded(&id,b);assert(mcm_row(array,100,&index)==1&&index==24);
 puts("BASELINE NEGATIVE REPRO: embedded terminator collapses distinct MCM identity to recognized prefix");
#else
 assert(mcm_row(array,100,&index)<0);
 reset();embedded(&id,b);assert(mcm_row(array,100,&index)<0);
 reset();set(&id,b,"XP_Headshot");assert(mcm_row(array,100,&index)==2&&index==13);
 reset();set(&mod,a,"OtherMod");assert(mcm_row(array,100,&index)==0);
 reset();set(&mod,a,"OtherMod");a[0]=0x0410;assert(mcm_row(array,100,&index)==0);
 reset();mod.num=0;mod.cap=0;assert(mcm_string(100,out)&&!out[0]);
 reset();mode=1;assert(mcm_row(array,100,&index)<0);
 reset();mode=2;assert(mcm_row(array,100,&index)<0);
 reset();mode=3;assert(mcm_row(array,100,&index)<0);
 reset();mod.cap=mod.num-1;assert(!mcm_string(100,out));
 reset();mod.num=257;mod.cap=257;assert(!mcm_string(100,out));
 reset();mod.data=0;assert(!mcm_string(100,out));
 reset();a[mod.num-1]='A';assert(!mcm_string(100,out));
 puts("PASS actual MCM identity: exact current/legacy, foreign/Unicode/empty, embedded terminator, torn header/payload and invalid layout rejected");
#endif
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
    for label,source in (("baseline",(root/"test_mcm_string_baseline.inc").read_text()),("candidate",body)):
        c=Path(tmp)/(label+".c");exe=Path(tmp)/label
        c.write_text(mock+source+"\n"+checks)
        subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined","-I",str(root),*(["-DBASELINE"] if label=="baseline" else []),str(c),"-o",str(exe)],check=True)
        subprocess.run([str(exe)],check=True)
