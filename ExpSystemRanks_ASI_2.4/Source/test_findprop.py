#!/usr/bin/env python3
"""Replay actual property lookup with a synthetic derived/base class list.
No native game calls or unverified layout assumptions."""
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).parent
s=(root/"reflection.inc").read_text()
body=s[s.index("static U findprop("):s.index("\nstatic __attribute__((unused)) void class_props")]
mock=r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint64_t U;
static U fail_at,child_head,child_next,base_head,child_super;
static int name_fail,chain_mode;
static unsigned names;
enum { CHILD=0x1000, BASE=0x2000, CHILD_PROP=0x3000, BASE_PROP=0x4000, OTHER_PROP=0x5000 };
static int rd(U a,void*out,U n){
 if(n!=8||a==fail_at)return 0;
 U v=0;
 if(a==CHILD+0x50)v=child_head;
 else if(a==CHILD+0x40)v=child_super;
 else if(a==BASE+0x50)v=base_head;
 else if(a==BASE+0x40)v=0;
 else if(a==CHILD_PROP+0x20)v=1;
 else if(a==BASE_PROP+0x20)v=2;
 else if(a==OTHER_PROP+0x20)v=2;
 else if(a==CHILD_PROP+0x18)v=child_next;
 else if(a==BASE_PROP+0x18||a==OTHER_PROP+0x18)v=0;
 else if(chain_mode&&a>=0x10000&&a<0x10000+513*0x100){
  if((a&255)==0x20)v=1;
  else if((a&255)==0x18)v=(a&~255ULL)+0x100;
  else return 0;
 }else return 0;
 memcpy(out,&v,n);return 1;
}
static U q(U a){U v=0;rd(a,&v,8);return v;}
static int name(U id,char*out){
 names++;
 if(id==1&&name_fail)return 0;
 strcpy(out,id==2?"Target":"Other");
 return 1;
}
static int eq(const char*a,const char*b){return !strcmp(a,b);}
static void reset(void){
 fail_at=0;child_head=CHILD_PROP;child_next=0;base_head=BASE_PROP;child_super=BASE;
 name_fail=chain_mode=0;names=0;
}
'''
checks=r'''
int main(void){
 reset();assert(findprop(CHILD,"Target")==BASE_PROP); /* genuine inherited field */
 reset();child_head=0;assert(findprop(CHILD,"Target")==BASE_PROP); /* confirmed empty */
 reset();child_next=OTHER_PROP;assert(findprop(CHILD,"Target")==OTHER_PROP); /* derived match wins */
 reset();assert(!findprop(CHILD,"Absent"));
 reset();fail_at=CHILD+0x40;assert(!findprop(CHILD,"Target"));
 reset();child_super=CHILD;assert(!findprop(CHILD,"Target"));
 for(int mode=0;mode<6;mode++){
  reset();
  if(mode==0)fail_at=CHILD+0x50;
  if(mode==1)fail_at=CHILD_PROP+0x20;
  if(mode==2)name_fail=1;
  if(mode==3)fail_at=CHILD_PROP+0x18;
  if(mode==4)child_next=CHILD_PROP;
  if(mode==5){child_head=0x10000;chain_mode=1;}
#ifdef PRIOR
  assert(findprop(CHILD,"Target")==BASE_PROP);
#else
  assert(!findprop(CHILD,"Target"));
  reset();assert(findprop(CHILD,"Target")==BASE_PROP);
#endif
 }
#ifdef PRIOR
 puts("BASELINE NEGATIVE REPRO: inherited field selected after unreadable, cyclic or truncated derived list");
#else
 puts("PASS actual property traversal: confirmed inheritance, derived precedence, uncertain list rejection and recovery");
#endif
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
 for label,source in (("prior",(root/"test_findprop_baseline.inc").read_text()),("candidate",body)):
  c=Path(tmp)/(label+".c");exe=Path(tmp)/label
  c.write_text(mock+source+"\n"+checks)
  subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined",*(["-DPRIOR"] if label=="prior" else []),str(c),"-o",str(exe)],check=True)
  subprocess.run([str(exe)],check=True)
