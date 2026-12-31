#pragma once

#include "engine/deuteros_amiga_post_timer_bootstrap_userstate_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_post_timer_bootstrap_handoff(const NativeRuntimeMemory& original,
    const DeuterosResearchMountedDiskEon& disk) {
    using W = MemoryTransferElementWidth;
    auto memory = original;
    const auto write = [&memory](unsigned at, unsigned value) {
        assert(memory.apply({"test-bootstrap-" + std::to_string(memory.revision()), true,
            {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at}, W::longword,
                NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    write(0x204b8, 0x204c0);
    write(0x204bc, 0x202ca);
    write(0x206a0, 0x205e4);
    write(4, 0x1000);
    const auto track = disk.range(0x2c00, 0x1600);
    assert(track);
    NativeRuntimeEffectBatch image{"test-bootstrap-reset-image", true, {}};
    for (unsigned i = 0; i < track->size(); ++i)
        image.effects.push_back({i + 1U, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x12800U + i},
            W::byte, NativeRuntimeByteOrder::big_endian, (*track)[i]});
    assert(memory.apply(image).accepted);
    DeuterosPostTimerVblankRegisterEon registration;
    registration.accepted = registration.eon_registered = true;
    registration.generation = 1; registration.stop_before_address = 0x3803e;
    DeuterosAmigaGraphicsEonCheckpoint graphics;
    graphics.generation = 1;
    for (const unsigned base : {0x8ab00U, 0x70000U}) {
        graphics.display_base = base;
        write(0x12ff4, base);
        const auto view = inspect_deuteros_registered_view_restore(registration, graphics, memory);
        assert(view.accepted && view.generation == 1 && view.caller_address == 0x3803e
            && view.restoration_required == (base == 0x8ab00)
            && view.stop_before_address == (base == 0x8ab00 ? 0x37f0aU : 0x38042U));
        DeuterosPostTimerViewExecCleanupEon cleanup;
        cleanup.accepted = cleanup.eon_cleanup_applied = true;
        cleanup.generation = 1; cleanup.stop_before_address = 0x38032;
        const auto revision = memory.revision();
        assert(!handoff_deuteros_restored_view_bootstrap(view, cleanup, 2, memory).accepted);
        assert(memory.revision() == revision);
        const auto result = handoff_deuteros_restored_view_bootstrap(view, cleanup, 1, memory);
        assert(result.accepted == (base != 0x8ab00));
        if (result.accepted) {
            assert(result.stop_before_address == 0x12800 && result.disk_request == 0x205e4 && result.mode == 4);
            assert(deuteros_action_button_detail::read(memory, 0x12ff8, 4) == 0x205e4);
            assert(deuteros_action_button_detail::read(memory, 0x12ffc, 4) == 4);
            const auto reset = begin_deuteros_post_timer_bootstrap_reset(result, memory);
            assert(reset && reset->next_call == 0x1280a && reset->stack_top == 0x12dca);
            const auto super = advance_deuteros_post_timer_bootstrap_superstate(result, memory);
            assert(super.accepted && super.stop_before_address == 0x12818
                && super.active_stack == 0x12dca && super.saved_supervisor_stack == 0x7fff0
                && super.next_d0 == 0x7ff00);
            auto detached_super = super; detached_super.generation = 2;
            assert(!advance_deuteros_post_timer_bootstrap_userstate(result, detached_super, memory).accepted);
            const auto user = advance_deuteros_post_timer_bootstrap_userstate(result, super, memory);
            assert(user.accepted && user.active_stack == 0x12dca && user.supervisor_stack == 0x7ff00
                && user.stop_before_address == 0x128be);
            assert(deuteros_action_button_detail::read(memory, 0x12a34, 2) == 4);
            assert(deuteros_action_button_detail::read(memory, 0x12822, 4) == 0x205e4);
            auto detached = result; detached.generation = 0;
            assert(!begin_deuteros_post_timer_bootstrap_reset(detached, memory));
            write(4, 0);
            assert(!begin_deuteros_post_timer_bootstrap_reset(result, memory));
            assert(!advance_deuteros_post_timer_bootstrap_superstate(result, memory).accepted);
        }
    }
}
} // namespace eon::test
