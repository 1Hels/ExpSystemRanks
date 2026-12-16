#!/usr/bin/env python3
"""Actual old/current UI reflected pointer reader on synthetic UObject boundary."""
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).parent
ui=(root/"ui.inc").read_text()
body=ui[ui.index("/* Reflected property lookup"):ui.index("static U ui_parent(")]
mock=r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t D;typedef uint64_t U;
typedef struct {U obj,cls,item;D serial,index,size;} Binding;
static D mode,prop_reads,ptr_reads,owner_validations,lookup_calls;
static int object_valid(U o){return o==0x1000||o==0x2000||o==0x3000;}
static Binding capture_binding(U o){
 if(!object_valid(o))return (Binding){0};
 return (Binding){o,0x4000,o+0x100,1,(D)o,128};
}
static int eq(const char*a,const char*b){return !strcmp(a,b);}
static int valid_binding(Binding b){
 if(!b.obj)return 0;
 if(b.obj==0x1000&&mode==7&&++owner_validations==2)return 0;
 if(b.obj==0x2000&&mode==8)return 0;
 return 1;
}
static U findprop(U cls,const char*pn){
 lookup_calls++;
 if(cls!=0x4000||strcmp(pn,"WidgetTree"))return 0;
 prop_reads++;
 return mode==6&&prop_reads>1?0x6000:0x5000;
}
static int rd(U a,void*out,U n){
 U v=0;
 if(a==0x5034&&n==4)v=mode==3?4:8;
 else if(a==0x5030&&n==4)v=mode==4?2:1;
 else if(a==0x5044&&n==4){if(mode==1)return 0;v=mode==2?0xfffffffcU:mode==9?124:32;}
 else if(a==0x4058&&n==4)v=128;
 else if(a==0x1010&&n==8)v=0x4000;
 else if(a==0x1020&&n==8){ptr_reads++;v=mode==5&&ptr_reads>1?0x3000:mode==10?0:0x2000;}
 else if((a==0x1000||a==0x100000ffcULL)&&n==8)v=0x2000;
 else return 0;
 memcpy(out,&v,n);return 1;
}
static U q(U a){U v=0;rd(a,&v,8);return v;}
static D d(U a){D v=0;rd(a,&v,4);return v;}
#ifndef PRIOR
static void ui_prop_cache_clear(void);
#endif
static void reset(D m){mode=m;prop_reads=ptr_reads=owner_validations=lookup_calls=0;
#ifndef PRIOR
ui_prop_cache_clear();
#endif
}
'''
checks=r'''
int main(void){
 reset(0);assert(ui_ptr(0x1000,"WidgetTree")==0x2000);
 reset(0);assert(!ui_ptr(0xdead,"WidgetTree"));
 reset(0);assert(!ui_ptr(0x1000,"NoSuchProperty"));
 reset(3);assert(!ui_ptr(0x1000,"WidgetTree"));
 reset(4);assert(!ui_ptr(0x1000,"WidgetTree"));
 reset(9);assert(!ui_ptr(0x1000,"WidgetTree"));
 reset(10);assert(!ui_ptr(0x1000,"WidgetTree"));
 for(D i=1;i<=8;i++){
  if(i==3||i==4)continue;
  reset(i);
#ifdef PRIOR
  assert(ui_ptr(0x1000,"WidgetTree")==0x2000);
#else
  assert(!ui_ptr(0x1000,"WidgetTree"));
  reset(0);assert(ui_ptr(0x1000,"WidgetTree")==0x2000);
#endif
 }
#ifdef PRIOR
 puts("BASELINE NEGATIVE REPRO: UI property read admits failed offset, wrapping extent, torn pointer, replaced property and stale owner/child");
#else
 reset(0);assert(ui_ptr(0x1000,"WidgetTree")==0x2000&&lookup_calls==2);
 assert(ui_ptr(0x1000,"WidgetTree")==0x2000&&lookup_calls==2);
 reset(0);assert(!ui_ptr(0x1000,"NoSuchProperty")&&lookup_calls==1);
 assert(!ui_ptr(0x1000,"NoSuchProperty")&&lookup_calls==2);
 puts("PASS actual UI property reader: checked metadata/extent, stable pointer and binding, failure/recovery, repeated class/property resolved once and failed lookup not cached");
#endif
}
'''
with tempfile.TemporaryDirectory() as tmp:
 for label,code in (("prior",(root/"test_ui_ptr_baseline.inc").read_text()),("candidate",body)):
  c=Path(tmp)/(label+".c");exe=Path(tmp)/label
  c.write_text(mock+code+checks)
  subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined",*(["-DPRIOR"] if label=="prior" else []),str(c),"-o",str(exe)],check=True)
  subprocess.run([str(exe)],check=True)
