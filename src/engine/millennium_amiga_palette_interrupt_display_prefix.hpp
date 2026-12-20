#pragma once

#include "data/sha256.hpp"

#include <cstdint>
#include <optional>
#include <span>

namespace eon {

struct MillenniumAmigaPaletteInterruptDisplayPrefix {
    std::uint32_t entry=0, next_instruction=0, saved_register_bytes=0;
    std::uint32_t counter_slot=0, next_target=0;
    std::uint8_t counter_after=0,accumulator_after=0;
    bool counter_written=false,accumulator_written=false;
};

// Local branch analysis only. The caller must separately establish the
// MOVEM register values and stack ownership before materializing the frame.
[[nodiscard]] inline std::optional<MillenniumAmigaPaletteInterruptDisplayPrefix>
millennium_amiga_palette_interrupt_display_prefix(std::span<const std::uint8_t> stage,
    std::uint32_t entry,std::uint32_t return_address,std::uint8_t enabled,
    std::uint8_t divider,std::uint8_t countdown,std::uint8_t increment,
    std::uint8_t accumulator,std::uint8_t animation_setting=0) {
    if (entry!=0x49416 || return_address!=0x41eec || stage.size()!=0x24200
        || to_hex(sha256(stage))!="df97c7f6cd622b16b9ffb57bc562906e349c18c56ed8abeb564c6f411e64891c"
        || to_hex(sha256(stage.subspan(0x8416,14)))!="870e4fed388e8e2803fb95ade575873ee7f0ae34b83fc0dce720cd96bfdbb6a7"
        || to_hex(sha256(stage.subspan(0x8564,0x4c)))!="ef3b2526eb4a59d5af7a41f06b724a8241181128b9d37ae7cbac1684b640db9f")
        return std::nullopt;
    MillenniumAmigaPaletteInterruptDisplayPrefix result;
    result.entry=entry; result.next_instruction=0x49564; result.saved_register_bytes=48;
    result.counter_slot=0x4998e; result.counter_after=countdown;
    result.accumulator_after=accumulator;
    if (!enabled) { result.next_instruction=0x49562; return result; }
    if (divider) {
        result.counter_after=static_cast<std::uint8_t>(countdown-1U);
        result.counter_written=true;
        if (!result.counter_after) {
            result.counter_after=6;
            result.next_instruction=0x49562;
            return result;
        }
    }
    result.next_instruction=0x4958a;
    result.accumulator_written=true;
    result.accumulator_after=static_cast<std::uint8_t>(unsigned(increment)+accumulator);
    result.next_target=unsigned(increment)+accumulator>255U ? 0x49562
        : animation_setting ? 0x49592 : 0x495ae;
    return result;
}

} // namespace eon
