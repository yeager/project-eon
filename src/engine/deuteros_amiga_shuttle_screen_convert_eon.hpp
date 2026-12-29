#pragma once

#include "engine/deuteros_amiga_callback_action_wait_eon.hpp"

namespace eon {

// $2df42 converts the first 30 bytes of each 32-byte packed row to
// eight planar bytes. The last byte preserves its low nibble. This
// policy requires owned source and destination bytes throughout.
[[nodiscard]] inline bool convert_shuttle_screen_eon(NativeRuntimeMemory& memory,
    std::uint32_t display, const std::string& identity) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    if (identity.empty() || !display || display > 0x1000000U - 0x7d00U
        || (display < 0x2ccc0U && display + 0x7d00U > 0x256c0U)
        || read(memory, 0x1f168, 4) != display
        || !matches(memory, 0x2df42, 0x7a, "55102282dc596671db7ec3ab9cd2c9cc1b979f09d4730bea1afd77d7384e81e6"))
        return false;
    NativeRuntimeEffectBatch batch{identity,true,{}};
    for (unsigned plane=0;plane<4;++plane) for(unsigned row=0;row<30;++row) {
        const auto src=memory.read_linear_range(0x256c0U+plane*0x1e00U+row*256U,32);
        const auto dst=display+0x1817U+plane*0x1f40U+row*40U;
        const auto old=memory.read_linear_range(dst,8);
        if (!src || !old) return false;
        for(unsigned col=0;col<8;++col) {
            std::uint8_t out=0;
            for(unsigned n=0;n<4;++n) for(unsigned bit=0;bit<2;++bit) {
                const auto value=((*src)[col*4+n]>>(bit ? 3U : 7U))&1U;
                out |= static_cast<std::uint8_t>(value << (7U-n*2U-bit));
            }
            if(col==7) out=(out & 0xf0U) | ((*old)[col]&0x0fU);
            batch.effects.push_back({batch.effects.size()+1,
                {NativeRuntimeAddressSpace::linear,std::nullopt,dst+col},W::byte,
                NativeRuntimeByteOrder::big_endian,out});
        }
    }
    return memory.apply(batch).accepted;
}

} // namespace eon
