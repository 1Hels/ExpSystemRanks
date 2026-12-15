#!/usr/bin/env python3
"""Exercise actual startup admission and worker exit with mocked WinAPI boundaries.
This tests host lifecycle, not engine discovery or Windows thread integration.
"""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).parent
source = (root / "probe.c").read_text()
state = source[source.index("enum {CORE_COLD"):source.index("/* Only raw, validated sources under frozen bindings/rates.")]
start = source.index("static D worker(void*p){")
end = source.index("\nint DllMain(", start)
body = ((root / "adapter_state.inc").read_text() + state + source[start:end]).replace("__declspec(dllexport) ", "")
assert "if(!worker_initialize(&base,&pe))return 0;core_mark_ready();D ui_ticks=0;" in source
mock = r'''
#include <assert.h>
#include <stdio.h>
typedef void *H;
typedef unsigned long D;
typedef unsigned long long U;
typedef unsigned short W;
static W path[1024];
static H core_module;
static unsigned thread_calls, failure, immediate, body_ready;
static D (*pending)(void*);
static D worker_body(void*);
static D GetModuleFileNameW(H h,W *out,D cap){
 const W input[]=L"C:\\Games\\Stalker2\\Binaries\\Win64\\ESRNativeCore.dll";
 assert(h==core_module && cap>=sizeof(input)/sizeof(W));
 if(failure==1)return 0;
 for(D i=0;i<sizeof(input)/sizeof(W);i++)out[i]=input[i];
 return sizeof(input)/sizeof(W)-1;
}
static int GetModuleHandleExW(D flags,const W *addr,H *out){
 assert(flags==5 && addr);*out=core_module;return failure!=2;
}
static H CreateThread(void *a,U b,D (*entry)(void*),void *c,D d,D *e){
 (void)a;(void)b;(void)d;(void)e;thread_calls++;
 if(failure==3)return 0;
 pending=entry;if(immediate)pending(c);
 return (H)2;
}
static int CloseHandle(H h){assert(h==(H)2);return 1;}
'''
baseline = r'''
static volatile long core_started;
static D worker(void *p){return worker_body(p);}
''' + (root / "test_start_baseline.inc").read_text() + r'''
static D worker_body(void *p){(void)p;return 0;}
int main(void){
 core_module=(H)1;(void)body_ready;
 assert(ESR_Start()==1 && thread_calls==1 && pending);
 pending(0);
 assert(ESR_Start()==1 && thread_calls==1);
 puts("BASELINE NEGATIVE REPRO: exited worker still accepted as started");
 return 0;
}
'''
check = r'''
static D worker_body(void *p){
 (void)p;
 assert(ESR_Status()==CORE_STARTING);
 if(body_ready){
  core_mark_ready();
  assert(ESR_Status()==CORE_READY);
  assert(ESR_Start()==1&&thread_calls==1);
 }
 return 0;
}
static void reset(void){
 /* Isolated mocked process scenarios, not a production restart path. */
 core_started=CORE_COLD;core_adapter=-1;core_module=(H)1;thread_calls=failure=immediate=body_ready=0;pending=0;
}
int main(void){
 const W expected[]=L"C:\\Games\\Stalker2\\Binaries\\Win64\\ExpSystemRanks.log";
 reset();assert(ESR_Status()==CORE_COLD);
 assert(ESR_StartWithEdition(99)==0&&ESR_Status()==CORE_COLD&&!thread_calls);
 assert(ESR_StartWithEdition(ESR_ADAPTER_ASI)==1&&ESR_Status()==CORE_STARTING);
 assert(adapter_name()[0]=='A'&&ESR_StartWithEdition(ESR_ADAPTER_UE4SS)==0&&ESR_Start()==0);
 for(unsigned i=0;i<sizeof(expected)/sizeof(W);i++)assert(path[i]==expected[i]);
 assert(thread_calls==1&&ESR_StartWithEdition(ESR_ADAPTER_ASI)==1&&thread_calls==1);
 pending(0);
 assert(ESR_Status()==CORE_FAILED&&ESR_StartWithEdition(ESR_ADAPTER_ASI)==0&&thread_calls==1);
 puts("PASS deferred worker rejection; duplicate start does not recreate worker; mixed adapters rejected");
 reset();assert(ESR_StartWithEdition(ESR_ADAPTER_UE4SS)==1&&adapter_name()[0]=='U');
 assert(ESR_StartWithEdition(ESR_ADAPTER_ASI)==0&&thread_calls==1);
 reset();body_ready=1;
 assert(ESR_Start()==1 && ESR_Status()==CORE_STARTING&&adapter_name()[0]=='u');
 pending(0);
 assert(ESR_Status()==CORE_FAILED && ESR_Start()==0 && thread_calls==1);
 puts("PASS initial discovery readiness publication and terminal exit");
 reset();immediate=1;
 assert(ESR_Start()==0 && ESR_Status()==CORE_FAILED && thread_calls==1);
 puts("PASS immediate worker rejection before CreateThread returns");
 for(unsigned i=1;i<=3;i++){
  reset();failure=i;
  assert(ESR_Start()==0 && ESR_Status()==CORE_FAILED);
  unsigned calls=thread_calls;
  assert(ESR_Start()==0 && thread_calls==calls);
 }
 puts("PASS path, module-pin and thread-creation failures are terminal");
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
    for label, code in (("baseline", mock + baseline), ("candidate", mock + body + check)):
        c = Path(tmp) / (label + ".c")
        exe = Path(tmp) / label
        c.write_text(code)
        subprocess.run(["clang","-std=c11","-fshort-wchar","-Wall","-Wextra","-Werror","-fsanitize=address,undefined","-I",str(root),str(c),"-o",str(exe)],check=True)
        subprocess.run([str(exe)],check=True)
