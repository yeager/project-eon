#pragma once

#include "engine/deuteros_amiga_callback_hover_highlight_eon.hpp"

namespace eon {

struct DeuterosAmigaHoverTextEonCheckpoint {
    std::uint64_t generation = 0, selection_sequence = 0;
    std::uint32_t source_offset = 0, source_size = 0, cursor = 0, cursor_after = 0;
    std::uint32_t stop_before_address = 0;
    std::string_view text_key;
    bool eon_rendered = false, original_execution_observed = false;
};

struct DeuterosAmigaHoverTextEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaHoverTextEonCheckpoint checkpoint;
};

// The identity-four branch of $2248c tail-dispatches into the selected
// Disk 1 copy. Its German label differs from the pre-copy English title stage.
[[nodiscard]] inline DeuterosAmigaHoverTextEonResult
advance_deuteros_amiga_hover_text(const DeuterosAmigaHoverHighlightEonCheckpoint& previous,
    const DeuterosAmigaTitleHitSelectionOutcome& selection,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaHoverTextEonResult result;
    const bool french = read(memory, 0x1c5da, 2) == 0x0d0c;
    const std::uint32_t source = french ? 0x1c7e6U : 0x1c7e2U;
    const std::uint32_t size = french ? 11U : 9U;
    if (!previous.eon_applied || !previous.generation || previous.generation != graphics.generation
        || previous.selection_sequence != selection.sequence || selection.selector_identity != 4
        || previous.stop_before_address != 0x2248c || previous.stream != 0x1c7c3
        || read(memory, 0x22292, 4) != 4 || read(memory, 0x1f97c, 4) != 0x1c482
        || read(memory, 0x1f974, 4) != previous.cursor || read(memory, 0x1f98e, 1) != 0
        || read(memory, 0x1f99c, 4) != 0x1f46e || read(memory, 0x1f9a0, 4) != 1
        || read(memory, 0x1f96c, 4) != 0x1f964 || read(memory, 0x1f970, 4) != 0x1f8ec
        || read(memory, 0x1f168, 4) != graphics.display_base || graphics.display_byte_count != 0x7d00
        || !matches(memory, 0x2248c, 0x14, "8d502b5f1305218a1c6470f721be3bf1f310a4cbc9ed746de30120fa4878615a")
        || !matches(memory, 0x1fb9a, 0x18, "173ecec3e880b6b6d9022567622548e25629dd23d671f6f8f9e46fe700edcbbb")
        || !matches(memory, 0x1fa00, 0x40, "d059ef11b33642b1552eea10313a2d80200339498892d9d90cfdaf0822cf998e")
        || !matches(memory, 0x1fbe6, 8, "bf29f469ea5c1961f937bbf8e9004a581799f25a6ee64742304bf3f499de263e")
        || !matches(memory, 0x1fc22, 0xe8, "462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548")
        || !matches(memory, 0x1f46e, 0x2f8, "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438")
        || !matches(memory, source, size + 1U, french
            ? "9214f21bd6123c49ae9391a263f0961ec5bee1a9a4760243918f92bc2ef6475a"
            : "105f770919190e9f86db5ba67fd30d16b50ca172ad0afda77baaa303aa9ba9f1")) {
        result.error = "Deuteros hover text lacks owned source, glyphs or display state";
        return result;
    }
    const auto offset = read(memory, 0x1c48a, 2);
    const auto text = memory.read_linear_range(source, size);
    const auto font = memory.read_linear_range(0x1f46e, 0x2f8);
    const auto bg = memory.read_linear_range(0x1f8ec, 8);
    const auto fg = memory.read_linear_range(0x1f964, 8);
    if (!offset || static_cast<std::int64_t>(0x1c482) + static_cast<std::int16_t>(*offset) != source
        || !text || !font || !bg || !fg || previous.cursor < graphics.display_base) {
        result.error = "Deuteros hover text dispatch or palette is unowned";
        return result;
    }
    const auto display_offset = previous.cursor - graphics.display_base;
    if (display_offset >= 0x1f40U || display_offset % 0x28U + size > 0x28U
        || display_offset / 0x28U + 8U > 200U) {
        result.error = "Deuteros hover text exceeds the owned display";
        return result;
    }
    NativeRuntimeEffectBatch effects{"deuteros-hover-text-" + std::to_string(previous.generation)
        + "-" + std::to_string(selection.sequence), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x1f98c, MemoryTransferElementWidth::byte, 0);
    for (std::uint32_t column = 0; column < size; ++column) {
        const auto ch = (*text)[column];
        if (ch < 0x20U || ch > 0x7eU) {
            result.error = "Deuteros hover text has an unsupported glyph";
            return result;
        }
        for (std::uint32_t row = 0; row < 8; ++row)
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto address = previous.cursor + column + row * 0x28U + plane * 0x1f40U;
                if (!memory.read_linear_range(address, 1)) {
                    result.error = "Deuteros hover text pixels are unowned"; return result;
                }
                const auto bits = (*font)[(ch - 0x20U) * 8U + row];
                const auto pixel = ((*bg)[plane * 2U + 1U] & static_cast<std::uint8_t>(~bits))
                    | ((*fg)[plane * 2U + 1U] & bits);
                add(address, MemoryTransferElementWidth::byte, static_cast<std::uint32_t>(pixel));
            }
    }
    add(0x1f974, MemoryTransferElementWidth::longword, previous.cursor + size);
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.checkpoint = {previous.generation, selection.sequence, french ? 0x13764U : 0x15fe0U, size, previous.cursor,
        previous.cursor + size, 0x1fbae, french ? "deuteros.amiga.title.earth-city-french"
            : "deuteros.amiga.title.earth-city", true, false};
    result.accepted = true;
    return result;
}
} // namespace eon
