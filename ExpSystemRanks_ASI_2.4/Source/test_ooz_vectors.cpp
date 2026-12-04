#include <fstream>
#include <vector>
#include <iterator>
#include <iostream>
#include <cstdint>
extern "C" int DCR_DecodeOoz(const unsigned char*, unsigned int, unsigned char*, unsigned int);
int main(int argc,char**argv){std::vector<unsigned char> expected;for(int i=1;i<argc;i++){std::ifstream f(argv[i],std::ios::binary);std::vector<unsigned char> p((std::istreambuf_iterator<char>(f)),{});if(p.size()<10)return 1;uint64_t n=0;for(int j=0;j<4;j++)n|=uint64_t(p[j])<<(j*8);size_t hdr=p[4]==0x8c||p[4]==0xcc?4:8;if(n<11||n>52*1024*1024)return 2;std::vector<unsigned char> out(n);if(!DCR_DecodeOoz(p.data()+hdr,p.size()-hdr,out.data(),out.size()))return 3;if(expected.empty())expected=out;else if(out!=expected)return 4;std::cout<<"PASS OOZ vector "<<argv[i]<<" -> "<<n<<" bytes\n";}return 0;}
