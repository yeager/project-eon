#pragma once

#include "engine/deuteros_amiga_post_timer_view_reload_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_post_timer_view_reload(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    auto memory = original;
    assert(memory.apply({"test-post-view-reload-pointers", true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 4}, W::longword,
            NativeRuntimeByteOrder::big_endian, 0x1000},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x206a0}, W::longword,
            NativeRuntimeByteOrder::big_endian, 0x205e4}}}).accepted);
    DeuterosPostTimerRestoreTailCopyEon copied;
    copied.accepted = copied.eon_copied = true; copied.generation = 1;
    copied.source = 0x13006; copied.destination = 0x66000; copied.byte_count = 0x9392;
    copied.stop_before_address = 0x37f7a;
    auto stale = copied; stale.generation = 0;
    const auto revision = memory.revision();
    assert(!begin_deuteros_restored_view_reload(stale, memory).accepted && memory.revision() == revision);
    const auto reload = begin_deuteros_restored_view_reload(copied, memory);
    if (!reload.accepted) throw std::runtime_error(reload.error);
    assert(!reload.original_execution_observed && reload.generation == 1
        && reload.disk_offset == 0x2c00 && reload.destination == 0x12800 && reload.length == 0x600
        && reload.call_address == 0x37fca && reload.return_address == 0x37fce && reload.vector == -462
        && read(memory, 0x20600, 2) == 0x8003 && read(memory, 0x20608, 4) == 0x600
        && read(memory, 0x2060c, 4) == 0x12800 && read(memory, 0x20610, 4) == 0x2c00
        && read(memory, 0x1ef16, 2) == 10 && read(memory, 0x1ef22, 4) == 0x1ef48);
}
} // namespace eon::test
