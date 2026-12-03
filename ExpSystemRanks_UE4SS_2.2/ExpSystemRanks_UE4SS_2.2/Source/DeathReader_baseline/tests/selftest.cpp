#include "EmbeddedOoz.h"
#include <fstream>
#include <iostream>
#include <iterator>
#include <vector>
#include <cstdlib>
int main(int argc, char** argv) {
    if (argc != 4) return 2;
    std::ifstream input(argv[1], std::ios::binary);
    if (!input) return 3;
    std::vector<std::uint8_t> packed((std::istreambuf_iterator<char>(input)), {}), out;
    std::size_t header=std::strtoull(argv[2],nullptr,10);
    if ((header!=4 && header!=8) || packed.size()<=header) return 4;
    std::uint64_t raw=0; for(std::size_t i=0;i<header;++i) raw|=std::uint64_t(packed[i])<<(8*i);
    if (raw>SIZE_MAX || !esr::DecodeTrustedOoz(packed.data()+header,packed.size()-header,static_cast<std::size_t>(raw),out)) return 5;
    std::ofstream output(argv[3],std::ios::binary);
    output.write(reinterpret_cast<const char*>(out.data()),out.size());
    if (!output) return 6;
    std::cout << "OK " << out.size() << '\n';
    return 0;
}
