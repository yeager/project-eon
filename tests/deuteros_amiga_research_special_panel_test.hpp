#pragma once

#include "engine/deuteros_amiga_research_special_panel_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_research_special_panel(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    const auto set = [](NativeRuntimeMemory& memory, std::string id, std::uint32_t at, Width width, std::uint32_t value) {
        assert(memory.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    for (unsigned project : {13U, 25U}) {
        auto memory = original;
        const auto address = 0x19e54U + (project - 1U) * 0x28U;
        set(memory, "panel-project", 0x19dff, Width::byte, project);
        set(memory, "panel-id", address, Width::byte, project);
        set(memory, "panel-progress", address + 2U, Width::byte, 95);
        set(memory, "panel-required", address + 3U, Width::byte, 1);
        set(memory, "panel-effort", address + 0x24U, Width::word, 0x10fa);
        set(memory, "panel-team", 0x19dfc, Width::word, 1);
        set(memory, "panel-kind", 0x197c2, Width::byte, 2);
        set(memory, "panel-rate", 0x197c4, Width::byte, 200);
        if (project == 25) set(memory, "panel-active", 0x1a176, Width::byte, 0);
        const auto status = advance_deuteros_amiga_research_turn_status(1, 2, memory);
        const auto special = advance_deuteros_research_project_special(1, 2, status, memory);
        const auto prefix = advance_deuteros_research_special_service_prefix(special, memory);
        assert(prefix.accepted);

        DeuterosAmigaGraphicsEonCheckpoint graphics;
        graphics.generation = 1; graphics.display_base = 0x8ab00;
        set(memory, "panel-display-base", 0x1f168, Width::longword, graphics.display_base);
        NativeRuntimeEffectBatch display{"panel-test-display", true, {}};
        for (std::uint32_t i = 0; i < 0x7d00; ++i)
            display.effects.push_back({i + 1U, {NativeRuntimeAddressSpace::linear, std::nullopt, graphics.display_base + i},
                Width::byte, NativeRuntimeByteOrder::big_endian, 0xaa});
        assert(memory.apply(display).accepted);
        auto corrupt = memory;
        set(corrupt, "panel-corrupt", 0x2d688, Width::byte, *read(corrupt, 0x2d688, 1) ^ 1U);
        const auto revision = corrupt.revision();
        assert(!advance_deuteros_research_special_panel(prefix, graphics, corrupt).accepted
            && corrupt.revision() == revision);
        auto detached = graphics;
        detached.generation = 0;
        const auto before = memory.revision();
        assert(!advance_deuteros_research_special_panel(prefix, detached, memory).accepted
            && memory.revision() == before);
        const auto panel = advance_deuteros_research_special_panel(prefix, graphics, memory);
        assert(panel.accepted && panel.stop_before_address == 0x37dcc
            && panel.display_pending == (project == 25) && panel.byte_count == 34U * 168U * 4U
            && read(memory, 0x1f970, 4) == 0x1f8ec);
        for (unsigned plane = 0; plane < 4; ++plane) {
            const auto start = graphics.display_base + plane * 0x1f40U + 16U * 0x28U + 6U;
            assert(read(memory, start, 1) == 0 && read(memory, start + 167U * 0x28U + 33U, 1) == 0
                && read(memory, start - 1U, 1) == 0xaa && read(memory, start + 34U, 1) == 0xaa);
        }
    }
}
} // namespace eon::test
