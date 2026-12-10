#!/usr/bin/env python3
"""Exercise the actual ESR_Start path builder using a host-side WinAPI mock."""
from pathlib import Path
import subprocess
import tempfile

source = Path(__file__).with_name("probe.c").read_text()
start = source.index("__declspec(dllexport) int ESR_Start(void){")
end = source.index("\nint DllMain(", start)
body = source[start:end].replace("__declspec(dllexport) ", "", 1)
mock = r'''
#include <assert.h>
#include <stdio.h>
#include <stddef.h>
typedef void *H;
typedef unsigned long D;
typedef unsigned long long U;
typedef unsigned short W;
static W path[1024];
static H core_module=(H)1;
static volatile long core_started;
static unsigned thread_calls;
static D worker(void *p){(void)p;return 0;}
static D GetModuleFileNameW(H h,W *out,D cap){
 const W input[]=L"C:\\Games\\Stalker2\\Binaries\\Win64\\ESRNativeCore.dll";
 assert(h==core_module && cap>=sizeof(input)/sizeof(W));
 for(D i=0;i<sizeof(input)/sizeof(W);i++)out[i]=input[i];
 return sizeof(input)/sizeof(W)-1;
}
static int GetModuleHandleExW(D flags,const W *addr,H *out){
 assert(flags==5 && addr);*out=core_module;return 1;
}
static H CreateThread(void *a,U b,D (*entry)(void*),void *c,D d,D *e){
 (void)a;(void)b;(void)c;(void)d;(void)e;assert(entry==worker);
 thread_calls++;return (H)2;
}
static int CloseHandle(H h){assert(h==(H)2);return 1;}
'''
check = r'''
int main(void){
 const W expected[]=L"C:\\Games\\Stalker2\\Binaries\\Win64\\ExpSystemRanks.log";
 assert(ESR_Start()==1);
 for(unsigned i=0;i<sizeof(expected)/sizeof(W);i++)assert(path[i]==expected[i]);
 assert(thread_calls==1);
 assert(ESR_Start()==1 && thread_calls==1);
 puts("PASS actual ESR_Start common log path and single start");
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
    c = Path(tmp)/"test.c"
    exe = Path(tmp)/"test"
    c.write_text(mock + "\n" + body + "\n" + check)
    subprocess.run(["clang","-std=c11","-fshort-wchar","-Wall","-Wextra","-Werror",str(c),"-o",str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
