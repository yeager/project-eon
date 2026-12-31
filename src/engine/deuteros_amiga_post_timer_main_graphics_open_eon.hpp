#pragma once

#include "engine/deuteros_amiga_post_timer_main_userstate_eon.hpp"
#include "engine/deuteros_amiga_graphics_eon_compatibility_service.hpp"

namespace eon {

struct DeuterosPostTimerMainGraphicsOpenEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0;
    std::uint32_t library = 0, stop_before_address = 0;
};

// $20074 OpenLibrary uses the Eon-owned graphics capability. The caller
// tests D0 and takes the nonzero branch only with that capability.
// ADF $5868/22 SHA-256 c993334024cf0af1febfe77ffa1d6a9241b2288502bf290382a62942d6a93e4c.
// ADF $5878/62 SHA-256 8db5c66905ac24a7904d833937b7b32b6042c736b3eb27c02ea876401f385eac.
[[nodiscard]] inline DeuterosPostTimerMainGraphicsOpenEon
advance_deuteros_post_timer_main_graphics_open(const DeuterosPostTimerMainEntryEon& entry,
    const DeuterosPostTimerMainUserStateEon& user, const DeuterosAmigaGraphicsEonCheckpoint& graphics,
    NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    DeuterosPostTimerMainGraphicsOpenEon out;
    const auto name = memory.read_linear_range(0x20006, 17);
    constexpr std::string_view expected = "graphics.library";
    if (!advance_deuteros_post_timer_main_superstate(entry, memory).accepted || !user.accepted
        || user.original_execution_observed || user.stop_before_address != 0x20068
        || user.exec_base != entry.a6 || user.supervisor_stack != 0x7fff0
        || !graphics.generation || !graphics.library_token
        || graphics.provenance != DeuterosAmigaGraphicsEonProvenance::eon_native_graphics_library_subset
        || !name || (*name)[16] != 0
        || !matches(memory, 0x20068, 22, "c993334024cf0af1febfe77ffa1d6a9241b2288502bf290382a62942d6a93e4c")
        || !matches(memory, 0x20078, 62, "8db5c66905ac24a7904d833937b7b32b6042c736b3eb27c02ea876401f385eac")) {
        out.error = "Main graphics open lacks its owned capability or caller"; return out;
    }
    for (std::size_t i = 0; i < expected.size(); ++i)
        if ((*name)[i] != static_cast<std::uint8_t>(expected[i])) {
            out.error = "Main graphics library name differs"; return out;
        }
    const auto applied = memory.apply({"deuteros-post-timer-main-graphics-" + std::to_string(graphics.generation)
        + "-" + std::to_string(memory.revision()), true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x12fec}, W::longword,
        NativeRuntimeByteOrder::big_endian, graphics.library_token}}});
    if (!applied.accepted) { out.error = applied.error; return out; }
    out.generation = graphics.generation; out.library = graphics.library_token;
    out.stop_before_address = 0x200b2; out.accepted = true;
    return out;
}

} // namespace eon
