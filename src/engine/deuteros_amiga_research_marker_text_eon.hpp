#pragma once

#include "engine/deuteros_amiga_research_after_none_marker_eon.hpp"
#include "engine/deuteros_amiga_research_marker_text_definitions.hpp"

namespace eon {
struct DeuterosResearchMarkerTextEon {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0;
    std::uint32_t segment = 0, source = 0, next_control = 0, position = 0, cursor_after = 0, foreground = 0;
    LocalizedGameText localized;
};

// Render one bounded printable run. The second run starts with another
// position and foreground command. The next control remains pending.
// The central localization table must admit the source before any writes.
[[nodiscard]] inline DeuterosResearchMarkerTextEon advance_deuteros_research_marker_text(
    const DeuterosResearchAfterNoneMarkerEon& marker, const DeuterosResearchMarkerTextEon* previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory,
    std::string_view selected_language, const Translator& translator) {
    using namespace deuteros_action_button_detail;
    DeuterosResearchMarkerTextEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    const auto language = read(memory, 0x1c5da, 2);
    const bool german = language == 0x0d22;
    const std::uint32_t stream_address = german ? 0x1d0aeU : 0x1cfbaU;
    const std::uint32_t stream_size = german ? 39U : 37U;
    if (!marker.accepted || !marker.generation || marker.generation != graphics.generation
        || !marker.selection_sequence || (language != 0x0c33 && !german)
        || marker.stream != stream_address || marker.next_glyph != stream_address + 5U
        || graphics.display_byte_count != 0x7d00
        || read(memory, 0x1f168, 4) != graphics.display_base
        || read(memory, 0x1f98c, 1) != 1 || read(memory, 0x1f98e, 1) != 0
        || read(memory, 0x1f99c, 4) != 0x1f46e
        || !matches(memory, stream_address, stream_size, german
            ? "ff77f3bab6c35877244ae7b754ccdff6817201da7457b825e94dad103b9d68c4"
            : "5c053a837e6047ea4ff0d364360993e0c837f156f8252514c9819e9fa32a4378")
        || !matches(memory, 0x1f46e, 0x2f8, "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438")
        || !matches(memory, 0x1fc9c, 0x6e, "4a9f28164b9d07b6c1b4e273adfa832040c190c3046877b043b2e37bcb391501"))
        return reject("Deuteros Research marker text lacks its owned stream or renderer");
    const auto stream = memory.read_linear_range(stream_address, stream_size);
    if (!stream) return reject("Deuteros Research marker stream is unowned");
    const std::uint32_t segment = previous ? 1U : 0U;
    const auto& definition = deuteros_research_marker_text_definitions[(german ? 2U : 0U) + segment];
    const std::uint32_t control = previous ? (german ? 19U : 18U) : 0U;
    const std::uint32_t start = control + 5U;
    const auto length = static_cast<std::uint32_t>(definition.source_size);
    const auto end = start + length;
    if (end >= stream_size || (*stream)[control] != 0x16 || (*stream)[control + 3U] != 0x10
        || (*stream)[end] != 0x16)
        return reject("Deuteros Research marker controls differ");
    const auto offset = std::min<std::uint32_t>((*stream)[control + 2U], 0x30U) * 0xa0U
        + (*stream)[control + 1U];
    const auto cursor = (graphics.display_base & 0xffff0000U) | ((graphics.display_base + offset) & 0xffffU);
    const auto foreground = 0x1f8ecU + ((*stream)[control + 4U] & 15U) * 8U;
    if (cursor != graphics.display_base + offset || offset % 0x28U + length > 0x28U
        || offset / 0x28U + 8U > 200U
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U)
        return reject("Deuteros Research marker text exceeds the display");
    if (!previous) {
        if (marker.cursor != cursor || marker.foreground != foreground
            || read(memory, 0x1f974, 4) != cursor || read(memory, 0x1f96c, 4) != foreground)
            return reject("Deuteros Research marker position changed");
    } else if (!previous->accepted || previous->generation != marker.generation
        || previous->selection_sequence != marker.selection_sequence || previous->segment != 0
        || previous->next_control != stream_address + control
        || read(memory, 0x1f974, 4) != previous->cursor_after)
        return reject("Deuteros Research marker continuation changed");
    const std::string original(stream->begin() + start, stream->begin() + end);
    if (original != definition.original_text)
        return reject("Deuteros Research marker text differs from its source");
    LocalizedGameText localized;
    try {
        localized = localize_game_text(Game::deuteros, Platform::amiga,
            deuteros_research_marker_disk_hash, original, selected_language, translator);
    } catch (const std::exception& error) { return reject(error.what()); }
    if (localized.id != definition.id || localized.source_offset != definition.source_offset)
        return reject("Deuteros Research marker localization is not registered");
    const auto masks = memory.read_linear_range(foreground, 8);
    if (!masks) return reject("Deuteros Research marker foreground is unowned");
    NativeRuntimeEffectBatch effects{"deuteros-research-marker-text-" + std::to_string(marker.generation)
        + "-" + std::to_string(marker.selection_sequence) + "-" + std::to_string(segment), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    if (previous) add(0x1f96c, MemoryTransferElementWidth::longword, foreground);
    for (std::uint32_t x = 0; x < length; ++x) {
        if ((*stream)[start + x] < 0x20 || (*stream)[start + x] > 0x7e)
            return reject("Deuteros Research marker glyph is unsupported");
        const auto glyph = memory.read_linear_range(0x1f46eU + ((*stream)[start + x] - 0x20U) * 8U, 8);
        if (!glyph)
            return reject("Deuteros Research marker glyph is unowned");
        for (std::uint32_t row = 0; row < 8; ++row) for (std::uint32_t plane = 0; plane < 4; ++plane) {
            const auto address = cursor + x + row * 0x28U + plane * 0x1f40U;
            const auto old = memory.read_linear_range(address, 1);
            if (!old) return reject("Deuteros Research marker destination is unowned");
            const auto bits = (*glyph)[row];
            add(address, MemoryTransferElementWidth::byte,
                static_cast<std::uint8_t>(((*old)[0] & ~bits) | ((*masks)[plane * 2U + 1U] & bits)));
        }
    }
    add(0x1f974, MemoryTransferElementWidth::longword, cursor + length);
    const auto applied = memory.apply(effects);
    if (!applied.accepted) return reject(applied.error);
    result.generation = marker.generation; result.selection_sequence = marker.selection_sequence;
    result.segment = segment; result.source = stream_address + start; result.next_control = stream_address + end;
    result.position = cursor; result.cursor_after = cursor + length; result.foreground = foreground;
    result.localized = std::move(localized); result.accepted = true;
    return result;
}
} // namespace eon
