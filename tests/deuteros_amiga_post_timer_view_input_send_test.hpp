#pragma once

#include "engine/deuteros_amiga_post_timer_view_input_send_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_post_timer_view_input_send(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    auto memory = original;
    assert(memory.apply({"test-view-input-exec", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 4}, MemoryTransferElementWidth::longword,
        NativeRuntimeByteOrder::big_endian, 0x1000}}}).accepted);
    DeuterosPostTimerViewDiskBlockEon block;
    block.accepted = block.eon_read_completed = true; block.generation = 1;
    block.disk_offset = 0x2c00; block.destination = 0x12800; block.length = 0x600;
    block.stop_before_address = 0x37fb2;
    const auto revision = memory.revision();
    auto stale = block; stale.generation = 0;
    assert(!begin_deuteros_restored_view_input_remove(stale, memory).accepted && memory.revision() == revision);
    const auto result = begin_deuteros_restored_view_input_remove(block, memory);
    if (!result.accepted) throw std::runtime_error(result.error);
    assert(result.request == 0x1eefa && result.descriptor == 0x1ef48 && result.vector == -462
        && result.call_address == 0x37fca && result.return_address == 0x37fce
        && read(memory, 0x1ef16, 2) == 10 && read(memory, 0x1ef22, 4) == 0x1ef48);
}
} // namespace eon::test
