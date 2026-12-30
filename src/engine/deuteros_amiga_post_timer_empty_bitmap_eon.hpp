#pragma once

#include "engine/deuteros_amiga_turn_post_timer_ship_timer_resume_eon.hpp"

namespace eon {

// $36466 tail-jumps to $23ef8 when its forty-byte bitmap becomes
// empty. The UI gate reset is followed by a separate graphics call.
[[nodiscard]] inline DeuterosPostTimerEon advance_deuteros_post_timer_empty_bitmap_ui(
    const DeuterosPostTimerEon& returned, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosPostTimerEon out;
    if (!returned.accepted || returned.stop_before_address != 0x38062 || returned.index >= 9
        || read(memory, 0x38cb8, 2) != returned.index
        || !matches(memory, 0x23ef8, 0x28, "0fbed19957b7c07a8e5c4cdfd76861aaaa20aab93de41c97d26c35c52398eea2")
        || !matches(memory, 0x36466, 0x32, "01254a43395d45f3544297d0c8d4f21271f42c6c694dde9e29ee671dd2157e4f")) {
        out.error = "Post-timer empty bitmap UI lacks its owned caller or source";
        return out;
    }
    const auto bitmap = memory.read_linear_range(0x1c13c, 40);
    if (!bitmap) { out.error = "Post-timer bitmap is unowned"; return out; }
    for (const auto byte : *bitmap) if (byte) {
        out.error = "Post-timer bitmap is not empty";
        return out;
    }
    const auto applied = memory.apply({"deuteros-post-empty-bitmap-ui-" + std::to_string(memory.revision()), true,
        {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1c396}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::big_endian, 0}}});
    if (!applied.accepted) { out.error = applied.error; return out; }
    out = returned; out.stop_before_address = 0x3fbf8;
    return out;
}

} // namespace eon
