#pragma once

#include "engine/deuteros_amiga_post_timer_vblank_register_eon.hpp"
#include "engine/deuteros_amiga_vblank_ownership_eon.hpp"
#include "engine/deuteros_amiga_title_vblank_counter_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_post_timer_vblank_register(const NativeRuntimeMemory& original) {
    constexpr auto both = deuteros_vblank_ownership(7, 7, 7, 6, false);
    static_assert(both.main && both.recovery && !both.title);
    constexpr auto recovery = deuteros_vblank_ownership(7, 6, 7, 7, false);
    static_assert(!recovery.main && recovery.recovery && !recovery.title);
    constexpr auto title = deuteros_vblank_ownership(7, 6, 6, 7, true);
    static_assert(!title.main && !title.recovery && title.title);
    constexpr auto inactive = deuteros_vblank_ownership(0, 0, 0, 0, true);
    static_assert(!inactive.main && !inactive.recovery && !inactive.title);
    static_assert(deuteros_vblank_audio_pending(7, 7));
    static_assert(!deuteros_vblank_audio_pending(7, 6));
    static_assert(!deuteros_vblank_audio_pending(0, 0));
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    auto memory = original;
    // A pending main callback must leave recovery memory and pulse untouched
    // across repeated host requests.
    const auto pending_checksum = memory.checksum();
    const std::uint64_t last_pulse = 4;
    for (unsigned attempt = 0; attempt < 3; ++attempt) {
        if (!deuteros_vblank_audio_pending(7, 7))
            static_cast<void>(advance_deuteros_amiga_title_vblank_counter(7, last_pulse + 1, memory));
        assert(memory.checksum() == pending_checksum);
    }
    assert(memory.apply({"test-post-vblank-signature", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x206a8}, W::longword,
        NativeRuntimeByteOrder::big_endian, 0x8b632804}}}).accepted);
    DeuterosResearchDiskIdentityEon identity;
    identity.accepted = identity.matched = identity.eon_read_completed = true;
    identity.signature = 0x8b632804; identity.stop_before_address = 0x38068;
    DeuterosAmigaGraphicsEonCheckpoint graphics;
    graphics.generation = 1;
    const auto revision = memory.revision();
    assert(!register_deuteros_post_timer_vblank(identity, 2, graphics, memory).accepted
        && memory.revision() == revision);
    auto mismatch = identity; mismatch.matched = false;
    assert(!register_deuteros_post_timer_vblank(mismatch, 1, graphics, memory).accepted
        && memory.revision() == revision);
    const auto result = register_deuteros_post_timer_vblank(identity, 1, graphics, memory);
    if (!result.accepted) throw std::runtime_error(result.error);
    assert(result.eon_registered && !result.original_execution_observed
        && result.node == 0x204aa && result.handler == 0x202ca && result.data == 0x204c0
        && result.stop_before_address == 0x3806e
        && read(memory, 0x204b2, 1) == 2 && read(memory, 0x204b3, 1) == 0xc4
        && read(memory, 0x204b8, 4) == 0x204c0 && read(memory, 0x204bc, 4) == 0x202ca);
}
} // namespace eon::test
