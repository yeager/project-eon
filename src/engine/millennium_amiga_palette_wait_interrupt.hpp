#pragma once

#include "engine/millennium_amiga_palette_wait_prefix.hpp"

namespace eon {

struct MillenniumAmigaPaletteWaitInterrupt {
    std::uint32_t interrupt_entry=0,counter_address=0,counter_before=0,counter_after=0;
    std::uint32_t pending_call=0,call_return=0,wait_instruction=0;
};

// Eon's virtual interrupt delivery executes the registered server's first
// instruction. The subsequent local call is a boundary and is not executed.
[[nodiscard]] inline std::optional<MillenniumAmigaPaletteWaitInterrupt>
millennium_amiga_palette_wait_interrupt(std::span<const std::uint8_t> stage,
    const MillenniumAmigaPaletteWaitPrefix& wait,std::uint32_t live_counter,
    bool eon_registered_interrupt_delivered) {
    const auto verified=millennium_amiga_palette_wait_prefix(stage,wait.palette_return,0x42592,
        wait.sampled_counter);
    if (!eon_registered_interrupt_delivered || !verified
        || wait.wait_call!=verified->wait_call || wait.wait_return!=verified->wait_return
        || wait.counter_address!=verified->counter_address || wait.d0!=verified->d0
        || wait.d1!=verified->d1 || wait.d2!=verified->d2 || wait.next_instruction!=verified->next_instruction
        || live_counter!=wait.sampled_counter
        || to_hex(sha256(stage.subspan(0xedc,0x12)))!="55f1d4b30bec9f244781348e94d068f502e93c41983344fc2d7829845e4f35a6"
        || to_hex(sha256(stage.subspan(0x8416,14)))!="870e4fed388e8e2803fb95ade575873ee7f0ae34b83fc0dce720cd96bfdbb6a7")
        return std::nullopt;
    return MillenniumAmigaPaletteWaitInterrupt{0x41ee0,0x41edc,live_counter,
        live_counter+1U,0x41ee6,0x41eec,0x424e6};
}

} // namespace eon
