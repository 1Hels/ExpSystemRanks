#pragma once
// Adapted for an embedded decoder; no Win32 CLI dependencies.
#ifdef DCR_FREESTANDING
#include <stddef.h>
#include <stdint.h>
extern "C" {
void *malloc(size_t);
void free(void*);
void *memcpy(void*,const void*,size_t);
void *memmove(void*,const void*,size_t);
void *memset(void*,int,size_t);
}
#define assert(x) ((void)0)
#define _byteswap_ulong __builtin_bswap32
#define _byteswap_ushort __builtin_bswap16
#define _byteswap_uint64 __builtin_bswap64
#else
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cassert>
#include <cstdint>
#include <cstddef>
#endif
#include <immintrin.h>
#ifdef _MSC_VER
#include <intrin.h>
#pragma warning(disable:4244)
#else
#define __forceinline inline __attribute__((always_inline))
inline unsigned char _BitScanReverse(unsigned long* index, uint32_t mask) { if (!mask) { *index=0; return 0; } *index=31u-__builtin_clz(mask); return 1; }
inline unsigned char _BitScanForward(unsigned long* index, uint32_t mask) { if (!mask) { *index=0; return 0; } *index=__builtin_ctz(mask); return 1; }
inline uint32_t esr_rotl(uint32_t x, int n) { unsigned s=static_cast<unsigned>(n)&31u; return (x<<s)|(x>>((32u-s)&31u)); }
#undef _rotl
#define _rotl esr_rotl
#define _byteswap_ulong __builtin_bswap32
#define _byteswap_ushort __builtin_bswap16
#define _byteswap_uint64 __builtin_bswap64
#endif
using byte = unsigned char;
using uint8 = uint8_t;
using uint32 = uint32_t;
using uint64 = uint64_t;
using int64 = int64_t;
using int32 = int32_t;
using uint16 = uint16_t;
using int16 = int16_t;
using uint = unsigned int;
