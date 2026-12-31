#pragma once

#include "engine/deuteros_amiga_post_timer_view_exec_cleanup_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_post_timer_view_exec_cleanup(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    auto memory = original;
    const auto put = [&memory](unsigned at, W width, unsigned value) {
        assert(memory.apply({"test-view-cleanup-" + std::to_string(memory.revision()), true,
            {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
                NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    put(0x1ef16, W::word, 10); put(0x1ef22, W::longword, 0x1ef48);
    put(0x20698, W::longword, 0x205e4);
    DeuterosPostTimerViewInputSendEon sent;
    sent.accepted = true; sent.generation = 1; sent.request = 0x1eefa; sent.descriptor = 0x1ef48;
    sent.call_address = sent.stop_before_address = 0x37fca; sent.return_address = 0x37fce; sent.vector = -462;
    assert(!resume_deuteros_restored_view_input_remove(sent, 2, memory).accepted);
    const auto input = resume_deuteros_restored_view_input_remove(sent, 1, memory);
    assert(input.accepted && input.eon_remove_requested && input.next_vector == -450);
    put(0x2069c, W::longword, 0x205e4);
    const auto equal = cleanup_deuteros_restored_view_exec(input, 1, memory);
    assert(equal.accepted && !equal.distinct_disk_ports && equal.stop_before_address == 0x38032);
    put(0x2069c, W::longword, 0x2063e);
    const auto unequal = cleanup_deuteros_restored_view_exec(input, 1, memory);
    assert(unequal.accepted && unequal.distinct_disk_ports && unequal.eon_cleanup_applied);
    assert(!cleanup_deuteros_restored_view_exec(input, 2, memory).accepted);
}
} // namespace eon::test
