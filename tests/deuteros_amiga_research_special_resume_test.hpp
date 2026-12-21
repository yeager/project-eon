#pragma once

#include "engine/deuteros_amiga_research_special_resume_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_research_special_resume(
    const DeuterosResearchSpecialSelectorEon& selector, const DeuterosResearchSpecialReturnEon& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    auto memory = original;
    const auto set = [&memory](std::string id, std::uint32_t at, Width width, std::uint32_t value) {
        assert(memory.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    set("resume-display", 0x410d8, Width::longword, graphics.display_base);
    set("resume-source", 0x42086, Width::longword, 0x22748);
    set("resume-mask", 0x3f7be, Width::word, 0);
    auto detached = previous;
    detached.stop_before_address = 0;
    const auto revision = memory.revision();
    assert(!advance_deuteros_research_special_resume(selector, detached, graphics, memory).accepted
        && memory.revision() == revision);
    const auto result = advance_deuteros_research_special_resume(selector, previous, graphics, memory);
    if (!result.accepted) throw std::runtime_error(result.error);
    assert(result.stop_before_address == 0x37e18 && result.copied_bytes == 192
        && read(memory, 0x3f7be, 2) == 0x0f && read(memory, 0x3f752, 1) == 0);
    const auto record = memory.read_linear_range(0x3f7fa, 14);
    assert(record);
    for (unsigned slot = 0; slot < 4; ++slot)
        assert(memory.read_linear_range(0x3f7c2U + slot * 14U, 14) == record);
}
} // namespace eon::test
