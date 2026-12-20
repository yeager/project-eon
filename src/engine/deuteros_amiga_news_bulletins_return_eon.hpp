#pragma once

#include "engine/deuteros_amiga_news_bulletins_post_copy_eon.hpp"
#include "engine/deuteros_amiga_callback_third_field_eon.hpp"

#include <algorithm>

namespace eon {

struct DeuterosAmigaNewsBulletinsReturnEonResult {
    bool accepted = false;
    std::string error;
    std::uint64_t selection_sequence = 0;
    std::uint32_t stop_before_address = 0, selected_value = 0, cursor_after = 0;
    std::array<std::uint32_t, 3> field_cursors{};
    std::array<std::uint8_t, 3> first_digits{};
    std::array<std::uint8_t, 2> second_digits{};
    std::array<std::uint8_t, 4> third_digits{};
    bool numeric_rendered = false, original_execution_observed = false;
};

// $20c80 returns through $20e02 to the $22bca formatter. Follow its
// live flag, then return to $3965c without assuming a counter value.
[[nodiscard]] inline DeuterosAmigaNewsBulletinsReturnEonResult
advance_deuteros_amiga_news_bulletins_return(
    const DeuterosAmigaNewsBulletinsSelectorEonResult& selector,
    const DeuterosAmigaPostCopyDescriptorEonCheckpoint& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaNewsBulletinsReturnEonResult result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    const auto flag = read(memory, 0x137f6, 1);
    if (!selector.accepted || !selector.selection_sequence || !selector.selector.eon_selected
        || !previous.eon_decoded || previous.original_execution_observed || previous.saved_word != 0
        || previous.source != 0x76e24 || previous.stop_before_address != 0x20c80
        || !graphics.generation || previous.generation != graphics.generation
        || selector.selector.generation != graphics.generation || read(memory, 0x19d1e, 4) != 0
        || !flag || !matches(memory, 0x20c80, 8, "457462f38e994a97b0d37b21cbead532d6bfdb685fc3a8c8784cea654422357d")
        || !matches(memory, 0x20cb8, 2, "1ceeabf0c6a5a30bad12cdac0e3ab015a7188a42e6aebb556aad00bb9cd693ad")
        || !matches(memory, 0x20e02, 6, "0d79f433a8d430ac0940fa10ec344b529cb317360144bd458f478a9fedaf3f12")
        || !matches(memory, 0x22bca, 0x94, "3730263aded19d98692a1ad78226ef4fb6d2b740c8a226591ed0854542c84cdd")
        || !matches(memory, 0x3965c, 8, "5c4a9782168f9b756ea0d655f83844dcde01822201578be32171266615804915")) {
        return reject("Deuteros News Bulletins return lacks its owned caller or zero pointer");
    }
    if (*flag) {
        const auto position = read(memory, 0x22bae, 2);
        const auto value = read(memory, 0x1378e, 4);
        if (!position || !value || !matches(memory, 0x22bae, 2, "79d045c052a716dcab0ff53f372dba9557a741a2aed00ff94323a5f454d49732")
            || !matches(memory, 0x1f9ae, 0x3e, "62eee901949d10608cfedf04687fd5bdc14a4ef5c6ae78e83446559331cba1f4")
            || !matches(memory, 0x1faee, 0x12, "5b8177fa6a2b28835708a19d80e208866faef6e9267491b40f5f623c047acee7")
            || !matches(memory, 0x1fb00, 0x3a, "617e05e145ee984b224a3e2c58bcc7dfaa0cf66b91dfff98ecda2d7aca94a660")
            || read(memory, 0x1f98e, 1) != 0 || read(memory, 0x1f168, 4) != graphics.display_base
            || graphics.display_byte_count != 0x7d00
            || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U)
            return reject("Deuteros News Bulletins numeric entry lacks its owned display or source");
        const auto offset = std::min(*position & 0xffU, 0x30U) * 0xa0U + (*position >> 8U);
        const auto cursor = (graphics.display_base & 0xffff0000U)
            | ((graphics.display_base + offset) & 0xffffU);
        if (offset >= 0x1f40U || cursor != graphics.display_base + offset)
            return reject("Deuteros News Bulletins numeric cursor exceeds the display");
        auto next = memory;
        const auto scope = "-news-bulletins-" + std::to_string(selector.selection_sequence);
        using Width = MemoryTransferElementWidth;
        const auto applied = next.apply({"deuteros-news-bulletins-numeric-entry-" + std::to_string(graphics.generation)
            + scope, true, {
            {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f970}, Width::longword, NativeRuntimeByteOrder::big_endian, 0x1f8ec},
            {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f96c}, Width::longword, NativeRuntimeByteOrder::big_endian, 0x1f964},
            {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1faec}, Width::word, NativeRuntimeByteOrder::big_endian, *position},
            {4, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f974}, Width::longword, NativeRuntimeByteOrder::big_endian, cursor}}});
        if (!applied.accepted) return reject(applied.error);
        DeuterosAmigaCallbackCursorEonCheckpoint positioned;
        positioned.generation = graphics.generation;
        positioned.position_word = static_cast<std::uint16_t>(*position);
        positioned.display_offset = offset;
        positioned.cursor = cursor;
        positioned.eon_positioned = true;
        const auto numeric = advance_deuteros_amiga_callback_numeric(positioned, next, scope);
        if (!numeric.accepted) return reject(numeric.error);
        const auto first = advance_deuteros_amiga_callback_numeric_render(numeric.checkpoint, graphics, next, scope);
        if (!first.accepted) return reject(first.error);
        const auto separator = advance_deuteros_amiga_callback_separator(first.checkpoint, graphics, next, scope);
        if (!separator.accepted) return reject(separator.error);
        const auto second = advance_deuteros_amiga_callback_second_field(
            separator.checkpoint, numeric.checkpoint, graphics, next, scope);
        if (!second.accepted) return reject(second.error);
        const auto second_render = advance_deuteros_amiga_callback_second_render(second.checkpoint, graphics, next, scope);
        if (!second_render.accepted) return reject(second_render.error);
        const auto third = advance_deuteros_amiga_callback_third_field(
            second_render.checkpoint, numeric.checkpoint, graphics, next, scope);
        if (!third.accepted) return reject(third.error);
        result.selected_value = *value;
        result.cursor_after = third.checkpoint.cursor_after;
        result.field_cursors = {first.checkpoint.cursor_after - 3U,
            second_render.checkpoint.cursor_after - 2U, third.checkpoint.cursor};
        result.first_digits = first.checkpoint.glyphs;
        result.second_digits = second_render.checkpoint.glyphs;
        result.third_digits = third.checkpoint.glyphs;
        result.numeric_rendered = true;
        memory = std::move(next);
    }
    result.selection_sequence = selector.selection_sequence;
    result.stop_before_address = 0x3965c;
    result.accepted = true;
    return result;
}

} // namespace eon
