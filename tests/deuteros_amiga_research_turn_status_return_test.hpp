#pragma once

#include "engine/deuteros_amiga_research_turn_status_return_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_research_turn_status_return(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    const auto set = [](NativeRuntimeMemory& target, std::string id, std::uint32_t at, Width width, std::uint32_t value) {
        assert(target.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    for (unsigned expected : {0U, 1U, 2U, 3U}) {
        auto memory = original;
        set(memory, "return-project", 0x19dff, Width::byte, expected ? 1 : 0);
        set(memory, "return-team", 0x19dfc, Width::word, expected == 2 ? 1 : 0);
        set(memory, "return-progress", 0x19e56, Width::byte, expected == 1 ? 100 : 0);
        set(memory, "return-required", 0x19e57, Width::byte, 0);
        set(memory, "return-effort", 0x19e78, Width::byte, 0);
        set(memory, "return-fraction", 0x19e79, Width::byte, 0);
        set(memory, "return-maintenance", 0x20292, Width::byte, 0);
        const auto status = advance_deuteros_amiga_research_turn_status(1, expected + 1U, memory);
        if (!status.accepted) throw std::runtime_error(status.error);
        assert(status.status == expected);
        const auto normal = advance_deuteros_research_turn_status_return(status, memory);
        assert(normal.accepted && !normal.maintenance_pending && normal.stop_before_address == 0x23cfe);
        auto pending = memory;
        set(pending, "return-maintenance-pending", 0x20292, Width::byte, 1);
        const auto branch = advance_deuteros_research_turn_status_return(status, pending);
        assert(branch.accepted && branch.maintenance_pending && branch.stop_before_address == 0x23776);
        auto corrupt = memory;
        set(corrupt, "return-corrupt", 0x2376c, Width::byte, *read(corrupt, 0x2376c, 1) ^ 1U);
        assert(!advance_deuteros_research_turn_status_return(status, corrupt).accepted);
    }
}
} // namespace eon::test
