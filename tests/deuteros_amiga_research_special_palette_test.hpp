#pragma once

#include "engine/deuteros_amiga_research_special_palette_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_research_special_palette(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    const auto set = [](NativeRuntimeMemory& memory, std::string id, std::uint32_t at, Width width, std::uint32_t value) {
        assert(memory.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    for (unsigned project : {13U, 25U}) {
        auto memory = original;
        const auto address = 0x19e54U + (project - 1U) * 0x28U;
        set(memory, "palette-project", 0x19dff, Width::byte, project);
        set(memory, "palette-id", address, Width::byte, project);
        set(memory, "palette-progress", address + 2U, Width::byte, 95);
        set(memory, "palette-required", address + 3U, Width::byte, 1);
        set(memory, "palette-effort", address + 0x24U, Width::word, 0x10fa);
        set(memory, "palette-team", 0x19dfc, Width::word, 1);
        set(memory, "palette-kind", 0x197c2, Width::byte, 2);
        set(memory, "palette-rate", 0x197c4, Width::byte, 200);
        if (project == 25) set(memory, "palette-active", 0x1a176, Width::byte, 0);
        const auto status = advance_deuteros_amiga_research_turn_status(1, 2, memory);
        const auto special = advance_deuteros_research_project_special(1, 2, status, memory);
        const auto prefix = advance_deuteros_research_special_service_prefix(special, memory);
        DeuterosAmigaGraphicsEonCheckpoint graphics;
        graphics.generation = 1; graphics.library_token = 0x1000; graphics.display_base = 0x8ab00;
        set(memory, "palette-library", 0x12fec, Width::longword, graphics.library_token);
        set(memory, "palette-display", 0x1f168, Width::longword, graphics.display_base);
        NativeRuntimeEffectBatch display{"palette-test-display", true, {}};
        for (std::uint32_t i = 0; i < 0x7d00; ++i)
            display.effects.push_back({i + 1U, {NativeRuntimeAddressSpace::linear, std::nullopt, graphics.display_base + i},
                Width::byte, NativeRuntimeByteOrder::big_endian, 0});
        assert(memory.apply(display).accepted);
        for (unsigned i = 0; i < 8; ++i) set(memory, "palette-shadow-" + std::to_string(i),
            0x1ed24U + i * 2U, Width::word, 0x123);
        const auto panel = advance_deuteros_research_special_panel(prefix, graphics, memory);
        assert(panel.accepted);
        auto invalid = memory;
        set(invalid, "palette-invalid-rgb", 0x1ed24, Width::word, 0xf123);
        const auto revision = invalid.revision();
        assert(!advance_deuteros_research_special_palette(panel, graphics, invalid).accepted
            && invalid.revision() == revision);
        auto corrupt = memory;
        set(corrupt, "palette-source-corrupt", 0x41148, Width::byte, *read(corrupt, 0x41148, 1) ^ 1U);
        const auto corrupt_revision = corrupt.revision();
        assert(!advance_deuteros_research_special_palette(panel, graphics, corrupt).accepted
            && corrupt.revision() == corrupt_revision);
        const auto palette = advance_deuteros_research_special_palette(panel, graphics, memory);
        assert(palette.accepted && palette.eon_load_rgb4 && palette.stop_before_address == 0x37dd4
            && palette.display_pending == (project == 25) && read(memory, 0x202b8, 1) == 1);
        for (unsigned i = 0; i < 5; ++i) assert(palette.rgb4[i] == 0x123);
        assert(palette.rgb4[5] == 0xa00 && palette.rgb4[6] == 0xc20 && palette.rgb4[7] == 0x600);
    }
}
} // namespace eon::test
