#pragma once

#include "data/sha256.hpp"
#include "engine/millennium_amiga_graphics_unpack_prefix.hpp"

#include <array>
#include <cstdint>
#include <optional>
#include <span>

namespace eon {

// Two packets of the admitted first-stage graphics stream. The caller must
// apply these bytes to its owned allocation before resuming at next_instruction.
struct MillenniumAmigaGraphicsUnpackPackets {
    std::array<std::uint8_t, 32> bytes{};
    std::uint32_t destination = 0, a4_after = 0, a5_after = 0;
    std::uint16_t d6_after = 0, d7_after = 0, d5_after = 0, d2_after = 0;
    std::uint32_t next_instruction = 0;
};

// This adapter admits only the two source-proven packets at the initial
// stream position. It does not interpret arbitrary streams or infer any
// subsequent destination contents.
[[nodiscard]] inline std::optional<MillenniumAmigaGraphicsUnpackPackets>
millennium_amiga_graphics_unpack_packets(std::span<const std::uint8_t> stage,
    const MillenniumAmigaGraphicsUnpackPrefix& prefix,
    std::uint32_t allocation_begin, std::uint32_t allocation_end_exclusive) {
    if (prefix.next_instruction != 0x419b4 || prefix.a3 != 0x41990
        || prefix.a4 != 0x42694 || prefix.a5 != allocation_begin
        || prefix.a6 != allocation_begin || prefix.a0 != allocation_begin
        || prefix.d6_word != 20 || prefix.d7_word != 200
        || prefix.d5_word != 4 || prefix.d2_word != 0
        || allocation_begin == 0 || (allocation_begin & 1U) != 0
        || allocation_end_exclusive > 0x1000000U
        || allocation_end_exclusive < allocation_begin
        || allocation_end_exclusive - allocation_begin < 32
        || stage.size() != 0x24200
        || to_hex(sha256(stage)) !=
            "df97c7f6cd622b16b9ffb57bc562906e349c18c56ed8abeb564c6f411e64891c"
        || to_hex(sha256(stage.subspan(0x9b2, 0x56))) !=
            "eccc76e936d0d5a8f000c9e5b59f59246d6439e3a66369b566aaec2d2f6072ec"
        || to_hex(sha256(stage.subspan(0x1694, 0x1c))) !=
            "3c8fb33b2fec7dd8cb71a404e510ffa76b7ed220e467737008ab56d678bb9717")
        return std::nullopt;

    // $44 selects the repeated-word path. Its count is four and its
    // following byte supplies both halves of the word. $0c then selects
    // twelve literal words, read in source order.
    const auto stream = stage.subspan(0x1694);
    if (stream[0] != 0x44 || stream[2] != 0x0c) return std::nullopt;
    MillenniumAmigaGraphicsUnpackPackets result;
    result.destination = allocation_begin;
    for (std::size_t i = 0; i < 8; ++i) result.bytes[i] = stream[1];
    for (std::size_t i = 0; i < 24; ++i) result.bytes[8+i] = stream[3+i];
    result.a4_after = prefix.a4 + 27;
    result.a5_after = allocation_begin + 32;
    result.d6_after = 4;
    result.d7_after = 200;
    result.d5_after = 4;
    result.d2_after = 0;
    result.next_instruction = 0x419b4;
    return result;
}

} // namespace eon
