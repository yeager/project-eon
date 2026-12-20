#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace eon {

struct MillenniumDosGxTypeTwoImage {
    std::vector<std::uint8_t> indices;
    std::size_t next_source_byte = 0;
    bool next_source_high_nibble = false;
};

// Decode the bounded type-2 $44a9 prefix. Input starts at the 28-byte
// record header. No video-driver effects or file operations are performed.
[[nodiscard]] MillenniumDosGxTypeTwoImage decode_millennium_dos_gx_type_two(
    std::span<const std::uint8_t> record);

} // namespace eon
