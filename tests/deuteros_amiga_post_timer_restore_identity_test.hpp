#pragma once

#include "engine/deuteros_amiga_post_timer_restore_register_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_post_timer_restore_identity(const NativeRuntimeMemory& original,
    const DeuterosResearchMountedDiskEon& disk) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    auto memory = original;
    assert(memory.apply({"test-restored-view-pointers", true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x206a0}, W::longword,
            NativeRuntimeByteOrder::big_endian, 0x205e4},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x206a4}, W::longword,
            NativeRuntimeByteOrder::big_endian, 0x256c0}}}).accepted);
    DeuterosPostTimerViewRestoreCopyEon copied;
    copied.accepted = copied.eon_read_completed = true;
    copied.destination = 0x12800; copied.byte_count = 0xe00; copied.stop_before_address = 0x37f56;
    const auto revision = memory.revision();
    auto stale = copied; stale.stop_before_address = 0x38062;
    assert(!identify_deuteros_restored_view_disk(stale, disk, memory).accepted && memory.revision() == revision);
    const auto identity = identify_deuteros_restored_view_disk(copied, disk, memory);
    if (!identity.accepted) throw std::runtime_error(identity.error);
    assert(identity.matched == disk.data_disk() && identity.stop_before_address ==
        (disk.data_disk() ? 0x37f5cU : 0x3881aU));
    const auto scratch = memory.read_linear_range(0x256c0, 0x1600);
    assert(scratch && std::equal(scratch->begin(), scratch->end(), disk.first_track().begin()));
    DeuterosAmigaGraphicsEonCheckpoint graphics;
    graphics.generation = 1;
    const auto registered = register_deuteros_restored_view_vblank(identity, 1, graphics, memory);
    assert(registered.accepted == disk.data_disk());
    if (registered.accepted) {
        assert(registered.eon_registered && registered.stop_before_address == 0x37f62
            && read(memory, 0x204b8, 4) == 0x204c0 && read(memory, 0x204bc, 4) == 0x202ca);
        assert(!register_deuteros_restored_view_vblank(identity, 2, graphics, memory).accepted);
    }
}
} // namespace eon::test
