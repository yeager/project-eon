#pragma once

#include "engine/runtime_host.hpp"

#include <algorithm>
#include <cassert>

// Invoke after a real motion changes the selection following the action.
inline void test_deuteros_amiga_hover_highlight(eon::RuntimeHost& host) {
    using namespace eon;
    const auto chain = host.deuteros_amiga_title_dependency_chain_checkpoint();
    const auto memory = host.native_runtime_memory_checkpoint();
    assert(chain && memory && chain->native_callback_hover_highlight);
    const auto& highlight = *chain->native_callback_hover_highlight;
    assert(highlight.eon_applied && !highlight.original_execution_observed
        && highlight.descriptor_row == 0x3fb96 && highlight.stream == 0x1c7c3
        && highlight.blank_count == 30 && highlight.stop_before_address == 0x2248c
        && highlight.flags_after == (highlight.flags_before | 4U));
    const auto read = [&](std::uint32_t address) {
        const NativeRuntimeLocation location{NativeRuntimeAddressSpace::linear, std::nullopt, address};
        const auto cell = std::lower_bound(memory->initialized_bytes.begin(), memory->initialized_bytes.end(),
            location, [](const auto& item, const auto& target) { return item.location < target; });
        assert(cell != memory->initialized_bytes.end() && cell->location == location);
        return cell->value;
    };
    for (std::uint32_t column = 0; column < 30; ++column)
        for (std::uint32_t row = 0; row < 8; ++row)
            for (std::uint32_t plane = 0; plane < 4; ++plane)
                assert(read(highlight.cursor + column + row * 0x28U + plane * 0x1f40U)
                    == read(0x1f8edU + plane * 2U));
    for (std::uint32_t i = 0; i < 14; ++i)
        assert(read(0x3f7deU + i) == read(0x3fb96U + i));
}
