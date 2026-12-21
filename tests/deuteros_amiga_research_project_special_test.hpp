#pragma once

#include "engine/deuteros_amiga_research_project_special_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_research_project_special(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    const auto set = [](NativeRuntimeMemory& memory, std::string id, std::uint32_t at, Width width, std::uint32_t value) {
        assert(memory.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    for (unsigned project : {13U, 25U}) {
        auto base = original;
        const auto address = 0x19e54U + (project - 1U) * 0x28U;
        set(base, "special-project", 0x19dff, Width::byte, project);
        set(base, "special-id", address, Width::byte, project);
        set(base, "special-progress", address + 2U, Width::byte, 95);
        set(base, "special-required", address + 3U, Width::byte, 1);
        set(base, "special-effort", address + 0x24U, Width::word, 0x10fa);
        set(base, "special-team", 0x19dfc, Width::word, 1);
        set(base, "special-kind", 0x197c2, Width::byte, 2);
        set(base, "special-rate", 0x197c4, Width::byte, 200);
        set(base, "special-status", 0x19dfe, Width::byte, 2);
        const auto status = advance_deuteros_amiga_research_turn_status(1, 2, base);
        assert(status.accepted && status.stop_before_address == 0x236e6);
        const auto flag = project == 13 ? 0x1a036U : 0x1a176U;

        if (project == 25) {
            auto inactive = base;
            set(inactive, "special-inactive", flag, Width::byte, 1);
            const auto done = advance_deuteros_research_project_special(1, 2, status, inactive);
            assert(done.accepted && done.completion.accepted && done.stop_before_address == 0x22e12
                && read(inactive, address + 2U, 1) == 106 && read(inactive, 0x19dfe, 1) == 1);
        }

        auto active = base;
        if (project == 25) set(active, "special-active", flag, Width::byte, 0);
        const auto first = 0x19e54U + (project == 13 ? 29U : 20U) * 0x28U + 2U;
        set(active, "special-first-target", first, Width::byte, 0);
        if (project == 25)
            set(active, "special-second-target", 0x19e54U + 28U * 0x28U + 2U, Width::byte, 5);
        const auto pending = advance_deuteros_research_project_special(1, 3, status, active);
        assert(pending.accepted && !pending.completion.accepted && pending.stop_before_address == 0x37dee
            && pending.message == (project == 13 ? 7U : 3U) && pending.display_pending == (project == 25)
            && read(active, first, 1) == 1 && read(active, address + 2U, 1) == 106
            && read(active, 0x19dfe, 1) == 2);
        if (project == 25) assert(read(active, 0x19e54U + 28U * 0x28U + 2U, 1) == 5);

        auto corrupt = base;
        set(corrupt, "special-source-corrupt", 0x377b0, Width::byte, *read(corrupt, 0x377b0, 1) ^ 1U);
        const auto revision = corrupt.revision();
        assert(!advance_deuteros_research_project_special(1, 2, status, corrupt).accepted
            && corrupt.revision() == revision);
    }
}
} // namespace eon::test
