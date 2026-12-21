#pragma once

#include "engine/deuteros_amiga_research_special_copy_loop_eon.hpp"
#include "deuteros_amiga_research_special_post_copy_test.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_research_special_copy_loop(
    const DeuterosResearchSpecialSelectorEon& selector,
    const DeuterosAmigaPostPlanarDescriptorEonCheckpoint& descriptor,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, const NativeRuntimeMemory& original, bool check_post_copy,
    bool check_return) {
    using namespace deuteros_action_button_detail;
    auto memory = original;
    auto detached = selector;
    detached.selector.saved_word = 1;
    const auto revision = memory.revision();
    assert(!advance_deuteros_research_special_copy_loop(detached, descriptor, graphics, memory).accepted
        && memory.revision() == revision);
    auto corrupt = memory;
    assert(corrupt.apply({"special-copy-corrupt", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20c2c}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::big_endian, *read(corrupt, 0x20c2c, 1) ^ 1U}}}).accepted);
    const auto corrupt_revision = corrupt.revision();
    assert(!advance_deuteros_research_special_copy_loop(selector, descriptor, graphics, corrupt).accepted
        && corrupt.revision() == corrupt_revision);
    const auto result = advance_deuteros_research_special_copy_loop(selector, descriptor, graphics, memory);
    if (!result.accepted) throw std::runtime_error(result.error);
    assert(result.checkpoint.eon_completed && result.checkpoint.helper_calls == 10
        && result.checkpoint.copied_bytes == 1920 && result.checkpoint.saved_word == 0
        && result.checkpoint.stop_before_address == 0x20c58);
    if (check_post_copy) check_deuteros_research_special_post_copy(selector, result.checkpoint, graphics, memory, check_return);
    constexpr auto source = 0x422faU + 0x1fedcU + 4U + 3U * 12U + 8U * 0x400U;
    for (unsigned iteration = 0; iteration < 12; ++iteration) {
        const auto d6 = 11U - iteration;
        if (d6 == 4 || d6 == 5) continue;
        const auto pair = *read(original, 0x20a3cU + iteration * 4U + 2U, 2);
        const auto offset = (pair >> 8U) + (pair & 0xffU) * 0x28U;
        for (unsigned row = 0; row < 16; ++row)
            for (unsigned column = 0; column < 3; ++column)
                for (unsigned plane = 0; plane < 4; ++plane)
                    assert(read(memory, graphics.display_base + offset + row * 0x28U + column + plane * 0x1f40U, 1)
                        == read(original, source + row * 0x40U + column * 4U + plane, 1));
    }
}
} // namespace eon::test
