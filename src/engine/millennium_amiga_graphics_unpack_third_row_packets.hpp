#pragma once

#include "engine/millennium_amiga_graphics_unpack_second_row_packet.hpp"

namespace eon {

struct MillenniumAmigaGraphicsUnpackThirdRowPackets {
    std::array<std::uint8_t,24> bytes{};
    std::uint32_t destination=0, a4_after=0, a5_after=0, a6_after=0;
    std::uint16_t d6_after=0, d7_after=0, d5_after=0, d2_after=0;
    std::uint32_t next_instruction=0;
};

[[nodiscard]] inline std::optional<MillenniumAmigaGraphicsUnpackThirdRowPackets>
millennium_amiga_graphics_unpack_third_row_packets(std::span<const std::uint8_t> stage,
    const MillenniumAmigaGraphicsUnpackSecondRowPacket& previous,
    std::uint32_t allocation_begin,std::uint32_t allocation_end_exclusive) {
    if (previous.destination!=allocation_begin+112 || previous.a4_after!=0x426e5
        || previous.a5_after!=allocation_begin+128 || previous.a6_after!=allocation_begin+120
        || previous.d6_after!=16 || previous.d7_after!=197 || previous.d5_after!=4
        || previous.d2_after!=0 || previous.next_instruction!=0x419b4
        || allocation_end_exclusive<allocation_begin || allocation_end_exclusive-allocation_begin<152)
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
    if (!second || previous.bytes!=second->bytes
        || to_hex(sha256(stage.subspan(0x16e5,0x18)))!=
            "a4d5536ee9b78520905fd953ed4eb9784da52dccac4d5b8af51a5fc2b23125e2")
        return std::nullopt;
    const auto stream=stage.subspan(0x16e5,0x18);
    if (stream[0]!=0xc2 || stream[3]!=0x0a) return std::nullopt;
    MillenniumAmigaGraphicsUnpackThirdRowPackets result;
    result.destination=previous.a5_after;
    for (std::size_t i=0;i<2;++i) {
        result.bytes[2*i]=stream[2];
        result.bytes[2*i+1]=stream[1];
    }
    for (std::size_t i=0;i<20;++i) result.bytes[4+i]=stream[4+i];
    result.a4_after=previous.a4_after+0x18;
    result.a5_after=previous.a5_after+24; result.a6_after=previous.a6_after;
    result.d6_after=4; result.d7_after=197; result.d5_after=4; result.d2_after=0;
    result.next_instruction=0x419b4;
    return result;
}

} // namespace eon
