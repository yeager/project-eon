#pragma once

#include "engine/deuteros_amiga_research_disk_load_eon.hpp"

namespace eon {

struct DeuterosResearchReportIndexEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint32_t project = 0, heading_index = 0, report_index = 0;
    std::uint32_t heading_pointer = 0, report_pointer = 0, stop_before_address = 0;
};

// Resolve the two calls independently. The heading uses the global text
// table; the report uses the offset table loaded from the data disk.
// Text rendering and the interactive continuation remain separate services.
[[nodiscard]] inline DeuterosResearchReportIndexEon
resolve_deuteros_research_report_indices(const DeuterosResearchDiskLoadEon& load,
    const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosResearchReportIndexEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    if (!load.accepted || !load.eon_read_completed || load.original_execution_observed
        || (load.project != 13 && load.project != 25) || load.stop_before_address != 0x37e20
        || load.next_call_target != 0x1fbb2 || load.next_call_return != 0x37e26
        || load.destination != 0x29540 || load.byte_count != 0x2c00
        || !matches(memory, 0x1fbb2, 0x1c, "622090f4f52fab3870d874c99e11bcf35009c9800965391929d2f0856515293c"))
        return reject("Deuteros Research report index lacks its owned caller or text service");
    const auto table = read(memory, 0x1f97c, 4);
    const auto report = read(memory, 0x19dfc, 2);
    if (!table || !*table || !report || (*report != 3 && *report != 7))
        return reject("Deuteros Research report index is unsupported");
    const auto signed_word = [](std::uint32_t word) -> std::int32_t {
        return word & 0x8000U ? static_cast<std::int32_t>(word) - 0x10000 : static_cast<std::int32_t>(word);
    };
    const auto heading_offset = read(memory, *table + 0x300U, 2);
    const auto report_offset = read(memory, 0x29540U + *report * 2U, 2);
    if (!heading_offset || !report_offset)
        return reject("Deuteros Research report offset is unowned");
    const auto heading_ptr = static_cast<std::int64_t>(*table) + signed_word(*heading_offset);
    const auto report_ptr = 0x29540 + signed_word(*report_offset);
    if (heading_ptr < 0 || heading_ptr >= 0x1000000 || report_ptr < 0x29540 || report_ptr >= 0x2c140
        || !read(memory, static_cast<std::uint32_t>(heading_ptr), 1)
        || !read(memory, static_cast<std::uint32_t>(report_ptr), 1))
        return reject("Deuteros Research report text pointer is outside owned memory");
    result.project = load.project;
    result.heading_index = 0x180;
    result.report_index = *report;
    result.heading_pointer = static_cast<std::uint32_t>(heading_ptr);
    result.report_pointer = static_cast<std::uint32_t>(report_ptr);
    result.stop_before_address = 0x37e20;
    result.accepted = true;
    return result;
}

} // namespace eon
