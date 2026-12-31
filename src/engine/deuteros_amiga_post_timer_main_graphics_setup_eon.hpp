#pragma once

#include "engine/deuteros_amiga_post_timer_main_graphics_open_eon.hpp"

namespace eon {

struct DeuterosPostTimerMainGraphicsSetupEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint32_t display_base = 0, auxiliary_base = 0, stop_before_address = 0;
};

// Follow the nonzero OpenLibrary result. The next graphics service at
// $200b2 remains pending. ADF $58b2/0x68 SHA-256
// 81b92bed2394b3ce206631de28fcacc47bb4f4a9a685bdf380ed18b4f2d515c1.
[[nodiscard]] inline DeuterosPostTimerMainGraphicsSetupEon
advance_deuteros_post_timer_main_graphics_setup(const DeuterosPostTimerMainGraphicsOpenEon& opened,
    NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    DeuterosPostTimerMainGraphicsSetupEon out;
    const auto display = read(memory, 0x12ff4, 4), auxiliary = read(memory, 0x12ff0, 4);
    const auto count = read(memory, 0x20054, 2);
    if (!opened.accepted || opened.original_execution_observed || !opened.generation || !opened.library
        || opened.stop_before_address != 0x200b2 || read(memory, 0x12fec, 4) != opened.library
        || !display || !auxiliary || !count
        || !matches(memory, 0x200b2, 0x68, "81b92bed2394b3ce206631de28fcacc47bb4f4a9a685bdf380ed18b4f2d515c1")
        || !matches(memory, 0x200b6, 0x64, "dae07bc465b16549bf82f4ebb9fe343d534d5075160a6d5076748ce3bb366a8e")) {
        out.error = "Main graphics setup lacks its owned display cells or caller"; return out;
    }
    const auto applied = memory.apply({"deuteros-post-timer-main-graphics-setup-"
        + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20054}, W::word,
            NativeRuntimeByteOrder::big_endian, (*count + 1U) & 0xffffU},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20128}, W::longword,
            NativeRuntimeByteOrder::big_endian, *display},
        {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20124}, W::longword,
            NativeRuntimeByteOrder::big_endian, *auxiliary}}});
    if (!applied.accepted) { out.error = applied.error; return out; }
    out.display_base = *display; out.auxiliary_base = *auxiliary;
    out.stop_before_address = 0x200b2; out.accepted = true;
    return out;
}

} // namespace eon
