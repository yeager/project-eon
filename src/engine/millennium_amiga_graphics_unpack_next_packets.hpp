#pragma once

#include "engine/millennium_amiga_graphics_unpack_packets.hpp"

namespace eon {

struct MillenniumAmigaGraphicsUnpackNextPackets {
    std::array<std::uint8_t, 32> bytes{};
    std::uint32_t destination=0, a4_after=0, a5_after=0, a6_after=0;
    std::uint16_t d6_after=0, d7_after=0, d5_after=0, d2_after=0;
    std::uint32_t next_instruction=0;
};

// The next two packets cross the first 40-byte row boundary. No read of
// the following $c2 command or its referenced source is admitted here.
[[nodiscard]] inline std::optional<MillenniumAmigaGraphicsUnpackNextPackets>
millennium_amiga_graphics_unpack_next_packets(std::span<const std::uint8_t> stage,
    const MillenniumAmigaGraphicsUnpackPackets& previous,
    const std::uint32_t a6, const std::uint32_t allocation_begin,
    const std::uint32_t allocation_end_exclusive) {
    const auto verified=millennium_amiga_graphics_unpack_packets(stage,
        {0x41990,0x42694,allocation_begin,allocation_begin,allocation_begin,20,200,4,0,0x419b4},
        allocation_begin,allocation_end_exclusive);
    if (!verified || previous.bytes != verified->bytes
        || previous.destination != allocation_begin || previous.a4_after != 0x426af
        || previous.a5_after != allocation_begin+32 || previous.d6_after != 4
        || previous.d7_after != 200 || previous.d5_after != 4 || previous.d2_after != 0
        || previous.next_instruction != 0x419b4 || a6 != allocation_begin
        || allocation_end_exclusive-allocation_begin < 64
        || to_hex(sha256(stage.subspan(0x16af,0x14))) !=
            "80688b201198aa4f9c36e0b457b84689133765e16265ab2743d2f56590d69d8f")
        return std::nullopt;
    const auto stream=stage.subspan(0x16af);
    if (stream[0]!=0x48 || stream[2]!=0x08 || stream[19]!=0xc2)
        return std::nullopt;
    MillenniumAmigaGraphicsUnpackNextPackets result;
    result.destination=previous.a5_after;
    for (std::size_t i=0;i<16;++i) result.bytes[i]=stream[1];
    for (std::size_t i=0;i<16;++i) result.bytes[16+i]=stream[3+i];
    result.a4_after=previous.a4_after+19;
    result.a5_after=previous.a5_after+32;
    result.a6_after=a6+40;
    result.d6_after=8; result.d7_after=199; result.d5_after=4; result.d2_after=0;
    result.next_instruction=0x419b4;
    return result;
}

} // namespace eon
