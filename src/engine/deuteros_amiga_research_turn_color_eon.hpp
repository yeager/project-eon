#pragma once

#include "engine/deuteros_amiga_research_turn_mode_entry_eon.hpp"

namespace eon {

struct DeuterosResearchTurnColorEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint32_t foreground = 0, background = 0, stop_before_address = 0;
};

// $252ea selects the two live color table entries through $1f9ae.
// The original stack saves are represented by the local values.
[[nodiscard]] inline DeuterosResearchTurnColorEon advance_deuteros_research_turn_color(
    const DeuterosResearchTurnTextPositionEon& position, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosResearchTurnColorEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    if (!position.accepted || position.original_execution_observed || position.stop_before_address != 0x252ea
        || position.coordinate != 0xd27 || position.offset != 0x186d
        || read(memory, 0x1faec, 2) != position.coordinate || read(memory, 0x1f974, 4) != position.cursor
        || !matches(memory, 0x252ea, 0xa, "ee468a148e90ef9bae2257e495f62009e5defa63a597fc80685611bab5490e25")
        || !matches(memory, 0x1f9ae, 0x24, "018a392989b7d394b882876f2083c87992cd352fbd5dcecf267cfda97bdd3c43")
        || !matches(memory, 0x1f9d2, 0x1a, "f488d16abd19300d49deeb62d7d4227c0bdbb1b0d40b7bc305383414f1d195d3"))
        return reject("Deuteros Research turn color lacks its owned caller or source");
    constexpr std::uint32_t background = 0x1f8ec, foreground = 0x1f964;
    if (!memory.read_linear_range(background, 8) || !memory.read_linear_range(foreground, 8))
        return reject("Deuteros Research turn color table is unowned");
    const auto applied = memory.apply({"deuteros-research-turn-color-" + std::to_string(memory.revision()),
        true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f970},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, background},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f96c},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, foreground}}});
    if (!applied.accepted) return reject(applied.error);
    result.background = background; result.foreground = foreground;
    result.stop_before_address = 0x252f4; result.accepted = true;
    return result;
}

} // namespace eon
