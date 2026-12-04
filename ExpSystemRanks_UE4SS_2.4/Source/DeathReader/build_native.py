"""Reproducible Windows x64 cross-build using Clang/LLD (tested with v17)."""
from pathlib import Path
import subprocess, shutil
ROOT=Path(__file__).resolve().parent
B=ROOT/'winbuild'; B.mkdir(exist_ok=True)
def run(*args): subprocess.run([str(x) for x in args],cwd=ROOT,check=True)
for tool in ('clang','lld-link'):
    if not shutil.which(tool): raise SystemExit('Missing '+tool+'; install LLVM and put it on PATH')
common=['clang','--target=x86_64-pc-windows-msvc','-O2','-ffreestanding','-fno-stack-protector','-fno-builtin','-funwind-tables','-c']
objs=[]
for src in ['Native_source.c','EmbeddedOozC.cpp','ooz/kraken.cpp','ooz/bitknit.cpp','ooz/lzna.cpp']:
    obj=B/(Path(src).name+'.obj'); objs.append(obj)
    opts=['-std=c++17','-fno-exceptions','-DDCR_FREESTANDING','-DNDEBUG','-msse4.1'] if src.endswith('.cpp') else []
    run(*common,*opts,src,'-o',obj)
obj=B/'win_support.obj';objs.append(obj)
run('clang','--target=x86_64-pc-windows-msvc','-c','win_support.s','-o',obj)
libs=[]
for dll in ['kernel32','msvcrt']:
    lib=B/(dll+'.lib'); libs.append(lib)
    run('lld-link','/lib','/def:'+dll+'.def','/machine:x64','/out:'+str(lib))
run('lld-link','/dll','/entry:DllMain','/nodefaultlib','/machine:x64','/subsystem:windows','/out:'+str(B/'DCRNativeMulti.dll'),*objs,*libs)
print('Built',B/'DCRNativeMulti.dll')
