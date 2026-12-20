#pragma once

#include "engine/deuteros_amiga_production_status_empty_stream_eon.hpp"

namespace eon {

struct DeuterosAmigaProductionStatusEmptyRenderEon {
    bool accepted = false, eon_rendered = false, original_execution_observed = false;
    std::string error, text_key;
    std::uint64_t generation = 0, selection_sequence = 0, host_event_count = 0;
    std::uint32_t source_offset = 0, glyph_count = 0, cursor_after = 0, stop_before_address = 0;
};

// Render only the selected, hash-bound $4a stream with the original font
// and palette. Localization remains a presentation mapping.
[[nodiscard]] inline DeuterosAmigaProductionStatusEmptyRenderEon
advance_deuteros_amiga_production_status_empty_render(
    const DeuterosAmigaProductionStatusEmptyStreamEon& stream,
    const DeuterosAmigaProductionStatusLayoutReturnEon& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaProductionStatusEmptyRenderEon result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!stream.accepted || !stream.eon_resolved || stream.original_execution_observed
        || !previous.accepted || !previous.eon_applied || previous.original_execution_observed
        || previous.branch != DeuterosAmigaProductionStatusLayoutBranchEon::empty
        || !stream.generation || stream.generation != graphics.generation || stream.generation != previous.generation
        || !stream.selection_sequence || stream.selection_sequence != previous.selection_sequence
        || !stream.host_event_count || stream.host_event_count != previous.host_event_count
        || stream.table_index != 0x4a || stream.return_address != 0x24dfa || stream.stop_before_address != 0x1fa00
        || read(memory, 0x1f974, 4) != previous.cursor || read(memory, 0x1f98e, 1) != 0
        || read(memory, 0x1f96c, 4) != 0x1f964 || read(memory, 0x1f970, 4) != 0x1f8ec
        || read(memory, 0x1f168, 4) != graphics.display_base || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || !matches(memory, 0x1fa00, 0xbc, "d352d7f90052423ad8792cf2d0a5c849d1d830c10f1bbb7df9ce7e2c46467874")
        || !matches(memory, 0x1fc22, 0xe8, "462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548")
        || !matches(memory, 0x1f46e, 0x2f8, "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438"))
        return reject("Deuteros Production empty render lacks its owned caller or display");
    const auto resolved = advance_deuteros_amiga_production_status_empty_stream(previous, memory);
    if (!resolved.accepted || resolved.stream != stream.stream)
        return reject("Deuteros Production empty render source changed");
    const auto language = read(memory, 0x1c5da, 2);
    if (!language) return reject("Deuteros Production empty render language is unowned");
    const bool en = *language == 0x0c33, fr = *language == 0x0d0c, de = *language == 0x0d22;
    if (!en && !fr && !de) return reject("Deuteros Production empty render language differs");
    const std::uint32_t length = en ? 8U : 5U;
    const auto text = memory.read_linear_range(stream.stream, length);
    const auto font = memory.read_linear_range(0x1f46e, 0x2f8);
    const auto fg = memory.read_linear_range(0x1f964, 8), bg = memory.read_linear_range(0x1f8ec, 8);
    if (!text || !font || !fg || !bg || previous.cursor < graphics.display_base)
        return reject("Deuteros Production empty render source or palette is unowned");
    const auto offset = previous.cursor - graphics.display_base;
    if (offset >= 0x1f40U || offset % 0x28U + length > 0x28U || offset / 0x28U + 8U > 200U)
        return reject("Deuteros Production empty render exceeds the display");
    NativeRuntimeEffectBatch effects{"deuteros-production-empty-render-" + std::to_string(stream.generation)
        + "-" + std::to_string(stream.host_event_count), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    using Width = MemoryTransferElementWidth;
    add(0x1f98c, Width::byte, 0);
    for (std::uint32_t column = 0; column < length; ++column) {
        const auto glyph = (*text)[column];
        if (glyph < 0x20U || glyph >= 0x7fU) return reject("Deuteros Production empty render glyph differs");
        for (std::uint32_t row = 0; row < 8; ++row)
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto address = previous.cursor + column + row * 0x28U + plane * 0x1f40U;
                if (!memory.read_linear_range(address, 1))
                    return reject("Deuteros Production empty render destination is unowned");
                const auto bits = (*font)[(glyph - 0x20U) * 8U + row];
                const auto pixel = ((*bg)[plane * 2U + 1U] & static_cast<std::uint8_t>(~bits))
                    | ((*fg)[plane * 2U + 1U] & bits);
                add(address, Width::byte, static_cast<std::uint32_t>(pixel));
            }
    }
    add(0x1f974, Width::longword, previous.cursor + length);
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = stream.generation; result.selection_sequence = stream.selection_sequence;
    result.host_event_count = stream.host_event_count;
    result.text_key = en ? "deuteros.amiga.production.status-none"
        : fr ? "deuteros.amiga.production.status-none-french" : "deuteros.amiga.production.status-none-german";
    result.source_offset = en ? 0x77ab0U : fr ? 0x13a76U : 0x162f1U;
    result.glyph_count = length; result.cursor_after = previous.cursor + length; result.stop_before_address = 0x24dfa;
    result.eon_rendered = result.accepted = true;
    return result;
}

