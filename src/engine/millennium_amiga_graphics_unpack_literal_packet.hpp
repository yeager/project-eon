#pragma once

#include "engine/millennium_amiga_graphics_unpack_row_packet.hpp"

namespace eon {

struct MillenniumAmigaGraphicsUnpackLiteralPacket {
    std::array<std::uint8_t,24> bytes{};
    std::uint32_t destination=0, a4_after=0, a5_after=0, a6_after=0;
    std::uint16_t d6_after=0, d7_after=0, d5_after=0, d2_after=0;
    std::uint32_t next_instruction=0;
};

// Two commands after the row transition, ending before the next $48.
[[nodiscard]] inline std::optional<MillenniumAmigaGraphicsUnpackLiteralPacket>
millennium_amiga_graphics_unpack_literal_packet(std::span<const std::uint8_t> stage,
    const MillenniumAmigaGraphicsUnpackRowPacket& previous,
    std::uint32_t allocation_begin, std::uint32_t allocation_end_exclusive) {
    if (previous.destination != allocation_begin+72 || previous.a4_after != 0x426cc
        || previous.a5_after != allocation_begin+88 || previous.a6_after != allocation_begin+80
        || previous.d6_after != 16 || previous.d7_after != 198 || previous.d5_after != 4
        || previous.d2_after != 0 || previous.next_instruction != 0x419b4
        || allocation_end_exclusive < allocation_begin || allocation_end_exclusive-allocation_begin < 112)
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
    if (!row || previous.bytes != row->bytes
        || to_hex(sha256(stage.subspan(0x16cc,0x17))) !=
            "09512d365503ba3de33687fab0b42578abf7954dbc56c231e47c9f05ace876a0")
        return std::nullopt;
    const auto stream=stage.subspan(0x16cc,0x17);
    if (stream[0]!=0x42 || stream[2]!=0x0a) return std::nullopt;
    MillenniumAmigaGraphicsUnpackLiteralPacket result;
    result.destination=previous.a5_after;
    for (std::size_t i=0;i<4;++i) result.bytes[i]=stream[1];
    for (std::size_t i=0;i<20;++i) result.bytes[4+i]=stream[3+i];
    result.a4_after=previous.a4_after+23;
    result.a5_after=previous.a5_after+24;
    result.a6_after=previous.a6_after;
    result.d6_after=4; result.d7_after=198; result.d5_after=4; result.d2_after=0;
    result.next_instruction=0x419b4;
    return result;
}

} // namespace eon
