#!/usr/bin/env python3
"""Actual prior/current ui_set with synthetic conversion/target boundaries."""
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).parent
s=(root/"ui.inc").read_text()
body=s[s.index("static int ui_set(int index,"):s.index("static int ui_bind_texts(")]
mock=r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
typedef uint64_t U;typedef uint32_t D;typedef uint16_t W;
typedef struct {W*data;int num,cap;} FString;
#include "text_storage.inc"
typedef struct {U prop,init,destroy,setter,cdo;} TextLifecycle;
#define UF_TEXT 0
#define __try if(1)
#define __except(x) else
static unsigned mode,converted,sets,inits,destroys,converted_this;
static U q(U a){return a;}
static U ui_find_method(U cls,const char*s){(void)cls;(void)s;return 5;}
static void metric(const char*s,U v){(void)s;(void)v;}
static void str(const char*s){(void)s;}
static void init(U prop,U dst){(void)prop;inits++;converted_this=0;((U*)(uintptr_t)dst)[0]=1;}
static void destroy(U prop,U dst){(void)prop;destroys++;((U*)(uintptr_t)dst)[0]=0;}
static int text_lifecycle_prepare(U o,U f,TextLifecycle*l){(void)o;*l=(TextLifecycle){1,(U)(uintptr_t)init,(U)(uintptr_t)destroy,f,2};return 1;}
static int text_lifecycle_setter_ready(TextLifecycle*l){(void)l;return converted_this?(mode!=1&&mode!=2):mode!=3;}
static int text_lifecycle_release_ok(TextLifecycle*l,UIText*p){(void)l;(void)p;return mode!=2;}
static int ui_call(int i,U o,UIText*p){(void)i;(void)o;converted++;converted_this=1;p->text[0]=7;return 1;}
static int native_process_call(U o,U f,U*p){assert(o&&f&&p[0]);sets++;return 1;}
static unsigned occupied(void){unsigned n=0;for(unsigned i=0;i<UI_TEXT_SLOTS;i++)n+=ui_text_slots[i].occupied!=0;return n;}
'''
checks=r'''
int main(void){
 W txt[]={65,0};
 for(unsigned i=0;i<8192;i++)assert(ui_set(3,10,txt));
 assert(sets==8192&&inits==destroys&&!occupied());
 mode=1;
#ifdef PRIOR
 assert(ui_set(3,10,txt)&&sets==8193&&destroys==8193);
#else
 assert(!ui_set(3,10,txt)&&sets==8192&&destroys==8193&&!occupied());
#endif
 mode=2;assert(!ui_set(3,10,txt)&&occupied()==1&&destroys==8193);
#ifdef PRIOR
 assert(sets==8194);
 puts("BASELINE NEGATIVE REPRO: converted FText writes to rejected target and cannot distinguish setter admission from release");
#else
 assert(sets==8192);
 mode=0;assert(ui_set(3,10,txt)&&sets==8193&&destroys==8194&&occupied()==1);
 puts("PASS actual FText setter boundary: 8192 healthy cycles, reject stale target, verified release or quarantine independently, recover");
#endif
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
 for label,source in (("prior",(root/"test_ui_set_continuity_baseline.inc").read_text()),("candidate",body)):
  c=Path(tmp)/(label+".c");exe=Path(tmp)/label
  c.write_text(mock+source+checks)
  subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined","-I",str(root),*(["-DPRIOR"] if label=="prior" else []),str(c),"-o",str(exe)],check=True)
  subprocess.run([str(exe)],check=True)

init_checks=r'''
int main(void){
 W txt[]={65,0};
 mode=3;
#ifdef PRIOR_INIT
 assert(ui_set(3,10,txt)&&converted==1&&sets==1&&destroys==1&&!occupied());
 puts("BASELINE NEGATIVE REPRO: initialized text begins conversion after the lease becomes unavailable");
#else
 assert(!ui_set(3,10,txt)&&!converted&&!sets&&inits==1&&destroys==1&&!occupied());
 puts("PASS actual FText pre-conversion boundary: defer conversion after init, verified release, healthy retry");
#endif
 mode=0;unsigned before=converted;
 assert(ui_set(3,10,txt)&&converted==before+1&&destroys==2&&!occupied());
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
 for label,source in (("prior_init",(root/"test_ui_set_init_baseline.inc").read_text()),("init_candidate",body)):
  c=Path(tmp)/(label+".c");exe=Path(tmp)/label
  c.write_text(mock+source+init_checks)
  subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined","-I",str(root),*(["-DPRIOR_INIT"] if label=="prior_init" else []),str(c),"-o",str(exe)],check=True)
  subprocess.run([str(exe)],check=True)
