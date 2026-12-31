#pragma once

#include "engine/deuteros_amiga_post_timer_main_graphics_setup_eon.hpp"

namespace eon {

struct DeuterosPostTimerMainLoadViewEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint32_t view = 0, library = 0, stop_before_address = 0;
};

// $200b2 calls graphics.library LoadView. This Eon policy admits only
// the owned first View and library. It does not claim chipset output.
// ADF $58b2/4 SHA-256 a236cca192ccea1bc90fd02660a5397e8b354cd2485f7afd1023f6bb5982fbfb.
// ADF $591a/0x20 SHA-256 0e88c0c91ac12fb630246f78fd92edef90e8a525bbf3a5c1a04c8aef7067410f.
[[nodiscard]] inline DeuterosPostTimerMainLoadViewEon
advance_deuteros_post_timer_main_load_view(const DeuterosPostTimerMainGraphicsOpenEon& opened,
    const DeuterosPostTimerMainGraphicsSetupEon& setup, const DeuterosAmigaGraphicsEonCheckpoint& graphics,
    NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    DeuterosPostTimerMainLoadViewEon out;
    if (!opened.accepted || !opened.generation || !setup.accepted || setup.original_execution_observed
        || setup.stop_before_address != 0x200b2 || !graphics.generation
        || opened.generation != graphics.generation || opened.library != graphics.library_token
        || !opened.library || read(memory, 0x12fec, 4) != opened.library
        || read(memory, 0x20128, 4) != setup.display_base || read(memory, 0x20124, 4) != setup.auxiliary_base
        || read(memory, 0x12e00, 4) != 0x12e12
        || read(memory, 0x12e2a, 2) != 320 || read(memory, 0x12e2c, 2) != 200
        || read(memory, 0x12e36, 4) != 0x12e62 || read(memory, 0x12e66, 4) != 0x12e3a
        || read(memory, 0x12e3a, 2) != 40 || read(memory, 0x12e3c, 2) != 200
        || read(memory, 0x12e3f, 1) != 4
        || !matches(memory, 0x200b2, 4, "a236cca192ccea1bc90fd02660a5397e8b354cd2485f7afd1023f6bb5982fbfb")
        || !matches(memory, 0x2011a, 0x20, "0e88c0c91ac12fb630246f78fd92edef90e8a525bbf3a5c1a04c8aef7067410f")) {
        out.error = "Main LoadView lacks its owned capability or caller"; return out;
    }
    const auto plane = read(memory, 0x12e42, 4);
    if (!plane || !*plane || (*plane & 1U) || *plane > 0x1000000U - 32000U) {
        out.error = "Main LoadView bitmap plane is unowned"; return out;
    }
    for (std::uint32_t i = 1; i < 4; ++i)
        if (read(memory, 0x12e42 + i * 4U, 4) != *plane + i * 8000U) {
            out.error = "Main LoadView bitmap plane link differs"; return out;
        }
    // LoadView takes A1=$12e00. Follow the local RTS into $2013a,
    // clear $2012c and copy the saved display pointer. Stop before audio.
    // ADF $593a/16 SHA-256 178dc6f8e66805b92438b1c049121151d44fb9b6ebb1461f50f7979c488d9aa2.
    if (!matches(memory, 0x2013a, 16, "178dc6f8e66805b92438b1c049121151d44fb9b6ebb1461f50f7979c488d9aa2")) {
        out.error = "Main LoadView local return differs"; return out;
    }
    const auto applied = memory.apply({"deuteros-post-timer-main-load-view-" + std::to_string(opened.generation)
        + "-" + std::to_string(memory.revision()), true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x2012c}, W::word,
        NativeRuntimeByteOrder::big_endian, 0}, {2,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20510}, W::longword,
        NativeRuntimeByteOrder::big_endian, setup.display_base}, {3,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20c20}, W::longword,
        NativeRuntimeByteOrder::big_endian, setup.display_base}}});
    if (!applied.accepted) { out.error = applied.error; return out; }
    out.view = 0x12e00; out.library = opened.library; out.stop_before_address = 0x2177c;
    out.accepted = true;
    return out;
}

} // namespace eon
