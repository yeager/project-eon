#pragma once

#include "engine/deuteros_amiga_post_timer_main_graphics_setup_eon.hpp"
#include "engine/deuteros_amiga_post_timer_main_load_view_eon.hpp"
#include "engine/deuteros_amiga_post_timer_main_display_prefix_eon.hpp"
#include "engine/deuteros_amiga_post_timer_main_task_eon.hpp"
#include "engine/deuteros_amiga_post_timer_main_port_eon.hpp"
#include "engine/deuteros_amiga_post_timer_main_device_eon.hpp"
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
            const auto task = advance_deuteros_post_timer_bootstrap_find_task(result, user, memory);
            assert(task.accepted && task.task == 0x1100 && task.port == 0x1285e
                && task.stop_before_address == 0x128ea);
            auto detached_task = task; detached_task.generation = 2;
            assert(!advance_deuteros_post_timer_bootstrap_add_port(result, detached_task, memory).accepted);
            const auto port = advance_deuteros_post_timer_bootstrap_add_port(result, task, memory);
            assert(port.accepted && port.stop_before_address == 0x12910 && port.request == 0x12826);
            assert(deuteros_action_button_detail::read(memory, 0x12822, 4) == 0x12826);
            assert(deuteros_action_button_detail::read(memory, 0x12834, 4) == 0x1285e);
            auto detached_port = port; detached_port.generation = 2;
            assert(!advance_deuteros_post_timer_bootstrap_open_device(result, detached_port, memory).accepted);
            const auto opened = advance_deuteros_post_timer_bootstrap_open_device(result, port, memory);
            assert(opened.accepted && opened.stop_before_address == 0x12a6a);
            assert(deuteros_action_button_detail::read(memory, 0x1283a, 4) == opened.device);
            assert(deuteros_action_button_detail::read(memory, 0x12856, 4) == 0xffffffffU);
            for (const unsigned display : {0x70000U, 0x8ab00U, 0x1234ab00U}) {
                write(0x12ff4, display);
                const auto dispatch = advance_deuteros_post_timer_bootstrap_dispatch(result, opened, memory);
                const bool configured = (display & 0xffffU) == 0xab00;
                assert(dispatch.accepted && dispatch.d0 == display
                    && dispatch.call == (configured ? 0x12a7eU : 0x12a76U)
                    && dispatch.target == (configured ? 0x12932U : 0x13000U));
                const auto request = prepare_deuteros_post_timer_bootstrap_request(result, dispatch, memory);
                assert(request.accepted == configured);
                if (configured) {
                    assert(request.stop_before_address == 0x12950);
                    assert(deuteros_action_button_detail::read(memory, 0x1284a, 4) == 1);
                    assert(deuteros_action_button_detail::read(memory, 0x12842, 2) == 9);
                    assert(deuteros_action_button_detail::read(memory, 0x12844, 1) == 0);
                    auto stale = request; stale.generation = 2;
                    assert(!resume_deuteros_post_timer_bootstrap_request(result, stale, memory).accepted);
                    const auto returned = resume_deuteros_post_timer_bootstrap_request(result, request, memory);
                    assert(returned.accepted && returned.stop_before_address == 0x12a92 && returned.vector == -0x1c8);
                    assert(deuteros_action_button_detail::read(memory, 0x12842, 2) == 0x8005);
                    const auto profile = advance_deuteros_post_timer_bootstrap_profile(result, returned, memory);
                    assert(profile.accepted && profile.stop_before_address == 0x12aa8
                        && profile.return_address == 0x12aaa && profile.d0_low == 16);
                    assert(profile.table_address == 0x12a46 && profile.target == 0x12b1c);
                    auto stale_return = returned; stale_return.generation = 2;
                    assert(!advance_deuteros_post_timer_bootstrap_profile(result, stale_return, memory).accepted);
                    auto stale_profile = profile; stale_profile.generation = 2;
                    assert(!prepare_deuteros_post_timer_bootstrap_load(result, stale_profile, memory).accepted);
                    const auto load = prepare_deuteros_post_timer_bootstrap_load(result, profile, memory);
                    assert(load.accepted && load.stop_before_address == 0x12ad2 && load.destination == 0x20000
                        && load.length == 0x4200 && load.disk_offset == 0x5800);
                    assert(deuteros_action_button_detail::read(memory, 0x12842, 2) == 0x8002);
                    assert(deuteros_action_button_detail::read(memory, 0x1284a, 4) == 0x4200);
                    assert(deuteros_action_button_detail::read(memory, 0x12852, 4) == 0x5800);
                    auto stale_load = load; stale_load.generation = 2;
                    assert(!complete_deuteros_post_timer_bootstrap_main_load(result, stale_load, disk, memory).accepted);
                    const auto completed = complete_deuteros_post_timer_bootstrap_main_load(result, load, disk, memory);
                    assert(completed.accepted == !disk.data_disk());
                    if (completed.accepted) {
                        assert(completed.stop_before_address == 0x12aee);
                        auto stale_completed = completed; stale_completed.generation = 2;
                        assert(!advance_deuteros_post_timer_bootstrap_main_cleanup(result, stale_completed, memory).accepted);
                        const auto cleanup = advance_deuteros_post_timer_bootstrap_main_cleanup(result, completed, memory);
                        assert(cleanup.accepted && cleanup.stop_before_address == 0x12afc && cleanup.vector == -0x1c2);
                        const auto next = finish_deuteros_post_timer_bootstrap_main_cleanup(result, cleanup, memory);
                        assert(next.accepted && next.destination == 0x20000 && next.stop_before_address == 0x20000
                            && next.profile == 4);
                        auto detached = memory;
                        assert(detached.apply({"detached-main-entry", true, {{1,
                            {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20002},
                            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0xff}}}).accepted);
                        assert(!finish_deuteros_post_timer_bootstrap_main_cleanup(result, cleanup, detached).accepted);
                        assert(!enter_deuteros_post_timer_main_stage(next, detached).accepted);
                        auto entry_memory = memory;
                        const auto entry = enter_deuteros_post_timer_main_stage(next, entry_memory);
                        assert(entry.accepted && entry.stop_before_address == 0x2174a
                            && entry.a1 == 0x12826 && entry.a7 == 0x22296 && entry.profile == 4);
                        assert(deuteros_action_button_detail::read(entry_memory, 0x20976, 4) == 0x12826);
                        assert(deuteros_action_button_detail::read(entry_memory, 0x21704, 2) == 4);
                        const auto super = advance_deuteros_post_timer_main_superstate(entry, entry_memory);
                        assert(super.accepted && super.stop_before_address == 0x21758 && super.next_d0 == 0x7fff0);
                        auto stale_super = super; stale_super.exec_base = 0;
                        assert(!advance_deuteros_post_timer_main_userstate(entry, stale_super, entry_memory).accepted);
                        const auto user = advance_deuteros_post_timer_main_userstate(entry, super, entry_memory);
                        assert(user.accepted && user.stop_before_address == 0x20068
                            && user.supervisor_stack == 0x7fff0);
                        DeuterosAmigaGraphicsEonCheckpoint graphics;
                        graphics.generation = 1;
                        assert(!advance_deuteros_post_timer_main_graphics_open(entry, user, graphics, entry_memory).accepted);
                        graphics.library_token = 0x1400;
                        const auto opened_graphics = advance_deuteros_post_timer_main_graphics_open(
                            entry, user, graphics, entry_memory);
                        assert(opened_graphics.accepted && opened_graphics.stop_before_address == 0x200b2
                            && opened_graphics.library == graphics.library_token);
                        assert(deuteros_action_button_detail::read(entry_memory, 0x12fec, 4) == graphics.library_token);
                        assert(!advance_deuteros_post_timer_main_graphics_setup(opened_graphics, entry_memory).accepted);
                        assert(entry_memory.apply({"test-main-display-cells", true, {
                            {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x12ff4}, W::longword,
                                NativeRuntimeByteOrder::big_endian, 0x8ab00},
                            {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x12ff0}, W::longword,
                                NativeRuntimeByteOrder::big_endian, 0x70000}}}).accepted);
                        const auto setup = advance_deuteros_post_timer_main_graphics_setup(opened_graphics, entry_memory);
                        assert(setup.accepted && setup.stop_before_address == 0x200b2 && setup.display_base == 0x8ab00);
                        assert(deuteros_action_button_detail::read(entry_memory, 0x20128, 4) == 0x8ab00);
                        assert(deuteros_action_button_detail::read(entry_memory, 0x20124, 4) == 0x70000);
                        assert(!advance_deuteros_post_timer_main_load_view(
                            opened_graphics, setup, graphics, entry_memory).accepted);
                        NativeRuntimeEffectBatch view_fixture{"test-main-view-links", true, {}};
                        const auto add_view = [&view_fixture](std::uint32_t address, W width, std::uint32_t value) {
                            view_fixture.effects.push_back({view_fixture.effects.size() + 1U,
                                {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
                                NativeRuntimeByteOrder::big_endian, value});
                        };
                        add_view(0x12e00, W::longword, 0x12e12);
                        add_view(0x12e04, W::longword, 0x12e12);
                        add_view(0x12f04, W::longword, 0x12f12);
                        add_view(0x12e16, W::longword, 0x50000);
                        add_view(0x12f16, W::longword, 0x51000);
                        add_view(0x12e2a, W::word, 320);
                        add_view(0x12e2c, W::word, 200);
                        add_view(0x12e36, W::longword, 0x12e62);
                        add_view(0x12e66, W::longword, 0x12e3a);
                        add_view(0x12e3a, W::word, 40);
                        add_view(0x12e3c, W::word, 200);
                        add_view(0x12e3f, W::byte, 4);
                        for (std::uint32_t i = 0; i < 4; ++i)
                            add_view(0x12e42 + i * 4U, W::longword, 0x8ab00 + i * 8000U);
                        assert(entry_memory.apply(view_fixture).accepted);
                        auto stale_graphics = graphics;
                        ++stale_graphics.generation;
                        assert(!advance_deuteros_post_timer_main_load_view(
                            opened_graphics, setup, stale_graphics, entry_memory).accepted);
                        const auto loaded_view = advance_deuteros_post_timer_main_load_view(
                            opened_graphics, setup, graphics, entry_memory);
                        assert(loaded_view.accepted && loaded_view.stop_before_address == 0x2177c
                            && loaded_view.view == 0x12e00 && !loaded_view.original_execution_observed);
                        assert(deuteros_action_button_detail::read(entry_memory, 0x2012c, 2) == 0);
                        assert(deuteros_action_button_detail::read(entry_memory, 0x20510, 4) == 0x8ab00);
                        assert(deuteros_action_button_detail::read(entry_memory, 0x20c20, 4) == 0x8ab00);
                        const auto sound_stage = advance_deuteros_post_timer_main_sound_stage(loaded_view, entry_memory);
                        assert(sound_stage.accepted && sound_stage.stop_before_address == 0x21782);
                        assert(deuteros_action_button_detail::read(entry_memory, 0x22a30, 1) == 0);
                        assert(deuteros_action_button_detail::read(entry_memory, 0x22a6c, 2) == 15);
                        auto broken_display = entry_memory;
                        assert(broken_display.apply({"test-main-detached-viewport", true, {{1,
                            {NativeRuntimeAddressSpace::linear, std::nullopt, 0x12e04}, W::longword,
                            NativeRuntimeByteOrder::big_endian, 0}}}).accepted);
                        const auto before = broken_display.revision();
                        assert(!advance_deuteros_post_timer_main_display_prefix(sound_stage, broken_display).accepted);
                        assert(broken_display.revision() == before);
                        const auto display_prefix = advance_deuteros_post_timer_main_display_prefix(sound_stage, entry_memory);
                        assert(display_prefix.accepted && display_prefix.stop_before_address == 0x217d8
                            && !display_prefix.original_execution_observed);
                        assert(display_prefix.audio[0].dma_writes[0] == 15
                            && display_prefix.audio[0].dma_writes[1] == 0x8000
                            && display_prefix.audio[1].dma_writes[0] == 0
                            && display_prefix.audio[1].dma_writes[1] == 0x800f);
                        for (unsigned i = 0; i < 2; ++i) {
                            const auto viewport = deuteros_action_button_detail::read(entry_memory, 0x12e04 + i * 0x100, 4);
                            assert(viewport);
                            const auto copper = deuteros_action_button_detail::read(entry_memory, *viewport + 4, 4);
                            assert(copper && display_prefix.copper_pointer_cells[i] == *copper + 4);
                            assert(deuteros_action_button_detail::read(entry_memory, 0x2197a + i * 4, 4) == *copper + 4);
                        }
                        auto no_exec = entry_memory;
                        assert(no_exec.apply({"test-main-detached-exec", true, {{1,
                            {NativeRuntimeAddressSpace::linear, std::nullopt, 4}, W::longword,
                            NativeRuntimeByteOrder::big_endian, 0}}}).accepted);
                        const auto no_exec_revision = no_exec.revision();
                        assert(!advance_deuteros_post_timer_main_task(display_prefix, no_exec).accepted);
                        assert(no_exec.revision() == no_exec_revision);
                        const auto main_task = advance_deuteros_post_timer_main_task(display_prefix, entry_memory);
                        assert(main_task.accepted && main_task.task == 0x1100 && main_task.port == 0x20954
                            && main_task.stop_before_address == 0x209ca && !main_task.original_execution_observed);
                        assert(deuteros_action_button_detail::read(entry_memory, 0x2095e, 4) == 0x20982);
                        assert(deuteros_action_button_detail::read(entry_memory, 0x20964, 4) == main_task.task);
                        assert(deuteros_action_button_detail::read(entry_memory, 0x20963, 1) == 1);
                        auto broken_port = entry_memory;
                        assert(broken_port.apply({"test-main-detached-port", true, {{1,
                            {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20964}, W::longword,
                            NativeRuntimeByteOrder::big_endian, 0}}}).accepted);
                        const auto port_revision = broken_port.revision();
                        assert(!advance_deuteros_post_timer_main_port(main_task, broken_port).accepted);
                        assert(broken_port.revision() == port_revision);
                        const auto main_port = advance_deuteros_post_timer_main_port(main_task, entry_memory);
                        assert(main_port.accepted && main_port.port == 0x20954 && main_port.request == 0x2091c
                            && main_port.stop_before_address == 0x209f0 && !main_port.original_execution_observed);
                        assert(deuteros_action_button_detail::read(entry_memory, 0x20976, 4) == 0x2091c);
                        assert(deuteros_action_button_detail::read(entry_memory, 0x2092a, 4) == 0x20954);
                        auto broken_request = entry_memory;
                        assert(broken_request.apply({"test-main-detached-request", true, {{1,
                            {NativeRuntimeAddressSpace::linear, std::nullopt, 0x2092a}, W::longword,
                            NativeRuntimeByteOrder::big_endian, 0}}}).accepted);
                        const auto request_revision = broken_request.revision();
                        assert(!advance_deuteros_post_timer_main_device(main_port, broken_request).accepted);
                        assert(broken_request.revision() == request_revision);
                        const auto main_device = advance_deuteros_post_timer_main_device(main_port, entry_memory);
                        assert(main_device.accepted && main_device.stop_before_address == 0x217e4
                            && main_device.device == 0x1200 && main_device.unit == 0x1300
                            && !main_device.original_execution_observed);
                        assert(deuteros_action_button_detail::read(entry_memory, 0x20930, 4) == 0x1200);
                        assert(deuteros_action_button_detail::read(entry_memory, 0x20934, 4) == 0x1300);
                        assert(deuteros_action_button_detail::read(entry_memory, 0x2094c, 4) == 0xffffffffU);
                        assert(deuteros_action_button_detail::read(entry_memory, 0x2093a, 1) == 0);
                        assert(deuteros_action_button_detail::read(memory, 0x12842, 2) == 9);
                        assert(deuteros_action_button_detail::read(memory, 0x1284a, 4) == 0);
                        assert(memory.read_linear_range(0x20000, 0x4200)
                            == std::optional<std::vector<std::uint8_t>>(
                                std::vector<std::uint8_t>(disk.range(0x5800, 0x4200)->begin(),
                                    disk.range(0x5800, 0x4200)->end())));
                    }
                }
            }
            auto detached_opened = opened; detached_opened.generation = 2;
            assert(!advance_deuteros_post_timer_bootstrap_dispatch(result, detached_opened, memory).accepted);
            auto detached = result; detached.generation = 0;
            assert(!begin_deuteros_post_timer_bootstrap_reset(detached, memory));
            write(4, 0);
            assert(!begin_deuteros_post_timer_bootstrap_reset(result, memory));
            assert(!advance_deuteros_post_timer_bootstrap_superstate(result, memory).accepted);
        }
    }
}
} // namespace eon::test
