#!/usr/bin/env python3
"""Actual old/current UI method lookup, mocked read and name boundaries.
No function invocation, engine detour, or game ABI proof."""
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).parent
s=(root/"ui.inc").read_text()
body=s[s.index("static U ui_find_method("):s.index("\n/* FText lifetime:")]
mock=r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint64_t U;
enum { CHILD=0x1000, BASE=0x2000, CHILD_METHOD=0x3000, BASE_METHOD=0x4000, OTHER_METHOD=0x5000 };
static U fail_at,child_head,child_next,child_super;
static int name_fail,identity_fail,chain_mode,child_named;
static unsigned short child_params,child_ret;
static U child_entry;
static int rd(U a,void*out,U n){
 if(a==fail_at)return 0;
 U v=0;
 if(a==CHILD+0x48&&n==8)v=child_head;
 else if(a==CHILD+0x40&&n==8)v=child_super;
 else if(a==BASE+0x48&&n==8)v=BASE_METHOD;
 else if(a==BASE+0x40&&n==8)v=0;
 else if(a==CHILD_METHOD+0x28&&n==8)v=child_next;
 else if(a==BASE_METHOD+0x28&&n==8)v=0;
 else if(a==CHILD_METHOD+0xb6&&n==2)v=child_params;
 else if(a==CHILD_METHOD+0xb8&&n==2)v=child_ret;
 else if(a==CHILD_METHOD+0xd8&&n==8)v=child_entry;
 else if(a==BASE_METHOD+0xb6&&n==2)v=16;
 else if(a==BASE_METHOD+0xb8&&n==2)v=65535;
 else if(a==BASE_METHOD+0xd8&&n==8)v=1;
 else if(chain_mode&&a>=0x10000&&a<0x10000+513*0x100&&n==8&&(a&255)==0x28)v=(a&~255ULL)+0x100;
 else return 0;
 memcpy(out,&v,n);return 1;
}
static U q(U a){U v=0;rd(a,&v,8);return v;}
static unsigned short r16(U a){unsigned short v=0;rd(a,&v,2);return v;}
static int object_valid(U o){return o!=0&&!(o==CHILD_METHOD&&identity_fail);}
static int objname(U o,char*s){
 if(o==CHILD_METHOD&&name_fail)return 0;
 strcpy(s,(o==BASE_METHOD||(o==CHILD_METHOD&&child_named))?"SetText":"Other");return 1;
}
static int eq(const char*a,const char*b){return !strcmp(a,b);}
static int code_page(U a){return a==1;}
static void reset(void){
 fail_at=0;child_head=CHILD_METHOD;child_next=0;child_super=BASE;
 name_fail=identity_fail=chain_mode=child_named=0;child_params=16;child_ret=65535;child_entry=1;
}
'''
checks=r'''
int main(void){
 reset();assert(ui_find_method(CHILD,"SetText")==BASE_METHOD);
 reset();child_head=0;assert(ui_find_method(CHILD,"SetText")==BASE_METHOD);
 reset();child_named=1;assert(ui_find_method(CHILD,"SetText")==CHILD_METHOD);
 reset();assert(!ui_find_method(CHILD,"Absent"));
 for(int mode=0;mode<13;mode++){
  reset();
  if(mode==0)fail_at=CHILD+0x48;
  if(mode==1)name_fail=1;
  if(mode==2)identity_fail=1;
  if(mode==3)fail_at=CHILD_METHOD+0x28;
  if(mode==4)child_next=CHILD_METHOD;
  if(mode==5){child_head=0x10000;chain_mode=1;}
  if(mode>=6)child_named=1;
  if(mode==6)child_params=8;
  if(mode==7)child_ret=0;
  if(mode==8)child_entry=0;
  if(mode==9)fail_at=CHILD_METHOD+0xb6;
  if(mode==10)fail_at=CHILD_METHOD+0xb8;
  if(mode==11)fail_at=CHILD_METHOD+0xd8;
  if(mode==12)child_entry=2;
#ifdef PRIOR
  assert(ui_find_method(CHILD,"SetText")==BASE_METHOD);
#else
  assert(!ui_find_method(CHILD,"SetText"));
  reset();assert(ui_find_method(CHILD,"SetText")==BASE_METHOD);
#endif
 }
#ifdef PRIOR
 puts("BASELINE NEGATIVE REPRO: inherited UI method selected after unknown list or incompatible named override");
#else
 puts("PASS actual UI method lookup: confirmed inheritance, valid override, reject uncertainty/incompatible override and recover");
#endif
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
 for label,source in (("prior",(root/"test_ui_method_baseline.inc").read_text()),("candidate",body)):
  c=Path(tmp)/(label+".c");exe=Path(tmp)/label
  c.write_text(mock+source+"\n"+checks)
  subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined",*(["-DPRIOR"] if label=="prior" else []),str(c),"-o",str(exe)],check=True)
  subprocess.run([str(exe)],check=True)
