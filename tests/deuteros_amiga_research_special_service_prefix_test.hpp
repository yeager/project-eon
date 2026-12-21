#pragma once

#include "engine/deuteros_amiga_research_special_service_prefix_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_research_special_service_prefix(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    const auto set = [](NativeRuntimeMemory& memory, std::string id, std::uint32_t at, Width width, std::uint32_t value) {
        assert(memory.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    for (unsigned project : {13U, 25U}) {
        auto memory = original;
        const auto address = 0x19e54U + (project - 1U) * 0x28U;
        set(memory, "prefix-project", 0x19dff, Width::byte, project);
        set(memory, "prefix-id", address, Width::byte, project);
        set(memory, "prefix-progress", address + 2U, Width::byte, 95);
        set(memory, "prefix-required", address + 3U, Width::byte, 1);
        set(memory, "prefix-effort", address + 0x24U, Width::word, 0x10fa);
        set(memory, "prefix-team", 0x19dfc, Width::word, 1);
        set(memory, "prefix-kind", 0x197c2, Width::byte, 2);
        set(memory, "prefix-rate", 0x197c4, Width::byte, 200);
        if (project == 25) set(memory, "prefix-active", 0x1a176, Width::byte, 0);
        const auto status = advance_deuteros_amiga_research_turn_status(1, 2, memory);
        const auto special = advance_deuteros_research_project_special(1, 2, status, memory);
        assert(special.accepted && special.stop_before_address == 0x37dee);
        auto corrupt = memory;
        set(corrupt, "prefix-corrupt", 0x37dae, Width::byte, *read(corrupt, 0x37dae, 1) ^ 1U);
        const auto revision = corrupt.revision();
        assert(!advance_deuteros_research_special_service_prefix(special, corrupt).accepted
            && corrupt.revision() == revision);
        auto invalid = special;
        ++invalid.message;
        const auto before = memory.revision();
        assert(!advance_deuteros_research_special_service_prefix(invalid, memory).accepted
            && memory.revision() == before);
        const auto prefix = advance_deuteros_research_special_service_prefix(special, memory);
        assert(prefix.accepted && prefix.stop_before_address == 0x37dc6
            && prefix.display_pending == (project == 25)
            && read(memory, 0x1c168, 2) == (project == 13 ? 7U : 3U)
            && read(memory, 0x1c16a, 4) == 0 && read(memory, 0x1be86, 1) == 9
            && read(memory, 0x222b2, 4) == 0 && read(memory, 0x22d34, 2) == 0x13);
    }
}
} // namespace eon::test
