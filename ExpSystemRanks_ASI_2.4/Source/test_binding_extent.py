#!/usr/bin/env python3
"""Replay exact prior/current binding validation using synthetic registry
observations. Does not prove live engine atomicity or lifetime."""
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).parent
s=(root/"probe.c").read_text()
body=s[s.index("static int object_registry_header("):s.index("static U bound,boundcls")]
mock=r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t D;typedef uint64_t U;
typedef struct {U obj,cls,item;D serial,index,size;} Binding;
static U image=0x10000;
static struct {U gobj;} cfg={0x1000},*profile=&cfg;
enum{ARR=0x11010,CHUNKS=0x12000,CHUNK=0x200000,ITEM=CHUNK+24,OBJ=0x3000,CLS=0x4000};
static D mode,headers,index_reads,cls_reads,size_reads,flags_reads,serial=7;
static U from(const unsigned char*p){U x;memcpy(&x,p,8);return x;}
static D u32(const unsigned char*p){D x;memcpy(&x,p,4);return x;}
static void w32(unsigned char*p,D x){memcpy(p,&x,4);}
static void w64(unsigned char*p,U x){memcpy(p,&x,8);}
static int rd(U a,void*out,U n){
 U v=0;
 if(a==ARR&&n==32){
  unsigned char h[32]={0};headers++;
  w64(h,CHUNKS);w32(h+16,16);w32(h+20,8);w32(h+24,1);w32(h+28,1);
  if(mode==1||(mode==4&&headers>1))w32(h+16,4);
  if(mode==2||(mode==5&&headers>1))w32(h+24,0);
  if(mode==3||(mode==6&&headers>1))w32(h+24,1025);
  if(mode==7&&headers>1)w32(h+20,1);
  memcpy(out,h,32);return 1;
 }
 if(a==ARR&&n==8)v=CHUNKS;
 else if(a==ARR+0x14&&n==4)v=8;
 else if(a==ARR+0x1c&&n==4)v=1;
 else if(a==CHUNKS&&n==8)v=CHUNK;
 else if(a==ITEM&&n==8)v=OBJ;
 else if(a==ITEM+0x10&&n==4)v=serial;
 else if(a==OBJ+0xc&&n==4){index_reads++;v=mode==11&&index_reads>1?2:1;}
 else if(a==OBJ+0x10&&n==8){cls_reads++;v=mode==8&&cls_reads>1?0x5000:CLS;}
 else if(a==CLS+0x58&&n==4){size_reads++;v=mode==9&&size_reads>1?256:128;}
 else if(a==OBJ+8&&n==4){flags_reads++;v=mode==10&&flags_reads>1?0x30:0;}
 else return 0;
 memcpy(out,&v,n);return 1;
}
static void reset(D m){mode=m;headers=index_reads=cls_reads=size_reads=flags_reads=0;serial=7;}
'''
checks=r'''
int main(void){
 Binding b={OBJ,CLS,ITEM,7,1,128};
 reset(0);assert(valid_binding(b));
 reset(0);serial=0;b.serial=0;assert(valid_binding(b));b.serial=7;
 for(D m=1;m<=11;m++){
  reset(m);
#ifdef PRIOR
  assert(valid_binding(b));
#else
  assert(!valid_binding(b));
  reset(0);assert(valid_binding(b));
#endif
 }
#ifdef PRIOR
 puts("BASELINE NEGATIVE REPRO: binding admits malformed extent or changed index/class/size/flags after first observation");
#else
 puts("PASS actual binding extent: complete repeated registry/identity metadata, valid zero serial and recovery");
#endif
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
 for label,source in (("prior",(root/"test_binding_extent_baseline.inc").read_text()),("candidate",body)):
  c=Path(tmp)/(label+".c");exe=Path(tmp)/label
  c.write_text(mock+source+checks)
  subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined",*(["-DPRIOR"] if label=="prior" else []),str(c),"-o",str(exe)],check=True)
  subprocess.run([str(exe)],check=True)
