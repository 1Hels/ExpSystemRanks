#!/usr/bin/env python3
"""Actual prior/current MCM layout resolution, with checked-read faults.
Synthetic metadata, no native virtual calls."""
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).parent
s=(root/"mcm.inc").read_text()
body=s[s.index("static int mcm_prop_field("):s.index("static int mcm_layout(")]
mock=r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t D;typedef uint64_t U;
typedef struct {U addr,prop,inner,st;D stride,mo,io,vo;} McmArray;
static const char*mcm_fields[]={"ModID","SettingID","IntValue"};
static unsigned char mem[20000];static U fail_at;
static int rd(U a,void*out,U n){if(a==fail_at||a>=sizeof(mem)||n>sizeof(mem)-a)return 0;memcpy(out,mem+a,n);return 1;}
static D d(U a){D v=0;rd(a,&v,4);return v;}
static U q(U a){U v=0;rd(a,&v,8);return v;}
static void w32(U a,D v){memcpy(mem+a,&v,4);}
static void w64(U a,U v){memcpy(mem+a,&v,8);}
static unsigned findprop_calls;
static U findprop(U owner,const char*key){
 findprop_calls++;
 if(owner==1000&&!strcmp(key,"AllSettings"))return 2000;
 if(owner==4000){if(!strcmp(key,"ModID"))return 6000;if(!strcmp(key,"SettingID"))return 7000;if(!strcmp(key,"IntValue"))return 8000;}
 return 0;
}
static int object_valid(U o){return o==4000;}
static int derives(U o,const char*s){return o==5000&&!strcmp(s,"ScriptStruct");}
static void str(const char*s){(void)s;}static void metric(const char*s,U v){(void)s;(void)v;}static void field(const char*s,U v){(void)s;(void)v;}
static void prop_list(U a,int b,U c){(void)a;(void)b;(void)c;}static void describe_obj(U a){(void)a;}
static void prop(U p,D off,D size){w32(p+0x34,size);w32(p+0x30,1);w32(p+0x44,off);}
static void reset(void){
 memset(mem,0,sizeof(mem));fail_at=0;findprop_calls=0;prop(2000,32,16);w64(2000+0x78,3000);
 prop(3000,0,80);w64(3000+0x70,4000);w64(4000+0x10,5000);w32(4000+0x58,80);w32(4000+0x5c,8);
 prop(6000,8,16);prop(7000,32,16);prop(8000,48,4);
}
'''
checks=r'''
int main(void){
 McmArray a={0};
 reset();assert(mcm_resolve(1000,10000,128,"AllSettings",&a,0)&&a.addr==10032&&a.mo==8&&a.io==32&&a.vo==48&&a.stride==80);
#ifndef BASELINE
 unsigned full_lookups=findprop_calls;
 assert(full_lookups>0);
 assert(mcm_resolve(1000,10000,128,"AllSettings",&a,0)&&a.addr==10032&&a.mo==8&&a.io==32&&a.vo==48&&a.stride==80);
 assert(findprop_calls==full_lookups);
 prop(8000,52,4);findprop_calls=0;
 assert(mcm_resolve(1000,10000,128,"AllSettings",&a,0)&&a.vo==52&&findprop_calls>0);
 assert(mcm_resolve(1000,10000,128,"AllSettings",&a,0)&&a.vo==52&&findprop_calls==4);
 puts("PASS cached MCM layout revalidation: steady hit avoids property-name walk; changed field metadata falls back to checked lookup");
#endif
 reset();fail_at=2000+0x44;
#ifdef BASELINE
 assert(mcm_resolve(1000,10000,128,"AllSettings",&a,0)&&a.addr==10000);
 reset();fail_at=6000+0x44;assert(mcm_resolve(1000,10000,128,"AllSettings",&a,0)&&a.mo==0);
 puts("BASELINE NEGATIVE REPRO: unreadable MCM property offsets silently become zero");
#else
 assert(!mcm_resolve(1000,10000,128,"AllSettings",&a,0));
 U faults[]={2000+0x34,2000+0x30,2000+0x78,3000+0x70,3000+0x34,3000+0x30,4000+0x58,4000+0x5c,6000+0x44,7000+0x44,8000+0x44};
 for(unsigned i=0;i<sizeof(faults)/sizeof(*faults);i++){reset();fail_at=faults[i];assert(!mcm_resolve(1000,10000,128,"AllSettings",&a,0));}
 reset();prop(6000,0,16);assert(mcm_resolve(1000,10000,128,"AllSettings",&a,0)&&a.mo==0);
 reset();prop(7000,12,16);assert(!mcm_resolve(1000,10000,128,"AllSettings",&a,0));
 reset();prop(8000,78,4);assert(!mcm_resolve(1000,10000,128,"AllSettings",&a,0));
 reset();w32(4000+0x5c,3);assert(!mcm_resolve(1000,10000,128,"AllSettings",&a,0));
 puts("PASS actual MCM layout resolution: checked offsets, all metadata read failures, valid zero offset, overlap/bounds/alignment rejection");
#endif
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
    for label,source in (("baseline",(root/"test_mcm_resolve_baseline.inc").read_text()),("candidate",body)):
        c=Path(tmp)/(label+".c");exe=Path(tmp)/label
        c.write_text(mock+source+"\n"+checks)
        subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined",*(["-DBASELINE"] if label=="baseline" else []),str(c),"-o",str(exe)],check=True)
        subprocess.run([str(exe)],check=True)
