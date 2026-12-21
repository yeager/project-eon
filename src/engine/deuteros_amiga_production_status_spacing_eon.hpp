#pragma once

#include "engine/deuteros_amiga_production_status_glyph_eon.hpp"

namespace eon {

// The remainder of the verified spacing run contains nine spaces. The
// following control is left for its own adapter; no following text is read.
[[nodiscard]] inline DeuterosAmigaProductionStatusSpacingEon
advance_deuteros_amiga_production_status_spacing(const DeuterosAmigaProductionStatusGlyphEon& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaProductionStatusSpacingEon result;
    const std::uint32_t stream_address = read(memory, 0x1c5da, 2) == 0x0d22 ? 0x1cee9U : 0x1ce24U;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!previous.accepted || !previous.eon_rendered || previous.original_execution_observed
        || !previous.generation || previous.generation != graphics.generation || !previous.selection_sequence
        || !previous.host_event_count || previous.stream_next != stream_address + 8U || previous.stop_before_address != 0x1fa08
        || read(memory, 0x1f974, 4) != previous.cursor_after || read(memory, 0x1f98c, 1) != 0
        || read(memory, 0x1f98e, 1) != 0 || read(memory, 0x1f99c, 4) != 0x1f46e
        || read(memory, 0x1f9a0, 4) != 1 || read(memory, 0x1f168, 4) != graphics.display_base
        || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || !matches(memory, stream_address + 8U, 9, "670af646a34cdc2a616874dc29d30abc2b5523cc091c081c25a2e51079484b9c")
        || !matches(memory, 0x1fa00, 0xbc, "d352d7f90052423ad8792cf2d0a5c849d1d830c10f1bbb7df9ce7e2c46467874")
        || !matches(memory, 0x1fbe6, 8, "bf29f469ea5c1961f937bbf8e9004a581799f25a6ee64742304bf3f499de263e")
        || !matches(memory, 0x1fc22, 0xe8, "462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548")
        || !matches(memory, 0x1f46e, 8, "af5570f5a1810b7af78caf4bc70a660f0df51e42baf91d4de5b2328de0e83dfc"))
        return reject("Deuteros Production spacing lacks its owned glyph, code or display");
    const auto stream = memory.read_linear_range(previous.stream_next, 9);
    const auto font = memory.read_linear_range(0x1f46e, 8);
    const auto fg_address = read(memory, 0x1f96c, 4), bg_address = read(memory, 0x1f970, 4);
    if (!stream || !font || !fg_address || !bg_address || *fg_address != 0x1f93c || *bg_address != 0x1f8ec)
        return reject("Deuteros Production spacing palette differs or is unowned");
    for (const auto byte : *stream) if (byte != 0x20U) return reject("Deuteros Production spacing differs");
    const auto foreground = memory.read_linear_range(*fg_address, 8);
    const auto background = memory.read_linear_range(*bg_address, 8);
    const auto cursor = previous.cursor_after;
    if (!foreground || !background || cursor < graphics.display_base)
        return reject("Deuteros Production spacing palette or cursor is unowned");
    const auto offset = cursor - graphics.display_base;
    if (offset >= 0x1f40U || offset % 0x28U + 9U > 0x28U || offset / 0x28U + 8U > 200U)
        return reject("Deuteros Production spacing exceeds the display");
    NativeRuntimeEffectBatch effects{"deuteros-production-status-spacing-" + std::to_string(previous.generation)
        + "-" + std::to_string(previous.host_event_count), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    using Width = MemoryTransferElementWidth;
    for (std::uint32_t col = 0; col < 9; ++col)
        for (std::uint32_t row = 0; row < 8; ++row)
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto address = cursor + col + row * 0x28U + plane * 0x1f40U;
                if (!memory.read_linear_range(address, 1))
                    return reject("Deuteros Production spacing destination is unowned");
                const auto bits = (*font)[row];
                const auto pixel = ((*background)[plane * 2U + 1U] & static_cast<std::uint8_t>(~bits))
                    | ((*foreground)[plane * 2U + 1U] & bits);
                add(address, Width::byte, static_cast<std::uint32_t>(pixel));
            }
    add(0x1f974, Width::longword, cursor + 9U);
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = previous.generation;
    result.selection_sequence = previous.selection_sequence;
    result.host_event_count = previous.host_event_count;
    result.glyph_count = 9;
    result.stream_next = stream_address + 17U;
    result.cursor_after = cursor + 9U;
    result.stop_before_address = 0x1fa08;
    result.eon_rendered = result.accepted = true;
    return result;
}

} // namespace eon