// Recover presentation metadata from the owned cursor, source and exact
// glyph pixels. This avoids keeping a second runtime checkpoint.
[[nodiscard]] inline std::optional<DeuterosAmigaProductionStatusEmptyRenderEon>
deuteros_amiga_production_status_empty_render_projection(
    const DeuterosAmigaProductionStatusLayoutReturnEon& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    if (!previous.accepted || !previous.eon_applied || previous.original_execution_observed
        || previous.branch != DeuterosAmigaProductionStatusLayoutBranchEon::empty
        || !previous.generation || previous.generation != graphics.generation
        || !previous.selection_sequence || !previous.host_event_count || previous.stop_before_address != 0x24df4
        || read(memory, 0x19dc6, 2) != 0 || read(memory, 0x1f96c, 4) != 0x1f964
        || read(memory, 0x1f970, 4) != 0x1f8ec || read(memory, 0x1f168, 4) != graphics.display_base)
        return std::nullopt;
    const auto language = read(memory, 0x1c5da, 2);
    if (!language) return std::nullopt;
    const bool en = *language == 0x0c33, fr = *language == 0x0d0c, de = *language == 0x0d22;
    if (!en && !fr && !de) return std::nullopt;
    const auto source = en ? 0x1cab0U : fr ? 0x1caf8U : 0x1caf3U;
    const auto length = en ? 8U : 5U;
    const auto hash = en ? "559e443c79aaffcfa4fdc6bf3623dd5eb69ab0153896533511de9638e3dee985"
        : fr ? "1923d07a55c3b51386b28eb992b6ea36ac255ef92c6cadf21754ca0ab7c4f6a7"
             : "b3e03e4d213aa524b60f8e06e58afbc8b8fde8f04e9e1b56eaac845824f8fa43";
    if (read(memory, 0x1f974, 4) != previous.cursor + length || !matches(memory, source, length + 1U, hash)
        || !matches(memory, 0x1f46e, 0x2f8, "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438"))
        return std::nullopt;
    const auto text = memory.read_linear_range(source, length), font = memory.read_linear_range(0x1f46e, 0x2f8);
    const auto fg = memory.read_linear_range(0x1f964, 8), bg = memory.read_linear_range(0x1f8ec, 8);
    if (!text || !font || !fg || !bg) return std::nullopt;
    for (std::uint32_t column = 0; column < length; ++column) {
        const auto glyph = (*text)[column];
        if (glyph < 0x20U || glyph >= 0x7fU) return std::nullopt;
        for (std::uint32_t row = 0; row < 8; ++row)
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto bits = (*font)[(glyph - 0x20U) * 8U + row];
                const auto pixel = ((*bg)[plane * 2U + 1U] & static_cast<std::uint8_t>(~bits))
                    | ((*fg)[plane * 2U + 1U] & bits);
                if (read(memory, previous.cursor + column + row * 0x28U + plane * 0x1f40U, 1)
                    != static_cast<std::uint32_t>(pixel)) return std::nullopt;
            }
    }
    DeuterosAmigaProductionStatusEmptyRenderEon result;
    result.accepted = result.eon_rendered = true;
    result.generation = previous.generation; result.selection_sequence = previous.selection_sequence;
    result.host_event_count = previous.host_event_count; result.cursor_after = previous.cursor + length;
    result.glyph_count = length; result.stop_before_address = 0x24dfa;
    result.source_offset = en ? 0x77ab0U : fr ? 0x13a76U : 0x162f1U;
    result.text_key = en ? "deuteros.amiga.production.status-none"
        : fr ? "deuteros.amiga.production.status-none-french" : "deuteros.amiga.production.status-none-german";
    return result;
}

} // namespace eon
