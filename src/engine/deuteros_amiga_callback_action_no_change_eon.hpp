#pragma once

#include "engine/deuteros_amiga_callback_action_resume_eon.hpp"
#include "engine/deuteros_amiga_training_input_wait_eon.hpp"

namespace eon {

// The mode dispatcher returns to $2239e without drawing when both cached
// values already match. Changed modes still require the normal stream path.
struct DeuterosAmigaActionNoChangeModeEon {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, host_event_count = 0;
    std::uint32_t value = 0, detail = 0, stop_before_address = 0;
};

[[nodiscard]] inline DeuterosAmigaActionNoChangeModeEon
advance_deuteros_amiga_action_no_change_mode(const DeuterosAmigaActionResumeEonCheckpoint& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaActionNoChangeModeEon result;
    if (!previous.eon_applied || previous.original_execution_observed
        || previous.original_graphics_return_observed || !previous.generation
        || previous.generation != graphics.generation || !previous.host_event_count
        || previous.stop_before_address != 0x22390 || read(memory, 0x222be, 1) != 0
        || read(memory, 0x1be86, 1) != 1
        || !matches(memory, 0x22390, 0x20, "479838769621748ec45bd2a000947350f2d0bae0fcb21128649a7d48b238f58d")
        || !matches(memory, 0x20aa6, 0x16, "7dfe679963892a22157014066b100aadc35510794cca6b00e09136a42164d4af")
        || !matches(memory, 0x20abc, 0x64, "5c666e06f882d040fba79c0826b87292765d1bdfa00843e5a00e58b98ea948bf")
        || !matches(memory, 0x20b20, 0x1c, "ed9908e32c220dad14925e5ffd9db8d26698dbd8cd741c80abc55b814764e632")
        || !matches(memory, 0x20b3c, 0x24, "c332126a7a908b61e160d3c28a7991b3e00acc64537bc7686b8874ec165ebc05")) {
        result.error = "Deuteros unchanged action mode lacks its owned dispatcher";
        return result;
    }
    const auto value = read(memory, 0x19d48, 1), detail = read(memory, 0x19d1a, 1);
    const auto cached_value = read(memory, 0x1be88, 4), cached_detail = read(memory, 0x1be8c, 4);
    if (!value || !detail || !cached_value || !cached_detail) {
        result.error = "Deuteros unchanged action mode cache is unowned";
        return result;
    }
    result.value = 0x80000000U | *value;
    result.detail = 0xf0U + (*detail == 0 ? 1U + (*value != 0 ? 1U : 0U) : 0U);
    if (*cached_value != result.value || *cached_detail != result.detail) {
        result.error = "Deuteros action mode changed and requires its drawing stream";
        return result;
    }
    result.generation = previous.generation;
    result.host_event_count = previous.host_event_count;
    result.stop_before_address = 0x2239e;
    result.accepted = true;
    return result;
}

[[nodiscard]] inline DeuterosAmigaActionInputReturnEonResult
advance_deuteros_amiga_action_no_change_input(const DeuterosAmigaActionNoChangeModeEon& mode,
    const std::optional<DeuterosAmigaActionInputReturnEonCheckpoint>& waiting,
    std::uint64_t host_event_count, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    if (!mode.accepted || !mode.generation || !mode.host_event_count || mode.stop_before_address != 0x2239e
        || read(memory, 0x1be86, 1) != 1 || read(memory, 0x1be88, 4) != mode.value
        || read(memory, 0x1be8c, 4) != mode.detail
        || !matches(memory, 0x2239e, 6, "bd92e66d8ab61d098ff131eafe765873d3c423b57e6245e6700345620473c8ae")
        || !matches(memory, 0x20aa6, 0x16, "7dfe679963892a22157014066b100aadc35510794cca6b00e09136a42164d4af")) {
        DeuterosAmigaActionInputReturnEonResult result;
        result.error = "Deuteros unchanged action input lacks its owned mode return";
        return result;
    }
    return deuteros_training_input_wait_detail::advance(mode.generation, mode.host_event_count,
        waiting, host_event_count, memory);
}

} // namespace eon
