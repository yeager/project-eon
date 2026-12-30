#pragma once

#include "engine/deuteros_amiga_post_timer_empty_bitmap_eon.hpp"

namespace eon {

struct DeuterosPostTimerEmptyBitmapGraphicsEon {
    bool accepted = false;
    std::string error;
    std::uint32_t index = 0, draw_value = 0, draw_detail = 0, stop_before_address = 0;
};

// $23ef8 passes D0=0,D1=8 to $3fbf8. The direct row-zero
// branch copies fourteen bytes to row three and tail-dispatches $41a68.
[[nodiscard]] inline DeuterosPostTimerEmptyBitmapGraphicsEon draw_deuteros_post_timer_empty_bitmap(
    const DeuterosPostTimerEon& ui, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    DeuterosPostTimerEmptyBitmapGraphicsEon out;
    const auto flags = read(memory, 0x3f7be, 2), head = read(memory, 0x3f7fa, 4);
    const auto row = memory.read_linear_range(0x3f7fa, 14);
    const auto value = read(memory, 0x20a28, 2), detail = read(memory, 0x20a2a, 2);
    if (!ui.accepted || ui.stop_before_address != 0x3fbf8 || ui.index >= 9
        || read(memory, 0x38cb8, 2) != ui.index || read(memory, 0x1c396, 1) != 0
        || read(memory, 0x3f752, 1) != 0 || !flags || !head || (*head & 0x80000000U)
        || !row || !value || !detail || !memory.read_linear_range(0x3f7ec, 14)
        || !matches(memory, 0x23ef8, 0x28, "0fbed19957b7c07a8e5c4cdfd76861aaaa20aab93de41c97d26c35c52398eea2")
        || !matches(memory, 0x3fbf8, 0xb8, "a2301bf08c6c1c5615368687c620f17293d3f148e19934092854762ca91507b2")) {
        out.error = "Post-timer empty bitmap graphics requires its owned direct row";
        return out;
    }
    NativeRuntimeEffectBatch batch{"deuteros-post-empty-bitmap-graphics-" + std::to_string(memory.revision()), true, {}};
    batch.effects.push_back({1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x3f7be},
        W::word, NativeRuntimeByteOrder::big_endian, *flags | 8U});
    for (unsigned i = 0; i < 14; ++i)
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, 0x3f7ecU + i}, W::byte,
            NativeRuntimeByteOrder::big_endian, (*row)[i]});
    const auto applied = memory.apply(batch);
    if (!applied.accepted) { out.error = applied.error; return out; }
    out.index = ui.index; out.draw_value = *value; out.draw_detail = *detail;
    out.stop_before_address = 0x41a68; out.accepted = true;
    return out;
}

} // namespace eon
