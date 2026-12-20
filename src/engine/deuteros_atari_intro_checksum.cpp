#include "engine/deuteros_atari_intro_checksum.hpp"

#include "data/sha256.hpp"

#include <bit>

namespace eon {

std::optional<DeuterosAtariIntroChecksum> inspect_deuteros_atari_intro_checksum(
    const std::span<const std::uint8_t> bytes, const DeuterosAtariRawRangeLoadPlan& state1) {
    constexpr std::size_t code = 0x489fc, code_size = 0x46;
    constexpr std::size_t records = 0x48006, count = 0x43b;
    if (state1.source_offset != 0x55800 || state1.destination != 0xb000
        || state1.byte_count != 0x5e400 || bytes.size() != state1.byte_count
        || code > bytes.size() || code_size > bytes.size() - code
        || records > bytes.size() || count > bytes.size() - records
        || to_hex(sha256(bytes.subspan(code, code_size)))
            != "d05b32c80c12c551a9e398a3fdf715b606010a5cd263e57b0709972eb6cfe26f") {
        return std::nullopt;
    }

    // The initial branch enters DBRA before the first byte operation.
    // ADD.B changes only the low byte, then ROL.L rotates the entire value.
    std::uint32_t value = 0x22225555;
    for (const auto byte : bytes.subspan(records, count)) {
        value = (value & 0xffffff00U) | ((value + byte) & 0xffU);
        value = std::rotl(value, 8);
    }
    constexpr std::uint32_t expected = 0x7ae26af7;
    return DeuterosAtariIntroChecksum{value, expected, value == expected ? 0x48a42U : 0x48a5aU};
}

} // namespace eon
