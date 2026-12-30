#pragma once

#include "engine/deuteros_amiga_post_timer_view_reload_read_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_post_timer_view_reload_read(const NativeRuntimeMemory& original,
    const DeuterosResearchMountedDiskEon& disk) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    auto memory = original;
    assert(memory.apply({"test-view-reload-read-setup", true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 4}, W::longword, NativeRuntimeByteOrder::big_endian, 0x1000},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x206a0}, W::longword, NativeRuntimeByteOrder::big_endian, 0x205e4}}}).accepted);
    DeuterosPostTimerRestoreTailCopyEon copied;
    copied.accepted = copied.eon_copied = true; copied.generation = 1;
    copied.source = 0x13006; copied.destination = 0x66000; copied.byte_count = 0x9392;
    copied.stop_before_address = 0x37f7a;
    const auto request = begin_deuteros_restored_view_reload(copied, memory);
    if (!request.accepted) throw std::runtime_error(request.error);
    const auto revision = memory.revision();
    auto stale = request; stale.length = 0;
    assert(!read_deuteros_restored_view_first_block(stale, disk, memory).accepted && memory.revision() == revision);
    const auto result = read_deuteros_restored_view_first_block(request, disk, memory);
    if (!result.accepted) throw std::runtime_error(result.error);
    const auto source = disk.range(0x2c00, 0x600);
    const auto destination = memory.read_linear_range(0x12800, 0x600);
    assert(result.eon_read_completed && !result.original_execution_observed && result.stop_before_address == 0x37fd8
        && source && destination && std::equal(source->begin(), source->end(), destination->begin()));
}
} // namespace eon::test
