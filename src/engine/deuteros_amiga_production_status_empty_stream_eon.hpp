#pragma once

#include "engine/deuteros_amiga_production_status_layout_return_eon.hpp"

namespace eon {

struct DeuterosAmigaProductionStatusEmptyStreamEon {
    bool accepted = false, eon_resolved = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0, host_event_count = 0;
    std::uint32_t table_index = 0, stream = 0, return_address = 0, stop_before_address = 0;
};

// The empty-word branch calls the indexed text service with $4a.
// Resolve its selected-language stream without interpreting or drawing it.
[[nodiscard]] inline DeuterosAmigaProductionStatusEmptyStreamEon
advance_deuteros_amiga_production_status_empty_stream(
    const DeuterosAmigaProductionStatusLayoutReturnEon& previous, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaProductionStatusEmptyStreamEon result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!previous.accepted || !previous.eon_applied || previous.original_execution_observed
        || !previous.generation || !previous.selection_sequence || !previous.host_event_count
        || previous.branch != DeuterosAmigaProductionStatusLayoutBranchEon::empty
        || previous.status_word || previous.stop_before_address != 0x24df4
        || read(memory, 0x19dc6, 2) != 0 || read(memory, 0x1f974, 4) != previous.cursor
        || read(memory, 0x1faec, 2) != 0x1f27 || read(memory, 0x1f970, 4) != 0x1f8ec
        || read(memory, 0x1f96c, 4) != 0x1f964 || read(memory, 0x1f97c, 4) != 0x1c482
        || !matches(memory, 0x24df2, 8, "f040146a8da048547b49b13449429e6db04faec4429ac4ab816d42303e59ebda")
        || !matches(memory, 0x1fb9a, 0x18, "173ecec3e880b6b6d9022567622548e25629dd23d671f6f8f9e46fe700edcbbb"))
        return reject("Deuteros Production empty stream lacks its owned caller or state");
    const auto language = read(memory, 0x1c5da, 2);
    if (!language) return reject("Deuteros Production empty stream language is unowned");
    const bool en = *language == 0x0c33, fr = *language == 0x0d0c, de = *language == 0x0d22;
    if (!en && !fr && !de) return reject("Deuteros Production empty stream language is unsupported");
    const auto entry = read(memory, 0x1c482U + 0x4aU * 2U, 2);
    if (!entry) return reject("Deuteros Production empty stream table is unowned");
    const auto displacement = *entry & 0x8000U ? static_cast<std::int32_t>(*entry) - 0x10000
                                                : static_cast<std::int32_t>(*entry);
    const auto target = static_cast<std::int64_t>(0x1c482) + displacement;
    const auto expected = en ? 0x1cab0U : fr ? 0x1caf8U : 0x1caf3U;
    const auto hash = en ? "559e443c79aaffcfa4fdc6bf3623dd5eb69ab0153896533511de9638e3dee985"
        : fr ? "1923d07a55c3b51386b28eb992b6ea36ac255ef92c6cadf21754ca0ab7c4f6a7"
             : "b3e03e4d213aa524b60f8e06e58afbc8b8fde8f04e9e1b56eaac845824f8fa43";
    if (target != expected || !matches(memory, expected, en ? 9U : 6U, hash))
        return reject("Deuteros Production empty stream source differs");
    result.generation = previous.generation; result.selection_sequence = previous.selection_sequence;
    result.host_event_count = previous.host_event_count; result.table_index = 0x4a;
    result.stream = expected; result.return_address = 0x24dfa; result.stop_before_address = 0x1fa00;
    result.eon_resolved = result.accepted = true;
    return result;
}

} // namespace eon
