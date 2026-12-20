#pragma once

#include "engine/deuteros_amiga_research_marker_progress_eon.hpp"
#include "engine/deuteros_amiga_research_marker_suffix_text_definitions.hpp"

namespace eon {
struct DeuterosResearchMarkerSuffixTextEon {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0;
    std::uint32_t position = 0, cursor_after = 0, source = 0, foreground = 0, stop_before_address = 0;
    LocalizedGameText localized;
};

// $1f9f6 resumes at the suffix following the adjacent terminator.
// Preserve the original glyph plane and publish the shared localization key.
[[nodiscard]] inline DeuterosResearchMarkerSuffixTextEon advance_deuteros_research_marker_suffix_text(
    const DeuterosResearchMarkerProgressEon& previous, const DeuterosAmigaGraphicsEonCheckpoint& graphics,
    NativeRuntimeMemory& memory, std::string_view selected_language, const Translator& translator) {
    using namespace deuteros_action_button_detail;
    DeuterosResearchMarkerSuffixTextEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    const auto language = read(memory, 0x1c5da, 2);
    const bool german = language == 0x0d22;
    const std::uint32_t source = german ? 0x1d0d6U : 0x1cfe0U;
    const auto& definition = deuteros_research_marker_suffix_definitions[german ? 1U : 0U];
    if (!previous.accepted || !previous.generation || previous.generation != graphics.generation
        || !previous.selection_sequence || previous.stop_before_address != 0x1fa08
        || previous.pending_suffix != source || (language != 0x0c33 && !german)
        || read(memory, 0x1f974, 4) != previous.cursor_after || read(memory, 0x1f98c, 1) != 1
        || read(memory, 0x1f98e, 1) != 0 || read(memory, 0x1f168, 4) != graphics.display_base
        || graphics.display_byte_count != 0x7d00
        || !matches(memory, source - 1U, german ? 18U : 12U, german
            ? "3e049e33b5058c711b3aa1717bd463ed724c83f5f6acea2d86f7d6fdd2996cdd"
            : "77023e75d37919f8aebdda59c550367b70ae2306396a937d81686ce35fb184b9")
        || !matches(memory, 0x1fc9c, 0x6e, "4a9f28164b9d07b6c1b4e273adfa832040c190c3046877b043b2e37bcb391501"))
        return reject("Deuteros Research suffix lacks its owned caller or source");
    const auto text = memory.read_linear_range(source, definition.source_size);
    const auto fg_address = read(memory, 0x1f96c, 4);
    if (!text || !fg_address || *fg_address < 0x1f8ec || *fg_address > 0x1f964
        || (*fg_address - 0x1f8ecU) % 8U) return reject("Deuteros Research suffix foreground is unowned");
    const auto foreground = memory.read_linear_range(*fg_address, 8);
    const std::string original(text->begin(), text->end());
    if (!foreground || original != definition.original_text)
        return reject("Deuteros Research suffix differs from its source");
    LocalizedGameText localized;
    try {
        localized = localize_game_text(Game::deuteros, Platform::amiga,
            deuteros_research_marker_disk_hash, original, selected_language, translator);
    } catch (const std::exception& error) { return reject(error.what()); }
    if (localized.id != definition.id || localized.source_offset != definition.source_offset)
        return reject("Deuteros Research suffix localization is not registered");
    if (previous.cursor_after < graphics.display_base) return reject("Deuteros Research suffix cursor is outside display");
    const auto offset = previous.cursor_after - graphics.display_base;
    if (offset >= 0x1f40U || offset % 0x28U + text->size() > 0x28U || offset / 0x28U + 8U > 200U
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U)
        return reject("Deuteros Research suffix exceeds display");
    NativeRuntimeEffectBatch batch{"deuteros-research-marker-suffix-text-" + std::to_string(previous.generation)
        + "-" + std::to_string(previous.selection_sequence), true, {}};
    const auto add = [&batch](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        batch.effects.push_back({batch.effects.size() + 1U, {NativeRuntimeAddressSpace::linear, std::nullopt, address},
            width, NativeRuntimeByteOrder::big_endian, value});
    };
    for (std::size_t x = 0; x < text->size(); ++x) {
        if ((*text)[x] < 0x20 || (*text)[x] > 0x7e) return reject("Deuteros Research suffix glyph is unsupported");
        const auto glyph = memory.read_linear_range(0x1f46eU + ((*text)[x] - 0x20U) * 8U, 8);
        if (!glyph) return reject("Deuteros Research suffix font is unowned");
        for (std::uint32_t row = 0; row < 8; ++row) for (std::uint32_t plane = 0; plane < 4; ++plane) {
            const auto address = previous.cursor_after + x + row * 0x28U + plane * 0x1f40U;
            const auto old = memory.read_linear_range(address, 1);
            if (!old) return reject("Deuteros Research suffix destination is unowned");
            const auto bits = (*glyph)[row];
            add(static_cast<std::uint32_t>(address), MemoryTransferElementWidth::byte,
                static_cast<std::uint8_t>(((*old)[0] & ~bits) | ((*foreground)[plane * 2U + 1U] & bits)));
        }
    }
    const auto after = previous.cursor_after + static_cast<std::uint32_t>(text->size());
    add(0x1f974, MemoryTransferElementWidth::longword, after);
    add(0x1f98c, MemoryTransferElementWidth::byte, 0);
    const auto applied = memory.apply(batch);
    if (!applied.accepted) return reject(applied.error);
    result.generation = previous.generation; result.selection_sequence = previous.selection_sequence;
    result.position = previous.cursor_after; result.cursor_after = after; result.source = source;
    result.foreground = *fg_address;
    result.stop_before_address = 0x253ac; result.localized = std::move(localized); result.accepted = true;
    return result;
}
} // namespace eon
