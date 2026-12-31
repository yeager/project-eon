#pragma once

#include "engine/deuteros_amiga_post_timer_main_entry_eon.hpp"

namespace eon {

struct DeuterosPostTimerMainSuperStateEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint32_t active_stack = 0, exec_base = 0, next_d0 = 0, stop_before_address = 0;
};

// Project the Eon SuperState transition. The caller immediately replaces
// D0 with the literal $7fff0 before its UserState call.
// ADF $6f4a/4 SHA-256 469f5a88ca3072cc47cd8ccfc28e454755c0b950c97127b4837a445c2096df68.
// ADF $6f4e/14 SHA-256 acfd85508057bd603a91e57e4938ed759d3b7d325177ea5fe8c84e6a65ed7b82.
[[nodiscard]] inline DeuterosPostTimerMainSuperStateEon
advance_deuteros_post_timer_main_superstate(const DeuterosPostTimerMainEntryEon& entry,
    const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosPostTimerMainSuperStateEon out;
    if (!entry.accepted || entry.original_execution_observed || entry.stop_before_address != 0x2174a
        || entry.a7 != 0x22296 || entry.a1 != 0x12826 || !entry.a6
        || read(memory, 4, 4) != entry.a6 || read(memory, 0x20976, 4) != entry.a1
        || read(memory, 0x21704, 2) != entry.profile
        || !matches(memory, 0x2174a, 4, "469f5a88ca3072cc47cd8ccfc28e454755c0b950c97127b4837a445c2096df68")
        || !matches(memory, 0x2174e, 14, "acfd85508057bd603a91e57e4938ed759d3b7d325177ea5fe8c84e6a65ed7b82")) {
        out.error = "Main SuperState lacks its owned entry or caller"; return out;
    }
    out.active_stack = entry.a7; out.exec_base = entry.a6; out.next_d0 = 0x7fff0;
    out.stop_before_address = 0x21758; out.accepted = true;
    return out;
}

} // namespace eon
