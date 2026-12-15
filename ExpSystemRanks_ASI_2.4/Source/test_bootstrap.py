#!/usr/bin/env python3
"""Actual loader functions with mocked WinAPI boundaries, no Lua ABI calls."""
from pathlib import Path
import tempfile, subprocess
root=Path(__file__).parent
mock=r'''
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define __declspec(x)
'''
win=r'''
static unsigned scenario,debug_calls,open_calls,write_calls,close_calls,free_calls,start_calls;
static char appended[160];
static int weq(const W*a,const W*b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
D GetModuleFileNameW(H h,W*out,D cap){
 const W exe[]=L"C:\\Games\\Stalker2\\Binaries\\Win64\\Stalker2-Win64-Shipping.exe";
 assert(!h&&cap==1024);
 if(scenario==1)return 0;
 for(unsigned i=0;i<sizeof(exe)/sizeof(W);i++)out[i]=exe[i];
 return sizeof(exe)/sizeof(W)-1;
}
void OutputDebugStringW(const W*s){assert(s&&*s);debug_calls++;}
H CreateFileW(const W*path,D access,D share,void*sec,D mode,D flags,H tmpl){
 assert(weq(path,L"C:\\Games\\Stalker2\\Binaries\\Win64\\ExpSystemRanks.log"));
 assert(access==4&&share==3&&!sec&&mode==4&&flags==0x80&&!tmpl);
 open_calls++;
 return scenario==6?(H)-1:(H)2;
}
int WriteFile(H file,const void*buf,D len,D*written,void*ov){
 assert(file==(H)2&&len<sizeof(appended)&&!ov);
 memcpy(appended,buf,len);appended[len]=0;*written=len;write_calls++;return 1;
}
int CloseHandle(H h){assert(h==(H)2||h==(H)3);close_calls++;return 1;}
#ifdef BASELINE
int ESR_Start(void){start_calls++;return scenario!=4&&scenario!=6;}
#else
int ESR_StartWithEdition(unsigned edition){
#ifdef TEST_ASI
 assert(edition==ESR_ADAPTER_ASI);
#else
 assert(edition==ESR_ADAPTER_UE4SS);
#endif
 start_calls++;return scenario!=4&&scenario!=6;
}
#endif
static void reset(unsigned n){
 scenario=n;debug_calls=open_calls=write_calls=close_calls=free_calls=start_calls=0;appended[0]=0;
}
'''
uecheck=r'''
static int core_status(void){return scenario==5?3:1;}
H LoadLibraryExW(const W*path,H h,D flags){
 assert(weq(path,L"C:\\Games\\Stalker2\\Binaries\\Win64\\ESRNativeCore.dll")&&!h&&flags==0x1100);
 return scenario==2?(H)0:(H)1;
}
void *GetProcAddress(H h,const char*name){
 assert(h==(H)1);
#ifdef BASELINE
 if(!strcmp(name,"ESR_Start"))return scenario==3?0:(void*)&ESR_Start;
#else
 if(!strcmp(name,"ESR_StartWithEdition"))return scenario==3?0:(void*)&ESR_StartWithEdition;
#endif
 assert(!strcmp(name,"ESR_Status"));
 return scenario==7?0:(void*)&core_status;
}
int FreeLibrary(H h){assert(h==(H)1);free_calls++;return 1;}
int main(void){
 reset(2);assert(luaopen_ESRBootstrap(0)==0&&debug_calls==1);
#ifdef BASELINE
 assert(!open_calls&&!write_calls);
 puts("BASELINE NEGATIVE REPRO: missing core only emits debugger output");
#else
 assert(open_calls==1&&write_calls==1&&close_calls==1&&strstr(appended,"UE4SS CORE_LOAD"));
 reset(1);assert(luaopen_ESRBootstrap(0)==0&&debug_calls==1&&!open_calls&&!start_calls);
 reset(3);assert(luaopen_ESRBootstrap(0)==0&&free_calls==1&&!start_calls&&strstr(appended,"CORE_EXPORTS"));
 reset(7);assert(luaopen_ESRBootstrap(0)==0&&free_calls==1&&!start_calls&&strstr(appended,"CORE_EXPORTS"));
 reset(4);assert(luaopen_ESRBootstrap(0)==0&&start_calls==1&&free_calls==1&&strstr(appended,"CORE_START"));
 reset(5);assert(luaopen_ESRBootstrap(0)==0&&start_calls==1&&free_calls==1&&strstr(appended,"CORE_START"));
 reset(6);assert(luaopen_ESRBootstrap(0)==0&&start_calls==1&&debug_calls==1&&open_calls==1&&!write_calls&&!close_calls);
 reset(0);assert(luaopen_ESRBootstrap(0)==0&&start_calls==1&&free_calls==1&&!debug_calls&&!open_calls);
 puts("PASS UE4SS adapter: path, missing core/exports, startup rejection, terminal status, unavailable log, accepted start");
#endif
 return 0;
}
'''
asicheck=r'''
H CreateThread(void*a,U b,D(*entry)(void*),void*c,D d,D*e){
 assert(!a&&!b&&entry==launch&&!c&&!d&&!e);
 return scenario==8?0:(H)3;
}
int main(void){
 reset(0);assert(launch(0)==0&&start_calls==1&&!debug_calls&&!open_calls);
 reset(4);assert(launch(0)==1&&start_calls==1&&debug_calls==1&&write_calls==1&&strstr(appended,"ASI CORE_START"));
 reset(6);assert(launch(0)==1&&debug_calls==1&&open_calls==1&&!write_calls);
 reset(8);assert(DllMain(0,1,0)==1&&debug_calls==1&&!open_calls&&!start_calls);
 reset(0);assert(DllMain(0,1,0)==1&&close_calls==1&&!debug_calls);
 puts("PASS ASI adapter: accepted/rejected start, unavailable log, launch-thread failure (debug only)");
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
    for label, src, check in (
        ("baseline",(root/"test_bootstrap_baseline.inc").read_text(),uecheck),
        ("ue4ss",(root/"ue4ss_loader.c").read_text(),uecheck),
        ("asi",(root/"asi_loader.c").read_text(),asicheck),
    ):
        c=Path(tmp)/(label+".c")
        exe=Path(tmp)/label
        c.write_text(mock+src+win+check)
        flags=["-DBASELINE"] if label=="baseline" else ["-DTEST_ASI"] if label=="asi" else []
        subprocess.run(["clang","-fshort-wchar","-Wall","-Wextra","-Werror","-fsanitize=address,undefined","-I",str(root.resolve()),*flags,str(c),"-o",str(exe)],check=True)
        subprocess.run([str(exe)],check=True)


# A capped diagnostic message must not read its byte at the exclusive bound.
# Normal callers use C strings; this control uses an exact-sized fixture.
bound_mock=r'''
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef unsigned D;
typedef unsigned short W;
typedef void* H;
#define IMP
'''
bound_checks=r'''
static unsigned logged,expected=159;
D GetModuleFileNameW(H h,W*p,D n){(void)h;(void)p;(void)n;return 0;}
H CreateFileW(const W*p,D a,D b,void*c,D d,D e,H f){(void)p;(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;return (H)-1;}
int WriteFile(H f,const void*p,D n,D*w,void*o){(void)f;(void)p;(void)n;(void)w;(void)o;assert(0);return 0;}
int CloseHandle(H f){(void)f;assert(0);return 0;}
void OutputDebugStringW(const W*p){assert(p[0]=='x'&&p[expected-1]=='x'&&!p[expected]);logged++;}
static char message[159];
int main(void){memset(message,'x',sizeof(message));CALL_BOUND(message);assert(logged==1);\n#ifndef PRIOR_BOUND\n char short_message[3]={'x','x','x'};expected=3;CALL_BOUND(short_message);assert(logged==2);\n#endif\n return 0;}
'''
with tempfile.TemporaryDirectory() as tmp:
 for label,source in (("prior_bound",(root/"test_bootstrap_log_bound_baseline.inc").read_text()),("bound_candidate",(root/"bootstrap_log.h").read_text())):
  c=Path(tmp)/(label+".c");exe=Path(tmp)/label
  c.write_text(bound_mock+source+"\n"+("#define PRIOR_BOUND 1\n#define CALL_BOUND(x) bootstrap_failure(x)\n" if label=="prior_bound" else "#define CALL_BOUND(x) bootstrap_failure(x,(D)sizeof(x))\n")+bound_checks)
  subprocess.run(["clang","-O0","-g","-fshort-wchar","-fsanitize=address,undefined",str(c),"-o",str(exe)],check=True)
  result=subprocess.run([str(exe)],capture_output=True,text=True)
  if label=="prior_bound":
   assert result.returncode and "AddressSanitizer: global-buffer-overflow" in result.stderr,result.stderr
   print("BASELINE NEGATIVE REPRO: bootstrap message reads beyond exclusive bound")
  else:
   assert result.returncode==0,result.stderr
   print("PASS actual bootstrap message exclusive bound, 159 characters and terminator")
