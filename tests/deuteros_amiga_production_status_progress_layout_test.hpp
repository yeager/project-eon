#pragma once

#include "engine/deuteros_amiga_production_status_progress_layout_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_amiga_production_status_progress_layout(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    auto memory = original;
    const auto set = [](NativeRuntimeMemory& target, std::uint32_t at, MemoryTransferElementWidth width,
                        std::uint32_t value) {
        assert(target.apply({"progress-layout-fixture-" + std::to_string(at) + "-" + std::to_string(value), true,
            {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
                NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    using Width = MemoryTransferElementWidth;
    set(memory, 0x12fe0, Width::longword, 0);
    set(memory, 0x19d1e, Width::longword, 0x19dc6);
    set(memory, 0x19dc8, Width::byte, 3);
    set(memory, 0x19dc9, Width::byte, 1);
    set(memory, 0x1f974, Width::longword, 0x90010);
    DeuterosAmigaProductionStatusKnownTextEon text;
    text.accepted = text.eon_rendered = true; text.generation = text.selection_sequence = text.host_event_count = 1;
    text.stop_before_address = 0x24d06; text.d0 = 1; text.d1 = 0x881; text.call_target = 0x41966;
    text.cursor_after = 0x90010;
    DeuterosAmigaProductionStatusGraphicsEon graphics;
    graphics.accepted = graphics.eon_rendered = true;
    graphics.generation = graphics.selection_sequence = graphics.host_event_count = 1;
    graphics.stop_before_address = 0x24d0c; graphics.source = 0x6c762; graphics.copied_bytes = 1104;
    auto damaged = memory;
    set(damaged, 0x24d0c, Width::byte, *read(damaged, 0x24d0c, 1) ^ 1U);
    const auto checksum = damaged.checksum();
    assert(!advance_deuteros_amiga_production_status_progress_layout(text, graphics, damaged).accepted
        && damaged.checksum() == checksum);
    auto alternate = memory;
    set(alternate, 0x12fe0, Width::longword, 0x10000);
    assert(!advance_deuteros_amiga_production_status_progress_layout(text, graphics, alternate).accepted);
    const auto layout = advance_deuteros_amiga_production_status_progress_layout(text, graphics, memory);
    assert(layout.accepted && layout.progress == 3 && layout.stop_before_address == 0x24d98
        && read(memory, 0x41652, 2) == 0x71 && read(memory, 0x41654, 4) == 0x0004002c);
}
} // namespace eon::test
