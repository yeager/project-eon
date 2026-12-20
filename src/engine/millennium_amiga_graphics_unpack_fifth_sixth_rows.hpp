#pragma once

#include "engine/millennium_amiga_graphics_unpack_fourth_row_packets.hpp"

namespace eon {

struct MillenniumAmigaGraphicsUnpackFifthSixthRows {
    std::array<std::uint8_t,80> bytes{};
    std::uint32_t destination=0, a4_after=0, a5_after=0, a6_after=0;
    std::uint16_t d6_after=0, d7_after=0, d5_after=0, d2_after=0;
    std::uint32_t next_instruction=0;
};

// Two complete rows, starting at the last four words of the current row.
// The following command remains pending.
[[nodiscard]] inline std::optional<MillenniumAmigaGraphicsUnpackFifthSixthRows>
millennium_amiga_graphics_unpack_fifth_sixth_rows(std::span<const std::uint8_t> stage,
    const MillenniumAmigaGraphicsUnpackFourthRowPackets& previous,
    std::uint32_t allocation_begin,std::uint32_t allocation_end_exclusive) {
    if (previous.destination!=allocation_begin+152 || previous.a4_after!=0x42716
        || previous.a5_after!=allocation_begin+192 || previous.a6_after!=allocation_begin+160
        || previous.d6_after!=4 || previous.d7_after!=196 || previous.d5_after!=4
        || previous.d2_after!=0 || previous.next_instruction!=0x419b4
        || allocation_end_exclusive<allocation_begin || allocation_end_exclusive-allocation_begin<272)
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
    if (!fourth || previous.bytes!=fourth->bytes
        || to_hex(sha256(stage.subspan(0x1716,0x36)))!=
            "b29a2b64aa5ce5a60ceaae576852f1a8854a748f52c242bf50a8a7071f8ade95")
        return std::nullopt;
    const auto stream=stage.subspan(0x1716,0x36);
    if (stream[0]!=0x48 || stream[2]!=0x0c || stream[27]!=0x48 || stream[29]!=0x0c)
        return std::nullopt;
    MillenniumAmigaGraphicsUnpackFifthSixthRows result;
    result.destination=previous.a5_after;
    for (std::size_t row_index=0;row_index<2;++row_index) {
        const auto source=row_index*27;
        const auto dest=row_index*40;
        for (std::size_t i=0;i<16;++i) result.bytes[dest+i]=stream[source+1];
        for (std::size_t i=0;i<24;++i) result.bytes[dest+16+i]=stream[source+3+i];
    }
    result.a4_after=previous.a4_after+0x36;
    result.a5_after=previous.a5_after+80; result.a6_after=previous.a6_after+80;
    result.d6_after=4; result.d7_after=194; result.d5_after=4; result.d2_after=0;
    result.next_instruction=0x419b4;
    return result;
}

} // namespace eon
