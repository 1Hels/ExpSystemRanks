#!/usr/bin/env python3
"""Actual old/current widget target selection on a synthetic complete tree.
No UI modification or game runtime is performed."""
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).parent
s=(root/"ui.inc").read_text()
body=s[s.index("static int ui_selection_class("):s.index("\n/* Import our own PNGs")]
mock=r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint64_t U;
enum { A=0x1000,B=0x2000,ROOT=0x3000,IMAGE=0x4000,BOX=0x5000,LEAF=0x6000,BASE=0x7000 };
static U names_fail,identity_fail,read_fail,class_fail,types[3];
static const char*names[3];static int walk_fail,cycle;
static int idx(U o){return o==A?0:o==B?1:o==ROOT?2:-1;}
static U ui_ptr(U o,const char*s){(void)o;(void)s;return ROOT;}
static int ui_walk(U o,U*out,int cap){(void)o;assert(cap>=3);if(walk_fail)return -1;out[0]=ROOT;out[1]=A;out[2]=B;return 3;}
static int object_valid(U o){return idx(o)>=0&&o!=identity_fail;}
static int objname(U o,char*s){
 if(o==names_fail||o==class_fail)return 0;
 int i=idx(o);const char*n=i>=0?names[i]:o==IMAGE?"Image":o==BOX?"SizeBox":o==LEAF?"Leaf":o==BASE?"Base":0;
 if(!n)return 0;strcpy(s,n);return 1;
}
static int eq(const char*a,const char*b){return !strcmp(a,b);}
static int contains(const char*a,const char*b){return strstr(a,b)!=0;}
static void str(const char*s){(void)s;}
static int rd(U a,void*out,U n){
 if(n!=8||a==read_fail)return 0;U v=0;
 int i=idx(a-0x10);
 if(i>=0)v=types[i];
 else if(a==IMAGE+0x40||a==BOX+0x40||a==LEAF+0x40)v=cycle&&a==LEAF+0x40?LEAF:BASE;
 else if(a==BASE+0x40)v=0;
 else return 0;
 memcpy(out,&v,n);return 1;
}
static U q(U a){U v=0;rd(a,&v,8);return v;}
static int derives(U cls,const char*target){
 for(int i=0;cls&&i<32;i++){char n[256];if(!objname(cls,n))return 0;if(eq(n,target))return 1;U next=q(cls+0x40);if(next==cls)return 0;cls=next;}return 0;
}
static void reset(void){
 names_fail=identity_fail=read_fail=class_fail=0;walk_fail=cycle=0;
 names[0]="Target";names[1]="Other";names[2]="Root";types[0]=BOX;types[1]=LEAF;types[2]=LEAF;
}
static void icon_reset(void){reset();names[0]="RankIcon";names[1]="Other";types[0]=IMAGE;}
'''
checks=r'''
int main(void){
 reset();assert(ui_named_child(ROOT,"Target","SizeBox")==A);
 reset();names[1]="Target";assert(!ui_named_child(ROOT,"Target",0));
 reset();names[1]="Target";assert(ui_named_child(ROOT,"Target","SizeBox")==A); /* known different type */
 reset();walk_fail=1;assert(!ui_named_child(ROOT,"Target",0));
 for(int m=0;m<4;m++){
  reset();names[1]="Target";types[1]=BOX;
  if(m==0)names_fail=B;
  if(m==1){names[1]="Other";identity_fail=B;}
  if(m==2)read_fail=B+0x10;
  if(m==3){types[1]=LEAF;class_fail=LEAF;}
#ifdef PRIOR
  assert(ui_named_child(ROOT,"Target","SizeBox")==A);
#else
  assert(!ui_named_child(ROOT,"Target","SizeBox"));
  reset();assert(ui_named_child(ROOT,"Target","SizeBox")==A);
#endif
 }
 icon_reset();assert(icon_image(ROOT)==A);
 icon_reset();names[0]="Picture";assert(icon_image(ROOT)==A);
 icon_reset();types[1]=IMAGE;names[1]="OtherIcon";assert(!icon_image(ROOT));
 icon_reset();types[1]=IMAGE;names[1]="Background";assert(icon_image(ROOT)==A);
 icon_reset();walk_fail=1;assert(!icon_image(ROOT));
 for(int m=0;m<5;m++){
  icon_reset();
  if(m==0){types[1]=IMAGE;names_fail=B;}
  if(m==1)class_fail=LEAF;
  if(m==2)read_fail=B+0x10;
  if(m==3)identity_fail=B;
  if(m==4)cycle=1;
#ifdef PRIOR
  assert(icon_image(ROOT)==A);
#else
  assert(!icon_image(ROOT));
  icon_reset();assert(icon_image(ROOT)==A);
#endif
 }
#ifdef PRIOR
 puts("BASELINE NEGATIVE REPRO: widget uniqueness accepted despite unresolved node/name/class");
#else
 puts("PASS actual named child and icon selection: unknown observations reject, unique/known-type/fallback recovery retained");
#endif
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
 for label,source in (("prior",(root/"test_ui_selection_baseline.inc").read_text()),("candidate",body)):
  c=Path(tmp)/(label+".c");exe=Path(tmp)/label
  c.write_text(mock+source+"\n"+checks)
  subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined",*(["-DPRIOR"] if label=="prior" else []),str(c),"-o",str(exe)],check=True)
  subprocess.run([str(exe)],check=True)
