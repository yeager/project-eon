#pragma once

#include "engine/deuteros_amiga_training_slot_six_eon.hpp"

namespace eon {

// Separate profile for the last record. The adjustment resolver deliberately
// admits only records zero and one.
[[nodiscard]] inline std::optional<DeuterosAmigaTrainingControlHit>
resolve_deuteros_amiga_training_slot_six(const NativeRuntimeMemory& memory,
    std::uint16_t x, std::uint16_t y) {
    using namespace deuteros_action_button_detail;
    if (x < 232 || x >= 246 || y < 128 || y >= 133
        || read(memory, 0x222b2, 4) != 0x215b6
        || !matches(memory, 0x22584, 0x4a, "ff6cd388a467271f0d53930664a58620584faa156386fc947d5d6bb76418cfc9")
        || !matches(memory, 0x225ce, 0xc2, "17d785f365e8fcae43ba10f4e028e3dc85bf0f8fe1aa8b9a3e465bbbbcf5bb63")
        || !matches(memory, 0x215b6, 86, "b7ed473eb7e95227099c0232bec2a4e1ab7fcf7707ecdfcc91757af6d80c1834")
        || !matches(memory, 0x21304, 4, "52523b69a3e4b7be28c0bd79f8bb2fe61371d50a9b48669f85aecd58678b0d77")
        || read(memory, 0x21600, 2) != 232 || read(memory, 0x21602, 2) != 246
        || read(memory, 0x21604, 2) != 128 || read(memory, 0x21606, 2) != 133
        || read(memory, 0x21608, 2) != 2 || read(memory, 0x2160a, 2) != 21
        || read(memory, 0x21304, 4) != 0x241ea) return std::nullopt;
    return DeuterosAmigaTrainingControlHit{6, 2, 21, 0x241ea};
}

// Same owned mouse-motion boundary as the adjustment controls. $225d4
// installs the current mode and $22624/$2264c/$2265e publish the hit.
[[nodiscard]] inline DeuterosAmigaTrainingControlSelectionEonResult
advance_deuteros_amiga_training_slot_six_selection(
    const DeuterosAmigaActionInputReturnEonCheckpoint& input,
    const DeuterosAmigaTrainingCompleteEonResult& completion,
    const DeuterosAmigaInputDeviceEonHostEvent& event,
    const DeuterosAmigaInputDeviceEonResult& device, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaTrainingControlSelectionEonResult result;
    const auto hit = resolve_deuteros_amiga_training_slot_six(memory, event.mouse_x, event.mouse_y);
    const auto word = read(memory, 0x1ffd4, 2), x = read(memory, 0x1ffc8, 2);
    const auto y = read(memory, 0x1ffce, 2), identity = read(memory, 0x22292, 4);
    const auto mode = read(memory, 0x3f77e, 2);
    if (!hit || !completion.accepted || !completion.eon_applied || completion.original_execution_observed
        || completion.callback_pointer != 0x215b6 || !completion.generation
        || !input.eon_applied || input.original_execution_observed || !input.selector_resumed
        || input.waiting_for_release || input.stop_before_address != 0x223f0
        || input.generation != completion.generation || !device.accepted
        || device.checkpoint.generation != input.generation
        || device.checkpoint.host_event_count <= input.host_event_count
        || event.kind != DeuterosAmigaInputDeviceEonHostEventKind::mouse_motion || event.repeated
        || device.disposition != DeuterosAmigaInputDeviceEonHostEventDisposition::stopped_before_unknown_service
        || device.callback_stop_address != 0x20118 || !device.selection_checkpoint
        || device.selection_checkpoint->generation != input.generation
        || device.selection_checkpoint->last_host_event_count != device.checkpoint.host_event_count
        || device.checkpoint.last_event_code != std::optional<std::uint16_t>{0xff}
        || !word || (*word & 3U) || x != event.mouse_x || y != event.mouse_y || !identity || !mode
        || !matches(memory, 0x223f0, 0x24, "8524af81984f1a9eeab6b6f214aca4b93040fed7830586ad6d8e846867d75179")
        || !matches(memory, 0x22484, 0x8e, "396d4be76a908b3fa49f665210877d4e3f0ac9a433086dbbee1de715eb84f75d")) {
        result.error = "Training slot six lacks its owned pointer event or selector"; return result;
    }
    NativeRuntimeEffectBatch effects{"deuteros-training-slot-six-select-" + std::to_string(input.generation)
        + "-" + std::to_string(device.checkpoint.host_event_count), true, {}};
    const auto add = [&effects](std::uint32_t a, MemoryTransferElementWidth w, std::uint32_t v) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, a}, w, NativeRuntimeByteOrder::big_endian, v});
    };
    add(0x20a13, MemoryTransferElementWidth::byte, 0);
    add(0x3f77c, MemoryTransferElementWidth::word, *mode);
    add(0x222a0, MemoryTransferElementWidth::word, 6);
    add(0x2229e, MemoryTransferElementWidth::word, 21);
    if (*identity != 2) add(0x22292, MemoryTransferElementWidth::longword, 2);
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = input.generation; result.host_event_count = device.checkpoint.host_event_count;
    result.mouse_x = event.mouse_x; result.mouse_y = event.mouse_y; result.hit = *hit;
    result.changed = *identity != 2; result.stop_before_address = result.changed ? 0x22484U : 0x2265cU;
    result.eon_applied = result.accepted = true;
    return result;
}

