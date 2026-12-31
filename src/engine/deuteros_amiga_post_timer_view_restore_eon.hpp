#pragma once

#include "engine/deuteros_amiga_post_timer_vblank_register_eon.hpp"

namespace eon {

struct DeuterosPostTimerViewRestoreEon {
    bool accepted = false, restoration_required = false;
    std::uint64_t generation = 0;
    std::uint32_t caller_address = 0;
    std::string error;
    std::uint32_t display_base = 0, stop_before_address = 0;
};

// $3806e calls $37efa. Only the immediate RTS branch is projected.
// The matching display allocation enters a separate disk/view service.
[[nodiscard]] inline DeuterosPostTimerViewRestoreEon inspect_deuteros_post_timer_view_restore(
    const DeuterosPostTimerVblankRegisterEon& registration,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosPostTimerViewRestoreEon out;
    const auto display = read(memory, 0x12ff4, 4);
    if (!registration.accepted || !registration.eon_registered || registration.original_execution_observed
        || !registration.generation || registration.generation != graphics.generation
        || registration.stop_before_address != 0x3806e
        || read(memory, 0x204b8, 4) != 0x204c0 || read(memory, 0x204bc, 4) != 0x202ca
        || !display || *display != graphics.display_base
        || !matches(memory, 0x3806e, 4, "37b753363a3a20dffd62b9b2f1e759955a824c0a412ee388612f8019c2f66b98")
        || !matches(memory, 0x37efa, 0x10, "b3f87bde86c684fdf1313a8271bc80d3334dbfc4a71ab80a7a358f0310f817a1")) {
        out.error = "Post-timer view restoration lacks its owned caller or display";
        return out;
    }
    out.display_base = *display;
    out.generation = registration.generation;
    out.caller_address = 0x3806e;
    out.restoration_required = *display == 0x8ab00;
    out.stop_before_address = out.restoration_required ? 0x37f0a : 0x38072;
    out.accepted = true;
    return out;
}

// $3803e invokes the same $37efa service after the second VBL registration.
[[nodiscard]] inline DeuterosPostTimerViewRestoreEon inspect_deuteros_registered_view_restore(
    const DeuterosPostTimerVblankRegisterEon& registration,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosPostTimerViewRestoreEon out;
    const auto display = read(memory, 0x12ff4, 4);
    if (!registration.accepted || !registration.eon_registered || registration.original_execution_observed
        || !registration.generation || registration.generation != graphics.generation
        || registration.stop_before_address != 0x3803e
        || read(memory, 0x204b8, 4) != 0x204c0 || read(memory, 0x204bc, 4) != 0x202ca
        || !display || *display != graphics.display_base
        || !matches(memory, 0x3803e, 4, "f6cfe0b1e31d6f628f45df92385ed5b6e5370f534edca810a359fa4ba883d8c1")
        || !matches(memory, 0x37efa, 0x10, "b3f87bde86c684fdf1313a8271bc80d3334dbfc4a71ab80a7a358f0310f817a1")) {
        out.error = "Registered view restore lacks its owned caller or display";
        return out;
    }
    out.display_base = *display;
    out.generation = registration.generation;
    out.caller_address = 0x3803e;
    out.restoration_required = *display == 0x8ab00;
    out.stop_before_address = out.restoration_required ? 0x37f0a : 0x38042;
    out.accepted = true;
    return out;
}

} // namespace eon
