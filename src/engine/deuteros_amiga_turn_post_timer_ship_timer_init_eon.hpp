#pragma once

#include "engine/deuteros_amiga_turn_post_timer_ship_reinitialize_return_eon.hpp"

namespace eon {

// $38f28 initializes the selected timer, then $36466 clears its queue bit.
// The helper's all-zero bitmap branch enters a separate UI service.
[[nodiscard]] inline DeuterosPostTimerEon initialize_deuteros_post_ship_timer(
    const DeuterosPostTimerEon& returned, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosPostTimerEon out;
    if (!returned.accepted || returned.stop_before_address != 0x38f28 || returned.index >= 9
        || read(memory, 0x38cb8, 2) != returned.index
        || !matches(memory, 0x38f28, 0x56, "a6ddaf6b79b04296e94bffaef8858fab444d197bba36510a239dfb3c0a629c55")
        || !matches(memory, 0x36466, 0x32, "01254a43395d45f3544297d0c8d4f21271f42c6c694dde9e29ee671dd2157e4f")) {
        out.error = "Post-ship timer initialization lacks its owned caller or source";
        return out;
    }
    const auto index = returned.index;
    const auto mapping = read(memory, 0x1c270U + index * 2U, 2);
    if (!mapping || *mapping >= 160 || !read(memory, 0x1c118U + index * 2U, 2)) {
        out.error = "Post-ship timer mapping is unowned";
        return out;
    }
    const auto bitmap_at = 0x1c13cU + *mapping / 8U;
    const auto bitmap = read(memory, bitmap_at, 1);
    const auto all = memory.read_linear_range(0x1c13c, 40);
    const auto ship = read(memory, 0x21130, 4);
    if (!bitmap || !all || !ship || *ship < 0x13810 || *ship > 0x13810 + 97U * 0xf6U
        || (*ship - 0x13810U) % 0xf6U || !read(memory, *ship + 0xf2U, 2)) {
        out.error = "Post-ship timer initialization state is unowned";
        return out;
    }
    const auto new_bit = *bitmap & ~(1U << (*mapping & 7U));
    bool any = false;
    for (unsigned i = 0; i < all->size(); ++i)
        if (0x1c13cU + i == bitmap_at ? new_bit != 0 : (*all)[i] != 0) any = true;
    if (!any) {
        out.error = "Post-ship timer initialization requires the empty-bitmap UI service";
        return out;
    }
    using W = MemoryTransferElementWidth;
    const auto applied = memory.apply({"deuteros-post-ship-timer-init-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, *ship + 0xf2U}, W::word,
            NativeRuntimeByteOrder::big_endian, 50},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1c294U + index * 2U}, W::word,
            NativeRuntimeByteOrder::big_endian, 0},
        {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1c1ccU + *mapping}, W::byte,
            NativeRuntimeByteOrder::big_endian, 0},
        {4, {NativeRuntimeAddressSpace::linear, std::nullopt, bitmap_at}, W::byte,
            NativeRuntimeByteOrder::big_endian, new_bit}}});
    if (!applied.accepted) { out.error = applied.error; return out; }
    out = returned; out.stop_before_address = (*mapping & 0xffU) ? 0x38f7a : 0x38062;
    return out;
}

} // namespace eon
