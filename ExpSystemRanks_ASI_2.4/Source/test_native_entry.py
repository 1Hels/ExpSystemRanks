#!/usr/bin/env python3
"""Exercise actual native entry admission, including changed masked-tail bytes.
Original signatures are cross-checked against the discovery and layout sources.
No native game calls are made by this test."""
from pathlib import Path
import tempfile,subprocess,re
root=Path(__file__).parent
native=(root/"native_entry.inc").read_text()
ed=(root/"engine_discovery.inc").read_text()
layout=(root/"layout_activation.h").read_text()
for i,n in enumerate(("FNAME","PROCESS_EVENT")):
 pattern=re.search(r'\{"'+n+r'","([^"]+)",16\}',ed)[1].split()
 head=re.search(r'layout_'+("process" if i else "fname")+r'_head\[\]=\{([^}]+)\}',layout)[1].split(",")
 expected=[int(x,16) for x in head]+[0 if x=="??" else int(x,16) for x in pattern[16:]]
 mask=[1]*16+[int(x!="??") for x in pattern[16:]]
 for name,values in (("bytes",expected),("mask",mask)):
  actual=[int(x,0) for x in re.search(r'native_'+str(i)+'_'+name+r'\[\]=\{([^}]+)\}',native)[1].split(",")]
  assert actual==values,(n,name)
mock=r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t D;typedef uint64_t U;
#include "game_profiles.h"
static const GameProfile *profile,*layout_profile;
static U image=0x10000000;
static int which,mutation,reads;
static int rd(U a,void*out,U n);
static int code_page(U a){return a&&mutation!=3;}
#include "native_entry.inc"
static int rd(U a,void*out,U n){
 reads++;if(mutation==4)return 0;
 const unsigned char *s=which?native_1_bytes:native_0_bytes;
 unsigned len=which?sizeof(native_1_bytes):sizeof(native_0_bytes);
 if(a!=image+(which?profile->process:profile->fname)||n!=len)return 0;
 memcpy(out,s,n);
 if(mutation==1)((unsigned char*)out)[0]=0xe9;
 if(mutation==2)((unsigned char*)out)[16]^=1;
 if(mutation==5)((unsigned char*)out)[which?47:26]^=1;
 return 1;
}
int main(void){
 for(int i=0;i<2;i++)for(which=0;which<2;which++){
  profile=layout_profile=&game_profiles[i];mutation=0;
  assert(native_entry_ready(which));
  for(mutation=1;mutation<=4;mutation++)assert(!native_entry_ready(which));
  mutation=0;layout_profile=&game_profiles[1-i];assert(!native_entry_ready(which));
  layout_profile=profile;GameProfile copy=*profile;copy.size=which?copy.process+1:copy.fname+1;profile=&copy;
  int before=reads;assert(!native_entry_ready(which)&&reads==before);
 }
 profile=layout_profile=&game_profiles[0];which=1;mutation=1;
 assert(!native_process_call(1,2,0));assert(!native_process_call(0,2,0));
 puts("PASS native entry admission: original heads/tails both profiles; detours, changed tail, unreadable/non-executable/out-of-image/foreign vector refused");
}
'''
with tempfile.TemporaryDirectory() as tmp:
 c=Path(tmp)/"test.c";exe=Path(tmp)/"test";c.write_text(mock)
 subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined","-I",str(root),str(c),"-o",str(exe)],check=True)
 subprocess.run([str(exe)],check=True)
