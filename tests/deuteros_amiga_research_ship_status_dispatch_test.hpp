#pragma once

#include "engine/deuteros_amiga_research_ship_status_dispatch_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_research_ship_status_dispatch(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    const auto set = [](NativeRuntimeMemory& target, std::string id, std::uint32_t at, Width width, std::uint32_t value) {
        assert(target.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    const auto setup = [&](unsigned index, unsigned progress) {
        auto memory = original;
        set(memory, "dispatch-mode", 0x232de, Width::byte, 1);
        set(memory, "dispatch-word", 0x13810, Width::word, 0x8000U | index);
        set(memory, "dispatch-stage", 0x13813, Width::byte, 0);
        set(memory, "dispatch-flags", 0x13901, Width::byte, 0);
        for (unsigned i = 0; i < 32; ++i)
            set(memory, "dispatch-empty-" + std::to_string(i), 0x13816 + i, Width::byte, 0);
        set(memory, "dispatch-entry", 0x13816 + index, Width::byte, 1);
        set(memory, "dispatch-progress", 0x13810 + 0x26, Width::byte, progress);
        DeuterosResearchShipStatusScanEon scan;
        scan.accepted = scan.entry_found = true; scan.generation = 1; scan.pulse = 2;
        scan.entry_index = index; scan.entry_value = 1; scan.stop_before_address = 0x23522;
        return std::pair{std::move(memory), scan};
    };
    auto [clear_memory, clear_scan] = setup(0x10, 0);
    const auto clear = advance_deuteros_research_ship_status_dispatch(clear_scan, clear_memory);
    assert(clear.accepted && clear.stop_before_address == 0x2363c
        && read(clear_memory, 0x13810, 2) == 0x8011 && read(clear_memory, 0x13826, 1) == 0);
    assert(advance_deuteros_research_ship_scan_resume(clear, clear_memory).accepted);
    auto [ordinary_memory, ordinary_scan] = setup(0, 0x50);
    set(ordinary_memory, "dispatch-stage-value", 0x19e54, Width::byte, 3);
    set(ordinary_memory, "dispatch-value", 0x19e78, Width::word, 0x1234);
    const auto ordinary = advance_deuteros_research_ship_status_dispatch(ordinary_scan, ordinary_memory);
    assert(ordinary.accepted && ordinary.stop_before_address == 0x2363c
        && read(ordinary_memory, 0x13812, 1) == 5 && read(ordinary_memory, 0x13813, 1) == 3
        && read(ordinary_memory, 0x13814, 1) == 0x34);
    auto [zero_memory, zero_scan] = setup(0, 0);
    const auto zero = advance_deuteros_research_ship_status_dispatch(zero_scan, zero_memory);
    assert(zero.accepted && zero.stop_before_address == 0x235ae
        && !advance_deuteros_research_ship_scan_resume(zero, zero_memory).accepted);
    auto [special_memory, special_scan] = setup(0x12, 0);
    const auto special = advance_deuteros_research_ship_status_dispatch(special_scan, special_memory);
    assert(special.accepted && special.stop_before_address == 0x23558);
    auto [bad_memory, bad_scan] = setup(0, 0);
    set(bad_memory, "dispatch-corrupt", 0x23522, Width::byte, *read(bad_memory, 0x23522, 1) ^ 1U);
    assert(!advance_deuteros_research_ship_status_dispatch(bad_scan, bad_memory).accepted);
}
} // namespace eon::test
