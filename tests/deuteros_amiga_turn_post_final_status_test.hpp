#pragma once

#include "engine/deuteros_amiga_turn_post_final_status_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_turn_post_final_status(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    const auto set = [](NativeRuntimeMemory& target, std::string id, std::uint32_t at, Width width, std::uint32_t value) {
        assert(target.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    auto memory = original;
    for (unsigned i = 0; i < 16; ++i)
        set(memory, "post-final-kind-" + std::to_string(i), 0x1bc69U + i * 0x22U, Width::byte, 0);
    set(memory, "post-final-first", 0x1a354, Width::word, 0);
    set(memory, "post-final-counter", 0x1bf32, Width::word, 0);
    set(memory, "post-final-pointer", 0x21130, Width::longword, 0);
    set(memory, "post-final-flag", 0x1c372, Width::byte, 0);
    set(memory, "post-final-busy", 0x38cba, Width::byte, 0);
    set(memory, "post-final-delay", 0x1c392, Width::byte, 1);
    DeuterosTurnFinalStatusScanEon scan;
    scan.accepted = true; scan.index = 16; scan.record_address = 0x1be86; scan.stop_before_address = 0x23af6;
    auto active = memory;
    set(active, "post-final-active", 0x1a354, Width::word, 15);
    set(active, "post-final-phase", 0x36848, Width::byte, 1);
    set(active, "post-final-earth-input-a", 0x19d90, Width::word, 2);
    set(active, "post-final-earth-input-b", 0x19d94, Width::word, 2);
    set(active, "post-final-earth-stock", 0x19da2, Width::word, 0);
    const auto boundary = advance_deuteros_turn_post_final_status(scan, active);
    assert(boundary.accepted && boundary.stop_before_address == 0x35e02
        && read(active, 0x36848, 1) == 2 && read(active, 0x19da2, 2) == 3
        && read(active, 0x19d90, 2) == 0 && read(active, 0x19d94, 2) == 0);
    auto damaged_production = memory;
    set(damaged_production, "post-final-damaged-production", 0x1a354, Width::word, 15);
    set(damaged_production, "post-final-damaged-production-code", 0x36858, Width::byte,
        *read(damaged_production, 0x36858, 1) ^ 1U);
    const auto revision = damaged_production.revision();
    assert(!advance_deuteros_turn_post_final_status(scan, damaged_production).accepted
        && damaged_production.revision() == revision);
    const auto continued = advance_deuteros_turn_post_final_status(scan, memory);
    assert(continued.accepted && continued.stop_before_address == 0x35e02
        && read(memory, 0x1c392, 1) == 0 && read(memory, 0x21130, 4) == 0);
    auto stale = memory;
    set(stale, "post-final-stale", 0x1bc69, Width::byte, 1);
    assert(!advance_deuteros_turn_post_final_status(scan, stale).accepted);
    auto damaged = memory;
    set(damaged, "post-final-damaged", 0x23d02, Width::byte, *read(damaged, 0x23d02, 1) ^ 1U);
    assert(!advance_deuteros_turn_post_final_status(scan, damaged).accepted);
}
} // namespace eon::test
