#pragma once

#include "engine/deuteros_amiga_post_timer_view_restore_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_post_timer_view_restore(const NativeRuntimeMemory& original) {
    using W = MemoryTransferElementWidth;
    auto memory = original;
    const auto write = [&memory](unsigned at, W width, unsigned value) {
        assert(memory.apply({"test-post-view-restore-" + std::to_string(memory.revision()), true,
            {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
                NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    write(0x204b8, W::longword, 0x204c0);
    write(0x204bc, W::longword, 0x202ca);
    DeuterosPostTimerVblankRegisterEon registration;
    registration.accepted = registration.eon_registered = true;
    registration.generation = 1; registration.stop_before_address = 0x3806e;
    DeuterosAmigaGraphicsEonCheckpoint graphics;
    graphics.generation = 1;
    for (const unsigned base : {0x8ab00U, 0x70000U}) {
        graphics.display_base = base;
        write(0x12ff4, W::longword, base);
        const auto revision = memory.revision();
        const auto result = inspect_deuteros_post_timer_view_restore(registration, graphics, memory);
        assert(result.accepted && result.restoration_required == (base == 0x8ab00)
            && result.stop_before_address == (base == 0x8ab00 ? 0x37f0aU : 0x38072U)
            && memory.revision() == revision);
    }
    ++graphics.generation;
    assert(!inspect_deuteros_post_timer_view_restore(registration, graphics, memory).accepted);
}
} // namespace eon::test
