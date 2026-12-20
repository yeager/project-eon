#pragma once

#include "engine/deuteros_amiga_earth_city_copy_return_eon.hpp"
#include "engine/deuteros_amiga_nested_title_update_eon.hpp"

namespace eon {

struct DeuterosAmigaEarthCityAfterDescriptorEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaNestedTitleReturnEonCheckpoint returned;
    DeuterosAmigaNestedTitleRecordsEonCheckpoint records;
    DeuterosAmigaNestedTitleUpdateEonCheckpoint update;
};

// The Earth City descriptor returns to $20d18. The caller installs its
// callback and updates the first two local records before the next call.
// The whole sequence is private until every source/state check succeeds.
[[nodiscard]] inline DeuterosAmigaEarthCityAfterDescriptorEonResult
advance_deuteros_amiga_earth_city_after_descriptor(
    const DeuterosAmigaEarthCityAfterCopyEonResult& previous, NativeRuntimeMemory& memory) {
    DeuterosAmigaEarthCityAfterDescriptorEonResult result;
    if (!previous.accepted || !previous.returned.eon_returned || previous.returned.original_execution_observed
        || !previous.palette.eon_load_rgb4 || previous.palette.original_execution_observed
        || !previous.descriptor.eon_decoded || previous.descriptor.original_execution_observed
        || previous.returned.generation != previous.descriptor.generation
        || previous.palette.generation != previous.descriptor.generation
        || previous.descriptor.return_address != 0x20d18) {
        result.error = "Deuteros Earth City continuation lacks its owned descriptor";
        return result;
    }
    constexpr std::string_view scope = "-earth-city";
    auto next = memory;
    const auto returned = advance_deuteros_amiga_nested_title_return(previous.descriptor, next, scope);
    if (!returned.accepted) { result.error = returned.error; return result; }
    const auto records = advance_deuteros_amiga_nested_title_records(returned.checkpoint, next, scope);
    if (!records.accepted) { result.error = records.error; return result; }
    const auto update = advance_deuteros_amiga_nested_title_update(records.checkpoint, next, scope);
    if (!update.accepted) { result.error = update.error; return result; }
    result.returned = returned.checkpoint;
    result.records = records.checkpoint;
    result.update = update.checkpoint;
    memory = std::move(next);
    result.accepted = true;
    return result;
}

} // namespace eon
