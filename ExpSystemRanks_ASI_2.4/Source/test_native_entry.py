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
static const GameProfile *profile;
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
static void fresh(const GameProfile *p,int w){reset();profile=p;which=w;}
int main(void){
 for(int i=0;i<3;i++)for(which=0;which<2;which++){
  fresh(&game_profiles[i],which);
  assert(native_entry_ready(which));
  for(mode=1;mode<=4;mode++)assert(!native_entry_ready(which));
  fresh(&game_profiles[i],which);profile=0;assert(!native_entry_ready(which));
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
 profile=&game_profiles[0];which=1;mode=2;
 assert(!native_process_call(1,2,0));assert(!native_process_call(0,2,0));
 puts("PASS native entry admission without layout-profile dependency: originals all three reference vectors; strict FName; ProcessEvent recognizes executable E9/EB/FF25/mov-jmp hooks only with intact signature tail, rejects corrupt/invalid/non-executable detours");
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
 c=Path(tmp)/"test.c";exe=Path(tmp)/"test";c.write_text(mock+checks,encoding="utf-8")
 subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined","-I",str(root),str(c),"-o",str(exe)],check=True)
 subprocess.run([str(exe)],check=True)

# Synthetic PE resolver replay of actual production ed_resolve: original Tick,
# FF25-hooked Tick discovery, and tail/prefix negative controls.
resolver_slice=ed[:ed.index("/* Read-only check")]
def pat_tokens(name):
    if name=="TICK_HOOK_FF25":
        s=re.search(r'ed_tick_hook_pattern=\{"TICK_HOOK_FF25","([^"]+)",(\d+)\}',ed)
    else:
        s=re.search(r'\{"'+name+r'","([^"]+)",(\d+)\}',ed)
    return s[1].split()
def pat_bytes(name,hook_fill=0):
    return [0 if t=="??" else int(t,16) for t in pat_tokens(name)]
def c_array(name,vals):
    return "static const unsigned char "+name+"[]={"+",".join(str(x) for x in vals)+"};\n"
orig_tick=pat_bytes("TICK")
assert len(orig_tick)==len(pat_bytes("TICK_HOOK_FF25"))==62
arrays="".join(c_array(n,pat_bytes(n)) for n in ["FNAME","PROCESS_EVENT","GMALLOC","SID_TABLE","QUEST_MANAGER","TICK"])+c_array("TICK_HOOK",pat_bytes("TICK_HOOK_FF25"))
resolver_mock=r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t D;typedef uint64_t U;
typedef struct {unsigned size,stamp,checksum,gobj,gmalloc,fname,process,tick,sid,quest,quest_ins;} GameProfile;
#define BASE 0x10000000ULL
static unsigned char mem[0x10000];
static const char *last_str;
static void str(const char*s){last_str=s;}
static void field(const char*s,U v){(void)s;(void)v;}
static void metric(const char*s,U v){(void)s;(void)v;}
static D u32(const unsigned char*p){return (D)p[0]|((D)p[1]<<8)|((D)p[2]<<16)|((D)p[3]<<24);}
static void w32(unsigned char*p,U v){p[0]=(unsigned char)v;p[1]=(unsigned char)(v>>8);p[2]=(unsigned char)(v>>16);p[3]=(unsigned char)(v>>24);}
static void w16(unsigned char*p,U v){p[0]=(unsigned char)v;p[1]=(unsigned char)(v>>8);}
static int rd(U a,void*out,U n){
 if(a<BASE||n>sizeof(mem)||a-BASE>sizeof(mem)-n)return 0;
 memcpy(out,mem+(a-BASE),(size_t)n);return 1;
}
'''+arrays+resolver_slice+r'''
static void put_pat(U rva,const unsigned char*p,unsigned n){memcpy(mem+rva,p,n);}
static void build_image(int mode){
 memset(mem,0,sizeof(mem));
 w32(mem+0x100,0x4550);w16(mem+0x104,0x8664);w16(mem+0x118,0x20b);
 w16(mem+0x106,1);w16(mem+0x114,240);w32(mem+0x150,0x10000);
 /* section header at pe+24+opt = 0x100+24+240 = 0x208 */
 w32(mem+0x208+8,0x8000);w32(mem+0x208+12,0x1000);w32(mem+0x208+36,0x20000000);
 put_pat(0x1100,FNAME,sizeof(FNAME));
 put_pat(0x1200,PROCESS_EVENT,sizeof(PROCESS_EVENT));
 /* ProcessEvent validation tail: 39 05 rel32 and 48 8b 15 rel32 */
 mem[0x1200+63]=0x39;mem[0x1200+64]=0x05;mem[0x1200+80]=0x15;
 U a=0x234,c=a-0x14;
 w32(mem+0x1200+65,(U)(a-(0x1200+63+6)));
 w32(mem+0x1200+81,(U)(c-(0x1200+78+7)));
 put_pat(0x1300,GMALLOC,sizeof(GMALLOC));w32(mem+0x1300+3,(U)(0x3000-(0x1300+7)));
 put_pat(0x1400,SID_TABLE,sizeof(SID_TABLE));w32(mem+0x1400+3,(U)(0x3008-(0x1400+7)));
 put_pat(0x1500,QUEST_MANAGER,sizeof(QUEST_MANAGER));w32(mem+0x1500+3,(U)(0x3010-(0x1500+7)));
 const unsigned offs[]={0x5c,0xb8,0x114};
 for(unsigned k=0;k<3;k++){unsigned o=0x1500+offs[k];mem[o]=0x48;mem[o+1]=0x8b;mem[o+2]=0x0d;w32(mem+o+3,(U)(0x3010-(o+7)));}
 if(mode==1){put_pat(0x2000,TICK_HOOK,sizeof(TICK_HOOK));}
 else if(mode==2){put_pat(0x2000,TICK_HOOK,sizeof(TICK_HOOK));mem[0x2000+10]^=1;}
 else if(mode==3){put_pat(0x2000,TICK,sizeof(TICK));mem[0x2000+8]^=1;}
 else if(mode==4){put_pat(0x2000,TICK_HOOK,sizeof(TICK_HOOK));mem[0x2000]=0xfe;}
 else {put_pat(0x2000,TICK,sizeof(TICK));}
}
int main(void){
 GameProfile out={0};
 build_image(0);assert(ed_resolve(BASE,0x100,&out)&&out.tick==0x2000&&out.fname==0x1100&&out.process==0x1200&&out.gobj==0x210);
 build_image(1);assert(ed_resolve(BASE,0x100,&out)&&out.tick==0x2000);
 build_image(2);assert(!ed_resolve(BASE,0x100,&out));
 build_image(3);assert(!ed_resolve(BASE,0x100,&out));
 build_image(4);assert(!ed_resolve(BASE,0x100,&out));
 puts("PASS actual ed_resolve: original Tick and FF25-hooked Tick discovered without version/profile fallback; changed tail/prefix/hook rejected");
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
 c=Path(tmp)/"resolver.c";exe=Path(tmp)/"resolver";c.write_text(resolver_mock,encoding="utf-8")
 subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined","-I",str(root),str(c),"-o",str(exe)],check=True)
 subprocess.run([str(exe)],check=True)
