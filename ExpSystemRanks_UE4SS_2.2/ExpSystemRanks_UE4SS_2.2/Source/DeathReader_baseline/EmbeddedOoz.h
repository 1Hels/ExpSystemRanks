#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>
namespace esr {
// Raw Oodle stream, not the CLI's 4/8-byte length-prefixed file.
// Call ONLY after the save reader has validated its original container and CRC.
// OOZ is not fuzz-safe; size bounds and padding are not a security sandbox.
bool DecodeTrustedOoz(const std::uint8_t* src, std::size_t src_size,
                      std::size_t raw_size, std::vector<std::uint8_t>& out) noexcept;
}
