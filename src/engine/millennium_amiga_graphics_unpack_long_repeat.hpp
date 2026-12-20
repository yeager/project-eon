#pragma once

#include "engine/millennium_amiga_graphics_unpack_fifth_sixth_rows.hpp"

namespace eon {

struct MillenniumAmigaGraphicsUnpackLongRepeat {
    std::array<std::uint8_t,138> bytes{};
    std::uint32_t destination=0, a4_after=0, a5_after=0, a6_after=0;
    std::uint16_t d6_after=0, d7_after=0, d5_after=0, d2_after=0;
    std::uint32_t next_instruction=0;
};

// $80 extends the count with the next byte. This specific command spans
// four row boundaries and is bounded to the owned destination allocation.
[[nodiscard]] inline std::optional<MillenniumAmigaGraphicsUnpackLongRepeat>
millennium_amiga_graphics_unpack_long_repeat(std::span<const std::uint8_t> stage,
    const MillenniumAmigaGraphicsUnpackFifthSixthRows& previous,
    std::uint32_t allocation_begin,std::uint32_t allocation_end_exclusive) {
    if (previous.destination!=allocation_begin+192 || previous.a4_after!=0x4274c
        || previous.a5_after!=allocation_begin+272 || previous.a6_after!=allocation_begin+240
        || previous.d6_after!=4 || previous.d7_after!=194 || previous.d5_after!=4
        || previous.d2_after!=0 || previous.next_instruction!=0x419b4
        || allocation_end_exclusive<allocation_begin || allocation_end_exclusive-allocation_begin<410)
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
    if (!literal) return std::nullopt;
    const auto second=millennium_amiga_graphics_unpack_second_row_packet(stage,*literal,
        allocation_begin,allocation_end_exclusive);
    if (!second) return std::nullopt;
    const auto third=millennium_amiga_graphics_unpack_third_row_packets(stage,*second,
        allocation_begin,allocation_end_exclusive);
    if (!third) return std::nullopt;
    const auto fourth=millennium_amiga_graphics_unpack_fourth_row_packets(stage,*third,
        allocation_begin,allocation_end_exclusive);
    if (!fourth) return std::nullopt;
    const auto rows=millennium_amiga_graphics_unpack_fifth_sixth_rows(stage,*fourth,
        allocation_begin,allocation_end_exclusive);
    if (!rows || previous.bytes!=rows->bytes
        || to_hex(sha256(stage.subspan(0x174c,4)))!=
            "b6556abe9054c87d66ceea6e1cf57725ffdb1b790b2d55bb0b9e3f270c77c4d5")
        return std::nullopt;
    const auto stream=stage.subspan(0x174c,4);
    if (stream[0]!=0x80 || stream[1]!=0x45) return std::nullopt;
    MillenniumAmigaGraphicsUnpackLongRepeat result;
    result.destination=previous.a5_after;
    for (std::size_t i=0;i<69;++i) {
        result.bytes[2*i]=stream[3];
        result.bytes[2*i+1]=stream[2];
    }
    result.a4_after=previous.a4_after+4;
    result.a5_after=previous.a5_after+138;
    result.a6_after=previous.a6_after+160;
    result.d6_after=15; result.d7_after=190; result.d5_after=4; result.d2_after=0;
    result.next_instruction=0x419b4;
    return result;
}

} // namespace eon
