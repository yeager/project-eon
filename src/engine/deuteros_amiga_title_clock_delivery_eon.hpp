#pragma once

#include "engine/deuteros_amiga_title_clock_prefix_eon.hpp"
#include "engine/deuteros_amiga_vbl_sequence_draw_eon.hpp"
#include "engine/deuteros_amiga_clock_active_sequence_draw_eon.hpp"

namespace eon {

// The caller owns delivery and pulse sequencing. The counter receipt must
// already have been applied to this memory.
[[nodiscard]] inline DeuterosAmigaTitleClockPrefixEonResult
advance_deuteros_amiga_title_clock_delivery(std::uint64_t generation, std::uint64_t pulse,
    const DeuterosAmigaTitleVblankCounterEonResult& counter, NativeRuntimeMemory& memory,
    const DeuterosAmigaGraphicsEonCheckpoint* graphics = nullptr) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaTitleClockPrefixEonResult result;
    const auto palette_count = read(memory, 0x20294, 2);
    const auto phase = read(memory, 0x202ba, 1);
    if (!palette_count || !phase
        || !matches(memory, 0x202e2, 0x6a, "4b24855f2ea0a3c2c4542d55ef44626ffaa77876187519e84428cddf5deadf17")
        || !matches(memory, 0x202dc, 0xc8, "83ccd17a4f5d2d9cb9cbdcd0dbdbca4751fd7f5aed21684e921f0005359926b8")) {
        result.error = "Deuteros clock delivery lacks its owned VBL source";
        return result;
    }
    const auto next_phase = (*phase + 1U) & 7U;
    bool sequence_draw = false;
    if (next_phase == 0) {
        const auto sequence = read(memory, 0x202bc, 2);
        if (!sequence || (*sequence && !graphics)) {
            result.error = "Deuteros clock delivery requires the active VBL sequence";
            return result;
        }
        sequence_draw = *sequence != 0;
    } else if (next_phase == 4) {
        if (!read(memory, 0x1c396, 1) || (read(memory, 0x1c396, 1) != 0 && !graphics)) {
            result.error = "Deuteros clock delivery requires the VBL sequence service";
            return result;
        }
    }
    // Stage both the phase increment at $2034c and the bounded clock tail.
    // A rejected tail must leave the preceding phase untouched.
    auto next = memory;
    const auto low = *palette_count & 0xffU;
    std::optional<std::uint16_t> color14;
    NativeRuntimeEffectBatch palette_effects{"deuteros-vbl-palette-" + std::to_string(generation)
        + "-" + std::to_string(pulse), true, {}};
    const auto add = [&palette_effects](std::uint32_t address, MemoryTransferElementWidth width,
                                          std::uint32_t value) {
        palette_effects.effects.push_back({palette_effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    if (low == 1U) {
        const auto bank = read(memory, 0x202b8, 1);
        const auto index = read(memory, 0x20296, 2);
        if (!graphics || graphics->generation != generation || !graphics->library_token
            || read(memory, 0x12fec, 4) != graphics->library_token
            || read(memory, 0x12e16, 4) != 0x12ec4
            || read(memory, 0x12ec8, 4) != 0x12ecc
            || !bank || *bank >= 4U || !index
            || !matches(memory, 0x20298, 32, "bdc0dda4ffe334c4f77ce9f2c24d0dc1b2aceb019cfab183babc7332c5c15214")) {
            result.error = "Deuteros VBL palette service lacks its owned graphics or source";
            return result;
        }
        const auto updated = (*index + 1U) & 0xffffU;
        const auto color = read(memory, 0x20298U + *bank * 8U + (updated & 3U) * 2U, 2);
        if (!color || (*color & 0xf000U) || !read(memory, 0x12ee8, 2)) {
            result.error = "Deuteros VBL palette color is unowned";
            return result;
        }
        color14 = static_cast<std::uint16_t>(*color);
        add(0x20296, MemoryTransferElementWidth::word, updated);
        // Eon shadows the SetRGB4 color-map entry for presentation.
        add(0x12ee8, MemoryTransferElementWidth::word, *color);
    }
    add(0x20294, MemoryTransferElementWidth::word,
        (*palette_count & 0xff00U) | (low == 1U ? 1U : ((low - 1U) & 0xffU)));
    if (!next.apply(palette_effects).accepted) {
        result.error = "Deuteros VBL palette state is unowned";
        return result;
    }
    const auto applied = next.apply({"deuteros-title-clock-delivery-" + std::to_string(generation)
        + "-" + std::to_string(pulse), true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x202ba},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, (*phase + 1U) & 0xffU}}});
    if (!applied.accepted) { result.error = applied.error; return result; }
    if (sequence_draw && !draw_deuteros_amiga_vbl_sequence(generation, pulse,
        static_cast<std::uint8_t>(*phase + 1U), *graphics, next)) {
        result.error = "Deuteros clock delivery requires an owned VBL sequence image";
        return result;
    }
    if (next_phase == 4 && read(next, 0x1c396, 1) != 0) {
        const auto draw = advance_deuteros_clock_active_sequence_draw(generation, pulse, counter, *graphics, next);
        if (!draw.accepted) { result.error = draw.error; return result; }
    }
    result = advance_deuteros_amiga_title_clock_prefix(generation, pulse, counter, 0x203a4, next);
    if (result.accepted) {
        result.vblank_color14 = color14;
        memory = std::move(next);
    }
    return result;
}

} // namespace eon