// The changed identity calls stream 1 to clear 30 cells, then stream 2
// contains one space and a terminator. Both use the same cursor.
[[nodiscard]] inline DeuterosAmigaTrainingControlHighlightEonResult
advance_deuteros_amiga_training_slot_six_highlight(
    const DeuterosAmigaTrainingControlSelectionEonResult& selection,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaTrainingControlHighlightEonResult result;
    const auto hit = resolve_deuteros_amiga_training_slot_six(memory, selection.mouse_x, selection.mouse_y);
    const auto flags = read(memory, 0x3f7be, 2);
    const auto row = memory.read_linear_range(0x3fb96, 14);
    const auto bg = memory.read_linear_range(0x1f8ec, 8), fg = memory.read_linear_range(0x1f964, 8);
    const auto column = read(memory, 0x1c7c4, 1), line = read(memory, 0x1c7c5, 1);
    if (!selection.accepted || !selection.eon_applied || selection.original_execution_observed
        || !selection.changed || selection.stop_before_address != 0x22484 || !selection.host_event_count
        || !graphics.generation || selection.generation != graphics.generation || !hit
        || selection.hit.slot != 6 || selection.hit.identity != 2 || selection.hit.index != 21
        || selection.hit.target != 0x241ea || read(memory, 0x22292, 4) != 2
        || read(memory, 0x2229e, 2) != 21 || read(memory, 0x3f752, 1) != 0 || !flags
        || read(memory, 0x1f97c, 4) != 0x1c482 || read(memory, 0x1f98e, 1) != 0
        || read(memory, 0x1f99c, 4) != 0x1f46e || read(memory, 0x1f9a0, 4) != 1
        || read(memory, 0x1f168, 4) != graphics.display_base || graphics.display_byte_count != 0x7d00
        || !row || ((*row)[0] & 0x80U) || !bg || !fg || !column || !line
        || *line >= 0x31 || *column + 30U > 0x28
        || !matches(memory, 0x22484, 0x8e, "396d4be76a908b3fa49f665210877d4e3f0ac9a433086dbbee1de715eb84f75d")
        || !matches(memory, 0x3fbf8, 0xb8, "a2301bf08c6c1c5615368687c620f17293d3f148e19934092854762ca91507b2")
        || !matches(memory, 0x3fb96, 14, "4db9ad64c4a64f6be4e169c230e18da896004a17910a7a2ae69c921607e9cf91")
        || !matches(memory, 0x1fb9a, 24, "173ecec3e880b6b6d9022567622548e25629dd23d671f6f8f9e46fe700edcbbb")
        || !matches(memory, 0x1fa00, 0x40, "d059ef11b33642b1552eea10313a2d80200339498892d9d90cfdaf0822cf998e")
        || !matches(memory, 0x1fb00, 0x3a, "617e05e145ee984b224a3e2c58bcc7dfaa0cf66b91dfff98ecda2d7aca94a660")
        || !matches(memory, 0x1f9b8, 0x1a, "d15a4fe158160fd3aee3a439755fa108a403d09bd0d92c72ce0fea3505c1f3e5")
        || !matches(memory, 0x1f9d2, 0x1a, "f488d16abd19300d49deeb62d7d4227c0bdbb1b0d40b7bc305383414f1d195d3")
        || !matches(memory, 0x1fc22, 0xe8, "462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548")
        || !matches(memory, 0x1f46e, 0x310, "6603a293fea120d4e5bb2de7f6fa826589e8708e1a27197c4c3c2290b1f397b9")
        || !matches(memory, 0x1c7c3, 14, "86e5524f861b09c722b4e7e84b942d3a6841674b636b730a75fefc2d66f2afa3")
        || read(memory, 0x1c486, 2) != 0x034f
        || !matches(memory, 0x1c7d1, 2, "869f1dfb999a452f497a4cf7f44db2d6ee661f74a9e7e05251bc1420e50672d4")) {
        result.error = "Training slot six highlight lacks its owned source or display"; return result;
    }
    const auto displacement = *line * 0xa0U + *column;
    const auto cursor = (graphics.display_base & 0xffff0000U) | ((graphics.display_base + displacement) & 0xffffU);
    if (cursor != graphics.display_base + displacement || displacement + 7U * 0x28U + 30U > 0x1f40U) {
        result.error = "Training slot six highlight exceeds the display"; return result;
    }
    // Both streams draw spaces. Check the owned font's space row before
    // using the background masks for the clear and the single space.
    if (read(memory, 0x1f46e, 4) != 0 || read(memory, 0x1f472, 4) != 0) {
        result.error = "Training slot six space glyph differs"; return result;
    }
    NativeRuntimeEffectBatch effects{"deuteros-training-slot-six-highlight-" + std::to_string(selection.generation)
        + "-" + std::to_string(selection.host_event_count), true, {}};
    const auto add = [&effects](std::uint32_t a, MemoryTransferElementWidth w, std::uint32_t v) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, a}, w, NativeRuntimeByteOrder::big_endian, v});
    };
    add(0x3f7be, MemoryTransferElementWidth::word, *flags | 4U);
    for (std::uint32_t i = 0; i < row->size(); ++i) add(0x3f7deU + i, MemoryTransferElementWidth::byte, (*row)[i]);
    add(0x1f98c, MemoryTransferElementWidth::byte, 0);
    add(0x1f970, MemoryTransferElementWidth::longword, 0x1f8ec);
    add(0x1f96c, MemoryTransferElementWidth::longword, 0x1f964);
    add(0x1f974, MemoryTransferElementWidth::longword, cursor + 1U);
    for (std::uint32_t x = 0; x < 30; ++x)
        for (std::uint32_t y = 0; y < 8; ++y)
            for (std::uint32_t p = 0; p < 4; ++p) {
                const auto a = cursor + x + y * 0x28U + p * 0x1f40U;
                if (!memory.read_linear_range(a, 1)) { result.error = "Training slot six pixels are unowned"; return result; }
                add(a, MemoryTransferElementWidth::byte, (*bg)[p * 2U + 1U]);
            }
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = selection.generation; result.host_event_count = selection.host_event_count;
    result.position = cursor; result.cursor_after = cursor + 1U; result.source = 0x1c7d1;
    result.glyph_count = 1; result.eon_rendered = result.accepted = true;
    return result;
}

