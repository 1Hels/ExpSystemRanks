#!/usr/bin/env python3
"""Actual prior/current FText property and lifecycle admission; native calls mocked."""
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).parent
s=(root/"text_abi.h").read_text()
prop=s[s.index("static int text_property_ok("):s.index("static int text_abi_ok(")]
life=(root/"text_lifecycle.inc").read_text().split("\n",1)[1]
mock=r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint64_t U;typedef uint32_t D;
typedef struct {U obj,cls,item;D serial,index,size;} Binding;
typedef struct {U text[2];} UIText;
typedef struct {D fieldclass,vt,init,destroy,convert;const unsigned char*init_bytes,*destroy_bytes,*convert_bytes;} TextAbi;
static const TextAbi text_abis[3]={{20,30,40,50,60},{21,31,41,51,61},{22,32,42,52,62}};
static const TextAbi dyn_view={800,700,900,950,990};
static const int game_profiles[3]={1,2,3},*layout_profile;
static U image=10000;
static Binding uf[1]={{1000,1,1,1,1,64}};
#define UF_TEXT 0
static unsigned mode,dyn_ok;
static int unknown_profile;
static const TextAbi*abi;
static U ret=2000,in=3000,arg=4000,setter=5000,widget=6000,ref=7000;
static int rd(U a,void*out,U n){
 U x=0;
 if(!abi)return 0;
 if(mode==15&&a==image+abi->vt+0x160)return 0;
 if((mode==1&&a==arg+0x44)||(mode==2&&a==in+0x44)||(mode==3&&a==arg+0x18)||
    (mode==4&&a==ret+0x44)||(mode==7&&a==in+0x34)||(mode==9&&a==ref))return 0;
 if(a==ret||a==arg)x=image+abi->vt;
 else if(a==ret+8||a==arg+8)x=image+abi->fieldclass+(mode==8);
 else if(a==image+abi->vt+0x160)x=image+abi->init;
 else if(a==image+abi->vt+0x148)x=image+abi->destroy;
 else if(a==ret+0x30||a==arg+0x30||a==in+0x30)x=1;
 else if(a==ret+0x34||a==arg+0x34||a==in+0x34)x=16;
 else if(a==ret+0x44)x=16;
 else if(a==arg+0x44)x=mode==5?4:0;
 else if(a==arg+0x18)x=mode==6?9000:0;
 else if(a==ret+0x38)x=0x480;
 else if(a==arg+0x38)x=0x80;
 else if(a==uf[0].obj+0xd8)x=image+abi->convert;
 else if(a==setter+0x50)x=arg;
 else if(a==widget+0x10||a==setter+0x20)x=1;
 else if(a==setter+0xd8)x=11111;
 else if(a==ref)x=8000;
 else if(a==8000+0x10)x=11111;
 if(n==8)memcpy(out,&x,8);else if(n==4){D y=(D)x;memcpy(out,&y,4);}else return 0;
 return 1;
}
static U q(U a){U v=0;if(!rd(a,&v,8))return 0;return v;}
static D d(U a){D v=0;if(!rd(a,&v,4))return 0;return v;}
static unsigned short r16(U a){return a==setter+0xb6?16:65535;}
static int code_page(U a){return a!=0;}
static int executable(U a){return a!=0;}
static int ui_fn_ok(int i){return !i;}
static int text_abi_ok(const TextAbi*a){return a&&abi&&a->fieldclass==abi->fieldclass&&a->vt==abi->vt&&a->init==abi->init&&a->destroy==abi->destroy&&a->convert==abi->convert;}
static int native_entry_ready(int process){return process==1;}
static U ui_cdo(int i){return i?0:100;}
static U findprop(U f,const char*s){return f==uf[0].obj?(!strcmp(s,"ReturnValue")?ret:in):0;}
static Binding capture_binding(U o){return (Binding){o,1,1,1,1,64};}
static int valid_binding(Binding b){return b.obj!=0&&!(mode==10&&b.obj==widget)&&!(mode==11&&b.obj==setter)&&!(mode==14&&b.obj==uf[0].obj);}
static int owner_matches(U a,U b){return a&&a==b;}
static int dispatch_followup_ready(void){return mode!=12;}
static U ui_find_method(U cls,const char*s){return cls&&!strcmp(s,"SetText")&&mode!=13?setter:0;}
'''
checks=r'''
int main(void){
#ifdef PRIOR
 for(unsigned k=0;k<2;k++){
#else
 for(unsigned k=0;k<3;k++){
#endif
  abi=&text_abis[k];layout_profile=&game_profiles[k];mode=0;
#ifndef PRIOR
  runtime_text_abi_ready=0;runtime_text_abi=(TextAbi){0};
#endif
  TextLifecycle l;assert(text_lifecycle_prepare(widget,setter,&l)&&l.prop==ret);
  UIText p={{ref,0}};assert(text_lifecycle_release_ok(&l,&p));
  for(mode=1;mode<=8;mode++){
#ifdef PRIOR
   if(mode<=3)assert(text_lifecycle_prepare(widget,setter,&l));
   else assert(!text_lifecycle_prepare(widget,setter,&l));
#else
   assert(!text_lifecycle_prepare(widget,setter,&l));
#endif
  }
  mode=0;assert(text_lifecycle_prepare(widget,setter,&l));
  mode=9;assert(!text_lifecycle_release_ok(&l,&p));
  mode=8;assert(!text_lifecycle_release_ok(&l,&p));
  mode=0;assert(text_lifecycle_release_ok(&l,&p));
#ifndef PRIOR
  assert(text_lifecycle_setter_ready(&l));
  for(mode=10;mode<=14;mode++)assert(!text_lifecycle_setter_ready(&l));
  mode=14;assert(!text_lifecycle_release_ok(&l,&p));
  mode=0;assert(text_lifecycle_setter_ready(&l)&&text_lifecycle_release_ok(&l,&p));
#endif
 }
 mode=15;abi=&text_abis[1];layout_profile=&game_profiles[1];
#ifndef PRIOR
 runtime_text_abi_ready=0;runtime_text_abi=(TextAbi){0};
#endif
 TextLifecycle cannot_bypass;
#ifdef PRIOR
 assert(text_lifecycle_prepare(widget,setter,&cannot_bypass));
#else
 assert(!text_lifecycle_prepare(widget,setter,&cannot_bypass));
#endif
#ifndef PRIOR
 runtime_text_abi_ready=0;runtime_text_abi=(TextAbi){0};
 mode=0;abi=&dyn_view;dyn_ok=1;layout_profile=(const int*)&unknown_profile;
 TextLifecycle sentinel;assert(text_lifecycle_prepare(widget,setter,&sentinel));
 layout_profile=0;TextLifecycle dyn;assert(text_lifecycle_prepare(widget,setter,&dyn)&&dyn.prop==ret);
 UIText dp={{ref,0}};assert(text_lifecycle_release_ok(&dyn,&dp)&&text_lifecycle_setter_ready(&dyn)&&text_lifecycle_release_ok(&dyn,&dp));
 for(mode=1;mode<=8;mode++)assert(!text_lifecycle_prepare(widget,setter,&dyn));
 for(mode=10;mode<=13;mode++)assert(!text_lifecycle_setter_ready(&dyn));
 mode=0;abi=0;assert(!text_lifecycle_prepare(widget,setter,&dyn));/* unreadable live vt rejected */
#endif
#ifdef PRIOR
 puts("BASELINE NEGATIVE REPRO: unreadable zero-offset/next-property fields admitted by FText lifecycle");
#else
 puts("PASS actual FText lifecycle: dynamic live-FProperty discovery on all three game profiles, known fixture cannot bypass live ABI, explicit zero-offset/property-list reads, release identity/read rejection and recovery");
#endif
 return 0;
}
'''
abi_guard=r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint64_t U;typedef uint32_t D;
static U image=0x10000000;
static int pages=1,bad_init,bad_destroy,read_fail;
static int rd(U a,void*out,U n);
static U q(U a){U v=0;if(!rd(a,&v,8))return 0;return v;}
static int code_page(U a){return a!=0&&pages;}
#include "text_abi.h"
#include "test_known_text_profiles.h"
static TextAbi dyn={800,700,900,950,990,0,0,0};
static int rd(U a,void*out,U n){
 U v=0;
 if(read_fail||n!=8)return 0;
 if(a==image+dyn.vt+0x160)v=image+dyn.init+(bad_init?8:0);
 else if(a==image+dyn.vt+0x148)v=image+dyn.destroy+(bad_destroy?8:0);
 else return 0;
 memcpy(out,&v,8);return 1;
}
int main(void){
 assert(text_abi_ok(&dyn));
 pages=0;assert(!text_abi_ok(&dyn));pages=1;
 bad_init=1;assert(!text_abi_ok(&dyn));bad_init=0;
 bad_destroy=1;assert(!text_abi_ok(&dyn));bad_destroy=0;
 read_fail=1;assert(!text_abi_ok(&dyn));read_fail=0;
 dyn.init_bytes=text_abis[0].init_bytes;assert(text_abi_ok(&dyn));dyn.init_bytes=0;
 assert(!text_abi_ok(0));assert(text_abi_ok(&dyn));
 puts("PASS dynamic FText structural guard: executable targets and stable vtable init/destroy slots; unreadable/non-code/pages mismatch rejected");
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
 for label,p,l in (("prior",(root/"test_text_property_baseline.inc").read_text(),(root/"test_text_lifecycle_baseline.inc").read_text()),("candidate",prop,life)):
  c=Path(tmp)/(label+".c");exe=Path(tmp)/label
  c.write_text(mock+p+l+checks)
  subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined",*(["-DPRIOR"] if label=="prior" else []),str(c),"-o",str(exe)],check=True)
  subprocess.run([str(exe)],check=True)
 c=Path(tmp)/"abi_guard.c";exe=Path(tmp)/"abi_guard";c.write_text(abi_guard)
 subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined","-I",str(root),str(c),"-o",str(exe)],check=True)
 subprocess.run([str(exe)],check=True)
