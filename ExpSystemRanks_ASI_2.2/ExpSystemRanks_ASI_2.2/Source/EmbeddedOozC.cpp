// C bridge. The caller validates the original save CRC before decoding.
#include "ooz/stdafx.h"
int Kraken_Decompress(const unsigned char*, size_t, unsigned char*, size_t);
extern "C" int DCR_DecodeOoz(const unsigned char* src, unsigned int packed,
                              unsigned char* dst, unsigned int raw) {
    constexpr size_t pad=64;
    if (!src || !dst || packed<2 || packed>64u*1024u*1024u || raw<11 || raw>52u*1024u*1024u) return 0;
    auto in = static_cast<unsigned char*>(malloc(size_t(packed)+2*pad));
    auto out = static_cast<unsigned char*>(malloc(size_t(raw)+pad));
    if (!in || !out) { free(in); free(out); return 0; }
    memset(in,0,size_t(packed)+2*pad); memcpy(in+pad,src,packed);
    memset(out,0,size_t(raw)+pad);
    int n = Kraken_Decompress(in+pad,packed,out,raw);
    if (n==int(raw)) memcpy(dst,out,raw);
    free(out); free(in);
    return n==int(raw);
}
