#pragma once

#include "engine/deuteros_amiga_time_idle_initial_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_amiga_time_idle_initial(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using W=MemoryTransferElementWidth;
    auto memory=original;
    const auto set=[](NativeRuntimeMemory& target,unsigned at,W width,unsigned value) {
        assert(target.apply({"time-idle-fixture-"+std::to_string(at),true,{{1,
            {NativeRuntimeAddressSpace::linear,std::nullopt,at},width,
            NativeRuntimeByteOrder::big_endian,value}}}).accepted);
    };
    set(memory,0x20291,W::byte,0);
    set(memory,0x1c396,W::byte,0);
    set(memory,0x1ffd4,W::word,1);
    set(memory,0x202bc,W::word,1);
    set(memory,0x23f5e,W::word,2);
    set(memory,0x2027c,W::word,17);
    set(memory,0x38cba,W::word,0xffff);
    DeuterosAmigaCallbackActionPlanarEonCheckpoint planar;
    planar.generation=1; planar.host_event_count=3; planar.eon_applied=true;
    planar.stop_before_address=0x23f78; planar.prior_word=2; planar.next_word=1;
    auto damaged=memory;
    set(damaged,0x23ca8,W::byte,*read(damaged,0x23ca8,1)^1U);
    const auto checksum=damaged.checksum();
    assert(!begin_deuteros_amiga_time_idle_initial(planar,damaged).accepted);
    assert(damaged.checksum()==checksum);
    const auto waiting=begin_deuteros_amiga_time_idle_initial(planar,memory);
    assert(waiting.accepted && waiting.checkpoint.stop_before_address==0x23f96);
    assert(waiting.checkpoint.phase==DeuterosAmigaActionButtonPhase::waiting_release);
    assert(read(memory,0x38cba,2)==0 && read(memory,0x20276,2)==17
        && read(memory,0x2027c,2)==0x38 && read(memory,0x2027e,2)==0x3c
        && read(memory,0x20280,4)==0x64);
    // The idle call has returned without delivering a pending turn.
    assert(!waiting.checkpoint.initial_time_called);
    assert(read(memory,0x20291,1)==0);
    auto pending=original;
    set(pending,0x20291,W::byte,1);
    const auto pending_checksum=pending.checksum();
    assert(!begin_deuteros_amiga_time_idle_initial(planar,pending).accepted);
    assert(pending.checksum()==pending_checksum);
}
} // namespace eon::test
