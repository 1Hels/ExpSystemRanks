#!/usr/bin/env python3
"""Actual preceding/current generic UObject registry observation."""
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).parent
refl=(root/"reflection.inc").read_text()
probe=(root/"probe.c").read_text()
header=probe[probe.index("static int object_registry_header("):probe.index("static int valid_binding(")]
body=header+refl[refl.index("static int object_valid("):refl.index("static int derives(")]
mock=r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t D;typedef uint64_t U;
static struct {U gobj;} cfg={0x1000};
#define profile (&cfg)
static U image=0x10000;
static D mode,header_reads,slot_reads,serial_reads,chunk_reads,cls_reads;
static U from(const unsigned char*p){U v;memcpy(&v,p,8);return v;}
static D u32(const unsigned char*p){D v;memcpy(&v,p,4);return v;}
static void w32(void*p,D v){memcpy(p,&v,4);}
static void w64(void*p,U v){memcpy(p,&v,8);}
static int rd(U a,void*out,U n){
 U v=0;
 if(a==0x11010&&n==32){
  memset(out,0,32);header_reads++;w64(out,0x12000);
  w32((char*)out+16,131072);w32((char*)out+20,mode==2?65537:8);
  w32((char*)out+24,2);w32((char*)out+28,mode==7&&header_reads>1?0:1);return 1;
 }
 if(a==0x11010&&n==8)v=0x12000;
 else if(a==0x11024&&n==4)v=mode==2?65537:8;
 else if(a==0x3010&&n==8){cls_reads++;if(mode==10)return 0;v=mode==5&&cls_reads>1?0x5000:0x4000;}
 else if(a==0x300c&&n==4){if(mode==1)return 0;v=mode==2?65536:0;}
 else if((a==0x12000||a==0x12008)&&n==8){chunk_reads++;v=mode==4&&chunk_reads>1?0x210000:0x200000;}
 else if(a==0x200000&&n==8){slot_reads++;v=mode==6&&slot_reads>1?0x6000:0x3000;}
 else if(a==0x200010&&n==4){serial_reads++;if(mode==9)return 0;v=mode==3&&serial_reads>1?1:0;}
 else return 0;
 memcpy(out,&v,n);return 1;
}
static U q(U a){U v=0;rd(a,&v,8);return v;}
static D d(U a){D v=0;rd(a,&v,4);return v;}
static void reset(D m){mode=m;header_reads=slot_reads=serial_reads=chunk_reads=cls_reads=0;}
'''
checks=r'''
int main(void){
 reset(0);assert(object_valid(0x3000)); /* valid index=0, serial=0 */
 reset(0);assert(!object_valid(0));assert(!object_valid(0xdead));
 reset(10);assert(!object_valid(0x3000));
 for(D m=1;m<=9;m++){
  if(m==8)continue;
  reset(m);
#ifdef PRIOR
  assert(object_valid(0x3000));
#else
  assert(!object_valid(0x3000));
  reset(0);assert(object_valid(0x3000));
#endif
 }
#ifdef PRIOR
 puts("BASELINE NEGATIVE REPRO: generic object validator admits failed index, invalid chunk extent, changed identity and failed serial");
#else
 puts("PASS actual generic object validator: checked registry bounds, repeated chunk/item/serial/class/index, valid zero and recovery");
#endif
}
'''
with tempfile.TemporaryDirectory() as tmp:
 for label,code in (("prior",(root/"test_object_valid_baseline.inc").read_text()),("candidate",body)):
  c=Path(tmp)/(label+".c");exe=Path(tmp)/label
  c.write_text(mock+code+checks)
  subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined",*(["-DPRIOR"] if label=="prior" else []),str(c),"-o",str(exe)],check=True)
  subprocess.run([str(exe)],check=True)
