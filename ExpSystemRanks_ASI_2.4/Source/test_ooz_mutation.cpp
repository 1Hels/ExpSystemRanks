/* Deterministic compressed-stream mutation probe of the actual C bridge.
   Each case runs independently. No claim that passing a bounded set means
   the upstream decoder is safe for arbitrary malformed streams. */
#include <vector>
#include <fstream>
#include <iterator>
#include <iostream>
#include <cstdint>
#include <cstdlib>
#include <algorithm>
extern "C" int DCR_DecodeOoz(const unsigned char*, unsigned int, unsigned char*, unsigned int);
static uint32_t rng=0x52e348b1;
static uint32_t rnd(){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
int main(int argc,char**argv){
 if(argc!=4)return 2;
 std::ifstream f(argv[1],std::ios::binary);
 std::vector<unsigned char> original((std::istreambuf_iterator<char>(f)),{});
 if(original.size()<10)return 2;
 uint64_t raw=0;for(int j=0;j<4;j++)raw|=uint64_t(original[j])<<(j*8);
 size_t hdr=original[4]==0x8c||original[4]==0xcc?4:8;
 if(raw<11||raw>52*1024*1024||original.size()<=hdr+2)return 2;
 unsigned mode=std::strtoul(argv[2],nullptr,10),index=std::strtoul(argv[3],nullptr,10);
 std::vector<unsigned char> p(original.begin()+hdr,original.end()),out(raw,0xA5);
 rng^=(index+1)*0x9e3779b9u;
 if(mode==0){size_t n=2+rnd()%(p.size()-2);p.resize(n);}
 else if(mode==1){for(unsigned j=0;j<1+index%4;j++){size_t off=2+rnd()%(p.size()-2);p[off]^=1u<<(rnd()%8);}}
 else return 2;
 std::cout<<"OOZ case mode="<<mode<<" index="<<index<<std::endl;
 int ok=DCR_DecodeOoz(p.data(),(unsigned)p.size(),out.data(),(unsigned)out.size());
 if(!ok&&!std::all_of(out.begin(),out.end(),[](unsigned char v){return v==0xA5;}))return 3;
 return 0;
}
