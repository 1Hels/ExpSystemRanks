#!/usr/bin/env python3
"""Actual decoder scalar functions/expressions under UBSan. No native game call.
Historical fixtures are exact slices of the pre-screen revision.
The full pinned compressed corpus is still required after these tests.
"""
from pathlib import Path
import tempfile,subprocess,json
root=Path(__file__).parent
kr=(root/"ooz/kraken.cpp").read_text()
bk=(root/"ooz/bitknit.cpp").read_text()
prior=json.loads((root/"test_ooz_scalar_baseline.json").read_text())
def function(s,anchor):
 i=s.index(anchor);j=s.index("{",i)+1;depth=1
 while depth:
  if s[j]=="{":depth+=1
  if s[j]=="}":depth-=1
  j+=1
 return s[i:j]+"\n"
def struct(s,anchor,tail):
 i=s.index(anchor);return s[i:s.index(tail,i)+len(tail)]+"\n"
common='#include "ooz/stdafx.h"\n#define CHECK(x) do { if(!(x)) std::abort(); } while(0)\n'
common+=struct(kr,"typedef struct BitReader {","} BitReader;")
common+=struct(kr,"struct TansData {","};")
common+=struct(kr,"struct TansLutEnt {","};")+function(kr,"uint32 BSR(")+function(kr,"uint32 BSF(")
gamma=function(kr,"int BitReader_ReadGamma(")
gammax=function(kr,"int BitReader_ReadGammaX(")
mask=next(l for l in bk.splitlines() if "uint32 mask = ~7u <<" in l)
zigzag=next(l for l in kr.splitlines() if "v = average_div4 + ((v & 1)" in l)
tans=function(kr,"void Tans_InitLut(")
def run(tmp,label,code,negative=None):
 c=Path(tmp)/(label+".cpp");exe=Path(tmp)/label;c.write_text(common+code)
 subprocess.run(["clang++","-std=c++17","-O0","-g","-DNDEBUG","-msse4.1","-fsanitize=address,undefined","-fno-sanitize-recover=all","-I",str(root),str(c),"-o",str(exe)],check=True)
 r=subprocess.run([str(exe)],capture_output=True,text=True)
 if negative:
  assert r.returncode and negative in r.stderr,r.stderr
  print("BASELINE NEGATIVE REPRO:",label,negative,flush=True)
 else:
  assert r.returncode==0,r.stderr
with tempfile.TemporaryDirectory() as tmp:
 run(tmp,"gamma_prior",prior["gamma"]+r'''
int main(){BitReader b={};volatile int result=BitReader_ReadGamma(&b);(void)result;}
''',"shift exponent")
 run(tmp,"gamma_current",gamma+r'''
int main(){
 for(unsigned lz=0;lz<=10;lz++){
  BitReader b={};b.bits=(0x80000000u>>lz)|0x15555u;b.bitpos=-8;
  unsigned n=2*lz+2,old=b.bits;int expect=int(old>>(32-n))-2;
  CHECK(BitReader_ReadGamma(&b)==expect&&b.bits==(old<<n)&&b.bitpos==-8+int(n));
 }
 for(unsigned lz=11;lz<33;lz++){
  BitReader b={};b.bits=lz==32?0:0x80000000u>>lz;b.bitpos=-8;
  unsigned old=b.bits;CHECK(BitReader_ReadGamma(&b)==-1&&b.bits==old&&b.bitpos==-8);
 }
}
''')
 run(tmp,"gammax_current",gammax+r'''
int main(){
 BitReader b={};unsigned old=0;
 b.bits=0;b.bitpos=-8;CHECK(BitReader_ReadGammaX(&b,0)==0&&b.bits==0&&b.bitpos==-8);
 for(int forced=-1;forced<=8;forced++){
  b.bits=0x80000000u;b.bitpos=-8;old=b.bits;
  CHECK(BitReader_ReadGammaX(&b,forced)==0&&b.bits==old&&b.bitpos==-8);
 }
 for(unsigned lz=1;lz<=23;lz++){
  b.bits=0x80000000u>>lz;b.bitpos=-8;old=b.bits;
  int r=int(old>>(31-lz-2))+((int(lz)-1)<<2);
  CHECK(BitReader_ReadGammaX(&b,2)==r&&b.bits==(old<<(lz+3))&&b.bitpos==-8+int(lz)+3);
 }
 for(unsigned lz=24;lz<32;lz++){
  b.bits=0x80000000u>>lz;b.bitpos=-8;old=b.bits;
  CHECK(BitReader_ReadGammaX(&b,0)==0&&b.bits==old&&b.bitpos==-8);
 }
}
''')
 run(tmp,"mask_prior",r'''
uint32 f(unsigned sym){
'''+prior["mask"]+r'''
 return mask;
}
int main(){volatile unsigned sym=1;volatile uint32 m=f(sym);(void)m;}
''',"left shift of negative value")
 run(tmp,"mask_current",r'''
uint32 f(unsigned sym){
'''+mask+r'''
 return mask;
}
int main(){for(unsigned i=0;i<8;i++)CHECK(f(i)==(0xfffffff8u<<(3*i)));}
''')
 run(tmp,"tans_and_zigzag",r'''
int oldv(int average_div4,int v){
'''+prior["zigzag"]+r'''
 return v;
}
int newv(int average_div4,int v){
'''+zigzag+r'''
 return v;
}
'''+prior["tans"].replace("void Tans_InitLut(","void prior_Tans_InitLut(",1)+tans+r'''
int main(){
 const int averages[]={0,1,2,3,6,16,128,255,1024,32767,65535};
 for(int a:averages)for(int v=0;v<=2*a&&v<=65535;v++)CHECK(oldv(a,v)==newv(a,v)&&newv(a,v)>=0);
 TansData d={};d.A_used=256;for(unsigned i=0;i<256;i++)d.A[i]=(uint8)(255-i);
 TansLutEnt old[256]={},cur[256]={};prior_Tans_InitLut(&d,8,old);Tans_InitLut(&d,8,cur);
 for(unsigned i=0;i<256;i++)CHECK(cur[i].symbol==255-i&&cur[i].symbol==old[i].symbol&&cur[i].x==old[i].x&&cur[i].w==old[i].w&&cur[i].bits_x==old[i].bits_x);
}
''')
print("PASS actual OOZ gamma rejection, unsigned mask, TANS initialized singles and signed arithmetic equivalence")
