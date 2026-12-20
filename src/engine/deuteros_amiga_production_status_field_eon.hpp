#pragma once

#include "engine/deuteros_amiga_production_status_return_eon.hpp"

namespace eon {

// $24cda restores the record pointer. The byte at +3 selects an indexed
// text stream rather than a decimal formatter. Resolve the first call only.
[[nodiscard]] inline DeuterosAmigaProductionStatusFieldEon
advance_deuteros_amiga_production_status_field(const DeuterosAmigaProductionStatusPrefixEon& prefix,
    const DeuterosAmigaProductionStatusReturnEon& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaProductionStatusFieldEon result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!prefix.accepted || !prefix.eon_resolved || prefix.original_execution_observed
        || prefix.boundary != DeuterosAmigaProductionStatusBoundaryEon::first_color
        || prefix.status_pointer != 0x19dc6 || !previous.accepted || !previous.eon_resolved
        || previous.original_execution_observed || previous.stop_before_address != 0x24cda
        || !previous.rendered_records || !previous.generation || previous.generation != graphics.generation
        || prefix.generation != previous.generation || !previous.selection_sequence
        || prefix.selection_sequence != previous.selection_sequence || !previous.host_event_count
        || prefix.host_event_count != previous.host_event_count
        || read(memory, 0x1f974, 4) != previous.last_cursor_after
        || read(memory, 0x19d1e, 4) != prefix.status_pointer
        || read(memory, 0x1f97c, 4) != 0x1c482
        || !matches(memory, 0x24cda, 0x32, "bf4749ba4f02f98d5845e897cbccf3b015886d05cdce7354d79aecd39972c5df")
        || !matches(memory, 0x1fb9a, 0x18, "173ecec3e880b6b6d9022567622548e25629dd23d671f6f8f9e46fe700edcbbb"))
        return reject("Deuteros Production status field lacks its owned caller or state");
    const auto value = read(memory, prefix.status_pointer + 3U, 1);
    if (!value) return reject("Deuteros Production status field value is unowned");
    // Nonzero values call index $79 first. Zero skips directly to $100.
    const auto index = *value ? 0x79U : 0x100U;
    const auto word = read(memory, 0x1c482U + index * 2U, 2);
    if (!word) return reject("Deuteros Production status field table is unowned");
    const auto displacement = *word & 0x8000U ? static_cast<std::int32_t>(*word) - 0x10000
                                               : static_cast<std::int32_t>(*word);
    const auto target = static_cast<std::int64_t>(0x1c482) + displacement;
    if (target < 0x13000 || target >= 0x7fa00 || !read(memory, static_cast<std::uint32_t>(target), 1))
        return reject("Deuteros Production status field stream is outside owned memory");
    result.generation = previous.generation;
    result.selection_sequence = previous.selection_sequence;
    result.host_event_count = previous.host_event_count;
    result.record = prefix.status_pointer;
    result.value = *value;
    result.table_index = index;
    result.stream = static_cast<std::uint32_t>(target);
    result.stop_before_address = *value ? 0x24ce6U : 0x24cf6U;
    result.eon_resolved = result.accepted = true;
    return result;
}

} // namespace eon
