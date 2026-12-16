#!/usr/bin/env python3
"""Exercise actual native entry admission, including changed masked-tail bytes
and legitimate ProcessEvent prologue hooks (UE4SS) while rejecting arbitrary
prologue corruption, changed signatures and unreadable/unexecutable targets.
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
static U image=0x10000000,hook_target=0x10002000,bad_target=0,ptr_loc=0,ptr_val=0;
static int which,mode,reads;
static int rd(U a,void*out,U n);
static int code_page(U a){return a&&mode!=3&&a!=bad_target&&profile&&a>=image&&a<image+profile->size;}
#include "native_entry.inc"
static void w32(void*p,U v){memcpy(p,&v,4);}
static void w64(void*p,U v){memcpy(p,&v,8);}
static int rd(U a,void*out,U n){
 reads++;if(mode==4)return 0;
 U entry=image+(which?profile->process:profile->fname);
 unsigned len=which?sizeof(native_1_bytes):sizeof(native_0_bytes);
 if(a==ptr_loc&&ptr_loc&&n==8){if(mode==12)return 0;if(ptr_val)w64(out,ptr_val);else memset(out,0,8);return 1;}
 if(a!=entry||n!=len)return 0;
 const unsigned char *s=which?native_1_bytes:native_0_bytes;
 memcpy(out,s,len);
 unsigned char *b=(unsigned char*)out;
 if(mode==1)b[0]=0xe9;
 if(mode==2)b[16]^=1;
 if(mode==5)b[which?47:26]^=1;
 if(mode==10||mode==18){
  int64_t rel=(int64_t)hook_target-(int64_t)(entry+5);
  b[0]=0xe9;w32(b+1,(U)(uint32_t)(int32_t)rel);
  if(mode==18)b[16]^=1;
 }
 if(mode==11||mode==12){
  b[0]=0xff;b[1]=0x25;w32(b+2,0);ptr_loc=entry+6;
 }
 if(mode==13||mode==14||mode==15){
  b[0]=0x48;b[1]=0xb8;w64(b+2,hook_target);b[10]=0xff;
  b[11]=(mode==15)?0xe1:0xe0;
 }
 if(mode==16)b[0]=0xcc;
 if(mode==17){b[0]=0xeb;b[1]=0x7e;} /* target beyond executable marker */
 return 1;
}
static void reset(void){which=mode=reads=0;ptr_loc=ptr_val=bad_target=0;}
'''
checks=r'''
static void fresh(const GameProfile *p,int w){reset();profile=layout_profile=p;which=w;}
int main(void){
 for(int i=0;i<3;i++)for(which=0;which<2;which++){
  fresh(&game_profiles[i],which);
  assert(native_entry_ready(which));
  for(mode=1;mode<=4;mode++)assert(!native_entry_ready(which));
  fresh(&game_profiles[i],which);layout_profile=&game_profiles[(i+1)%3];assert(!native_entry_ready(which));
  fresh(&game_profiles[i],which);GameProfile copy=*profile;copy.size=which?copy.process+1:copy.fname+1;profile=&copy;
  int before=reads;assert(!native_entry_ready(which)&&reads==before);
 }
 /* FName stays strict: an entry jump is not a legitimate hook here. */
 fresh(&game_profiles[0],0);mode=10;assert(!native_entry_ready(0));
 /* ProcessEvent may be detoured by other loaders (UE4SS). Accept only a
    recognized executable transfer in bytes 0..15 with bytes 16+ intact. */
 fresh(&game_profiles[0],1);mode=10;assert(native_entry_ready(1));
 fresh(&game_profiles[0],1);mode=10;bad_target=hook_target;assert(!native_entry_ready(1));
 fresh(&game_profiles[1],1);mode=10;assert(native_entry_ready(1));
 fresh(&game_profiles[2],1);mode=10;assert(native_entry_ready(1));
 fresh(&game_profiles[0],1);mode=11;ptr_val=hook_target;assert(native_entry_ready(1));
 fresh(&game_profiles[0],1);mode=11;ptr_val=0;assert(!native_entry_ready(1));
 fresh(&game_profiles[0],1);mode=11;ptr_val=hook_target;bad_target=hook_target;assert(!native_entry_ready(1));
 fresh(&game_profiles[0],1);mode=12;assert(!native_entry_ready(1));
 fresh(&game_profiles[0],1);mode=13;assert(native_entry_ready(1));
 fresh(&game_profiles[0],1);mode=13;bad_target=hook_target;assert(!native_entry_ready(1));
 fresh(&game_profiles[0],1);mode=15;assert(!native_entry_ready(1));
 fresh(&game_profiles[0],1);mode=16;assert(!native_entry_ready(1));
 fresh(&game_profiles[0],1);mode=17;assert(native_entry_ready(1));
 fresh(&game_profiles[0],1);mode=18;assert(!native_entry_ready(1));
 fresh(&game_profiles[0],1);mode=13;assert(native_entry_ready(1));
 profile=layout_profile=&game_profiles[0];which=1;mode=2;
 assert(!native_process_call(1,2,0));assert(!native_process_call(0,2,0));
 puts("PASS native entry admission: originals all three profiles; strict FName; ProcessEvent recognizes executable E9/EB/FF25/mov-jmp hooks only with intact signature tail, rejects corrupt/invalid/non-executable detours");
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
 c=Path(tmp)/"test.c";exe=Path(tmp)/"test";c.write_text(mock+checks,encoding="utf-8")
 subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined","-I",str(root),str(c),"-o",str(exe)],check=True)
 subprocess.run([str(exe)],check=True)
