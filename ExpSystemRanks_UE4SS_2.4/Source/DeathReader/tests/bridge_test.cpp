#include <fstream>
#include <vector>
#include <iterator>
#include <cstdlib>
#include <iostream>
extern "C" int DCR_DecodeOoz(const unsigned char*, unsigned int, unsigned char*, unsigned int);
int main(int argc,char**argv){
 if(argc!=4)return 2;
 std::ifstream in(argv[1],std::ios::binary),expected(argv[3],std::ios::binary);
 std::vector<unsigned char> packed((std::istreambuf_iterator<char>(in)),{}), ref((std::istreambuf_iterator<char>(expected)),{}), out(ref.size());
 size_t hdr=std::strtoul(argv[2],nullptr,10);if(!in.is_open()||!expected.is_open()||packed.size()<=hdr||ref.empty())return 3;
 if(!DCR_DecodeOoz(packed.data()+hdr,packed.size()-hdr,out.data(),out.size())||out!=ref)return 4;
 if(DCR_DecodeOoz(nullptr,100,out.data(),out.size())||DCR_DecodeOoz(packed.data()+hdr,1,out.data(),out.size())||DCR_DecodeOoz(packed.data()+hdr,packed.size()-hdr,out.data(),0))return 5;
 std::cout<<"PASS "<<argv[1]<<" "<<out.size()<<" bytes\n";
}
