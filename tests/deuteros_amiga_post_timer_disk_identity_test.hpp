#pragma once

#include "engine/deuteros_amiga_post_timer_disk_identity_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_post_timer_disk_identity(const NativeRuntimeMemory& original,
    const DeuterosResearchMountedDiskEon& system, const DeuterosResearchMountedDiskEon& data) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    auto memory = original;
    NativeRuntimeEffectBatch setup{"test-post-timer-disk-setup", true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x206a0}, W::longword,
            NativeRuntimeByteOrder::big_endian, 0x205e4},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x206a4}, W::longword,
            NativeRuntimeByteOrder::big_endian, 0x256c0},
        {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x38cb8}, W::word,
            NativeRuntimeByteOrder::big_endian, 2}}};
    assert(memory.apply(setup).accepted);
    DeuterosPostTimerEon caller;
    caller.accepted = true; caller.index = 2; caller.stop_before_address = 0x38062;
    auto stale = caller; stale.index = 1;
    const auto revision = memory.revision();
    assert(!advance_deuteros_post_timer_disk_identity(stale, data, memory).accepted
        && memory.revision() == revision);
    for (const auto* disk : {&system, &data}) {
        const auto result = advance_deuteros_post_timer_disk_identity(caller, *disk, memory);
        if (!result.accepted) throw std::runtime_error(result.error);
        assert(result.eon_read_completed && !result.original_doio_observed && !result.original_input_observed
            && result.matched == disk->data_disk()
            && result.stop_before_address == (disk->data_disk() ? 0x38068U : 0x3881aU));
        const auto scratch = memory.read_linear_range(0x256c0, 0x1600);
        const auto track = disk->first_track();
        assert(scratch && std::equal(scratch->begin(), scratch->end(), track.begin(), track.end()));
    }
    caller.stop_before_address = 0x38032;
    const auto restored = advance_deuteros_post_timer_disk_identity(caller, data, memory, 0x38032);
    assert(restored.accepted && restored.matched && restored.stop_before_address == 0x38038);
    assert(!advance_deuteros_post_timer_disk_identity(caller, data, memory).accepted);
}
} // namespace eon::test
