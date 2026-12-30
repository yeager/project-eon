#pragma once

#include "engine/deuteros_amiga_post_timer_view_restore_copy_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_post_timer_view_restore_copy(const NativeRuntimeMemory& original,
    const DeuterosResearchMountedDiskEon& disk) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    auto memory = original;
    const auto write = [&memory](unsigned at, unsigned value) {
        assert(memory.apply({"test-post-view-copy-" + std::to_string(memory.revision()), true,
            {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at}, W::longword,
                NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    write(0x12ff4, 0x8ab00); write(0x206a0, 0x205e4); write(0x206a4, 0x256c0);
    DeuterosPostTimerViewRestoreEon branch;
    branch.accepted = branch.restoration_required = true;
    branch.display_base = 0x8ab00; branch.stop_before_address = 0x37f0a;
    const auto revision = memory.revision();
    auto detached = branch; detached.restoration_required = false;
    assert(!restore_deuteros_post_timer_view_copy(detached, disk, memory).accepted
        && memory.revision() == revision);
    const auto copied = restore_deuteros_post_timer_view_copy(branch, disk, memory);
    if (!copied.accepted) throw std::runtime_error(copied.error);
    assert(copied.eon_read_completed && !copied.original_execution_observed
        && copied.destination == 0x12800 && copied.byte_count == 0xe00
        && copied.stop_before_address == 0x37f56 && read(memory, 0x20610, 4) == 0);
    const auto scratch = memory.read_linear_range(0x256c0, 0x1600);
    const auto destination = memory.read_linear_range(0x12800, 0xe00);
    const auto track = disk.first_track();
    assert(scratch && destination
        && std::equal(scratch->begin(), scratch->end(), track.begin())
        && std::equal(destination->begin(), destination->end(), track.begin()));
}
} // namespace eon::test
