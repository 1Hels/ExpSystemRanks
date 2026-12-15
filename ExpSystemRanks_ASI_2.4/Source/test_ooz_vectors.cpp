#include <fstream>
#include <vector>
#include <iterator>
#include <iostream>
#include <cstdint>
#include <string>
extern "C" int DCR_DecodeOoz(const unsigned char*, unsigned int, unsigned char*, unsigned int);
int main(int argc,char**argv){
 std::vector<unsigned char> expected;
 int first=1;
 const char* reference_output=nullptr;
 if(argc>1&&std::string(argv[1])=="--write-reference"){
  if(argc<4)return 5;
  reference_output=argv[2];first=3;
 }
 if(first>=argc)return 5;
 for(int i=first;i<argc;i++){
  std::ifstream f(argv[i],std::ios::binary);
  std::vector<unsigned char> p((std::istreambuf_iterator<char>(f)),{});
  if(p.size()<10)return 1;
  uint64_t n=0;for(int j=0;j<4;j++)n|=uint64_t(p[j])<<(j*8);
  size_t hdr=p[4]==0x8c||p[4]==0xcc?4:8;
  if(n<11||n>52*1024*1024)return 2;
  std::vector<unsigned char> out(n);
  if(!DCR_DecodeOoz(p.data()+hdr,p.size()-hdr,out.data(),out.size()))return 3;
  if(expected.empty())expected=out;else if(out!=expected)return 4;
  std::cout<<"PASS OOZ vector "<<argv[i]<<" -> "<<n<<" bytes\n";
 }
 if(reference_output){
  std::ofstream out(reference_output,std::ios::binary|std::ios::trunc);
  out.write(reinterpret_cast<const char*>(expected.data()),expected.size());
  out.close();if(!out)return 6;
 }
 return 0;
}
