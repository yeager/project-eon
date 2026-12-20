#pragma once

#include "engine/deuteros_amiga_turn_secondary_status_scan_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_turn_secondary_status_scan(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    auto memory = original;
    NativeRuntimeEffectBatch setup{"secondary-status-scan-fixture", true, {}};
    const auto clear = [&setup](std::uint32_t address) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::big_endian, 0});
    };
    for (unsigned i = 0; i < 98; ++i) clear(0x1a379U + i * 0x18U);
    for (unsigned i = 0; i < 144; ++i) clear(0x1aca9U + i * 0x1cU);
    assert(memory.apply(setup).accepted);
    const auto first = deuteros_turn_next_status_detail::scan(memory);
    assert(first.accepted && !first.record_found && first.stop_before_address == 0x238e0);
    const auto revision = memory.revision();
    const auto empty = advance_deuteros_turn_secondary_status_scan(first, memory);
    assert(empty.accepted && !empty.record_found && empty.index == 144
        && empty.record_address == 0x1bc66 && empty.stop_before_address == 0x23990
        && memory.revision() == revision);
    assert(memory.apply({"secondary-status-active", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1aca9 + 2 * 0x1c},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 1}}}).accepted);
    const auto active = advance_deuteros_turn_secondary_status_scan(first, memory);
    assert(active.accepted && active.record_found && active.index == 2 && active.stop_before_address == 0x238f6);
    auto damaged = memory;
    const auto code = read(damaged, 0x238e0, 1);
    assert(code && damaged.apply({"secondary-status-damaged", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x238e0}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::big_endian, *code ^ 1U}}}).accepted);
    assert(!advance_deuteros_turn_secondary_status_scan(first, damaged).accepted);
}
} // namespace eon::test
