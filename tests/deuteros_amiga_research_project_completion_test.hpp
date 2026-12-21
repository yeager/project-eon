#pragma once

#include "engine/deuteros_amiga_research_project_completion_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_research_project_completion(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    const auto set = [](NativeRuntimeMemory& memory, std::string id, std::uint32_t at, Width width, std::uint32_t value) {
        assert(memory.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    const auto prepare = [&](unsigned project) {
        auto memory = original;
        const auto address = 0x19e54U + (project - 1U) * 0x28U;
        set(memory, "project-team", 0x19dfc, Width::word, 1);
        set(memory, "project-selection", 0x19dff, Width::byte, project);
        set(memory, "project-id", address, Width::byte, project);
        set(memory, "project-progress", address + 2U, Width::byte, 95);
        set(memory, "project-required", address + 3U, Width::byte, 1);
        set(memory, "project-effort", address + 0x24U, Width::word, 0x10fa);
        set(memory, "team-kind", 0x197c2, Width::byte, 2);
        set(memory, "team-rate", 0x197c4, Width::byte, 200);
        const auto status = advance_deuteros_amiga_research_turn_status(1, 2, memory);
        assert(status.accepted && status.stop_before_address == 0x236e6 && status.fraction == 9);
        return std::pair{std::move(memory), status};
    };
    auto [memory, status] = prepare(5);
    set(memory, "completion-counter", 0x1a354, Width::word, 0xffff);
    auto corrupted = memory;
    set(corrupted, "completion-source-corrupt", 0x236e8, Width::byte, *read(corrupted, 0x236e8, 1) ^ 1U);
    const auto revision = corrupted.revision();
    assert(!advance_deuteros_research_project_completion(1, 2, status, corrupted).accepted
        && corrupted.revision() == revision);
    auto invalid = status;
    invalid.fraction ^= 1U;
    const auto before = memory.revision();
    assert(!advance_deuteros_research_project_completion(1, 2, invalid, memory).accepted
        && memory.revision() == before);
    const auto completed = advance_deuteros_research_project_completion(1, 2, status, memory);
    assert(completed.accepted && completed.stop_before_address == 0x22e12
        && completed.technology_address == 0x197c2 && completed.progress == 106
        && read(memory, completed.project_address + 2U, 1) == 106
        && read(memory, 0x1a354, 2) == 0 && read(memory, 0x19dfe, 1) == 1);

    auto [queued, queued_status] = prepare(1);
    set(queued, "queue-first", 0x19e12, Width::word, 7);
    set(queued, "queue-next", 0x19e14, Width::word, 0);
    assert(advance_deuteros_research_project_completion(1, 3, queued_status, queued).accepted
        && read(queued, 0x19e12, 2) == 7 && read(queued, 0x19e14, 2) == 1);
    auto [external, external_status] = prepare(13);
    const auto external_revision = external.revision();
    assert(!advance_deuteros_research_project_completion(1, 4, external_status, external).accepted
        && external.revision() == external_revision);
}
} // namespace eon::test
