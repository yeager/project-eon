#pragma once

#include "engine/deuteros_amiga_title_clock_delivery_eon.hpp"

#include <cassert>

namespace eon::test {
// Synthetic clock edge states on a private copy of admitted source memory.
// The caller supplies code and owned bytes from the real title fixture.
inline void check_deuteros_amiga_title_clock_prefix(const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    const auto seed = [](NativeRuntimeMemory& next, std::uint32_t tick, std::uint32_t pause) {
        return next.apply({"test-clock-edge-" + std::to_string(tick) + "-" + std::to_string(pause), true, {
            {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x13788},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, tick},
            {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1378a},
                MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, 17},
            {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x40410},
                MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, 0xfffffffeU},
            {4, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x202c6},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, pause},
            {5, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x202c8},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 0}}}).accepted;
    };
    for (const auto tick : {0U, 196U, 199U}) {
        for (const auto pause : {0U, 1U}) {
            auto next = memory;
            assert(seed(next, tick, pause));
            const auto counter = advance_deuteros_amiga_title_vblank_counter(1, 1, next);
            assert(counter.accepted);
            const auto before = next.checksum();
            assert(!advance_deuteros_amiga_title_clock_prefix(1, 1, counter, 0, next).accepted);
            assert(next.checksum() == before);
            const auto result = advance_deuteros_amiga_title_clock_prefix(1, 1, counter, 0x203a4, next);
            const bool wrap = !pause && tick + 4U >= 200U;
            assert(result.accepted && result.eon_applied && !result.original_execution_observed
                && result.paused == (pause != 0) && result.wrapped == wrap
                && result.ticks_after == (pause ? tick : (tick + 4U) % 200U)
                && result.date_after == (wrap ? 18U : 17U)
                && result.elapsed_after == (pause ? 0xfffffffeU : 2U)
                && result.stop_before_address == 0x203de);
            assert(read(next, 0x13788, 2) == result.ticks_after
                && read(next, 0x1378a, 4) == result.date_after
                && read(next, 0x40410, 4) == result.elapsed_after);
        }
    }
}

// Model the local VBL branch with explicit synthetic service state.
inline void check_deuteros_amiga_title_clock_delivery(const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    for (unsigned phase = 0; phase < 8; ++phase) {
        auto next = memory;
        const auto applied = next.apply({"test-clock-delivery-" + std::to_string(phase), true, {
            {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20294},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 0},
            {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x202ba},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, phase},
            {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x202bc},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 0},
            {4, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1c396},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0},
            {5, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x202c8},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 0}}});
        assert(applied.accepted);
        const auto counter = advance_deuteros_amiga_title_vblank_counter(1, 1, next);
        assert(counter.accepted);
        auto blocked = next;
        assert(blocked.apply({"test-clock-palette-block", true, {{1,
            {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20295},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 1}}}).accepted);
        const auto before = blocked.checksum();
        assert(!advance_deuteros_amiga_title_clock_delivery(1, 1, counter, blocked).accepted);
        assert(blocked.checksum() == before);
        const auto result = advance_deuteros_amiga_title_clock_delivery(1, 1, counter, next);
        assert(result.accepted && read(next, 0x202ba, 1) == ((phase + 1U) & 0xffU));
    }
}
} // namespace eon::test
