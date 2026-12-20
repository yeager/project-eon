#pragma once

#include "engine/millennium_amiga_graphics_unpack_next_packets.hpp"

namespace eon {

struct MillenniumAmigaGraphicsUnpackWordPackets {
    std::array<std::uint8_t, 8> bytes{};
    std::uint32_t destination=0, a4_after=0, a5_after=0, a6_after=0;
    std::uint16_t d6_after=0, d7_after=0, d5_after=0, d2_after=0;
    std::uint32_t next_instruction=0;
};

// The $c2 command emits the low byte of its source word first. The following
// literal command is separate. Neither command crosses a row boundary.
[[nodiscard]] inline std::optional<MillenniumAmigaGraphicsUnpackWordPackets>
millennium_amiga_graphics_unpack_word_packets(std::span<const std::uint8_t> stage,
    const MillenniumAmigaGraphicsUnpackNextPackets& previous,
    const std::uint32_t allocation_begin, const std::uint32_t allocation_end_exclusive) {
    if (previous.destination != allocation_begin+32 || previous.a4_after != 0x426c2
        || previous.a5_after != allocation_begin+64 || previous.a6_after != allocation_begin+40
        || previous.d6_after != 8 || previous.d7_after != 199 || previous.d5_after != 4
        || previous.d2_after != 0 || previous.next_instruction != 0x419b4
        || allocation_end_exclusive < allocation_begin || allocation_end_exclusive-allocation_begin < 72)
        return std::nullopt;
    const auto prefix=millennium_amiga_graphics_unpack_prefix(
        stage,0x41994,0x42694,allocation_begin,0x50,0xc8);
    if (!prefix) return std::nullopt;
    const auto first=millennium_amiga_graphics_unpack_packets(stage,*prefix,
        allocation_begin,allocation_end_exclusive);
    if (!first) return std::nullopt;
    const auto verified=millennium_amiga_graphics_unpack_next_packets(stage,*first,
        allocation_begin,allocation_begin,allocation_end_exclusive);
    if (!verified || previous.bytes != verified->bytes
        || to_hex(sha256(stage.subspan(0x16c2,8))) !=
            "ab68636dba2f64b99386afd61d1568e15f49ee192eecf8b73b5f9083189833e3"
        || to_hex(sha256(stage.subspan(0xa6c,0x62))) !=
            "08cc5d035095165519ca99e9f728925ab126724d7b0eea7a38773f495b3f82d5")
        return std::nullopt;
    const auto stream=stage.subspan(0x16c2,8);
    if (stream[0]!=0xc2 || stream[3]!=0x02) return std::nullopt;
    MillenniumAmigaGraphicsUnpackWordPackets result;
    result.destination=previous.a5_after;
    for (std::size_t i=0;i<2;++i) {
        result.bytes[2*i]=stream[2];
        result.bytes[2*i+1]=stream[1];
    }
    for (std::size_t i=0;i<4;++i) result.bytes[4+i]=stream[4+i];
    result.a4_after=previous.a4_after+8;
    result.a5_after=previous.a5_after+8;
    result.a6_after=previous.a6_after;
    result.d6_after=4; result.d7_after=199; result.d5_after=4; result.d2_after=0;
    result.next_instruction=0x419b4;
    return result;
}

} // namespace eon
