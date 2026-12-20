#pragma once

#include "engine/deuteros_amiga_title_clock_prefix_eon.hpp"

namespace eon {

// Admit only the local VBL branch which reaches $203a4 without invoking
// graphics/audio services. The caller owns delivery and pulse sequencing.
// The counter receipt must already have been applied to this memory.
[[nodiscard]] inline DeuterosAmigaTitleClockPrefixEonResult
advance_deuteros_amiga_title_clock_delivery(std::uint64_t generation, std::uint64_t pulse,
    const DeuterosAmigaTitleVblankCounterEonResult& counter, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaTitleClockPrefixEonResult result;
    const auto palette_count = read(memory, 0x20294, 2);
    const auto phase = read(memory, 0x202ba, 1);
    if (!palette_count || (*palette_count & 0xffU) == 1U || !phase
        || !matches(memory, 0x202dc, 0xc8, "83ccd17a4f5d2d9cb9cbdcd0dbdbca4751fd7f5aed21684e921f0005359926b8")) {
        result.error = "Deuteros clock delivery requires an unmodeled VBL palette service";
        return result;
    }
    const auto next_phase = (*phase + 1U) & 7U;
    if (next_phase == 0) {
        if (read(memory, 0x202bc, 2) != 0) {
            result.error = "Deuteros clock delivery requires the active VBL sequence";
            return result;
        }
    } else if (next_phase == 4) {
        if (read(memory, 0x1c396, 1) != 0) {
            result.error = "Deuteros clock delivery requires the VBL sequence service";
            return result;
        }
    }
    // Stage both the phase increment at $2034c and the bounded clock tail.
    // A rejected tail must leave the preceding phase untouched.
    auto next = memory;
    const auto applied = next.apply({"deuteros-title-clock-delivery-" + std::to_string(generation)
        + "-" + std::to_string(pulse), true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x202ba},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, (*phase + 1U) & 0xffU}}});
    if (!applied.accepted) { result.error = applied.error; return result; }
    result = advance_deuteros_amiga_title_clock_prefix(generation, pulse, counter, 0x203a4, next);
    if (result.accepted) memory = std::move(next);
    return result;
}

} // namespace eon
