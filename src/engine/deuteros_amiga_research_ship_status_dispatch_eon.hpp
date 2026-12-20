#pragma once

#include "engine/deuteros_amiga_research_ship_status_scan_eon.hpp"

namespace eon {

struct DeuterosResearchShipStatusDispatchEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, pulse = 0;
    std::uint32_t ship_index = 0, entry_index = 0, stop_before_address = 0;
};

// $23522 advances the status cursor. The local clear branches return to
// $2363c. Other ordinary entries use the packed status table; a zero
// progress nibble calls a separate service and remains an explicit boundary.
[[nodiscard]] inline DeuterosResearchShipStatusDispatchEon
advance_deuteros_research_ship_status_dispatch(
    const DeuterosResearchShipStatusScanEon& scan, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    DeuterosResearchShipStatusDispatchEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    if (!scan.accepted || scan.original_execution_observed || !scan.entry_found || !scan.generation || !scan.pulse
        || scan.ship_index >= 98 || scan.entry_index >= 32 || !scan.entry_value
        || scan.stop_before_address != 0x23522 || read(memory, 0x232de, 1) != 1
        || !matches(memory, 0x23522, 0x22, "e472885909e2456e7b6353939ffbf016219f737293f6bd84b262b9cd51c7b5ed")
        || !matches(memory, 0x23544, 0x32, "969256c16bf693e68d88b0dd0a269bf3d79f105515931dd7d5bc07e0575b7054"))
        return reject("Deuteros Research ship status dispatch lacks its owned caller or source");
    const auto ship = 0x13810U + scan.ship_index * 0xf6U;
    const auto word = read(memory, ship, 2), stage = read(memory, ship + 3U, 1);
    const auto flags = read(memory, ship + 0xf1U, 1);
    if (!word || !(*word & 0x8000U) || stage != 0 || !flags || (*flags & 0x80U)
        || read(memory, ship + 6U + scan.entry_index, 1) != scan.entry_value)
        return reject("Deuteros Research ship status dispatch lost its record");
    const auto index = scan.entry_index;
    auto next = memory;
    NativeRuntimeEffectBatch batch{"deuteros-research-ship-status-dispatch-" + std::to_string(scan.generation)
        + "-" + std::to_string(scan.pulse) + "-" + std::to_string(scan.ship_index), true, {}};
    const auto add = [&batch](std::uint32_t at, Width width, std::uint32_t value) {
        batch.effects.push_back({batch.effects.size() + 1U, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value});
    };
    add(ship, Width::word, 0x8000U | ((index + 1U) & 31U));
    bool clear = index == 0x10;
    if (index == 0x17) {
        const auto flag = read(memory, ship + 0x36U, 1);
        if (!flag) return reject("Deuteros Research ship status flag is unowned");
        clear = (*flag & 0x40U) != 0;
    }
    std::uint32_t stop = 0x23558;
    if (clear) {
        add(ship + 6U + index, Width::byte, 0);
        add(ship + 3U, Width::byte, 0);
        stop = 0x2363c;
    } else if (index != 0x12) {
        // The special $23558 branch for index $12 remains separate.
        if (!matches(memory, 0x23576, 0x38, "0cd812c6af7a86f1c8083b18e8fa86e4620c1151be6cb2f39a0f3e99b0b50ccb")
            || !matches(memory, 0x235ce, 0x14, "8a4d4b058f981858eff810818ffd4fc8baea521db9ab9e08d5c71e91c3f50249"))
            return reject("Deuteros Research ship status table source differs");
        const auto packed = read(memory, ship + 0x26U + index / 2U, 1);
        if (!packed) return reject("Deuteros Research ship status progress is unowned");
        const auto progress = index & 1U ? *packed & 15U : *packed >> 4U;
        if (!progress) stop = 0x235ae;
        else {
            const auto record = 0x19e54U + index * 0x28U;
            const auto stage_value = read(memory, record, 1), value = read(memory, record + 0x24U, 2);
            if (!stage_value || !value) return reject("Deuteros Research ship status table is unowned");
            add(ship + 3U, Width::byte, *stage_value);
            add(ship + 4U, Width::byte, *value & 0xffU);
            add(ship + 2U, Width::byte, progress);
            stop = 0x2363c;
        }
    }
    const auto applied = next.apply(batch);
    if (!applied.accepted) return reject(applied.error);
    result.generation = scan.generation; result.pulse = scan.pulse; result.ship_index = scan.ship_index;
    result.entry_index = index; result.stop_before_address = stop; result.accepted = true;
    memory = std::move(next);
    return result;
}

[[nodiscard]] inline DeuterosResearchShipScanEon advance_deuteros_research_ship_scan_resume(
    const DeuterosResearchShipStatusDispatchEon& dispatch, NativeRuntimeMemory& memory) {
    if (!dispatch.accepted || dispatch.original_execution_observed || !dispatch.generation || !dispatch.pulse
        || dispatch.ship_index >= 98 || dispatch.stop_before_address != 0x2363c) return {};
    DeuterosResearchShipStatusTickEon returned;
    returned.accepted = true; returned.generation = dispatch.generation; returned.pulse = dispatch.pulse;
    returned.ship_index = dispatch.ship_index; returned.stop_before_address = 0x2363c;
    return advance_deuteros_research_ship_scan_resume(returned, memory);
}

} // namespace eon