[[nodiscard]] inline bool deuteros_amiga_training_slot_six_highlight_reusable(
    const DeuterosAmigaTrainingControlSelectionEonResult& selection,
    const DeuterosAmigaTrainingControlHighlightEonResult& highlight,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    if (!resolve_deuteros_amiga_training_slot_six(memory, selection.mouse_x, selection.mouse_y)
        || !selection.accepted || !selection.eon_applied || !highlight.accepted || !highlight.eon_rendered
        || highlight.original_execution_observed || !graphics.generation || selection.generation != graphics.generation
        || highlight.generation != graphics.generation || !highlight.host_event_count
        || highlight.host_event_count > selection.host_event_count || highlight.source != 0x1c7d1
        || highlight.glyph_count != 1 || highlight.cursor_after != highlight.position + 1U
        || read(memory, 0x22292, 4) != 2 || read(memory, 0x2229e, 2) != 21
        || read(memory, 0x1f168, 4) != graphics.display_base || highlight.position < graphics.display_base
        || !matches(memory, 0x1c486, 2, "d48f353d612281f41abaf52bd1e13a6d7273f188f519d167d4c0731e9039c207")
        || !matches(memory, 0x1c7d1, 2, "869f1dfb999a452f497a4cf7f44db2d6ee661f74a9e7e05251bc1420e50672d4")
        || !matches(memory, 0x1f46e, 0x310, "6603a293fea120d4e5bb2de7f6fa826589e8708e1a27197c4c3c2290b1f397b9"))
        return false;
    const auto offset = highlight.position - graphics.display_base;
    const auto bg = memory.read_linear_range(0x1f8ec, 8);
    if (!bg || offset >= 0x1f40U || offset % 40U + 30U > 40U || offset / 40U + 8U > 200U) return false;
    for (std::uint32_t x = 0; x < 30; ++x)
        for (std::uint32_t y = 0; y < 8; ++y)
            for (std::uint32_t p = 0; p < 4; ++p)
                if (read(memory, highlight.position + x + y * 40U + p * 0x1f40U, 1)
                    != (*bg)[p * 2U + 1U]) return false;
    return true;
}

