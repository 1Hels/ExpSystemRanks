#!/usr/bin/env python3
"""Exercise current name admission and ownership state with local stubs.
The exception branch is selected synthetically; Windows SEH/Unreal ABI,
real allocator ownership and recovery after a real exception remain untested."""
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).parent
s=(root/"probe.c").read_text()
body=s[s.index("static int name(U id,"):s.index("/* Validated sparse maps")]
mock=r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint64_t U;typedef uint16_t W;
typedef struct {W*data;int num,cap;} FString;
static unsigned mode,calls,frees,logs,preflight_done,metadata_reads;
static int names_ok=1;
static U image;
static struct {U gmalloc,fname;} cfg,*profile=&cfg;
#define __try if(mode!=12)
#define __except(x) else
static W data[8]={ 'N','a','m','e',0 };
static void fake_name(const U*id,FString*f){
 (void)id;calls++;*f=(FString){data,5,8};
 if(mode==4)f->num=0;
 if(mode==5)data[4]='x';
 if(mode==6)f->num=257;
 if(mode==8)f->cap=3;
 if(mode==11)f->data=0;
}
static void fake_free(void*owner,void*ptr){assert(owner==(void*)(uintptr_t)100&&ptr==data);frees++;}
static U q(U a){
 metadata_reads++;
 if(a==20)return mode==1?0:(mode==9&&calls)||(mode==13&&preflight_done)?101:100;
 if(a==100)return mode==2?0:mode==14&&preflight_done?201:200;
 if(a==200+0x48)return mode==15&&preflight_done?0:(U)(uintptr_t)&fake_free;
 return 0;
}
static int executable(U a){return a==(U)(uintptr_t)&fake_free;}
static int code_page(U a){return executable(a)&&!(mode==10&&calls);}
static int native_entry_ready(int process){assert(!process);preflight_done=1;return mode!=3;}
static int rd(U a,void*out,U n){
 if(a==20||a==100||a==200+0x48){
  assert(n==8);if(mode==16&&preflight_done)return 0;
  U value=q(a);memcpy(out,&value,8);return 1;
 }
 if(mode==7||a!=(U)(uintptr_t)data||n>sizeof(data))return 0;memcpy(out,data,n);return 1;
}
static void str(const char*s){(void)s;logs++;}
static void reset(unsigned m){
 mode=m;names_ok=1;calls=frees=logs=preflight_done=metadata_reads=0;profile=&cfg;data[4]=0;cfg.gmalloc=20;cfg.fname=(U)(uintptr_t)&fake_name;
}
'''
checks=r'''
int main(void){
 char out[256];
 reset(0);assert(name(1,out)&&!strcmp(out,"Name")&&calls==1&&frees==1&&names_ok);
 for(unsigned m=1;m<=3;m++){
  reset(m);assert(!name(1,out)&&!calls&&!frees&&names_ok);
  mode=0;assert(name(1,out)&&calls==1&&frees==1&&names_ok);
 }
 for(unsigned m=4;m<=7;m++){
  reset(m);assert(!name(1,out)&&calls==1);
  if(m==6){assert(!names_ok&&!frees);continue;} /* invalid count > capacity */
  assert(names_ok&&frees==1);
  mode=0;data[4]=0;assert(name(1,out)&&calls==2&&frees==2);
 }
 for(unsigned m=8;m<=10;m++){
  reset(m);assert(!name(1,out)&&calls==1&&!frees&&!names_ok&&logs==1);
  mode=0;assert(!name(1,out)&&calls==1&&!frees);
 }
 reset(11);assert(!name(1,out)&&calls==1&&!frees&&names_ok);
 mode=0;assert(name(1,out)&&calls==2&&frees==1);
 reset(12);assert(!name(1,out)&&!calls&&!frees&&!names_ok&&logs==1);
 mode=0;assert(!name(1,out)&&!calls&&!frees);
 puts("PASS actual name admission: transient preflight/output rejection recovers; uncertain ownership and modeled exception remain latched");
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
 c=Path(tmp)/"test.c";exe=Path(tmp)/"test";c.write_text(mock+body+checks)
 subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined","-fno-sanitize-recover=all",str(c),"-o",str(exe)],check=True)
 subprocess.run([str(exe)],check=True)

preflight_checks=r'''
int main(void){
 char out[256];
 for(unsigned m=13;m<=15;m++){
  reset(m);assert(!name(1,out));
#ifdef PRIOR
  assert(calls==1&&!frees&&!names_ok&&logs==1);
#else
  assert(!calls&&!frees&&names_ok&&!logs);
  mode=0;assert(name(1,out)&&calls==1&&frees==1);
#endif
 }
 reset(16);
#ifdef PRIOR
 assert(name(1,out)&&calls==1&&frees==1);
 reset(0);names_ok=0;assert(!name(1,out)&&metadata_reads>0);
 puts("BASELINE NEGATIVE REPRO: allocator identity change reaches name call and permanently latches; disabled path still reads metadata");
#else
 assert(!name(1,out)&&!calls&&names_ok);
 reset(0);names_ok=0;assert(!name(1,out)&&!metadata_reads);
 reset(0);profile=0;assert(!name(1,out)&&!metadata_reads);
 reset(0);assert(!name(1,0)&&!metadata_reads);
 puts("PASS actual name preflight: repeated checked allocator identity, no call or latch on transient change, disabled/null guards");
#endif
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
 for label,source in (("prior",(root/"test_name_preflight_baseline.inc").read_text()),("candidate",body)):
  c=Path(tmp)/(label+".c");exe=Path(tmp)/label
  c.write_text(mock+source+preflight_checks)
  subprocess.run(["clang","-O1","-g","-fsanitize=address,undefined","-fno-sanitize-recover=all",*(["-DPRIOR"] if label=="prior" else []),str(c),"-o",str(exe)],check=True)
  subprocess.run([str(exe)],check=True)
