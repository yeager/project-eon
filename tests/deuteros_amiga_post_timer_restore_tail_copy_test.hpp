#pragma once

#include "engine/deuteros_amiga_post_timer_restore_tail_copy_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_post_timer_restore_tail_copy(const NativeRuntimeMemory& original) {
    using W = MemoryTransferElementWidth;
    auto memory = original;
    // Controlled owned state for the whole source, with one changed byte
    // to ensure the copy uses live memory.
    NativeRuntimeEffectBatch setup{"test-restored-tail-setup", true, {}};
    for (unsigned i = 0; i < 0x9392; ++i)
        if (!memory.read_linear_range(0x13006U + i, 1) || i == 3)
            setup.effects.push_back({setup.effects.size() + 1U,
                {NativeRuntimeAddressSpace::linear, std::nullopt, 0x13006U + i}, W::byte,
                NativeRuntimeByteOrder::big_endian, i == 3 ? 0x7bU : 0U});
    const auto put = [&setup](unsigned at, W width, unsigned value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    put(0x204b2, W::byte, 2); put(0x204b3, W::byte, 0xc4);
    put(0x204b8, W::longword, 0x204c0); put(0x204bc, W::longword, 0x202ca);
    assert(memory.apply(setup).accepted);
    DeuterosPostTimerVblankRegisterEon registration;
    registration.accepted = registration.eon_registered = true;
    registration.generation = 1; registration.node = 0x204aa;
    registration.handler = 0x202ca; registration.data = 0x204c0;
    registration.stop_before_address = 0x37f62;
    auto stale = registration; stale.stop_before_address = 0x3806e;
    const auto revision = memory.revision();
    assert(!copy_deuteros_restored_view_tail(stale, memory).accepted && memory.revision() == revision);
    const auto source = memory.read_linear_range(0x13006, 0x9392);
    const auto copied = copy_deuteros_restored_view_tail(registration, memory);
    if (!copied.accepted) throw std::runtime_error(copied.error);
    const auto destination = memory.read_linear_range(0x66000, 0x9392);
    assert(source && destination && *source == *destination && (*destination)[3] == 0x7b
        && copied.stop_before_address == 0x37f7a && copied.byte_count == 0x9392 && copied.generation == 1);
}
} // namespace eon::test
