#pragma once

#include "engine/deuteros_amiga_research_special_post_copy_eon.hpp"
#include "engine/deuteros_amiga_callback_third_field_eon.hpp"
#include <algorithm>

namespace eon {

struct DeuterosResearchSpecialReturnEon {
    bool accepted = false, numeric_rendered = false, original_execution_observed = false;
    std::string error;
    std::uint32_t project = 0, prior_panel = 0, stop_before_address = 0;
};

// Return through $20e02/$22bca, update panel six and clear the input
// workspace. $364a8 jumps to the interactive dispatcher at $23ef8.
[[nodiscard]] inline DeuterosResearchSpecialReturnEon
advance_deuteros_research_special_return(
    const DeuterosResearchSpecialSelectorEon& selector,
    const DeuterosAmigaPostCopyDescriptorEonCheckpoint& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    DeuterosResearchSpecialReturnEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    const auto flag = read(memory, 0x137f6, 1);
    const auto word = read(memory, 0x202bc, 2);
    if (!selector.accepted || selector.original_execution_observed || (selector.project != 13 && selector.project != 25)
        || !selector.selector.eon_selected || selector.selector.saved_word != 0
        || !previous.eon_decoded || previous.original_execution_observed || previous.saved_word != 0
        || previous.source != 0x76e24 || previous.descriptor != 0xbd || previous.stop_before_address != 0x20c80
        || !graphics.generation || previous.generation != graphics.generation || selector.selector.generation != graphics.generation
        || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || read(memory, 0x19d1e, 4) != 0 || !flag || !word || *word > 8
        || !matches(memory, 0x20c80, 8, "457462f38e994a97b0d37b21cbead532d6bfdb685fc3a8c8784cea654422357d")
        || !matches(memory, 0x20cb8, 2, "1ceeabf0c6a5a30bad12cdac0e3ab015a7188a42e6aebb556aad00bb9cd693ad")
        || !matches(memory, 0x20e02, 6, "0d79f433a8d430ac0940fa10ec344b529cb317360144bd458f478a9fedaf3f12")
        || !matches(memory, 0x22bca, 0x94, "3730263aded19d98692a1ad78226ef4fb6d2b740c8a226591ed0854542c84cdd")
        || !matches(memory, 0x37dda, 0xe, "ca4604b3751a2fb2992e9337dfec474a6d5c4c216f621164b4f5846299c77dc7")
        || !matches(memory, 0x20cba, 0x34, "ca35799468d0c3d9063c6a62af1fff7ef7ed162bbdce71ef0d2c8c2167e0125a")
        || !matches(memory, 0x36498, 0x16, "7f08a5e81e70250b3e1b8ce1d835338d059d657d7a78e6740ade41651c5c83c7")
        || !memory.read_linear_range(0x1c13c, 40))
        return reject("Deuteros special Research return lacks its owned caller or workspace");

    auto next = memory;
    const auto scope = "-research-special-" + std::to_string(graphics.generation) + "-" + std::to_string(memory.revision());
    if (*flag) {
        const auto position = read(next, 0x22bae, 2), value = read(next, 0x1378e, 4);
        if (!position || !value || !matches(next, 0x22bae, 2, "79d045c052a716dcab0ff53f372dba9557a741a2aed00ff94323a5f454d49732")
            || !matches(next, 0x1f9ae, 0x3e, "62eee901949d10608cfedf04687fd5bdc14a4ef5c6ae78e83446559331cba1f4")
            || !matches(next, 0x1faee, 0x12, "5b8177fa6a2b28835708a19d80e208866faef6e9267491b40f5f623c047acee7")
            || !matches(next, 0x1fb00, 0x3a, "617e05e145ee984b224a3e2c58bcc7dfaa0cf66b91dfff98ecda2d7aca94a660")
            || read(next, 0x1f98e, 1) != 0 || read(next, 0x1f168, 4) != graphics.display_base)
            return reject("Deuteros special Research numeric path lacks its owned display or source");
        const auto offset = std::min(*position & 0xffU, 0x30U) * 0xa0U + (*position >> 8U);
        const auto cursor = (graphics.display_base & 0xffff0000U) | ((graphics.display_base + offset) & 0xffffU);
        if (offset >= 0x1f40U || cursor != graphics.display_base + offset)
            return reject("Deuteros special Research numeric cursor exceeds the display");
        const auto positioned = next.apply({"deuteros-special-return-position" + scope, true, {
            {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f970}, Width::longword, NativeRuntimeByteOrder::big_endian, 0x1f8ec},
            {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f96c}, Width::longword, NativeRuntimeByteOrder::big_endian, 0x1f964},
            {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1faec}, Width::word, NativeRuntimeByteOrder::big_endian, *position},
            {4, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f974}, Width::longword, NativeRuntimeByteOrder::big_endian, cursor}}});
        if (!positioned.accepted) return reject(positioned.error);
        DeuterosAmigaCallbackCursorEonCheckpoint start;
        start.generation = graphics.generation; start.position_word = static_cast<std::uint16_t>(*position);
        start.display_offset = offset; start.cursor = cursor; start.eon_positioned = true;
        const auto numeric = advance_deuteros_amiga_callback_numeric(start, next, scope);
        if (!numeric.accepted) return reject(numeric.error);
        const auto first = advance_deuteros_amiga_callback_numeric_render(numeric.checkpoint, graphics, next, scope);
        if (!first.accepted) return reject(first.error);
        const auto separator = advance_deuteros_amiga_callback_separator(first.checkpoint, graphics, next, scope);
        if (!separator.accepted) return reject(separator.error);
        const auto second = advance_deuteros_amiga_callback_second_field(separator.checkpoint, numeric.checkpoint, graphics, next, scope);
        if (!second.accepted) return reject(second.error);
        const auto rendered = advance_deuteros_amiga_callback_second_render(second.checkpoint, graphics, next, scope);
        if (!rendered.accepted) return reject(rendered.error);
        const auto third = advance_deuteros_amiga_callback_third_field(rendered.checkpoint, numeric.checkpoint, graphics, next, scope);
        if (!third.accepted) return reject(third.error);
        result.numeric_rendered = true;
    }

    NativeRuntimeEffectBatch effects{"deuteros-special-return-panel" + scope, true, {}};
    const auto add = [&effects](std::uint32_t at, Width width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width, NativeRuntimeByteOrder::big_endian, value});
    };
    if (*word) {
        if (read(next, 0x1f168, 4) != graphics.display_base
            || !matches(next, 0x20a14, 32, "972b54c64d95b17049337ffb96e7a5c98b32f332e4b8e29d59ef6f83578591bb")
            || !matches(next, 0x41a68, 0x56, "4a5f97b6de4b66f79ed2cbb2d74d052c215813b5cf4ffb9c9119d4e29d9052d8")
            || !matches(next, 0x41b24, 0x2a, "617f61c21c0657b6b8bccc2df9bbeee455f12a049831624f42e69c5cfbe722ec")
            || read(next, 0x42086, 4) != 0x22748)
            return reject("Deuteros special Research prior panel lacks its owned source");
        const auto pair = read(next, 0x20a14U + (*word - 1U) * 4U, 4);
        if (!pair) return reject("Deuteros special Research panel coordinates are unowned");
        const auto d0 = *pair >> 16U, d1 = *pair & 0xffffU;
        const auto offset = (d1 >> 8U) + (d1 & 0xffU) * 0x28U;
        if (d0 > 0xffU || offset + 15U * 0x28U + 3U > 0x1f40U)
            return reject("Deuteros special Research panel geometry is unsupported");
        constexpr std::array<std::string_view, 8> hashes{{
            "a5d3c8ce976f25a2eb4d4324a28963d6b59c5490959b3f0ceea6dd6f861c364f",
            "1585a75d32f0f17b4009e8442d50e909dfe1e2b53cd6874a219c6ef37c6e6890",
            "d178161b3bb6a7c4979c61429726db56b2ee1417df622f6018de8e9989bf51c1",
            "295179e7620d34e289c6f5ea8a84bf1701c57aacd77cea83c138e80be33e5755",
            "96636601029b2a25c73dce21faad6e9987a6d5d4ef7aa2b67d4ad85408324efc",
            "7789d8047de2a8aa36d670c81460e25ad0ff50ba2adb0f7cc003235abf5a216a",
            "80671d880e162559c3c05515c1a24ade7b75808ad4c808a68242799f3dbef967",
            "a68d984b7092cbbe65d1dc0248987494f3d62428098628d79130a07affc4ed15"}};
        const auto source = 0x422faU + 0x22748U + 4U + (d0 / 9U) * 0x700U + (d0 % 9U) * 12U;
        std::vector<std::uint8_t> pixels;
        for (unsigned row = 0; row < 16; ++row) {
            const auto bytes = next.read_linear_range(source + row * 0x70U, 12);
            if (!bytes) return reject("Deuteros special Research panel source is unowned");
            pixels.insert(pixels.end(), bytes->begin(), bytes->end());
        }
        if (to_hex(sha256(pixels)) != hashes[*word - 1U])
            return reject("Deuteros special Research panel source differs");
        add(0x202bc, Width::word, 0);
        for (unsigned row = 0; row < 16; ++row)
            for (unsigned column = 0; column < 3; ++column)
                for (unsigned plane = 0; plane < 4; ++plane) {
                    const auto at = graphics.display_base + offset + row * 0x28U + column + plane * 0x1f40U;
                    if (!next.read_linear_range(at, 1)) return reject("Deuteros special Research panel destination is unowned");
                    add(at, Width::byte, pixels[row * 12U + column * 4U + plane]);
                }
    }
    if (!effects.effects.empty()) {
        const auto applied = next.apply(effects);
        if (!applied.accepted) return reject(applied.error);
    }
    const auto panel = next.apply({"deuteros-special-return-panel-word" + scope, true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x202bc}, Width::word, NativeRuntimeByteOrder::big_endian, 6}}});
    if (!panel.accepted) return reject(panel.error);
    NativeRuntimeEffectBatch clear{"deuteros-special-return-clear" + scope, true, {}};
    for (unsigned i = 0; i < 10; ++i)
        clear.effects.push_back({i + 1U, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1c13cU + i * 4U},
            Width::longword, NativeRuntimeByteOrder::big_endian, 0});
    const auto cleared = next.apply(clear);
    if (!cleared.accepted) return reject(cleared.error);
    result.project = selector.project; result.prior_panel = *word;
    result.stop_before_address = 0x23ef8; result.accepted = true;
    memory = std::move(next);
    return result;
}

} // namespace eon
