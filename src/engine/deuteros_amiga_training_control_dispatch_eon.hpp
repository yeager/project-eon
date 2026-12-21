#pragma once

#include "engine/deuteros_amiga_training_control_highlight_eon.hpp"

namespace eon {

struct DeuterosAmigaTrainingControlDispatchEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaTitlePreDispatchOutcome dispatch;
};

// The pointer-table controls use the same local descriptor service as the
// title, but their dispatch entries extend beyond the title's 16-entry profile.
[[nodiscard]] inline DeuterosAmigaTrainingControlDispatchEonResult
advance_deuteros_amiga_training_control_dispatch(
    const DeuterosAmigaTrainingControlSelectionEonResult& selection,
    const DeuterosAmigaTrainingControlHighlightEonResult& highlight,
    const DeuterosAmigaCallbackButtonPrefixEonCheckpoint& button,
    DeuterosAmigaGraphicsEonCompatibilityService& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaTrainingControlDispatchEonResult result;
    const auto hit = resolve_deuteros_amiga_training_control(memory, selection.mouse_x, selection.mouse_y);
    const auto flags = read(memory, 0x3f7be, 2), sprite = read(memory, 0x1ffd8, 1);
    const auto mode = read(memory, 0x3f77c, 2);
    if (!selection.accepted || !selection.eon_applied || selection.original_execution_observed
        || !hit || !highlight.accepted || !highlight.eon_rendered
        || highlight.original_execution_observed || highlight.generation != selection.generation
        || highlight.host_event_count > selection.host_event_count || !graphics.checkpoint().generation
        || graphics.checkpoint().generation != selection.generation
        || !button.eon_applied || button.original_execution_observed || button.generation != selection.generation
        || button.host_event_count <= selection.host_event_count || button.stop_before_address != 0x22354
        || !(button.input_word & 1U) || button.pointer_x != selection.mouse_x || button.pointer_y != selection.mouse_y
        || hit->index != selection.hit.index || hit->identity != selection.hit.identity
        || (hit->slot % 2U == 0
            ? !(highlight.source == 0x1c98b || highlight.source == 0x1c9cb || highlight.source == 0x1c9c3)
            : !(highlight.source == 0x1c99a || highlight.source == 0x1c9da || highlight.source == 0x1c9d3))
        || read(memory, 0x22292, 4) != hit->identity || read(memory, 0x2229e, 2) != hit->index
        || read(memory, 0x222be, 1) != 0 || !mode || (*mode != 0 && *mode != 1 && *mode != 3)
        || read(memory, 0x3f752, 1) != 0 || read(memory, 0x1c396, 1) != 0 || !flags || !sprite
        || !matches(memory, 0x22354, 60, "ab8f55945d7b8474064f58cd67151273d6510f6f124f9cbc8f164994af01659c")
        || !matches(memory, 0x3fbf8, 0xb8, "a2301bf08c6c1c5615368687c620f17293d3f148e19934092854762ca91507b2")
        || !matches(memory, 0x3f780, 0x2a, "db750d3384eb3c4004750124c026808a0afbcc31d17280dd2fc5aa3b3e698ee5")
        || (*mode == 1 && !matches(memory, 0x3f912, 14, "700466801210b7bc0f52f676f6a7103b53bf47bb562f54782639fe8614ab242f"))
        || (*mode == 3 && !matches(memory, 0x3f92e, 14, "9a4586f6b61bd4372ea219295c1e748f3aadf649f538538af162dfe5f1bffe28"))
        || !matches(memory, 0x2021e, 12, "87fc038aef3f6ba811dfa5517c5e681031db7919d869bc11573092f756e0ef6a")) {
        const auto describe = [](const auto& value) {
            return value ? std::to_string(static_cast<std::uint32_t>(*value)) : std::string("unowned");
        };
        result.error = "Deuteros Training control dispatch lacks its owned highlight, input or descriptor"
            " (selection=" + std::to_string(selection.accepted) + ", hit=" + std::to_string(hit.has_value())
            + ", highlight=" + std::to_string(highlight.accepted) + ", source=" + std::to_string(highlight.source)
            + ", button=" + std::to_string(button.eon_applied) + ", stop=" + std::to_string(button.stop_before_address)
            + ", button-event=" + std::to_string(button.host_event_count) + ", selection-event="
            + std::to_string(selection.host_event_count) + ", identity=" + describe(read(memory, 0x22292, 4))
            + ", index=" + describe(read(memory, 0x2229e, 2)) + ", state=" + describe(read(memory, 0x222be, 1))
            + ", mode=" + describe(read(memory, 0x3f77c, 2)) + ", descriptor=" + describe(read(memory, 0x3f752, 1))
            + ", wait=" + describe(read(memory, 0x1c396, 1)) + ", flags=" + describe(flags)
            + ", sprite=" + describe(sprite) + ")";
        return result;
    }
    const auto row_address = *mode ? 0x3f7faU + (0x13U + *mode) * 14U : 0U;
    const auto row = *mode ? memory.read_linear_range(row_address, 14) : std::optional<std::vector<std::uint8_t>>{};
    if (*mode && (!row || ((*row)[0] & 0x80U))) {
        result.error = "Deuteros Training control descriptor is unsupported"; return result;
    }
    // $3f780 immediately returns when $3f77c is zero.
    const auto flags_after = static_cast<std::uint16_t>(*mode ? (*flags | 0x000cU) : *flags);
    NativeRuntimeEffectBatch batch{"deuteros-training-control-dispatch-" + std::to_string(selection.generation)
        + "-" + std::to_string(button.host_event_count), true, {}};
    const auto add = [&batch](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width, NativeRuntimeByteOrder::big_endian, value});
    };
    if (*mode) {
        add(0x3f7be, MemoryTransferElementWidth::word, flags_after);
        for (const auto destination : {0x3f7deU, 0x3f7ecU})
            for (std::uint32_t i = 0; i < row->size(); ++i)
                add(destination + i, MemoryTransferElementWidth::byte, (*row)[i]);
    }
    add(0x1ffd9, MemoryTransferElementWidth::byte, 1);
    auto next = memory;
    auto next_graphics = graphics;
    const auto applied = next.apply(batch);
    if (!applied.accepted) { result.error = applied.error; return result; }
    if (*sprite) {
        const auto library = read(next, 0x12fec, 4);
        if (!library || !matches(next, 0x20258, 30, "98ec05a7bd2fa7ca0f9d02ac74b3f7cee701915b09c795eef47af2d108328dea")
            || !matches(next, 0x200fa, 28, "898e793ace4fa4176884cfc4ae475326874b51de2cb4f802534b223847137f40")) {
            result.error = "Deuteros Training control sprite service lacks its owned source"; return result;
        }
        const auto cleared = next.apply({batch.id + "-sprite", true, {
            {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffd8},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0},
            {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x2008e},
                MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, 0x2001e}}});
        if (!cleared.accepted || !next_graphics.hide_title_sprite_eon(0x1ffda, 0x2001e, *library, next)) {
            result.error = "Deuteros Training control sprite service is unsupported"; return result;
        }
    }
    result.dispatch = {button.host_event_count, hit->index, hit->identity, row_address, static_cast<std::uint16_t>(*mode),
        static_cast<std::uint16_t>(*flags), flags_after, hit->target, 0x2238e, false};
    result.accepted = true;
    memory = std::move(next); graphics = std::move(next_graphics);
    return result;
}

} // namespace eon
