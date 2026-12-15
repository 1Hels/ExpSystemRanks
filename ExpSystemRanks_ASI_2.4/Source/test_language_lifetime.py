#!/usr/bin/env python3
"""Actual old/current language lifetime, synthetic reflection/native boundaries."""
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).parent
s=(root/"ui.inc").read_text()
body=s[s.index("static int engine_locale=-1;"):s.index("static void ui_num(")]
mock=r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint64_t U;typedef uint32_t D;typedef uint16_t W;
typedef struct {W*data;int num,cap;} FString;
typedef struct {U obj,cls,item;D serial,index,size;} Binding;
#define UF_LANGUAGE 0
#define __try if(1)
#define __finally
static Binding uf[1]={{100,1,1,1,1,64}};
static D ui_locale_index,ui_locale_generation;
static const struct {const char*code;} locales[]={{"en"},{"ru"}};
static unsigned mode,calls,inits,destroys,changed,logs;
static W data[]={ 'r','u',0 };
static void init(U p,U a){assert(p==200);inits++;*(FString*)(uintptr_t)a=(FString){0};if(mode==7)changed=1;}
static void destroy(U p,U a){assert(p==200);destroys++;*(FString*)(uintptr_t)a=(FString){0};}
static U findprop(U f,const char*s){assert(f==100&&!strcmp(s,"ReturnValue"));return mode==1&&changed?201:200;}
static U q(U a){
 if(a==200)return 300;
 if(a==208)return 400;
 if(a==200+0x38)return 0x480;
 if(a==300+0x160)return (U)(uintptr_t)init;
 if(a==300+0x148)return mode==2&&changed?0:(U)(uintptr_t)destroy;
 return 0;
}
static D d(U a){if(a==200+0x34)return 16;if(a==200+0x30)return 1;return 0;}
static int rd(U a,void*out,U n){
 if(a==(U)(uintptr_t)data){if(mode==6)return 0;assert(n<=sizeof(data));memcpy(out,data,n);return 1;}
 if(n==8){U x=q(a);if(mode==3&&changed&&a==208)return 0;memcpy(out,&x,8);return 1;}
 assert(n==4);D x=d(a);memcpy(out,&x,4);return 1;
}
static int executable(U a){return a==(U)(uintptr_t)init||a==(U)(uintptr_t)destroy;}
static int code_page(U a){return executable(a);}
static int ui_fn_ok(int i){return i==0;}
static int valid_binding(Binding b){return b.obj==100&&!(mode==4&&changed);}
static U ui_cdo(int i){assert(!i);return 500;}
static int ui_call(int i,U o,void*a){
 assert(!i&&o==500);calls++;changed=1;
 *(FString*)a=(FString){data,3,3};
 if(mode==5)((FString*)a)->cap=1;
 if(mode==8)return 0;
 return 1;
}
static int locale_match(const char*s){return !strcmp(s,"ru");}
static void str(const char*s){(void)s;logs++;}
'''
checks=r'''
static void reset(unsigned m){
 mode=m;calls=inits=destroys=changed=logs=ui_locale_index=ui_locale_generation=0;engine_locale=-1;
#ifndef PRIOR
 language_ret=(FString){0};language_quarantined=0;
#endif
}
int main(void){
 reset(0);for(int i=0;i<10000;i++)ui_engine_language();
 assert(calls==10000&&inits==10000&&destroys==10000&&ui_locale_generation==1&&ui_locale_index==1);
 for(unsigned m=1;m<=5;m++){
  reset(m);ui_engine_language();
#ifdef PRIOR
  assert(calls==1&&destroys==1);
#else
  assert(calls==1&&!destroys&&language_quarantined&&!ui_locale_generation);
  mode=0;ui_engine_language();assert(calls==1&&!destroys&&language_quarantined);
#endif
 }
 reset(6);ui_engine_language();
#ifdef PRIOR
 assert(calls==1&&destroys==1&&!ui_locale_generation);
#else
 assert(calls==1&&!destroys&&!ui_locale_generation&&language_quarantined);
 mode=0;ui_engine_language();assert(calls==1&&!destroys);
#endif
 reset(8);ui_engine_language();assert(calls==1&&destroys==1&&!ui_locale_generation);
 reset(7);ui_engine_language();
#ifdef PRIOR
 assert(calls==1&&destroys==1);
 puts("BASELINE NEGATIVE REPRO: language temporary destruction uses stale property or malformed output");
#else
 /* mode 7 only marks a change; metadata remains valid in this control. */
 assert(calls==1&&destroys==1&&!language_quarantined);
 puts("PASS actual language lifetime: 10000 balanced cycles, changed property/vtable/read/binding and malformed output quarantine, refused read/call release");
#endif
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
 for label,source in (("prior",(root/"test_language_lifetime_baseline.inc").read_text()),("candidate",body)):
  c=Path(tmp)/(label+".c");exe=Path(tmp)/label
  c.write_text(mock+source+checks)
  subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined",*(["-DPRIOR"] if label=="prior" else []),str(c),"-o",str(exe)],check=True)
  subprocess.run([str(exe)],check=True)

read_checks=checks[:checks.index("int main(void){")]+r'''
int main(void){
 reset(6);ui_engine_language();
#ifdef PREVIOUS_READ
 assert(calls==1&&destroys==1&&!language_quarantined&&!ui_locale_generation);
 puts("BASELINE NEGATIVE REPRO: unreadable language allocation still passed to destructor");
#else
 assert(calls==1&&!destroys&&language_quarantined&&!ui_locale_generation);
 mode=0;ui_engine_language();assert(calls==1&&!destroys);
 puts("PASS actual language allocation read gate: unreadable output retained, no destructor or retry");
#endif
 reset(0);ui_engine_language();assert(calls==1&&destroys==1&&ui_locale_generation==1);
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
 for label,source in (("previous_read",(root/"test_language_read_baseline.inc").read_text()),("read_candidate",body)):
  c=Path(tmp)/(label+".c");exe=Path(tmp)/label
  c.write_text(mock+source+read_checks)
  subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined",*(["-DPREVIOUS_READ"] if label=="previous_read" else []),str(c),"-o",str(exe)],check=True)
  subprocess.run([str(exe)],check=True)
