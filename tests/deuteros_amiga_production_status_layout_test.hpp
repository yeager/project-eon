#pragma once

#include "engine/deuteros_amiga_production_status_layout_eon.hpp"
#include "deuteros_amiga_production_status_layout_graphics_test.hpp"
#include <cassert>

inline void test_deuteros_amiga_production_status_layout_live(
    const eon::DeuterosAmigaProductionStatusLayoutEon& layout,
    const eon::NativeRuntimeMemoryCheckpoint& memory) {
    using namespace eon;
    assert(layout.accepted && layout.eon_applied && !layout.original_execution_observed
        && layout.status_pointer == 0x19dc6 && layout.descriptor == 0x41652
        && layout.d0 == 0x44 && layout.d1 == 4 && layout.a4 == 0x41654
        && layout.stop_before_address == 0x24d98);
    constexpr std::array<std::uint8_t, 6> expected{0, 0x72, 0, 4, 0, 0x2c};
    std::array<bool, 6> found{};
    for (const auto& cell : memory.initialized_bytes) {
        if (cell.location.address_space != NativeRuntimeAddressSpace::linear) continue;
        const auto address = cell.location.offset;
        if (address < layout.descriptor || address - layout.descriptor >= expected.size()) continue;
        const auto index = static_cast<std::size_t>(address - layout.descriptor);
        assert(cell.value == expected[index]);
        found[index] = true;
    }
    for (const auto byte : found) assert(byte);
}

// Invoke after the real-media zero-status text and graphics steps.
inline void test_deuteros_amiga_production_status_layout(
    const eon::DeuterosAmigaProductionStatusKnownTextEon& text,
    const eon::DeuterosAmigaProductionStatusGraphicsEon& graphics,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics_checkpoint,
    const eon::NativeRuntimeMemory& live) {
    using namespace eon;
    using namespace deuteros_action_button_detail;
    auto memory = live;
    const auto before = memory.checksum();
    auto invalid = text;
    invalid.d0 = 1;
    assert(!advance_deuteros_amiga_production_status_layout(invalid, graphics, memory).accepted);
    assert(memory.checksum() == before);
    auto damaged = memory;
    const auto opcode = read(damaged, 0x24d0c, 1);
    if (!opcode) throw std::runtime_error("Production layout caller is unowned");
    const auto changed = damaged.apply({"test-production-layout-corrupt", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x24d0c}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::big_endian, *opcode ^ 1U}}});
    if (!changed.accepted) throw std::runtime_error(changed.error);
    const auto damaged_before = damaged.checksum();
    assert(!advance_deuteros_amiga_production_status_layout(text, graphics, damaged).accepted);
    assert(damaged.checksum() == damaged_before);
    const auto progress = read(memory, 0x19dc8, 1);
    if (!progress) throw std::runtime_error("Production layout progress is unowned");
    const auto result = advance_deuteros_amiga_production_status_layout(text, graphics, memory);
    if (!result.accepted) throw std::runtime_error("Production layout fixture: " + result.error);
    assert(result.eon_applied && !result.original_execution_observed
        && result.status_pointer == 0x19dc6 && result.progress == *progress
        && result.descriptor == 0x41652 && result.d0 == 0x44 && result.d1 == 4
        && result.d2_low == *progress && result.a4 == 0x41654 && result.stop_before_address == 0x24d98);
    assert(read(memory, 0x41652, 2) == 0x72 && read(memory, 0x41654, 4) == 0x0004002c);
    test_deuteros_amiga_production_status_layout_graphics(result,
        // The layout test uses the same owned display checkpoint as its caller.
        graphics_checkpoint, memory);
    const auto after = memory.checksum();
    assert(!advance_deuteros_amiga_production_status_layout(text, graphics, memory).accepted);
    assert(memory.checksum() == after && live.checksum() == before);
}
