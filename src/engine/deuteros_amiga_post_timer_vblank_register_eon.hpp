#pragma once

#include "engine/deuteros_amiga_post_timer_disk_identity_eon.hpp"
#include "engine/deuteros_amiga_graphics_eon_compatibility_service.hpp"

namespace eon {

struct DeuterosPostTimerVblankRegisterEon {
    bool accepted = false, eon_registered = false, original_execution_observed = false;
    bool eon_input_remove_requested = false, eon_view_cleanup_applied = false;
    std::string error;
    std::uint64_t generation = 0;
    std::uint32_t node = 0, handler = 0, data = 0, stop_before_address = 0;
};

// $38068 calls $204fa, which tail-returns after AddIntServer(5, $204aa).
// The node is initialized locally before Eon's virtual registration.
[[nodiscard]] inline DeuterosPostTimerVblankRegisterEon register_deuteros_post_timer_vblank(
    const DeuterosResearchDiskIdentityEon& identity, std::uint64_t generation,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    DeuterosPostTimerVblankRegisterEon out;
    if (!identity.accepted || !identity.matched || !identity.eon_read_completed
        || identity.original_doio_observed || identity.original_input_observed
        || (identity.stop_before_address != 0x38068 && identity.stop_before_address != 0x38038)
        || identity.signature != 0x8b632804
        || !generation || generation != graphics.generation
        || read(memory, 0x206a8, 4) != identity.signature
        || !memory.read_linear_range(0x204aa, 22)
        || (identity.stop_before_address == 0x38068
            ? !matches(memory, 0x38068, 6, "317ce2a5be6fb016906552f5afbedf09e3addd34b651b03cdbe35c598928915e")
            : !matches(memory, 0x38038, 6, "317ce2a5be6fb016906552f5afbedf09e3addd34b651b03cdbe35c598928915e"))
        || !matches(memory, 0x204fa, 0x14, "1fd4377040f354f07fe194030ccff377eb032819ecf6a45bb2448c5b9d5adb14")
        || !matches(memory, 0x204c8, 0x32, "76f4163c15e6761168f1d267e3feae94f0430975efa75b1c3576d7b88947e596")) {
        out.error = "Post-timer VBL registration lacks its owned caller or node";
        return out;
    }
    const auto applied = memory.apply({"deuteros-post-timer-vblank-register-" + std::to_string(memory.revision()),
        true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x204b2}, W::byte, NativeRuntimeByteOrder::big_endian, 2},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x204b3}, W::byte, NativeRuntimeByteOrder::big_endian, 0xc4},
        {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x204b8}, W::longword, NativeRuntimeByteOrder::big_endian, 0x204c0},
        {4, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x204bc}, W::longword, NativeRuntimeByteOrder::big_endian, 0x202ca}}});
    if (!applied.accepted) { out.error = applied.error; return out; }
    out.generation = generation; out.node = 0x204aa; out.handler = 0x202ca; out.data = 0x204c0;
    out.stop_before_address = identity.stop_before_address == 0x38068 ? 0x3806e : 0x3803e;
    out.eon_registered = out.accepted = true;
    return out;
}

} // namespace eon
