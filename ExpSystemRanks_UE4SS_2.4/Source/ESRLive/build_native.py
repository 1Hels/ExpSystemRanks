from pathlib import Path
import subprocess
root=Path(__file__).resolve().parent
for args in [ ['lld-link','/lib','/def:kernel32.def','/machine:x64','/out:kernel32.lib'], ['clang','--target=x86_64-pc-windows-msvc','-O2','-ffreestanding','-fno-stack-protector','-funwind-tables','-c','native.c','-o','native.obj'], ['lld-link','/dll','/entry:DllMain','/nodefaultlib','/machine:x64','/dynamicbase','/nxcompat','/out:ESRLive.dll','native.obj','kernel32.lib'] ]:
    subprocess.run(args,cwd=root,check=True)
