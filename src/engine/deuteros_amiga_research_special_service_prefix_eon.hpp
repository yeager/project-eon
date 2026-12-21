#pragma once

#include "engine/deuteros_amiga_research_project_special_eon.hpp"

namespace eon {

struct DeuterosResearchSpecialServicePrefixEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint32_t project = 0, message = 0, stop_before_address = 0;
    bool display_pending = false;
};

// $37dee calls $37e04 and $37dae. Admit their local state writes only
// through the first separate $2daa4 service call. The later text and mouse
// waits remain unobserved, including the additional project-25 display.
[[nodiscard]] inline DeuterosResearchSpecialServicePrefixEon
advance_deuteros_research_special_service_prefix(
    const DeuterosResearchProjectSpecialEon& special, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    DeuterosResearchSpecialServicePrefixEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    const auto selected = read(memory, 0x19dff, 1);
    const auto technology = read(memory, 0x19dfc, 2);
    if (!special.accepted || special.original_execution_observed || special.completion.accepted
        || special.stop_before_address != 0x37dee
        || (special.project != 13 && special.project != 25) || selected != special.project
        || special.message != (special.project == 13 ? 7U : 3U)
        || special.display_pending != (special.project == 25)
        || !technology || !*technology || *technology > 170
        || !matches(memory, 0x37dee, 0x38, "d62bd774e27d32bd683f9f307ab3649b70a1e65b372674b1e1dda84edf57f597")
        || !matches(memory, 0x37dae, 0x18, "a5e908459ff8b69995417a8dd3f791967c7d3ae1a5e4abf22b2301beead5d14d")
        || !matches(memory, 0x37dc6, 6, "dd935d9e6aa3586db51c73fb4bafc73cd40917eef9b82f937af38b3a100e9154"))
        return reject("Deuteros special Research service lacks its owned caller or source");
    const auto project_address = 0x19e54U + (special.project - 1U) * 0x28U;
    const auto progress = read(memory, project_address + 2U, 1);
    const auto first_target = 0x19e54U + (special.project == 13 ? 29U : 20U) * 0x28U + 2U;
    const auto target_progress = read(memory, first_target, 1);
    if (read(memory, project_address, 1) != special.project || !progress || *progress < 100 || *progress > 110
        || !target_progress || !*target_progress)
        return reject("Deuteros special Research service has no completed project or activated target");
    if (special.project == 25 && !read(memory, 0x19e54U + 28U * 0x28U + 2U, 1).value_or(0))
        return reject("Deuteros special Research second target is unowned or inactive");

    NativeRuntimeEffectBatch batch{"deuteros-research-special-service-prefix-"
        + std::to_string(memory.revision()), true, {}};
    const auto add = [&batch](std::uint32_t at, Width width, std::uint32_t value) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x1c168, Width::word, special.message);
    add(0x1c16a, Width::longword, 0);
    add(0x1be86, Width::byte, 9);
    add(0x222b2, Width::longword, 0);
    add(0x22d34, Width::word, 0x13);
    const auto applied = memory.apply(batch);
    if (!applied.accepted) return reject(applied.error);
    result.project = special.project; result.message = special.message;
    result.display_pending = special.display_pending;
    result.stop_before_address = 0x37dc6; result.accepted = true;
    return result;
}

} // namespace eon