// The title's 16-entry dispatcher cannot admit index 21. This bounded
// continuation applies the same local descriptor and sprite-clear services.
[[nodiscard]] inline DeuterosAmigaTrainingControlDispatchEonResult
advance_deuteros_amiga_training_slot_six_dispatch(
    const DeuterosAmigaTrainingControlSelectionEonResult& selection,
    const DeuterosAmigaTrainingControlHighlightEonResult& highlight,
    const DeuterosAmigaCallbackButtonPrefixEonCheckpoint& button,
    DeuterosAmigaGraphicsEonCompatibilityService& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaTrainingControlDispatchEonResult result;
    const auto hit = resolve_deuteros_amiga_training_slot_six(memory, selection.mouse_x, selection.mouse_y);
    const auto flags = read(memory, 0x3f7be, 2), sprite = read(memory, 0x1ffd8, 1);
    const auto mode = read(memory, 0x3f77c, 2);
    if (!hit || !selection.accepted || !selection.eon_applied || selection.original_execution_observed
        || selection.hit.slot != 6 || selection.hit.identity != 2 || selection.hit.index != 21
        || selection.hit.target != 0x241ea || !highlight.accepted || !highlight.eon_rendered
        || highlight.original_execution_observed || highlight.generation != selection.generation
        || !highlight.host_event_count || highlight.host_event_count > selection.host_event_count
        || highlight.source != 0x1c7d1 || highlight.glyph_count != 1
        || !graphics.checkpoint().generation || graphics.checkpoint().generation != selection.generation
        || !button.eon_applied || button.original_execution_observed || button.generation != selection.generation
        || button.host_event_count <= selection.host_event_count || button.stop_before_address != 0x22354
        || !(button.input_word & 1U) || button.pointer_x != selection.mouse_x || button.pointer_y != selection.mouse_y
        || read(memory, 0x22292, 4) != 2 || read(memory, 0x2229e, 2) != 21
        || read(memory, 0x222be, 1) != 0 || !mode || (*mode != 0 && *mode != 1 && *mode != 3)
        || read(memory, 0x3f752, 1) != 0 || read(memory, 0x1c396, 1) != 0
        || !flags || !sprite
        || !matches(memory, 0x22354, 60, "ab8f55945d7b8474064f58cd67151273d6510f6f124f9cbc8f164994af01659c")
        || !matches(memory, 0x3fbf8, 0xb8, "a2301bf08c6c1c5615368687c620f17293d3f148e19934092854762ca91507b2")
        || !matches(memory, 0x3f780, 0x2a, "db750d3384eb3c4004750124c026808a0afbcc31d17280dd2fc5aa3b3e698ee5")
        || (*mode == 1 && !matches(memory, 0x3f912, 14, "700466801210b7bc0f52f676f6a7103b53bf47bb562f54782639fe8614ab242f"))
        || (*mode == 3 && !matches(memory, 0x3f92e, 14, "9a4586f6b61bd4372ea219295c1e748f3aadf649f538538af162dfe5f1bffe28"))
        || !matches(memory, 0x241ea, 0x30, "13c5831c218b965601d1e0daceb507255b301315e89da2fd4df320ef844d7a66")) {
        const auto describe = [](const auto& value) {
            return value ? std::to_string(static_cast<std::uint32_t>(*value)) : std::string("unowned");
        };
        result.error = "Training slot six dispatch lacks owned input, descriptor or caller"
            " (hit=" + std::to_string(hit.has_value()) + ", selection=" + std::to_string(selection.accepted)
            + ", highlight=" + std::to_string(highlight.accepted) + ", button=" + std::to_string(button.eon_applied)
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
        result.error = "Training slot six descriptor is unsupported"; return result;
    }
    const auto after = static_cast<std::uint16_t>(*mode ? (*flags | 0x000cU) : *flags);
    NativeRuntimeEffectBatch batch{"deuteros-training-slot-six-dispatch-" + std::to_string(selection.generation)
        + "-" + std::to_string(button.host_event_count), true, {}};
    const auto add = [&batch](std::uint32_t a, MemoryTransferElementWidth w, std::uint32_t v) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, a}, w, NativeRuntimeByteOrder::big_endian, v});
    };
    if (*mode) {
        add(0x3f7be, MemoryTransferElementWidth::word, after);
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
            result.error = "Training slot six sprite caller is unowned"; return result;
        }
        const auto cleared = next.apply({batch.id + "-sprite", true, {
            {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffd8}, MemoryTransferElementWidth::byte,
                NativeRuntimeByteOrder::big_endian, 0},
            {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x2008e}, MemoryTransferElementWidth::longword,
                NativeRuntimeByteOrder::big_endian, 0x2001e}}});
        if (!cleared.accepted || !next_graphics.hide_title_sprite_eon(0x1ffda, 0x2001e, *library, next)) {
            result.error = "Training slot six sprite service is unsupported"; return result;
        }
    }
    result.dispatch = {button.host_event_count, 21, 2, row_address, static_cast<std::uint16_t>(*mode),
        static_cast<std::uint16_t>(*flags), after, 0x241ea, 0x2238e, false};
    result.accepted = true;
    memory = std::move(next); graphics = std::move(next_graphics);
    return result;
}

} // namespace eon
