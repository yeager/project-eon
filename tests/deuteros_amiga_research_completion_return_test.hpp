#pragma once

#include "engine/deuteros_amiga_research_completion_return_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_research_completion_return(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    const auto set = [](NativeRuntimeMemory& target, std::string id, std::uint32_t at, Width width, std::uint32_t value) {
        assert(target.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    auto memory = original;
    set(memory, "return-stage", 0x19dc9, Width::byte, 0);
    set(memory, "return-packed", 0x19dfa, Width::byte, 0x0b);
    set(memory, "return-mode", 0x22d34, Width::word, 3);
    set(memory, "return-display", 0x202c8, Width::word, 7);
    DeuterosResearchTeamPackedCompletionEon packed;
    packed.accepted = true; packed.generation = 1; packed.pulse = 2;
    packed.packed_address = 0x19dfa; packed.packed_value = 0x0b; packed.stop_before_address = 0x24e5a;
    auto alternate = memory;
    set(alternate, "return-mode-four", 0x22d34, Width::word, 4);
    const auto revision = alternate.revision();
    const auto branch = advance_deuteros_research_completion_return(packed, alternate);
    assert(branch.accepted && branch.alternate && branch.stop_before_address == 0x250e0
        && read(alternate, 0x202c8, 2) == 7 && alternate.revision() == revision);
    auto corrupt = memory;
    set(corrupt, "return-corrupt", 0x250cc, Width::byte, *read(corrupt, 0x250cc, 1) ^ 1U);
    assert(!advance_deuteros_research_completion_return(packed, corrupt).accepted);
    const auto normal = advance_deuteros_research_completion_return(packed, memory);
    assert(normal.accepted && !normal.alternate && normal.stop_before_address == 0x23418
        && read(memory, 0x202c8, 2) == 0);
}
} // namespace eon::test
