#pragma once

#include "engine/deuteros_amiga_production_status_control_eon.hpp"

namespace eon {

// Render only the evidenced first space of the $79 stream. The next
// printable byte is deliberately left at the parser boundary.
[[nodiscard]] inline DeuterosAmigaProductionStatusGlyphEon
advance_deuteros_amiga_production_status_glyph(const DeuterosAmigaProductionStatusControlEon& control,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaProductionStatusGlyphEon result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    const std::uint32_t stream_address = read(memory, 0x1c5da, 2) == 0x0d22 ? 0x1cee9U : 0x1ce24U;
    if (!control.accepted || !control.eon_applied || control.original_execution_observed
        || !control.generation || control.generation != graphics.generation || !control.selection_sequence
        || !control.host_event_count || control.stop_before_address != 0x1fa08 || control.stream_next != stream_address + 7U
        || read(memory, 0x1f974, 4) != control.cursor || read(memory, 0x1f96c, 4) != control.foreground
        || read(memory, 0x1f970, 4) != control.background || read(memory, 0x1f98c, 1) != 0
        || read(memory, 0x1f98e, 1) != 0 || read(memory, 0x1f99c, 4) != 0x1f46e
        || read(memory, 0x1f9a0, 4) != 1 || read(memory, 0x1f168, 4) != graphics.display_base
        || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || !matches(memory, stream_address, 8, "1383e8b786db928a289fdeb335761781b846a8e4e8f0ea0fbdd66db7ae49779d")
        || !matches(memory, 0x1fa00, 0xbc, "d352d7f90052423ad8792cf2d0a5c849d1d830c10f1bbb7df9ce7e2c46467874")
        || !matches(memory, 0x1fbe6, 8, "bf29f469ea5c1961f937bbf8e9004a581799f25a6ee64742304bf3f499de263e")
        || !matches(memory, 0x1fc22, 0xe8, "462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548")
        || !matches(memory, 0x1f46e, 8, "af5570f5a1810b7af78caf4bc70a660f0df51e42baf91d4de5b2328de0e83dfc"))
        return reject("Deuteros Production status glyph lacks its owned control, code or font");
    const auto stream = memory.read_linear_range(stream_address, 8);
    if (!stream || (*stream)[7] != 0x20U || control.foreground != 0x1f8ecU + ((*stream)[1] & 15U) * 8U
        || control.background != 0x1f8ecU + ((*stream)[3] & 15U) * 8U)
        return reject("Deuteros Production status glyph control differs");
    const auto offset = std::min<std::uint32_t>((*stream)[6], 0x30U) * 0xa0U + (*stream)[5];
    const auto cursor = (graphics.display_base & 0xffff0000U) | ((graphics.display_base + offset) & 0xffffU);
    if (cursor != control.cursor || cursor != graphics.display_base + offset
        || offset >= 0x1f40U || offset / 0x28U + 8U > 200U)
        return reject("Deuteros Production status glyph exceeds the display");
    const auto font = memory.read_linear_range(0x1f46e, 8);
    const auto foreground = memory.read_linear_range(control.foreground, 8);
    const auto background = memory.read_linear_range(control.background, 8);
    if (!font || !foreground || !background) return reject("Deuteros Production status glyph palette is unowned");
    NativeRuntimeEffectBatch effects{"deuteros-production-status-glyph-" + std::to_string(control.generation)
        + "-" + std::to_string(control.host_event_count), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    using Width = MemoryTransferElementWidth;
    for (std::uint32_t row = 0; row < 8; ++row)
        for (std::uint32_t plane = 0; plane < 4; ++plane) {
            const auto address = cursor + row * 0x28U + plane * 0x1f40U;
            if (!memory.read_linear_range(address, 1))
                return reject("Deuteros Production status glyph destination is unowned");
            const auto bits = (*font)[row];
            const auto pixel = ((*background)[plane * 2U + 1U] & static_cast<std::uint8_t>(~bits))
                | ((*foreground)[plane * 2U + 1U] & bits);
            add(address, Width::byte, static_cast<std::uint32_t>(pixel));
        }
    add(0x1f974, Width::longword, cursor + 1U);
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = control.generation;
    result.selection_sequence = control.selection_sequence;
    result.host_event_count = control.host_event_count;
    result.stream_next = control.stream_next + 1U;
    result.cursor_after = cursor + 1U;
    result.stop_before_address = 0x1fa08;
    result.eon_rendered = result.accepted = true;
    return result;
}

} // namespace eon
