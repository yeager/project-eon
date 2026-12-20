#pragma once

#include "engine/deuteros_amiga_callback_action_wait_eon.hpp"
#include "engine/deuteros_amiga_production_status_progress_layout_graphics_eon.hpp"
#include "engine/deuteros_amiga_production_status_layout_return_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_amiga_production_status_progress_layout_graphics(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    constexpr std::array<std::uint32_t, 3> addresses{0x6f534, 0x6f6b0, 0x6fa02};
    constexpr std::array<std::string_view, 3> hashes{
        "ce983dd44149f534b07bc9a152bae90fc06cda7c753fed355e363476e5b89aac",
        "fca9f1baeaf751d4c1cf75e255536e0dd7608cb2008f3a690f09e8499561882d",
        "5820faf07fd662c6d1a5fbc0ab343533d148fe30356e13997bbdf6015a7ee232"};
    for (std::uint32_t progress = 1; progress <= 3; ++progress) {
        auto memory = original;
        NativeRuntimeEffectBatch setup{"progress-layout-graphics-fixture", true, {}};
        const auto add = [&setup](std::uint32_t at, Width width, std::uint32_t value) {
            setup.effects.push_back({setup.effects.size() + 1U,
                {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
                NativeRuntimeByteOrder::big_endian, value});
        };
        add(0x1f168, Width::longword, 0x50000);
        add(0x19d1e, Width::longword, 0x19dc6);
        add(0x19dc6, Width::word, 1);
        add(0x1f98e, Width::byte, 0);
        add(0x41652, Width::word, 0x6e + progress); add(0x41654, Width::longword, 0x0004002c);
        add(0x41658, Width::longword, 0); add(0x4165c, Width::word, 0x1f3e); add(0x4165e, Width::word, 0x28);
        assert(memory.apply(setup).accepted);
        DeuterosAmigaGraphicsEonCheckpoint display;
        display.generation = 1; display.display_base = 0x50000; display.display_byte_count = 0x7d00;
        DeuterosAmigaProductionStatusLayoutEon layout;
        layout.accepted = layout.eon_applied = true;
        layout.generation = layout.selection_sequence = layout.host_event_count = 1;
        layout.descriptor = 0x41652; layout.d0 = 0x44; layout.d1 = 4; layout.a4 = 0x41654;
        layout.progress = progress; layout.stop_before_address = 0x24d98;
        auto damaged = memory;
        const auto byte = read(damaged, addresses[progress - 1U], 1);
        assert(byte && damaged.apply({"progress-layout-damaged", true, {{1,
            {NativeRuntimeAddressSpace::linear, std::nullopt, addresses[progress - 1U]}, Width::byte,
            NativeRuntimeByteOrder::big_endian, *byte ^ 1U}}}).accepted);
        const auto checksum = damaged.checksum();
        assert(!advance_deuteros_amiga_production_status_progress_layout_graphics(layout, display, damaged).accepted
            && damaged.checksum() == checksum);
        const auto result = advance_deuteros_amiga_production_status_progress_layout_graphics(layout, display, memory);
        if (!result.accepted) throw std::runtime_error("Production progress layout graphics: " + result.error);
        assert(result.source == addresses[progress - 1U] && result.copied_bytes == 1536
            && result.destination == 0x506e8 && result.stop_before_address == 0x24d9e);
        std::vector<std::uint8_t> pixels;
        for (std::uint32_t plane = 0; plane < 4; ++plane)
            for (std::uint32_t row = 0; row < 48; ++row)
                for (std::uint32_t col = 0; col < 8; ++col) {
                    const auto byte = read(memory, 0x506e8 + plane * 0x1f40 + row * 0x28 + col, 1);
                    assert(byte); pixels.push_back(static_cast<std::uint8_t>(*byte));
                }
        assert(to_hex(sha256(pixels)) == hashes[progress - 1U]);
        const auto returned = advance_deuteros_amiga_production_status_layout_return(result, display, memory);
        assert(returned.accepted && returned.branch == DeuterosAmigaProductionStatusLayoutBranchEon::indexed
            && returned.stop_before_address == 0x24dd0 && returned.descriptor == 0x197c2);
    }
}
} // namespace eon::test
