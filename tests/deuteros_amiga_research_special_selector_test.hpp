#pragma once

#include "engine/deuteros_amiga_research_special_selector_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_research_special_selector(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    const auto set = [](NativeRuntimeMemory& memory, std::string id, std::uint32_t at, Width width, std::uint32_t value) {
        assert(memory.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    for (unsigned project : {13U, 25U}) {
        auto memory = original;
        const auto address = 0x19e54U + (project - 1U) * 0x28U;
        set(memory, "selector-project", 0x19dff, Width::byte, project);
        set(memory, "selector-id", address, Width::byte, project);
        set(memory, "selector-progress", address + 2U, Width::byte, 95);
        set(memory, "selector-required", address + 3U, Width::byte, 1);
        set(memory, "selector-effort", address + 0x24U, Width::word, 0x10fa);
        set(memory, "selector-team", 0x19dfc, Width::word, 1);
        set(memory, "selector-kind", 0x197c2, Width::byte, 2);
        set(memory, "selector-rate", 0x197c4, Width::byte, 200);
        if (project == 25) set(memory, "selector-active", 0x1a176, Width::byte, 0);
        const auto status = advance_deuteros_amiga_research_turn_status(1, 2, memory);
        const auto special = advance_deuteros_research_project_special(1, 2, status, memory);
        const auto prefix = advance_deuteros_research_special_service_prefix(special, memory);
        DeuterosAmigaGraphicsEonCheckpoint graphics;
        graphics.generation = 1; graphics.library_token = 0x1000; graphics.display_base = 0x8ab00;
        graphics.display_byte_count = 0x7d00;
        set(memory, "selector-library", 0x12fec, Width::longword, graphics.library_token);
        set(memory, "selector-display", 0x1f168, Width::longword, graphics.display_base);
        NativeRuntimeEffectBatch display{"selector-test-display", true, {}};
        for (std::uint32_t i = 0; i < 0x7d00; ++i)
            display.effects.push_back({i + 1U, {NativeRuntimeAddressSpace::linear, std::nullopt, graphics.display_base + i},
                Width::byte, NativeRuntimeByteOrder::big_endian, 0});
        assert(memory.apply(display).accepted);
        for (unsigned i = 0; i < 8; ++i) set(memory, "selector-shadow-" + std::to_string(i),
            0x1ed24U + i * 2U, Width::word, 0x123);
        const auto panel = advance_deuteros_research_special_panel(prefix, graphics, memory);
        const auto palette = advance_deuteros_research_special_palette(panel, graphics, memory);
        assert(palette.accepted);
        set(memory, "selector-pointer", 0x21522, Width::longword, 0x13122);
        set(memory, "selector-clear", 0x20a0e, Width::byte, 0);
        for (const auto word : {0U, 1U, 0x40U}) {
            auto next = memory;
            set(next, "selector-word", 0x1305c, Width::word, word);
            auto invalid = next;
            set(invalid, "selector-branch-set", 0x20a0e, Width::byte, 1);
            const auto before = invalid.revision();
            assert(!advance_deuteros_research_special_selector(palette, graphics, invalid).accepted
                && invalid.revision() == before);
            auto corrupt = next;
            set(corrupt, "selector-corrupt", 0x20bf2, Width::byte, *read(corrupt, 0x20bf2, 1) ^ 1U);
            const auto corrupt_before = corrupt.revision();
            assert(!advance_deuteros_research_special_selector(palette, graphics, corrupt).accepted
                && corrupt.revision() == corrupt_before);
            const auto result = advance_deuteros_research_special_selector(palette, graphics, next);
            if (!result.accepted) throw std::runtime_error(result.error);
            const auto descriptor = word == 1 ? 0xb0U : 0xbdU;
            assert(result.project == project && result.display_pending == (project == 25)
                && result.selector.eon_selected && result.selector.saved_word == word
                && result.selector.descriptor == descriptor && result.selector.stop_before_address == 0x20c26
                && read(next, 0x13122, 4) == 0x1305c && read(next, 0x222ae, 4) == 0x21522
                && read(next, 0x1f96c, 4) == 0x1f964 && read(next, 0x417a2, 2) == descriptor
                && read(next, 0x1305c, 2) == word);
        }
    }
}
} // namespace eon::test
