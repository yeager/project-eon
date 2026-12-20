#pragma once

#include "engine/millennium_amiga_graphics_unpack_literal_packet.hpp"

namespace eon {

struct MillenniumAmigaGraphicsUnpackSecondRowPacket {
    std::array<std::uint8_t,16> bytes{};
    std::uint32_t destination=0, a4_after=0, a5_after=0, a6_after=0;
    std::uint16_t d6_after=0, d7_after=0, d5_after=0, d2_after=0;
    std::uint32_t next_instruction=0;
};

[[nodiscard]] inline std::optional<MillenniumAmigaGraphicsUnpackSecondRowPacket>
millennium_amiga_graphics_unpack_second_row_packet(std::span<const std::uint8_t> stage,
    const MillenniumAmigaGraphicsUnpackLiteralPacket& previous,
    std::uint32_t allocation_begin, std::uint32_t allocation_end_exclusive) {
    if (previous.destination!=allocation_begin+88 || previous.a4_after!=0x426e3
        || previous.a5_after!=allocation_begin+112 || previous.a6_after!=allocation_begin+80
        || previous.d6_after!=4 || previous.d7_after!=198 || previous.d5_after!=4
        || previous.d2_after!=0 || previous.next_instruction!=0x419b4
        || allocation_end_exclusive<allocation_begin || allocation_end_exclusive-allocation_begin<128)
        return std::nullopt;
    const auto prefix=millennium_amiga_graphics_unpack_prefix(stage,0x41994,0x42694,
        allocation_begin,0x50,0xc8);
    if (!prefix) return std::nullopt;
    const auto first=millennium_amiga_graphics_unpack_packets(stage,*prefix,
        allocation_begin,allocation_end_exclusive);
    if (!first) return std::nullopt;
    const auto next=millennium_amiga_graphics_unpack_next_packets(stage,*first,
        allocation_begin,allocation_begin,allocation_end_exclusive);
    if (!next) return std::nullopt;
    const auto words=millennium_amiga_graphics_unpack_word_packets(stage,*next,
        allocation_begin,allocation_end_exclusive);
    if (!words) return std::nullopt;
    const auto row=millennium_amiga_graphics_unpack_row_packet(stage,*words,
        allocation_begin,allocation_end_exclusive);
    if (!row) return std::nullopt;
    const auto literal=millennium_amiga_graphics_unpack_literal_packet(stage,*row,
        allocation_begin,allocation_end_exclusive);
    if (!literal || previous.bytes!=literal->bytes
        || to_hex(sha256(stage.subspan(0x16e3,2)))!=
            "70e57a516ef91f0b075ef52c2a5742912513ee31c1caf3643a32972df403a402")
        return std::nullopt;
    const auto stream=stage.subspan(0x16e3,2);
    if (stream[0]!=0x48 || stream[1]!=0) return std::nullopt;
    MillenniumAmigaGraphicsUnpackSecondRowPacket result;
    result.destination=previous.a5_after;
    result.bytes.fill(stream[1]);
    result.a4_after=previous.a4_after+2; result.a5_after=previous.a5_after+16;
    result.a6_after=previous.a6_after+40;
    result.d6_after=16; result.d7_after=197; result.d5_after=4; result.d2_after=0;
    result.next_instruction=0x419b4;
    return result;
}

} // namespace eon
