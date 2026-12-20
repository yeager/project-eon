#pragma once

#include "engine/millennium_amiga_graphics_unpack_third_row_packets.hpp"

namespace eon {

struct MillenniumAmigaGraphicsUnpackFourthRowPackets {
    std::array<std::uint8_t,40> bytes{};
    std::uint32_t destination=0, a4_after=0, a5_after=0, a6_after=0;
    std::uint16_t d6_after=0, d7_after=0, d5_after=0, d2_after=0;
    std::uint32_t next_instruction=0;
};

[[nodiscard]] inline std::optional<MillenniumAmigaGraphicsUnpackFourthRowPackets>
millennium_amiga_graphics_unpack_fourth_row_packets(std::span<const std::uint8_t> stage,
    const MillenniumAmigaGraphicsUnpackThirdRowPackets& previous,
    std::uint32_t allocation_begin,std::uint32_t allocation_end_exclusive) {
    if (previous.destination!=allocation_begin+128 || previous.a4_after!=0x426fd
        || previous.a5_after!=allocation_begin+152 || previous.a6_after!=allocation_begin+120
        || previous.d6_after!=4 || previous.d7_after!=197 || previous.d5_after!=4
        || previous.d2_after!=0 || previous.next_instruction!=0x419b4
        || allocation_end_exclusive<allocation_begin || allocation_end_exclusive-allocation_begin<192)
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
    if (!third || previous.bytes!=third->bytes
        || to_hex(sha256(stage.subspan(0x16fd,0x19)))!=
            "e76081aec74c5020ee85ca048eb5212bdb48c68d0c39dc08dde75a2c0d43ad5c")
        return std::nullopt;
    const auto stream=stage.subspan(0x16fd,0x19);
    if (stream[0]!=0x48 || stream[2]!=0x42 || stream[4]!=0x0a) return std::nullopt;
    MillenniumAmigaGraphicsUnpackFourthRowPackets result;
    result.destination=previous.a5_after;
    for (std::size_t i=0;i<16;++i) result.bytes[i]=stream[1];
    for (std::size_t i=0;i<4;++i) result.bytes[16+i]=stream[3];
    for (std::size_t i=0;i<20;++i) result.bytes[20+i]=stream[5+i];
    result.a4_after=previous.a4_after+0x19;
    result.a5_after=previous.a5_after+40; result.a6_after=previous.a6_after+40;
    result.d6_after=4; result.d7_after=196; result.d5_after=4; result.d2_after=0;
    result.next_instruction=0x419b4;
    return result;
}

} // namespace eon
