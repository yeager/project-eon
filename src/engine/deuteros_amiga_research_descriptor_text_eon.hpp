#pragma once

#include "engine/deuteros_amiga_research_descriptor_detail_eon.hpp"
#include "engine/deuteros_amiga_research_marker_text_definitions.hpp"

namespace eon {
struct DeuterosResearchDescriptorTextEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, host_event_count = 0;
    std::uint32_t position = 0, cursor_after = 0, foreground = 0, next_control = 0;
    LocalizedGameText localized;
};

// $1fa08 renders the first printable run in the $75 stream. Text mode 1
// uses the existing display as the background, via $1fc9c.
[[nodiscard]] inline DeuterosResearchDescriptorTextEon
advance_deuteros_research_descriptor_text(const DeuterosAmigaResearchDescriptorDetailEon& detail,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory,
    std::string_view selected_language, const Translator& translator, std::string_view scope = {}) {
    using namespace deuteros_action_button_detail;
    DeuterosResearchDescriptorTextEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    const bool german = detail.stream == 0x1ce33;
    const auto text_size = german ? 19U : 13U;
    if (!detail.accepted || detail.original_execution_observed || !detail.generation
        || detail.generation != graphics.generation || !detail.host_event_count
        || (!german && detail.stream != 0x1cd88) || detail.next_glyph != detail.stream + 7U
        || detail.stop_before_address != 0x1fa08 || detail.foreground != 0x1f954
        || read(memory, 0x1f974, 4) != detail.cursor || read(memory, 0x1f96c, 4) != detail.foreground
        || read(memory, 0x1f970, 4) != 0x1f8ec || read(memory, 0x1f98c, 1) != 1
        || read(memory, 0x1f98e, 1) != 0 || read(memory, 0x1f99c, 4) != 0x1f46e
        || read(memory, 0x1f9a0, 4) != 1 || read(memory, 0x1f168, 4) != graphics.display_base
        || graphics.display_byte_count != 0x7d00
        || !(german ? matches(memory, detail.stream, 0x2d, "dccc418d2f8831e9a1fd1db168c4c0487f8aaf1fb2eb6aef269219acb8839567")
                    : matches(memory, detail.stream, 0x16, "592af7b58b104a99ff339a2d86bae7b99b97e1ae0e7d3830c9029ccc3bafb80f"))
        || !matches(memory, 0x1fc9c, 0x6e, "4a9f28164b9d07b6c1b4e273adfa832040c190c3046877b043b2e37bcb391501")
        || !matches(memory, 0x1fa08, 0x62, "eef748a4a38c62cd56594222d2cc9c1c433a2e284e2180bb8a243ae4e280815d"))
        return reject("Deuteros Research descriptor text lacks its owned stream or renderer");
    const auto text = memory.read_linear_range(detail.next_glyph, text_size);
    const auto foreground = memory.read_linear_range(detail.foreground, 8);
    const auto font = memory.read_linear_range(0x1f46e, 0x2f8);
    if (!text || !foreground || !font || detail.cursor < graphics.display_base)
        return reject("Deuteros Research descriptor text inputs are unowned");
    const auto offset = detail.cursor - graphics.display_base;
    if (offset >= 0x1f40U || offset % 0x28U + text->size() > 0x28U
        || offset / 0x28U + 8U > 200U
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U)
        return reject("Deuteros Research descriptor text exceeds display");
    const std::string original(text->begin(), text->end());
    LocalizedGameText localized;
    try {
        localized = localize_game_text(Game::deuteros, Platform::amiga,
            deuteros_research_marker_disk_hash, original, selected_language, translator);
    } catch (const std::exception& error) { return reject(error.what()); }
    if (localized.id != (german ? "deuteros.amiga.research.item-analysis-german" : "deuteros.amiga.research.item-analysis")
        || localized.source_offset != (german ? 0x16638U : 490895U)
        || localized.source_size != text_size || read(memory, detail.next_glyph + text_size, 1) != 0x16)
        return reject("Deuteros Research descriptor text localization differs");
    NativeRuntimeEffectBatch batch{"deuteros-research-descriptor-text-" + std::to_string(detail.generation)
        + "-" + std::to_string(detail.host_event_count) + std::string(scope), true, {}};
    for (std::uint32_t x = 0; x < text->size(); ++x) {
        const auto ch = (*text)[x];
        if (ch < 0x20 || ch > 0x7e) return reject("Deuteros Research descriptor glyph is unsupported");
        for (std::uint32_t row = 0; row < 8; ++row) for (std::uint32_t plane = 0; plane < 4; ++plane) {
            const auto address = detail.cursor + x + row * 0x28U + plane * 0x1f40U;
            const auto old = memory.read_linear_range(address, 1);
            if (!old) return reject("Deuteros Research descriptor destination is unowned");
            const auto bits = (*font)[(ch - 0x20U) * 8U + row];
            const auto pixel = static_cast<std::uint8_t>(((*old)[0] & ~bits) | ((*foreground)[plane * 2U + 1U] & bits));
            batch.effects.push_back({batch.effects.size() + 1U,
                {NativeRuntimeAddressSpace::linear, std::nullopt, address},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, pixel});
        }
    }
    batch.effects.push_back({batch.effects.size() + 1U, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f974},
        MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, detail.cursor + text_size});
    const auto applied = memory.apply(batch);
    if (!applied.accepted) return reject(applied.error);
    result.generation = detail.generation; result.host_event_count = detail.host_event_count;
    result.position = detail.cursor; result.cursor_after = detail.cursor + text_size;
    result.foreground = detail.foreground; result.next_control = detail.next_glyph + text_size;
    result.localized = std::move(localized); result.accepted = true;
    return result;
}
} // namespace eon
