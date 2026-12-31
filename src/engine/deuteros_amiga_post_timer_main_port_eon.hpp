#pragma once

#include "engine/deuteros_amiga_post_timer_main_task_eon.hpp"

namespace eon {

struct DeuterosPostTimerMainPortEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint32_t port = 0, request = 0, stop_before_address = 0;
};

// $209ca registers the port built after FindTask. The Eon registration
// admits only the owned task and the exact caller-written fields.
// ADF $61ce/$26 SHA-256 f3c3c6520108823762e82c5ff8dae039b89b7961a23698df640eb88c74f34b76
[[nodiscard]] inline DeuterosPostTimerMainPortEon
advance_deuteros_post_timer_main_port(const DeuterosPostTimerMainTaskEon& task,
    NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    DeuterosPostTimerMainPortEon out;
    if (!task.accepted || task.original_execution_observed || task.stop_before_address != 0x209ca
        || task.port != 0x20954 || task.task != 0x1100 || !read(memory, 4, 4).value_or(0)
        || read(memory, 0x2095e, 4) != 0x20982 || read(memory, 0x2095d, 1) != 0x7f
        || read(memory, 0x2095c, 1) != 4 || read(memory, 0x20963, 1) != 1
        || read(memory, 0x20964, 4) != task.task
        || !matches(memory, 0x209ca, 4, "0acaa420010ebd1145330f16b23ddd3c9eeb4e551c37da70a0afd727c7d2604a")
        || !matches(memory, 0x209ce, 0x26, "f3c3c6520108823762e82c5ff8dae039b89b7961a23698df640eb88c74f34b76")) {
        out.error = "Main AddPort lacks its owned task, port or caller"; return out;
    }
    // $209ce selects A0=$20982, A1=$2091c; D0/D1 are cleared.
    const auto applied = memory.apply({"deuteros-main-add-port-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20976}, W::longword,
            NativeRuntimeByteOrder::big_endian, 0x2091c},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x2092a}, W::longword,
            NativeRuntimeByteOrder::big_endian, 0x20954}}});
    if (!applied.accepted) { out.error = applied.error; return out; }
    out.port = task.port; out.request = 0x2091c; out.stop_before_address = 0x209f0;
    out.accepted = true;
    return out;
}

} // namespace eon
