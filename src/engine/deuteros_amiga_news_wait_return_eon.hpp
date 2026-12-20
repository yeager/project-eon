#pragma once

#include "engine/deuteros_amiga_news_wait_blit_eon.hpp"
#include "engine/deuteros_amiga_title_hit_selection_eon_compatibility_service.hpp"

namespace eon {

struct DeuterosAmigaNewsWaitReturnEonResult {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0;
    std::uint32_t return_address = 0, stop_before_address = 0;
    bool eon_returned = false, original_execution_observed = false;
};

// The News action was called by the indirect JSR at $2238e. Its local
// $3973e RTS returns to $22390, where the live byte selects the next path.
// No graphics-library register result or later input is supplied here.
[[nodiscard]] inline DeuterosAmigaNewsWaitReturnEonResult
advance_deuteros_amiga_news_wait_return(
    const DeuterosAmigaNewsWaitBlitEonResult& previous,
    const DeuterosAmigaTitleHitSelectionOutcome& selection,
    const DeuterosAmigaTitlePreDispatchOutcome& dispatch, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaNewsWaitReturnEonResult result;
    if (!previous.accepted || !previous.eon_synchronous_wait || previous.original_execution_observed
        || !previous.generation || !previous.selection_sequence || previous.stop_before_address != 0x3973e
        || previous.return_address != 0x2e430 || previous.vector_offset != -0xe4
        || selection.sequence != previous.selection_sequence || selection.selector_index != 6
        || selection.selector_identity != 31 || selection.dispatch_target != 0x39632
        || dispatch.sequence != selection.sequence || dispatch.selector_index != 6
        || dispatch.selector_identity != 31 || dispatch.action_target != 0x39632
        || dispatch.stop_before_address != 0x2238e || dispatch.original_action_call_executed
        || read(memory, 0x212b0U + 6U * 4U, 4) != 0x39632
        || !matches(memory, 0x22354, 60, "ab8f55945d7b8474064f58cd67151273d6510f6f124f9cbc8f164994af01659c")
        || !matches(memory, 0x2238c, 4, "7a69552dcea15225c5ea0b2f2c0fae5e88979101583599de4633473b733fd9b6")
        || !matches(memory, 0x39632, 0x3a, "a33074a46fbcaf0f6a32855e77736f6cd33a65127ac07a4dacfa50bdf13b9641")
        || !matches(memory, 0x3973e, 2, "1ceeabf0c6a5a30bad12cdac0e3ab015a7188a42e6aebb556aad00bb9cd693ad")
        || !matches(memory, 0x22390, 0x20, "479838769621748ec45bd2a000947350f2d0bae0fcb21128649a7d48b238f58d")) {
        result.error = "Deuteros News wait return lacks its owned action frame or code";
        return result;
    }
    const auto flag = read(memory, 0x222be, 1);
    if (!flag) { result.error = "Deuteros News return flag is unowned"; return result; }
    result.generation = previous.generation;
    result.selection_sequence = previous.selection_sequence;
    result.return_address = 0x22390;
    result.stop_before_address = *flag ? 0x223aaU : 0x22398U;
    result.eon_returned = true;
    result.accepted = true;
    return result;
}

} // namespace eon
