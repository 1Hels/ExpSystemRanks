#include "EmbeddedOoz.h"
#include <cstring>
#include <utility>
#include <limits>
int Kraken_Decompress(const unsigned char*, std::size_t, unsigned char*, std::size_t);
namespace esr {
bool DecodeTrustedOoz(const std::uint8_t* src, std::size_t src_size,
                      std::size_t raw_size, std::vector<std::uint8_t>& out) noexcept {
    // Deliberate preliminary limit; reconcile with the native reader's actual limits.
    constexpr std::size_t cap = 64u * 1024u * 1024u;
    constexpr std::size_t pad = 64;
    if (!src || src_size < 2 || src_size > cap || !raw_size || raw_size > cap) { out.clear(); return false; }
    try {
        std::vector<std::uint8_t> in(src_size + 2 * pad, 0);
        std::memcpy(in.data() + pad, src, src_size);
        std::vector<std::uint8_t> result(raw_size + pad, 0);
        const int n = Kraken_Decompress(in.data() + pad, src_size, result.data(), raw_size);
        if (n < 0 || static_cast<std::size_t>(n) != raw_size) { out.clear(); return false; }
        result.resize(raw_size);
        out = std::move(result);
        return true;
    } catch (...) {
        out.clear(); return false;
    }
}
}
