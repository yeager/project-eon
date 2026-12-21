#pragma once

#include "engine/deuteros_amiga_production_status_position_return_eon.hpp"

namespace eon {

// $24cec selects the next indexed stream. Resolve the pointer without
// interpreting its contents or issuing the text service call.
[[nodiscard]] inline DeuterosAmigaProductionStatusNextFieldEon
advance_deuteros_amiga_production_status_next_field(const DeuterosAmigaProductionStatusPositionReturnEon& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaProductionStatusNextFieldEon result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    const std::uint32_t stream_address = read(memory, 0x1c5da, 2) == 0x0d22 ? 0x1cee9U : 0x1ce24U;
    if (!previous.accepted || !previous.eon_applied || previous.original_execution_observed
        || !previous.generation || previous.generation != graphics.generation || !previous.selection_sequence
        || !previous.host_event_count || previous.stop_before_address != 0x24cec || previous.stream_next != stream_address + 21U
        || read(memory, 0x1f974, 4) != previous.cursor || read(memory, 0x19d1e, 4) != 0x19dc6
        || read(memory, 0x1f97c, 4) != 0x1c482 || read(memory, 0x1f168, 4) != graphics.display_base
        || !matches(memory, 0x24cec, 0x10, "b9732d0c39ae4fdb26de311f3ad8032d7dd4860a4b71b30e6c8f49a17c0f07f3")
        || !matches(memory, 0x1fb9a, 0x18, "173ecec3e880b6b6d9022567622548e25629dd23d671f6f8f9e46fe700edcbbb"))
        return reject("Deuteros Production next field lacks its owned caller or state");
    const auto value = read(memory, 0x19dc9, 1);
    if (!value) return reject("Deuteros Production next field value is unowned");
    const auto index = 0x100U + *value;
    const auto word = read(memory, 0x1c482U + index * 2U, 2);
    if (!word) return reject("Deuteros Production next field table is unowned");
    const auto displacement = *word & 0x8000U ? static_cast<std::int32_t>(*word) - 0x10000
                                               : static_cast<std::int32_t>(*word);
    const auto target = static_cast<std::int64_t>(0x1c482) + displacement;
    if (target < 0x13000 || target >= 0x7fa00)
        return reject("Deuteros Production next field stream is outside the title stage");
    result.generation = previous.generation;
    result.selection_sequence = previous.selection_sequence;
    result.host_event_count = previous.host_event_count;
    result.table_index = index;
    result.stream = static_cast<std::uint32_t>(target);
    result.stop_before_address = 0x24cf6;
    result.eon_resolved = result.accepted = true;
    return result;
}

} // namespace eon
