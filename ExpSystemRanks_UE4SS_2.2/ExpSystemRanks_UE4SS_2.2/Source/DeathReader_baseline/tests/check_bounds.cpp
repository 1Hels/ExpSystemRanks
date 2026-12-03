#include "EmbeddedOoz.h"
#include <vector>
#include <cstdio>
int main() {
    std::vector<std::uint8_t> v{1,2,3};
    const std::uint8_t b[2]={0,0};
    if(esr::DecodeTrustedOoz(nullptr,2,100,v) || !v.empty()) return 1;
    if(esr::DecodeTrustedOoz(b,1,100,v) || !v.empty()) return 2;
    if(esr::DecodeTrustedOoz(b,2,0,v) || !v.empty()) return 3;
    if(esr::DecodeTrustedOoz(b,2,64u*1024u*1024u+1u,v) || !v.empty()) return 4;
    if(esr::DecodeTrustedOoz(b,64u*1024u*1024u+1u,10,v) || !v.empty()) return 5;
    if(esr::DecodeTrustedOoz(b,2,1,v) || !v.empty()) return 6;
    std::puts("OK six boundary checks");
    return 0;
}
