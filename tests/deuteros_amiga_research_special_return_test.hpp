#pragma once

#include "engine/deuteros_amiga_research_special_return_eon.hpp"
#include "deuteros_amiga_research_special_resume_test.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_research_special_return(
    const DeuterosResearchSpecialSelectorEon& selector,
    const DeuterosAmigaPostCopyDescriptorEonCheckpoint& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    const auto set = [](NativeRuntimeMemory& memory, std::string id, std::uint32_t at, Width width, std::uint32_t value) {
        assert(memory.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    for (unsigned flag : {0U, 1U}) {
        auto memory = original;
        set(memory, "return-flag", 0x137f6, Width::byte, flag);
        set(memory, "return-value", 0x1378e, Width::longword, 123456789);
        set(memory, "return-panel", 0x202bc, Width::word, flag);
        set(memory, "return-cursor-mode", 0x1f98e, Width::byte, 0);
        set(memory, "return-panel-source", 0x42086, Width::longword, 0x22748);
        set(memory, "return-clear", 0x1c13c, Width::longword, 0x12345678);
        auto detached = previous;
        detached.saved_word = 1;
        const auto revision = memory.revision();
        assert(!advance_deuteros_research_special_return(selector, detached, graphics, memory).accepted
            && memory.revision() == revision);
        const auto result = advance_deuteros_research_special_return(selector, previous, graphics, memory);
        if (!result.accepted) throw std::runtime_error(result.error);
        assert(result.stop_before_address == 0x23ef8 && result.numeric_rendered == (flag != 0)
            && result.prior_panel == flag && read(memory, 0x202bc, 2) == 6);
        for (unsigned i = 0; i < 10; ++i) assert(read(memory, 0x1c13cU + i * 4U, 4) == 0);
        check_deuteros_research_special_resume(selector, result, graphics, memory);
    }
}
} // namespace eon::test
