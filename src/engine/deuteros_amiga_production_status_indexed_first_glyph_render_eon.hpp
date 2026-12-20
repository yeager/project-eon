#pragma once

#include "engine/deuteros_amiga_production_status_indexed_first_glyph_call_eon.hpp"

namespace eon {

struct DeuterosAmigaProductionStatusIndexedFirstGlyphRenderEon {
    bool accepted = false, eon_rendered = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0, host_event_count = 0;
    std::uint32_t cursor_after = 0, return_address = 0, stop_before_address = 0;
};

// Model the transparent $1fc22 path for the first glyph only. The parser
// resumes at $1ff54; subsequent packed characters are not consumed here.
[[nodiscard]] inline DeuterosAmigaProductionStatusIndexedFirstGlyphRenderEon
advance_deuteros_amiga_production_status_indexed_first_glyph_render(
    const DeuterosAmigaProductionStatusIndexedFirstGlyphCallEon& call,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaProductionStatusIndexedFirstGlyphRenderEon result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!call.accepted || !call.eon_resolved || call.original_execution_observed || !call.generation
        || call.generation != graphics.generation || !call.selection_sequence || !call.host_event_count
        || call.stream != 0x40cbc || call.glyph != 'N' || call.return_address != 0x1ff54
        || call.stop_before_address != 0x1fbe6 || read(memory, 0x1f974, 4) != call.cursor
        || read(memory, 0x1f168, 4) != graphics.display_base || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || read(memory, 0x1f98c, 1) != 0 || read(memory, 0x1f98e, 1) != 0
        || read(memory, 0x1f99c, 4) != 0x1f46e || read(memory, 0x1f9a0, 4) != 1
        || read(memory, 0x1f96c, 4) != 0x1f964 || read(memory, 0x1f970, 4) != 0x1f8ec
        || !matches(memory, 0x1fbe6, 8, "bf29f469ea5c1961f937bbf8e9004a581799f25a6ee64742304bf3f499de263e")
        || !matches(memory, 0x1fc22, 0xe8, "462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548")
        || !matches(memory, 0x1f46e, 0x2f8, "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438")
        || !matches(memory, 0x40cbc, 3, "72af2710dcc618c4b12e8430d3e06693469892eade087dd8af04b160bb29d975"))
        return reject("Deuteros Production indexed glyph render lacks owned source or state");
    if (call.cursor < graphics.display_base) return reject("Deuteros Production glyph cursor is unowned");
    const auto offset = call.cursor - graphics.display_base;
    if (offset >= 0x1f40U || offset / 0x28U + 8U > 200U)
        return reject("Deuteros Production glyph exceeds the display");
    const auto font = memory.read_linear_range(0x1f46eU + ('N' - 0x20U) * 8U, 8);
    const auto foreground = memory.read_linear_range(0x1f964, 8);
    const auto background = memory.read_linear_range(0x1f8ec, 8);
    if (!font || !foreground || !background) return reject("Deuteros Production glyph palette is unowned");
    NativeRuntimeEffectBatch effects{"deuteros-production-indexed-first-glyph-" + std::to_string(call.generation)
        + "-" + std::to_string(call.host_event_count), true, {}};
    using Width = MemoryTransferElementWidth;
    const auto add = [&effects](std::uint32_t address, Width width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    for (std::uint32_t row = 0; row < 8; ++row)
        for (std::uint32_t plane = 0; plane < 4; ++plane) {
            const auto address = call.cursor + row * 0x28U + plane * 0x1f40U;
            if (!memory.read_linear_range(address, 1)) return reject("Deuteros Production glyph destination is unowned");
            const auto bits = (*font)[row];
            const auto pixel = ((*background)[plane * 2U + 1U] & static_cast<std::uint8_t>(~bits))
                | ((*foreground)[plane * 2U + 1U] & bits);
            add(address, Width::byte, static_cast<std::uint32_t>(pixel));
        }
    add(0x1f974, Width::longword, call.cursor + 1U);
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = call.generation; result.selection_sequence = call.selection_sequence;
    result.host_event_count = call.host_event_count; result.cursor_after = call.cursor + 1U;
    result.return_address = call.return_address; result.stop_before_address = call.return_address;
    result.eon_rendered = result.accepted = true;
    return result;
}

} // namespace eon
