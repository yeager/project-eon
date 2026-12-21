#pragma once

#include "engine/deuteros_amiga_research_special_descriptor_eon.hpp"
#include "deuteros_amiga_research_special_copy_loop_test.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_research_special_descriptor(const NativeRuntimeMemory& original, bool check_copy = false,
    bool check_post_copy = false, bool check_return = false) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    const auto set = [](NativeRuntimeMemory& memory, std::string id, std::uint32_t at, Width width, std::uint32_t value) {
        assert(memory.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    for (unsigned project : {13U, 25U}) {
        auto memory = original;
        const auto address = 0x19e54U + (project - 1U) * 0x28U;
        set(memory, "descriptor-project", 0x19dff, Width::byte, project);
        set(memory, "descriptor-id", address, Width::byte, project);
        set(memory, "descriptor-progress", address + 2U, Width::byte, 95);
        set(memory, "descriptor-required", address + 3U, Width::byte, 1);
        set(memory, "descriptor-effort", address + 0x24U, Width::word, 0x10fa);
        set(memory, "descriptor-team", 0x19dfc, Width::word, 1);
        set(memory, "descriptor-kind", 0x197c2, Width::byte, 2);
        set(memory, "descriptor-rate", 0x197c4, Width::byte, 200);
        if (project == 25) set(memory, "descriptor-active", 0x1a176, Width::byte, 0);
        const auto status = advance_deuteros_amiga_research_turn_status(1, 2, memory);
        const auto special = advance_deuteros_research_project_special(1, 2, status, memory);
        const auto prefix = advance_deuteros_research_special_service_prefix(special, memory);
        DeuterosAmigaGraphicsEonCheckpoint graphics;
        graphics.generation = 1; graphics.library_token = 0x1000; graphics.display_base = 0x8ab00;
        graphics.display_byte_count = 0x7d00;
        set(memory, "descriptor-library", 0x12fec, Width::longword, graphics.library_token);
        set(memory, "descriptor-display", 0x1f168, Width::longword, graphics.display_base);
        NativeRuntimeEffectBatch display{"descriptor-test-display", true, {}};
        for (std::uint32_t i = 0; i < 0x7d00; ++i)
            display.effects.push_back({i + 1U, {NativeRuntimeAddressSpace::linear, std::nullopt, graphics.display_base + i},
                Width::byte, NativeRuntimeByteOrder::big_endian, 0});
        assert(memory.apply(display).accepted);
        for (unsigned i = 0; i < 8; ++i) set(memory, "descriptor-shadow-" + std::to_string(i),
            0x1ed24U + i * 2U, Width::word, 0x123);
        const auto panel = advance_deuteros_research_special_panel(prefix, graphics, memory);
        const auto palette = advance_deuteros_research_special_palette(panel, graphics, memory);
        set(memory, "descriptor-pointer", 0x21522, Width::longword, 0x13122);
        set(memory, "descriptor-clear", 0x20a0e, Width::byte, 0);
        set(memory, "descriptor-word", 0x1305c, Width::word, 0);
        const auto selector = advance_deuteros_research_special_selector(palette, graphics, memory);
        assert(selector.accepted);
        auto corrupt = memory;
        set(corrupt, "descriptor-corrupt", 0x76e24, Width::byte, 0xff);
        const auto before = corrupt.revision();
        assert(!decode_deuteros_research_special_descriptor(selector, graphics, corrupt).accepted
            && corrupt.revision() == before);
        const auto result = decode_deuteros_research_special_descriptor(selector, graphics, memory);
        if (!result.accepted) throw std::runtime_error(result.error);
        assert(result.checkpoint.eon_decoded && result.checkpoint.source == 0x76e24
            && result.checkpoint.source_cursor == 0x76e2a && result.checkpoint.output_bytes == 384
            && result.checkpoint.stop_before_address == 0x20c2c && read(memory, 0x410ca, 2) == 0x8010);
        if (check_copy) check_deuteros_research_special_copy_loop(selector, result.checkpoint, graphics, memory, check_post_copy, check_return);
    }
}
} // namespace eon::test
