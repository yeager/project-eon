#pragma once

#include "engine/deuteros_amiga_research_special_post_copy_eon.hpp"
#include "deuteros_amiga_research_special_return_test.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_research_special_post_copy(
    const DeuterosResearchSpecialSelectorEon& selector,
    const DeuterosAmigaPostDescriptorCopyLoopEonCheckpoint& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, const NativeRuntimeMemory& original, bool check_return) {
    using namespace deuteros_action_button_detail;
    auto memory = original;
    auto detached = previous;
    detached.saved_word = 1;
    const auto revision = memory.revision();
    assert(!decode_deuteros_research_special_post_copy(selector, detached, graphics, memory).accepted
        && memory.revision() == revision);
    auto changed = memory;
    assert(changed.apply({"special-post-copy-adjustment", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20a10}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::big_endian, 3}}}).accepted);
    const auto changed_revision = changed.revision();
    assert(!decode_deuteros_research_special_post_copy(selector, previous, graphics, changed).accepted
        && changed.revision() == changed_revision);
    const auto result = decode_deuteros_research_special_post_copy(selector, previous, graphics, memory);
    if (!result.accepted) throw std::runtime_error(result.error);
    assert(result.checkpoint.eon_decoded && result.checkpoint.source == 0x76e24
        && result.checkpoint.stop_before_address == 0x20c80 && read(memory, 0x416b4, 2) == 0xbd
        && read(memory, 0x410ca, 2) == 0x8010);
    for (unsigned plane = 0; plane < 4; ++plane)
        for (unsigned row = 0; row < 16; ++row)
            for (unsigned column = 0; column < 6; ++column)
                assert(read(memory, graphics.display_base + 0x1540U + plane * 0x1f40U + row * 0x28U + column, 1) == 0);
    if (check_return) check_deuteros_research_special_return(selector, result.checkpoint, graphics, memory);
}
} // namespace eon::test
