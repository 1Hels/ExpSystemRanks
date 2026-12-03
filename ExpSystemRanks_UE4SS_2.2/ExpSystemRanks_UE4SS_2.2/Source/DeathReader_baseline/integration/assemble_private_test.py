"""Package the merged mod AFTER a rebuilt embedded Windows DLL is available.
This verifies structure and baseline hashes, not game compatibility. Private test only.
"""
import argparse, hashlib, struct, zipfile
from pathlib import Path
ROOT=Path(__file__).resolve().parent
MOD='Stalker2/Binaries/Win64/ue4ss/Mods/ExpSystemRanks/'
DLL=MOD+'DCRNativeMulti.dll'
PLATFORM=MOD+'DCR_platform.txt'
MAIN=MOD+'Scripts/main.lua'
MAIN_SHA='b0dac07ebf6ec624e8e15b23a33b88490eb49574a5d6f2a11380a31c31b2b169'
NATIVE_SHA='72c3f5f578ff3fef7ce53dc6ed364ed8b51b539fcc5e2785f4c7a047060a8646'
def digest(b):return hashlib.sha256(b).hexdigest()
def verify_pe64(d):
    if len(d)<64 or d[:2]!=b'MZ':raise ValueError('Not a PE DLL')
    off=struct.unpack_from('<I',d,60)[0]
    if off+26>len(d) or d[off:off+4]!=b'PE\0\0':raise ValueError('Invalid PE')
    machine=struct.unpack_from('<H',d,off+4)[0]
    flags=struct.unpack_from('<H',d,off+22)[0]
    magic=struct.unpack_from('<H',d,off+24)[0]
    if machine!=0x8664 or not flags&0x2000 or magic!=0x20b:raise ValueError('Expected x64 Windows DLL')
    for marker in (b'luaopen_dcr_native\0',b'luaopen_dcr_stop\0',b'ooz_embedded'):
        if marker not in d:raise ValueError('Missing expected DLL marker '+str(marker))
    if b'ooz_standalone_hidden' in d:raise ValueError('Legacy decoder marker remains')
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--main',type=Path,required=True);p.add_argument('--native',type=Path,required=True)
    p.add_argument('--dll',type=Path,required=True);p.add_argument('--out',type=Path,required=True)
    p.add_argument('--private-test',action='store_true',required=True)
    a=p.parse_args()
    if digest(a.main.read_bytes())!=MAIN_SHA or digest(a.native.read_bytes())!=NATIVE_SHA:raise ValueError('Baseline archive differs from supplied 1.0.15b / Native 1.0')
    d=a.dll.read_bytes();verify_pe64(d)
    if a.out.exists():raise FileExistsError(a.out)
    with zipfile.ZipFile(a.main) as m,zipfile.ZipFile(a.native) as n:
        if d==n.read(DLL):raise ValueError('Old DLL supplied')
        data={name:m.read(name) for name in m.namelist() if name!='README_ESR_Main.txt'}
        data[MAIN]=(ROOT/'main.lua').read_bytes();data[DLL]=d;data[PLATFORM]=n.read(PLATFORM)
        data['README_PRIVATE_TEST.txt']=('ExpSystemRanks 1.0.15b + embedded native reader development test.\n'
          'Requires UE4SS and MCM as before. Remove old split/combined versions first.\n'
          'Windows/game runtime compatibility requires validation. Private test only.\n'
          'Platform AUTO/GOG/STEAM/EOS as in the original reader.\n').encode()
        data['THIRD_PARTY_NOTICES.md']=(ROOT.parent/'THIRD_PARTY_NOTICES.md').read_bytes()
        data['OOZ_COPYING.txt']=(ROOT.parent/'ooz'/'COPYING').read_bytes()
        with zipfile.ZipFile(a.out,'x',zipfile.ZIP_DEFLATED) as out:
            for k,v in data.items():out.writestr(k,v)
        with zipfile.ZipFile(a.out) as out:
            assert out.testzip() is None
            assert all(out.read(k)==v for k,v in data.items())
            assert all(out.read(k)==m.read(k) for k in m.namelist() if k not in (MAIN,'README_ESR_Main.txt'))
    print('Private test package written:',a.out)
if __name__=='__main__':main()
