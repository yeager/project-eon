#pragma once

#include "engine/deuteros_amiga_post_timer_main_superstate_eon.hpp"

namespace eon {

struct DeuterosPostTimerMainUserStateEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint32_t exec_base = 0, supervisor_stack = 0, stop_before_address = 0;
};

// Eon's virtual UserState returns to $2175c. The next local BSR
// enters $20068; its graphics-library operation remains separate.
// ADF $6f58/4 SHA-256 2e913965c8c957805e19c0537fe51d47cfa5af33f9e733cf35fddc5299f2b7b4.
// ADF $6f5c/6 SHA-256 b973ddba4b2df85e0d49ba3b5cd0954c175add23771af8e63f0374a5d1c6bcf2.
[[nodiscard]] inline DeuterosPostTimerMainUserStateEon
advance_deuteros_post_timer_main_userstate(const DeuterosPostTimerMainEntryEon& entry,
    const DeuterosPostTimerMainSuperStateEon& super, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosPostTimerMainUserStateEon out;
    if (!advance_deuteros_post_timer_main_superstate(entry, memory).accepted || !super.accepted
        || super.original_execution_observed || super.stop_before_address != 0x21758
        || super.active_stack != entry.a7 || super.exec_base != entry.a6 || super.next_d0 != 0x7fff0
        || !matches(memory, 0x21758, 4, "2e913965c8c957805e19c0537fe51d47cfa5af33f9e733cf35fddc5299f2b7b4")
        || !matches(memory, 0x2175c, 6, "b973ddba4b2df85e0d49ba3b5cd0954c175add23771af8e63f0374a5d1c6bcf2")) {
        out.error = "Main UserState lacks its owned SuperState or caller"; return out;
    }
    out.exec_base = entry.a6; out.supervisor_stack = super.next_d0;
    out.stop_before_address = 0x20068; out.accepted = true;
    return out;
}

} // namespace eon
