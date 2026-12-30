#pragma once

#include "engine/deuteros_amiga_post_timer_view_disk_block_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_post_timer_view_disk_block(const NativeRuntimeMemory& original,
    const DeuterosResearchMountedDiskEon& disk) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    auto memory = original;
    assert(memory.apply({"test-view-disk-block-pointers", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x206a0}, W::longword,
        NativeRuntimeByteOrder::big_endian, 0x205e4}, {2,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x206a4}, W::longword,
        NativeRuntimeByteOrder::big_endian, 0x256c0}}}).accepted);
    DeuterosPostTimerRestoreTailCopyEon copied;
    copied.accepted = copied.eon_copied = true; copied.generation = 1;
    copied.source = 0x13006; copied.destination = 0x66000; copied.byte_count = 0x9392;
    copied.stop_before_address = 0x37f7a;
    auto stale = copied; stale.generation = 0;
    const auto revision = memory.revision();
    assert(!read_deuteros_restored_view_disk_block(stale, disk, memory).accepted && memory.revision() == revision);
    const auto block = read_deuteros_restored_view_disk_block(copied, disk, memory);
    if (!block.accepted) throw std::runtime_error(block.error);
    const auto source = disk.range(0x2c00, 0x600);
    const auto scratch = memory.read_linear_range(0x256c0, 0x600), destination = memory.read_linear_range(0x12800, 0x600);
    assert(block.eon_read_completed && !block.original_execution_observed && block.stop_before_address == 0x37fb2
        && source && scratch && destination && std::equal(source->begin(), source->end(), scratch->begin())
        && *scratch == *destination && read(memory, 0x20600, 2) == 9 && read(memory, 0x20610, 4) == 0);
}
} // namespace eon::test
