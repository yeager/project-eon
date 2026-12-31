#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "engine/millennium_dos_mcga_timed_status_background.hpp"
#include "engine/millennium_dos_post_gx_final_video_return_eon.hpp"
#include "engine/millennium_dos_post_gx_ega_return_eon.hpp"
#include "engine/millennium_dos_post_gx_index_setup_eon.hpp"
#include "engine/millennium_dos_console_input.hpp"
#include "engine/millennium_dos_research_completion.hpp"
#include "engine/millennium_dos_sibm_sample_playback.hpp"
#include "engine/millennium_dos_virtual_vga_eon_compatibility.hpp"

#include <cassert>
#include <utility>
#include <tuple>

static void test_millennium_dos_map_local_navigation(const std::span<const std::uint8_t> game) {
    using namespace eon;
    {
        constexpr std::uint16_t cs = 0x4000;
        NativeRuntimeMemory memory;
        NativeRuntimeEffectBatch setup{"test-map-f9-owned-code", true, {}};
        const auto put = [&](unsigned address, std::uint8_t value) {
            setup.effects.push_back({setup.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, cs, address},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
        };
        for (const auto& [start, size] : {std::pair{0x7339U, 0x4bU}, {0x731aU, 0x1dU},
                 {0x7a9dU, 0x0eU}, {0x7b47U, 0x2bU}, {0x7acfU, 4U}, {0x4124U, 0x1cU}, {0x4193U, 0x17U},
                 {0x73cfU, 0x18U}, {0xa2a0U, 0x12U}, {0x4111U, 0x13U}})
            for (unsigned i = 0; i < size; ++i) put(start + i, game[start - 0x100U + i]);
        for (const unsigned offset : {0xa19eU, 0xa19fU, 0xda39U, 0x6e2fU, 0x0121U,
                 0xdb4bU, 0x07d8U, 0xda41U, 0xdb14U, 0x2f23U, 0x2f36U,
                 0x40efU, 0x40f0U, 0x40ddU, 0x40deU, 0x40dfU, 0x40e0U,
                 0x40f5U, 0x40f6U, 0x40d9U, 0x40daU, 0x40dbU, 0x40dcU}) put(offset, 0);
        put(0xda06, 9); put(0xda0a, 3); put(0xdb4c, 1); put(0xdb4d, 2); put(0xdb4e, 0x89);
        put(0xdb12, 9); put(0x07f9, 0); put(0x07d9, 1); put(0xda05, 4);
        assert(memory.apply(setup).accepted);
        MillenniumDosPostGxSequenceCheckpoint action;
        action.generation = 1; action.game_segment = cs;
        action.next_instruction = 0x76e8; action.next_target = action.cx = 0x7339;
        // A map reset can leave F9 below the F8 preflight group. The
        // source skips $731a and redraws only when $da09 is clear.
        for (const std::uint8_t redraw : {std::uint8_t{0}, std::uint8_t{1}}) {
            auto direct_memory = memory;
            NativeRuntimeEffectBatch state{"test-map-f9-direct", true, {}};
            for (const auto& [offset, value] : {std::pair{0xda06U, 1U}, {0xda0aU, 0U},
                     {0xda09U, unsigned(redraw)}})
                state.effects.push_back({state.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::dos_segmented, cs, offset},
                    MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
            assert(direct_memory.apply(state).accepted);
            const auto start = advance_millennium_dos_map_local_navigation(game, action, direct_memory);
            assert(start.accepted && direct_memory.apply(start.effects).accepted);
            const auto direct = advance_millennium_dos_map_local_navigation(game, start.checkpoint, direct_memory);
            assert(direct.accepted && direct.checkpoint.next_instruction == (redraw ? 0x737e : 0x7948)
                && direct.checkpoint.next_target == (redraw ? 0x4124 : 0)
                && direct_memory.apply(direct.effects).accepted);
            assert(direct_memory.read_dos_owned_byte(cs, 0xda30) == 0);
        }
        {
            auto nested_memory = memory;
            NativeRuntimeEffectBatch state{"test-map-f9-nested", true, {}};
            state.effects.push_back({1, {NativeRuntimeAddressSpace::dos_segmented, cs, 0xda39},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0x11});
            assert(nested_memory.apply(state).accepted);
            const auto start = advance_millennium_dos_map_local_navigation(game, action, nested_memory);
            assert(start.accepted);
            const auto nested = advance_millennium_dos_map_local_navigation(game, start.checkpoint, nested_memory);
            assert(nested.accepted && nested.checkpoint.next_instruction == 0x7a67
                && nested.checkpoint.ax == 0x89 && nested_memory.apply(nested.effects).accepted);
            assert(nested_memory.read_dos_owned_byte(cs, 0xda39) == 0
                && nested_memory.read_dos_owned_byte(cs, 0xda0a) == 3
                && nested_memory.read_dos_owned_byte(cs, 0xdb4e) == 0x89
                && nested_memory.read_dos_owned_byte(cs, 0x6e2f) == 1);
        }
        const auto entered = advance_millennium_dos_map_local_navigation(game, action, memory);
        assert(entered.accepted && entered.checkpoint.map_function_nine
            && entered.checkpoint.next_instruction == 0x7346 && memory.apply(entered.effects).accepted);
        const auto pop = advance_millennium_dos_map_local_navigation(game, entered.checkpoint, memory);
        assert(pop.accepted && pop.checkpoint.next_instruction == 0x7948 && pop.checkpoint.ax == 2
            && memory.apply(pop.effects).accepted);
        assert(memory.read_dos_owned_byte(cs, 0xda0a) == 2 && memory.read_dos_owned_byte(cs, 0xda06) == 2);
        auto timer = pop.checkpoint;
        timer.next_instruction = 0x737e; timer.next_target = 0x4124;
        const auto scheduled = advance_millennium_dos_map_local_navigation(game, timer, memory);
        assert(scheduled.accepted && scheduled.checkpoint.next_instruction == 0x73cc
            && memory.apply(scheduled.effects).accepted);
        assert(memory.read_dos_owned_byte(cs, 0x40ef) == 0x13);
        auto animation = scheduled.checkpoint;
        animation.next_instruction = 0x73cf; animation.next_target = 0xa2a0;
        const auto idle = advance_millennium_dos_map_local_navigation(game, animation, memory);
        assert(idle.accepted && idle.checkpoint.next_instruction == 0x73d2);
        const auto held = advance_millennium_dos_map_local_navigation(
            game, idle.checkpoint, memory, MillenniumDosMouseState{0, 0, 1});
        assert(held.accepted && held.checkpoint.next_instruction == 0x73cc
            && held.checkpoint.next_target == 0x7bcb);
        {
            // A completed research event sets $da41 through $bcf4.
            // The original checks it before checking the mouse button.
            auto pending = memory;
            NativeRuntimeEffectBatch state{"test-map-f9-pending-bulletin", true, {}};
            const auto put_pending = [&](unsigned at, std::uint8_t value) {
                state.effects.push_back({state.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::dos_segmented, cs, at},
                    MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
            };
            for (unsigned i = 0x15; i < 0x3d; ++i)
                put_pending(0x73d2U + i, game[0x72d2U + i]);
            for (const auto& [start, count] : {std::pair{0x4193U, 0x17U}, {0xbe28U, 0x10U},
                     {0x0b9dU, 0x3aU}, {0x0ae3U, 0x1aU}, {0x4bf7U, 0x70U}})
                for (unsigned i = 0; i < count; ++i)
                    put_pending(start + i, game[start - 0x100U + i]);
            put_pending(0xda41, 1);
            put_pending(0xda05, 4);
            assert(pending.apply(state).accepted);
            for (std::uint8_t buttons : {std::uint8_t{0}, std::uint8_t{1}}) {
                const auto busy = advance_millennium_dos_map_local_navigation(
                    game, idle.checkpoint, pending, MillenniumDosMouseState{0, 0, buttons});
                assert(busy.accepted && busy.checkpoint.next_instruction == 0x73f1
                    && busy.checkpoint.next_target == 0xbe28);
                const auto display = advance_millennium_dos_map_local_navigation(
                    game, busy.checkpoint, pending, MillenniumDosMouseState{0, 0, buttons});
                assert(display.accepted && display.checkpoint.busy_bulletin_active
                    && display.checkpoint.next_instruction == 0xbe2b
                    && display.checkpoint.next_target == 0x52f9);
            }
        }
        const auto right_only = advance_millennium_dos_map_local_navigation(
            game, idle.checkpoint, memory, MillenniumDosMouseState{0, 0, 2});
        assert(right_only.accepted && !right_only.checkpoint.map_function_nine
            && right_only.checkpoint.next_instruction == 0x76e9);
        const auto released = advance_millennium_dos_map_local_navigation(
            game, idle.checkpoint, memory, MillenniumDosMouseState{0, 0, 0});
        assert(released.accepted && !released.checkpoint.map_function_nine
            && released.checkpoint.next_instruction == 0x76e9 && memory.apply(released.effects).accepted);
    }
    {
        constexpr std::uint16_t cs = 0x4000;
        NativeRuntimeMemory memory;
        NativeRuntimeEffectBatch setup{"test-map-f10-owned-code", true, {}};
        const auto put = [&](unsigned address, std::uint8_t value) {
            setup.effects.push_back({setup.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, cs, address},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
        };
        for (const auto& [start, size] : {std::pair{0x7384U, 0x45U}, {0x731aU, 0x1dU},
                 {0x7a9dU, 0x0eU}, {0x4140U, 0x1cU}, {0x73c9U, 0x1fU},
                 {0xa2a0U, 0x12U}, {0x4111U, 0x13U}})
            for (unsigned i = 0; i < size; ++i) put(start + i, game[start - 0x100U + i]);
        for (const unsigned offset : {0xa19eU, 0xa19fU, 0xda39U, 0x6e2fU, 0x0121U,
                 0xdb4bU, 0x07d8U, 0xda41U, 0xdb14U, 0x2f23U, 0x2f36U}) put(offset, 0);
        put(0xda06, 9); put(0xda0a, 3); put(0xdb4c, 1); put(0xdb4d, 2); put(0xdb4e, 0x89);
        put(0xdb12, 9); put(0x07f9, 0); put(0x07d9, 1); put(0xda05, 4);
        for (const unsigned offset : {0x40efU, 0x40f0U, 0x40e1U, 0x40e2U, 0x40e3U, 0x40e4U,
                 0x40f5U, 0x40f6U, 0x40d9U, 0x40daU, 0x40dbU, 0x40dcU}) put(offset, 0);
        assert(memory.apply(setup).accepted);
        MillenniumDosPostGxSequenceCheckpoint action;
        action.generation = 1; action.game_segment = cs;
        action.next_instruction = 0x76e8; action.next_target = action.cx = 0x7384;
        const auto entered = advance_millennium_dos_map_local_navigation(game, action, memory);
        assert(entered.accepted && entered.checkpoint.map_function_ten
            && entered.checkpoint.next_instruction == 0x7391 && memory.apply(entered.effects).accepted);
        const auto unwind = advance_millennium_dos_map_local_navigation(game, entered.checkpoint, memory);
        assert(unwind.accepted && unwind.checkpoint.next_instruction == 0x7948
            && unwind.checkpoint.ax == 1 && memory.apply(unwind.effects).accepted);
        assert(memory.read_dos_owned_byte(cs, 0xda0a) == 1
            && memory.read_dos_owned_byte(cs, 0xda06) == 1);
        auto timer = unwind.checkpoint;
        timer.next_instruction = 0x73c9; timer.next_target = 0x4140;
        const auto scheduled = advance_millennium_dos_map_local_navigation(game, timer, memory);
        assert(scheduled.accepted && scheduled.checkpoint.next_instruction == 0x73cc
            && memory.apply(scheduled.effects).accepted);
        auto animation = scheduled.checkpoint;
        animation.next_instruction = 0x73cf; animation.next_target = 0xa2a0;
        const auto idle = advance_millennium_dos_map_local_navigation(game, animation, memory);
        assert(idle.accepted && idle.checkpoint.next_instruction == 0x73d2);
        const auto released = advance_millennium_dos_map_local_navigation(
            game, idle.checkpoint, memory, MillenniumDosMouseState{0, 0, 0});
        assert(released.accepted && !released.checkpoint.map_function_ten
            && released.checkpoint.next_instruction == 0x76e9 && memory.apply(released.effects).accepted);
    }
    {
        constexpr std::uint16_t cs = 0x4000;
        NativeRuntimeMemory memory;
        NativeRuntimeEffectBatch setup{"test-map-f8-owned-code", true, {}};
        const auto put = [&](unsigned address, std::uint8_t value) {
            setup.effects.push_back({setup.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, cs, address},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
        };
        for (const auto& [start, size] : {std::pair{0x7306U, 0x37U}, {0x7b47U, 0x2bU},
                 {0x7a9dU, 0x0eU}, {0x7acfU, 4U}, {0x7a99U, 3U}, {0x5b94U, 1U},
                 {0x76e8U, 2U}, {0x09faU, 0x51U}})
            for (unsigned i = 0; i < size; ++i) put(start + i, game[start - 0x100U + i]);
        put(0xda39, 0x11); put(0x6e2f, 0); put(0x07d8, 0); put(0x07f9, 1);
        put(0x2f23, 0); put(0x2f36, 0);
        assert(memory.apply(setup).accepted);
        MillenniumDosPostGxSequenceCheckpoint action;
        action.generation = 1; action.game_segment = cs;
        action.next_instruction = 0x76e8; action.next_target = action.cx = 0x7306;
        const auto entered = advance_millennium_dos_map_local_navigation(game, action, memory);
        assert(entered.accepted && entered.checkpoint.map_function_eight
            && entered.checkpoint.next_instruction == 0x7a67 && entered.checkpoint.ax == 0x89);
        assert(memory.apply(entered.effects).accepted);
        assert(memory.read_dos_owned_byte(cs, 0xda39) == 0
            && memory.read_dos_owned_byte(cs, 0xda0a) == 3
            && memory.read_dos_owned_byte(cs, 0xdb4e) == 0x89);
        auto tail = entered.checkpoint;
        tail.map_high_navigation = true;
        tail.next_instruction = 0x7a99; tail.next_target = 0x5b1f;
        MillenniumDosPostGxEgaReturnCheckpoint comparison;
        comparison.generation = 1; comparison.game_segment = cs;
        comparison.next_instruction = 0x5b94;
        const auto returned = resume_millennium_dos_post_gx_sequence(game, tail, comparison, memory);
        assert(returned.accepted && returned.checkpoint.next_instruction == 0x7312
            && returned.checkpoint.next_target == 0x09fa);
        const auto released = advance_millennium_dos_map_local_navigation(game, returned.checkpoint, memory);
        assert(released.accepted && !released.checkpoint.map_function_eight
            && released.checkpoint.next_instruction == 0x76e9);
    }
    {
        constexpr std::uint16_t cs = 0x4000;
        NativeRuntimeMemory map_memory;
        NativeRuntimeEffectBatch setup{"test-map-local-owned-code", true, {}};
        const auto put = [&](unsigned address, std::uint8_t value) {
            setup.effects.push_back({setup.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, cs, address},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
        };
        for (const auto& [start, size] : {std::pair{0x76dcU, 0x14U}, {0x79faU, 0x6dU},
                 {0x7948U, 0x54U}, {0x7924U, 0x24U}, {0x79a0U, 10U}})
            for (unsigned i = 0; i < size; ++i) put(start + i, game[start - 0x100U + i]);
        const auto selector = game[0x79a0U - 0x100U];
        assert(selector == 4);
        const auto table = 0x78f4U + 2U * selector;
        const auto stream = static_cast<unsigned>(game[table - 0x100U])
            | (static_cast<unsigned>(game[table + 1U - 0x100U]) << 8U);
        assert(stream == 0x7830);
        put(table, game[table - 0x100U]); put(table + 1U, game[table + 1U - 0x100U]);
        for (unsigned i = 0; i < 5; ++i) put(stream + i, game[stream + i - 0x100U]);
        put(0xda06, 0); put(0xda13, 0); put(0xda0a, 0); put(0x6e2f, 0);
        assert(map_memory.apply(setup).accepted);
        MillenniumDosPostGxSequenceCheckpoint action;
        action.generation = 1; action.game_segment = cs;
        action.next_instruction = 0x76e8; action.next_target = 0x79fa; action.cx = 0x79fa;
        const auto entered = advance_millennium_dos_map_local_navigation(game, action, map_memory);
        assert(entered.accepted && entered.checkpoint.map_navigation
            && entered.checkpoint.next_instruction == 0x79fa);
        const auto selected = advance_millennium_dos_map_local_navigation(game, entered.checkpoint, map_memory);
        assert(selected.accepted && selected.checkpoint.next_instruction == 0x7948
            && selected.checkpoint.ax == selector && map_memory.apply(selected.effects).accepted);
        const auto dispatched = advance_millennium_dos_map_local_navigation(game, selected.checkpoint, map_memory);
        assert(dispatched.accepted && dispatched.checkpoint.next_instruction == 0x7943
            && dispatched.checkpoint.next_target == 0x5b1f && dispatched.checkpoint.remaining == 1
            && dispatched.checkpoint.ax == 6 && map_memory.apply(dispatched.effects).accepted);
        assert(map_memory.read_dos_owned_byte(cs, 0xda06) == selector);
        assert(map_memory.read_dos_owned_byte(cs, 0xdb4c) == selector);
        assert(!advance_millennium_dos_map_local_navigation(game, action, NativeRuntimeMemory{}).accepted);
    }
    {
        constexpr std::uint16_t cs = 0x4000;
        NativeRuntimeMemory memory;
        NativeRuntimeEffectBatch setup{"test-map-high-owned-code", true, {}};
        const auto put = [&](unsigned address, std::uint8_t value) {
            setup.effects.push_back({setup.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, cs, address},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
        };
        for (const auto& [start, size] : {std::pair{0x76dcU, 0x14U}, {0x79faU, 0x6dU},
                 {0x7948U, 0x54U}, {0x7924U, 0x24U}, {0x79a0U, 0x14U},
                 {0x7a67U, 0x36U}, {0x7892U, 0x4cU}, {0x7886U, 0x0cU}, {0x7906U, 2U},
                 {0x5b1fU, 27U}, {0x5b94U, 1U}, {0x799cU, 4U}, {0xd3abU, 6U}})
            for (unsigned i = 0; i < size; ++i) {
                const auto address = start + i;
                put(address, game[address - 0x100U]);
            }
        put(0xda06, 1); put(0xda13, 0); put(0xda0a, 0); put(0x6e2f, 0);
        put(0x105c, 180); put(0x105d, 0);
        assert(memory.apply(setup).accepted);
        MillenniumDosPostGxSequenceCheckpoint action;
        action.generation = 1; action.game_segment = cs;
        action.next_instruction = 0x76e8; action.next_target = 0x79fa; action.cx = 0x79fa;
        const auto entered = advance_millennium_dos_map_local_navigation(game, action, memory);
        assert(entered.accepted);
        const auto selected = advance_millennium_dos_map_local_navigation(game, entered.checkpoint, memory);
        assert(selected.accepted && selected.checkpoint.next_instruction == 0x7a67
            && selected.checkpoint.ax == 0x80 && memory.apply(selected.effects).accepted);
        const auto staged = advance_millennium_dos_map_local_navigation(game, selected.checkpoint, memory);
        assert(staged.accepted && staged.checkpoint.map_high_navigation && staged.checkpoint.ax == 9
            && staged.checkpoint.next_instruction == 0x7948 && memory.apply(staged.effects).accepted);
        assert(memory.read_dos_owned_byte(cs, 0x7886) == 0
            && memory.read_dos_owned_byte(cs, 0x788e) == 8
            && memory.read_dos_owned_byte(cs, 0x7891) == 8);
        const auto nested = advance_millennium_dos_map_local_navigation(game, staged.checkpoint, memory);
        assert(nested.accepted && nested.checkpoint.next_instruction == 0x792a
            && (nested.checkpoint.ax & 0xffU) == 0x0a && nested.checkpoint.remaining == 1
            && memory.apply(nested.effects).accepted);
        assert(memory.read_dos_owned_byte(cs, 0xda06) == 9);
        auto nested_return = nested.checkpoint;
        nested_return.remaining = 0;
        nested_return.next_instruction = 0x799a;
        nested_return.next_target = 0;
        const auto returned = resume_millennium_dos_post_gx_caller(game, nested_return, memory);
        assert(returned.accepted && returned.checkpoint.next_instruction == 0x7a89);
        auto restoring_return = nested_return;
        restoring_return.status_sprite_restore_phase = 3;
        restoring_return.map_function_nine = true;
        restoring_return.map_high_navigation = true;
        const auto restored_caller = resume_millennium_dos_post_gx_caller(game, restoring_return, memory);
        assert(restored_caller.accepted && restored_caller.checkpoint.next_instruction == 0x6bea
            && restored_caller.checkpoint.next_target == 0x0eea);
        const auto tail = advance_millennium_dos_map_local_navigation(game, returned.checkpoint, memory);
        assert(tail.accepted && tail.checkpoint.next_instruction == 0x7a99
            && tail.checkpoint.next_target == 0x5b1f && tail.checkpoint.ax == 0x38);
        const auto index = MillenniumDosPostGxIndexSetupEon::execute_sequence(game, tail.checkpoint, memory);
        assert(index.accepted && index.checkpoint.index == 56 && index.checkpoint.scaled_offset == 336);
        MillenniumDosPostGxEgaReturnCheckpoint comparison;
        comparison.generation = 1; comparison.game_segment = cs;
        comparison.ax = comparison.previous_value = 1;
        comparison.next_instruction = 0x5b94;
        const auto resumed = resume_millennium_dos_post_gx_sequence(game, tail.checkpoint, comparison, memory);
        assert(resumed.accepted && !resumed.checkpoint.map_high_navigation
            && resumed.checkpoint.next_instruction == 0x76e9 && resumed.checkpoint.next_target == 0x0b76);
    }
    {
        constexpr std::uint16_t cs = 0x4000;
        NativeRuntimeMemory memory;
        NativeRuntimeEffectBatch setup{"test-map-status-owned-code", true, {}};
        const auto put = [&](unsigned address, std::uint8_t value) {
            setup.effects.push_back({setup.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, cs, address},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
        };
        for (const auto& [start, size] : {std::pair{0x79faU, 0x6dU}, {0x5f9aU, 24U},
                 {0x5dd2U, 0x90U}, {0x27c4U, 4U}, {0x6f9aU, 0x10U}, {0x777fU, 0x0bU}})
            for (unsigned i = 0; i < size; ++i) put(start + i, game[start - 0x100U + i]);
        put(0xda06, 9); put(0x75a9, 17);
        assert(memory.apply(setup).accepted);
        MillenniumDosPostGxSequenceCheckpoint action;
        action.generation = 1; action.game_segment = cs; action.eon_owned = true;
        action.map_navigation = true; action.next_instruction = 0x79fa;
        const auto selected = advance_millennium_dos_map_local_navigation(game, action, memory);
        assert(selected.accepted && selected.checkpoint.next_instruction == 0x7728
            && memory.apply(selected.effects).accepted);
        assert(memory.read_dos_owned_byte(cs, 0xda1f) == 0);
        assert(memory.read_dos_owned_byte(cs, 0xda20) == 0xcc
            && memory.read_dos_owned_byte(cs, 0xda21) == 0x12);
        auto panel = selected.checkpoint;
        panel.next_instruction = 0x7789;
        const auto returned = return_millennium_dos_status_panel(game, panel, memory);
        assert(returned.accepted && returned.checkpoint.next_instruction == 0x76e9
            && returned.checkpoint.next_target == 0x0b76);
        setup = {"test-map-status-action-boundaries", true, {}};
        put(0x75a9, 8);
        assert(memory.apply(setup).accepted);
        const auto inactive = advance_millennium_dos_map_local_navigation(game, action, memory);
        assert(inactive.accepted && inactive.checkpoint.next_instruction == 0x76e9);
        setup = {"test-map-status-invalid-action", true, {}};
        put(0x75a9, 7);
        assert(memory.apply(setup).accepted);
        assert(!advance_millennium_dos_map_local_navigation(game, action, memory).accepted);
        setup = {"test-map-panel-unchanged-graphics-return", true, {}};
        for (const auto& [start, size] : {std::pair{0x774dU, 0x10U}, {0x5b94U, 1U}})
            for (unsigned i = 0; i < size; ++i) put(start + i, game[start - 0x100U + i]);
        assert(memory.apply(setup).accepted);
        auto graphics = selected.checkpoint;
        graphics.next_instruction = 0x774d; graphics.next_target = 0x5b1f; graphics.ax = 1;
        MillenniumDosPostGxEgaReturnCheckpoint compared;
        compared.generation = graphics.generation; compared.game_segment = cs;
        compared.next_instruction = 0x5b94; compared.ax = compared.previous_value = 3;
        const auto resumed = resume_millennium_dos_post_gx_sequence(game, graphics, compared, memory);
        assert(resumed.accepted && resumed.checkpoint.next_instruction == 0x7750
            && resumed.checkpoint.next_target == 0x7d60 && resumed.checkpoint.ax == 0x40);
        compared.value_changed = true;
        assert(!resume_millennium_dos_post_gx_sequence(game, graphics, compared, memory).accepted);
    }
}

void test_millennium_dos_post_gx_page_commands(const std::span<const std::uint8_t> game,
    const std::span<const std::uint8_t> driver) {
    using namespace eon;
    constexpr std::uint16_t game_segment = 0x4000, driver_segment = 0x9000, stream_segment = 0x8000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-post-gx-page-setup", true, {}};
    const auto put = [&](const std::uint16_t segment, const std::uint16_t offset, const std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, segment, offset}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [address, length] : {std::pair{0x05f7, 27}, std::pair{0x0131, 13},
             std::pair{0x0638, 9}, std::pair{0x0643, 9}})
        for (int i = 0; i < length; ++i)
            put(game_segment, static_cast<std::uint16_t>(address + i), game[address - 0x100 + i]);
    for (std::size_t i = 0; i < driver.size(); ++i)
        put(driver_segment, static_cast<std::uint16_t>(i), driver[i]);
    put(0, 0x024c, 0); put(0, 0x024d, 0);
    put(0, 0x024e, 0); put(0, 0x024f, 0x90);
    put(stream_segment, 0x1000, 7); put(stream_segment, 0x1001, 8);
    assert(memory.apply(setup).accepted);
    setup = {"test-post-gx-page-cursor", true, {}};
    put(driver_segment, 0x0020, 0x80); put(driver_segment, 0x0021, 0x01);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint sequence{.generation = 1, .game_segment = game_segment,
        .next_instruction = 0x067b, .next_target = 0x05f7, .remaining = 1,
        .helper_segment = stream_segment, .helper_offset = 0x1000};
    const auto save = advance_millennium_dos_post_gx_stream(game, sequence, memory, driver, driver_segment, nullptr);
    assert(save.accepted && save.checkpoint.helper_offset == 0x1001 && save.effects.effects.size() == 1);
    assert(memory.apply(save.effects).accepted);
    assert(memory.read_byte({NativeRuntimeAddressSpace::dos_segmented, driver_segment, 0x0022}) == 0x80);
    const auto next = advance_millennium_dos_post_gx_stream(game, save.checkpoint, memory, driver, driver_segment, nullptr);
    assert(next.accepted && next.checkpoint.helper_offset == 0x1002 && next.effects.effects.size() == 2);
    assert(memory.apply(next.effects).accepted);
    assert(memory.read_byte({NativeRuntimeAddressSpace::dos_segmented, driver_segment, 0x0021}) == 0x04);
    assert(memory.read_byte({NativeRuntimeAddressSpace::dos_segmented, driver_segment, 0x0023}) == 0x04);
    assert(!advance_millennium_dos_post_gx_stream(game, sequence, memory, driver, driver_segment + 1, nullptr).accepted);
    setup = {"test-post-gx-ega-position", true, {}};
    for (const auto& [address, length] : {std::pair{0x0741, 0x3d}, {0x04ef, 0x4b}})
        for (int i = 0; i < length; ++i)
            put(game_segment, static_cast<std::uint16_t>(address + i), game[address - 0x100 + i]);
    put(game_segment, 0xda05, 4);
    put(stream_segment, 0x1000, 0x16); put(stream_segment, 0x1001, 5); put(stream_segment, 0x1002, 20);
    assert(memory.apply(setup).accepted);
    const auto position = advance_millennium_dos_post_gx_stream(game, sequence, memory, driver, driver_segment, nullptr);
    assert(position.accepted && position.checkpoint.helper_offset == 0x1003 && memory.apply(position.effects).accepted);
    // $0741/$04ef: row 20 is scanline 160; EGA has 80 bytes per scanline.
    assert(memory.read_dos_owned_byte(driver_segment, 0x20) == 0x0a);
    assert(memory.read_dos_owned_byte(driver_segment, 0x21) == 0x32);
    setup = {"test-nested-stream", true, {}};
    for (unsigned i = 0; i < 0x19U; ++i)
        put(game_segment, static_cast<std::uint16_t>(0x07bdU + i), game[0x06bdU + i]);
    put(game_segment, 0x0116, 0); put(game_segment, 0x0117, 0x80);
    put(stream_segment, 0x1000, 0x1a); put(stream_segment, 0x1001, 0x12);
    put(stream_segment, 0x1002, 0x34); put(stream_segment, 0x1003, 0);
    put(stream_segment, 0x2468, 0); put(stream_segment, 0x2469, 0x40);
    put(stream_segment, 0x4000, 0);
    assert(memory.apply(setup).accepted);
    sequence.helper_segment = stream_segment; sequence.helper_offset = 0x1000;
    const auto nested = advance_millennium_dos_post_gx_stream(game, sequence, memory, driver, driver_segment, nullptr);
    assert(nested.accepted && nested.checkpoint.stream_call_depth == 1
        && nested.checkpoint.helper_offset == 0x4000);
    const auto returned = advance_millennium_dos_post_gx_stream(game, nested.checkpoint, memory, driver, driver_segment, nullptr);
    assert(returned.accepted && returned.checkpoint.stream_call_depth == 0
        && returned.checkpoint.helper_segment == stream_segment && returned.checkpoint.helper_offset == 0x1003);
    assert(memory.apply(returned.effects).accepted);
}

void test_millennium_dos_post_gx_table_call(const std::span<const std::uint8_t> game,
    const std::span<const std::uint8_t> driver, const std::span<const std::uint8_t> sound,
    const std::span<const std::uint8_t> static_data, const std::span<const std::uint8_t> text_driver,
    const std::span<const std::uint8_t> voc) {
    using namespace eon;
    test_millennium_dos_map_local_navigation(game);
    {
        constexpr std::uint16_t cs = 0x4000, ds = 0x9000;
        NativeRuntimeMemory memory;
        NativeRuntimeEffectBatch setup{"test-map-clear-owned", true, {}};
        const auto put = [&](NativeRuntimeLocation location, std::uint8_t value) {
            setup.effects.push_back({setup.effects.size() + 1U, location,
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
        };
        const auto dos = [&](std::uint16_t segment, unsigned offset, std::uint8_t value) {
            put({NativeRuntimeAddressSpace::dos_segmented, segment, offset}, value);
        };
        for (const auto& [start, size] : {std::pair{0x7924U, 0x24U}, {0x4e76U, 0x26U},
                 {0x4d8U, 0x17U}, {0x498U, 0x20U}, {0x124U, 13U}, {0x3ecdU, 0x9dU},
                 {0x3d8aU, 0x3eU}, {0x4beU, 0x19U}, {0x7795U, 9U}, {0x3368U, 512U}})
            for (unsigned i = 0; i < size; ++i) dos(cs, start + i, game[start - 0x100U + i]);
        const auto object_table = 0x78deU + 2U * 0x0aU;
        dos(cs, object_table, game[object_table - 0x100U]);
        dos(cs, object_table + 1U, game[object_table + 1U - 0x100U]);
        const auto object = static_cast<unsigned>(game[object_table - 0x100U])
            | (static_cast<unsigned>(game[object_table + 1U - 0x100U]) << 8U);
        dos(cs, object, game[object - 0x100U]);
        for (unsigned i = 0; i < driver.size(); ++i) dos(ds, i, driver[i]);
        dos(0, 0x244, 0); dos(0, 0x245, 0); dos(0, 0x246, 0); dos(0, 0x247, 0x90);
        dos(cs, 0x07d8, 0); dos(cs, 0xda05, 4);
        put({NativeRuntimeAddressSpace::ega_planar, 0, 33U * 40U - 1U}, 0x5a);
        assert(memory.apply(setup).accepted);
        MillenniumDosVirtualVgaEonCheckpoint vga;
        vga.generation = 1; vga.current_mode = 0x0e; vga.function_zero_complete = true;
        vga.ega_mode_register_profile = MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults;
        vga.ega_mode_graphics_controller_known_mask = 0x13f;
        MillenniumDosPostGxSequenceCheckpoint sequence;
        sequence.generation = 1; sequence.game_segment = cs; sequence.map_navigation = true;
        sequence.next_instruction = 0x792a; sequence.next_target = 0x4e80;
        sequence.ax = 0x0a; sequence.remaining = 1; sequence.status_video_segment = 0xa000;
        const auto cleared = advance_millennium_dos_map_low_command(game, sequence, memory, driver, ds, vga);
        assert(cleared.accepted && cleared.checkpoint.next_instruction == 0x793a
            && cleared.checkpoint.next_target == 0x3ecd && cleared.checkpoint.si == object);
        assert(memory.apply(cleared.effects).accepted);
        assert(memory.read_byte({NativeRuntimeAddressSpace::ega_planar, 0, 33U * 40U - 1U}) == 0x5a);
        assert(memory.read_byte({NativeRuntimeAddressSpace::ega_planar, 0, 33U * 40U}) == 0);
        assert(memory.read_byte({NativeRuntimeAddressSpace::ega_planar, 3, 33U * 40U + 167U * 80U - 1U}) == 0);
        const auto drawn = draw_millennium_dos_map_object(game, cleared.checkpoint, memory, driver, ds, vga);
        assert(drawn.accepted && drawn.checkpoint.next_instruction == 0x7985
            && drawn.checkpoint.map_pixel_count > 0 && !drawn.effects.effects.empty());
        assert(memory.apply(drawn.effects).accepted);
        assert(!draw_millennium_dos_map_object(game, drawn.checkpoint, memory, driver, ds, vga).accepted);
        sequence.ax = 0x8a;
        assert(!advance_millennium_dos_map_low_command(game, sequence, memory, driver, ds, vga).accepted);
    }
    {
        constexpr std::uint16_t driver_segment = 0x9000;
        NativeRuntimeMemory memory;
        NativeRuntimeEffectBatch setup{"test-sibm-sample-owned", true, {}};
        const auto put = [&](std::uint16_t segment, unsigned offset, std::uint8_t value) {
            setup.effects.push_back({setup.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, segment, offset},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
        };
        for (unsigned i = 0; i < sound.size(); ++i) put(driver_segment, i, sound[i]);
        assert(memory.apply(setup).accepted);
        setup = {"test-sibm-sample-pointers", true, {}};
        const auto word = [&](std::uint16_t segment, unsigned offset, std::uint16_t value) {
            put(segment, offset, static_cast<std::uint8_t>(value));
            put(segment, offset + 1U, static_cast<std::uint8_t>(value >> 8U));
        };
        put(driver_segment, 0xcd, 1); put(driver_segment, 0x71, 1);
        word(driver_segment, 0x72, 0); word(driver_segment, 0x74, 0x8000);
        word(driver_segment, 0x76, 0); word(driver_segment, 0x78, 0x8100);
        word(driver_segment, 0x7e, 0); word(driver_segment, 0x80, 0x8200);
        put(0x8000, 1, 1);
        word(0x8100, 4, 0); word(0x8100, 6, 0x8400);
        word(0x8200, 4, 0); word(0x8200, 6, 0x8300);
        for (unsigned i = 0; i < 6; ++i) put(0x8300, i, voc[26U + i]);
        for (unsigned i = 0; i < 738; ++i) put(0x8400, i, voc[32U + i]);
        assert(memory.apply(setup).accepted);
        auto admitted = prepare_millennium_dos_sibm_sample_playback(sound, driver_segment, voc, 1, memory, 3);
        assert(admitted.playback && admitted.playback->sample_rate() == 10000
            && admitted.playback->duration_frames() == 3538);
        auto& playback = *admitted.playback;
        assert(playback.completion_effects(memory).id.empty());
        assert(playback.render(100).size() == 100 && !playback.complete());
        assert(playback.render(10000).size() == 3438 && playback.complete());
        assert(playback.render(1).empty());
        setup = {"test-sibm-f1-return-code", true, {}};
        constexpr std::uint16_t game_segment = 0x4000;
        for (const auto& [start, count] : {std::pair{0xcf8fU, 0x4eU}, {0xd0c9U, 0x5fU},
                 {0x76dfU, 10U}, {0x7f75U, 0x23U}})
            for (unsigned i = 0; i < count; ++i) put(game_segment, start + i, game[start - 0x100U + i]);
        word(game_segment, 0x75aa, 0x6f9a);
        word(game_segment, 0xd0c7, 0);
        assert(memory.apply(setup).accepted);
        MillenniumDosPostGxSequenceCheckpoint f1_sound;
        f1_sound.generation = 1; f1_sound.game_segment = game_segment;
        f1_sound.next_instruction = 0xcf98; f1_sound.next_target = 0x95;
        f1_sound.ax = 0x0e; f1_sound.cx = 0x6f9a;
        // SIBM function $10 returns at $0b33 even while a voice slot is
        // active. It must not consume or require that slot's playback.
        auto function_ten = f1_sound;
        function_ten.ax = 0x10; function_ten.status_action_video = true;
        const auto before_ten = memory.checksum();
        const auto ten_return = return_millennium_dos_status_sound_request(
            game, function_ten, memory, sound, driver_segment);
        assert(ten_return.accepted && !ten_return.checkpoint.status_action_video
            && memory.checksum() == before_ten);
        // A right reset after Research retains $0106 across $d0c9(0).
        auto reset_memory = memory;
        setup = {"test-sibm-reset-video-selector", true, {}};
        word(game_segment, 0x75aa, 0x9d19);
        word(game_segment, 0xd0c7, 0x0106);
        put(game_segment, 0x121, 0);
        put(game_segment, 0x122, 4);
        assert(reset_memory.apply(setup).accepted);
        auto reset_video = function_ten; reset_video.cx = 0x7f75;
        const auto reset_video_return = return_millennium_dos_status_sound_request(
            game, reset_video, reset_memory, sound, driver_segment);
        assert(reset_video_return.accepted && !reset_video_return.checkpoint.status_action_video
            && reset_video_return.checkpoint.next_instruction == 0x7f85);
        assert(reset_memory.read_dos_owned_byte(game_segment, 0xd0c7) == 6);
        // After the ordinary Research analysis, $7f64 leaves $010a.
        // The right button selects $7f75 regardless of the hovered action.
        auto analysis_reset = reset_memory;
        setup = {"test-sibm-analysis-reset-video-selector", true, {}};
        word(game_segment, 0xd0c7, 0x010a); word(game_segment, 0x75aa, 0x9dcb);
        put(game_segment, 0xda3a, 0); put(game_segment, 0xda30, 0);
        put(game_segment, 0xda1f, 0); word(game_segment, 0xda20, 0x12cc);
        assert(analysis_reset.apply(setup).accepted);
        const auto analysis_video = return_millennium_dos_status_sound_request(
            game, reset_video, analysis_reset, sound, driver_segment);
        assert(analysis_video.accepted && analysis_video.checkpoint.next_instruction == 0x7f85
            && analysis_video.checkpoint.next_target == 0x0bd7 && !analysis_video.checkpoint.status_action_video);
        assert(analysis_reset.read_dos_owned_byte(game_segment, 0xd0c7) == 10);
        auto detached_analysis = analysis_reset;
        setup = {"test-sibm-analysis-reset-detached", true, {}};
        put(game_segment, 0xda3a, 1);
        assert(detached_analysis.apply(setup).accepted);
        assert(!return_millennium_dos_status_sound_request(
            game, reset_video, detached_analysis, sound, driver_segment).accepted);
        assert(!return_millennium_dos_status_sound_request(
            game, function_ten, reset_memory, sound, driver_segment).accepted);
        assert(!return_millennium_dos_status_sound_request(
            game, f1_sound, memory, sound, driver_segment).accepted);
        const auto f1_return = return_millennium_dos_status_sound_request(
            game, f1_sound, memory, sound, driver_segment, &playback);
        assert(f1_return.accepted && f1_return.checkpoint.next_instruction == 0x76e8
            && f1_return.checkpoint.next_target == 0x6f9a);
        ++f1_sound.generation;
        assert(!return_millennium_dos_status_sound_request(
            game, f1_sound, memory, sound, driver_segment, &playback).accepted);
        setup = {"test-sibm-f4-action-pointer", true, {}};
        word(game_segment, 0x75aa, 0x72f9);
        assert(memory.apply(setup).accepted);
        auto f4_sound = f1_sound;
        f4_sound.generation = 1;
        f4_sound.cx = 0x72f9;
        assert(!return_millennium_dos_status_sound_request(
            game, f4_sound, memory, sound, driver_segment).accepted);
        const auto f4_return = return_millennium_dos_status_sound_request(
            game, f4_sound, memory, sound, driver_segment, &playback);
        assert(f4_return.accepted && f4_return.checkpoint.next_instruction == 0x76e8
            && f4_return.checkpoint.next_target == 0x72f9);
        setup = {"test-sibm-file-panel-action-pointer", true, {}};
        word(game_segment, 0x75aa, 0x7415);
        assert(memory.apply(setup).accepted);
        auto file_panel_sound = f4_sound; file_panel_sound.cx = 0x7415;
        assert(!return_millennium_dos_status_sound_request(
            game, file_panel_sound, memory, sound, driver_segment).accepted);
        const auto file_panel_return = return_millennium_dos_status_sound_request(
            game, file_panel_sound, memory, sound, driver_segment, &playback);
        assert(file_panel_return.accepted && file_panel_return.checkpoint.next_instruction == 0x76e8
            && file_panel_return.checkpoint.next_target == 0x7415);
        setup = {"test-sibm-file-toggle-action-pointer", true, {}};
        word(game_segment, 0x75aa, 0x74ab);
        assert(memory.apply(setup).accepted);
        auto file_toggle_sound = f4_sound; file_toggle_sound.cx = 0x74ab;
        assert(!return_millennium_dos_status_sound_request(
            game, file_toggle_sound, memory, sound, driver_segment).accepted);
        const auto toggle_return = return_millennium_dos_status_sound_request(
            game, file_toggle_sound, memory, sound, driver_segment, &playback);
        assert(toggle_return.accepted && toggle_return.checkpoint.next_target == 0x74ab);
        setup = {"test-sibm-file-mode-action-pointer", true, {}};
        word(game_segment, 0x75aa, 0x7511);
        for (unsigned i = 0; i < 16; ++i) put(game_segment, 0x7511U + i, game[0x7411U + i]);
        assert(memory.apply(setup).accepted);
        auto file_mode_sound = f4_sound; file_mode_sound.cx = 0x7511;
        assert(!return_millennium_dos_status_sound_request(
            game, file_mode_sound, memory, sound, driver_segment).accepted);
        const auto file_mode_return = return_millennium_dos_status_sound_request(
            game, file_mode_sound, memory, sound, driver_segment, &playback);
        assert(!file_mode_sound.map_navigation && file_mode_return.accepted
            && file_mode_return.checkpoint.next_target == 0x7511 && file_mode_return.checkpoint.map_navigation);
        setup = {"test-sibm-file-load-mode-action-pointer", true, {}};
        word(game_segment, 0x75aa, 0x7519);
        assert(memory.apply(setup).accepted);
        auto load_mode_sound = file_mode_sound; load_mode_sound.cx = 0x7519;
        const auto load_mode_return = return_millennium_dos_status_sound_request(
            game, load_mode_sound, memory, sound, driver_segment, &playback);
        if (!load_mode_return.accepted) throw std::runtime_error(
            "File load sound fixture: " + load_mode_return.error);
        assert(load_mode_return.accepted && load_mode_return.checkpoint.next_target == 0x7519
            && load_mode_return.checkpoint.map_navigation);
        auto detached_file_mode = memory;
        setup = {"test-sibm-file-mode-detached", true, {}};
        word(game_segment, 0x75aa, 0x7511);
        put(game_segment, 0x7511, static_cast<std::uint8_t>(game[0x7411] ^ 1U));
        assert(detached_file_mode.apply(setup).accepted);
        assert(!return_millennium_dos_status_sound_request(
            game, file_mode_sound, detached_file_mode, sound, driver_segment, &playback).accepted);
        setup = {"test-sibm-f5-action-pointer", true, {}};
        word(game_segment, 0x75aa, 0x7597);
        assert(memory.apply(setup).accepted);
        auto f5_sound = f4_sound; f5_sound.cx = 0x7597;
        assert(!return_millennium_dos_status_sound_request(
            game, f5_sound, memory, sound, driver_segment).accepted);
        const auto f5_return = return_millennium_dos_status_sound_request(
            game, f5_sound, memory, sound, driver_segment, &playback);
        assert(f5_return.accepted && f5_return.checkpoint.next_instruction == 0x76e8
            && f5_return.checkpoint.next_target == 0x7597);
        setup = {"test-sibm-energy-action-pointer", true, {}};
        word(game_segment, 0x75aa, 0x834e);
        assert(memory.apply(setup).accepted);
        auto energy_sound = f4_sound; energy_sound.cx = 0x834e;
        assert(!return_millennium_dos_status_sound_request(
            game, energy_sound, memory, sound, driver_segment).accepted);
        const auto energy_return = return_millennium_dos_status_sound_request(
            game, energy_sound, memory, sound, driver_segment, &playback);
        assert(energy_return.accepted && energy_return.checkpoint.next_instruction == 0x76e8
            && energy_return.checkpoint.next_target == 0x834e);
        setup = {"test-sibm-base-view-action-pointer", true, {}};
        word(game_segment, 0x75aa, 0x8528);
        assert(memory.apply(setup).accepted);
        auto base_sound = f4_sound; base_sound.cx = 0x8528;
        assert(!return_millennium_dos_status_sound_request(
            game, base_sound, memory, sound, driver_segment).accepted);
        const auto base_return = return_millennium_dos_status_sound_request(
            game, base_sound, memory, sound, driver_segment, &playback);
        assert(base_return.accepted && base_return.checkpoint.next_instruction == 0x76e8
            && base_return.checkpoint.next_target == 0x8528);
        setup = {"test-sibm-planet-action-pointer", true, {}};
        word(game_segment, 0x75aa, 0x843c);
        assert(memory.apply(setup).accepted);
        auto planet_sound = f4_sound; planet_sound.cx = 0x843c;
        assert(!return_millennium_dos_status_sound_request(
            game, planet_sound, memory, sound, driver_segment).accepted);
        const auto planet_return = return_millennium_dos_status_sound_request(
            game, planet_sound, memory, sound, driver_segment, &playback);
        assert(planet_return.accepted && planet_return.checkpoint.next_instruction == 0x76e8
            && planet_return.checkpoint.next_target == 0x843c);
        setup = {"test-sibm-research-panel-action-pointer", true, {}};
        word(game_segment, 0x75aa, 0x7fb0);
        assert(memory.apply(setup).accepted);
        auto research_panel_sound = f4_sound; research_panel_sound.cx = 0x7fb0;
        assert(!return_millennium_dos_status_sound_request(
            game, research_panel_sound, memory, sound, driver_segment).accepted);
        const auto research_panel_return = return_millennium_dos_status_sound_request(
            game, research_panel_sound, memory, sound, driver_segment, &playback);
        assert(research_panel_return.accepted && research_panel_return.checkpoint.next_instruction == 0x76e8
            && research_panel_return.checkpoint.next_target == 0x7fb0);
        auto right_sound = f4_sound; right_sound.cx = 0x7f75;
        assert(!return_millennium_dos_status_sound_request(
            game, right_sound, memory, sound, driver_segment).accepted);
        const auto right_return = return_millennium_dos_status_sound_request(
            game, right_sound, memory, sound, driver_segment, &playback);
        assert(right_return.accepted && right_return.checkpoint.next_instruction == 0x76e8
            && right_return.checkpoint.next_target == 0x7f75);
        ++right_sound.generation;
        assert(!return_millennium_dos_status_sound_request(
            game, right_sound, memory, sound, driver_segment, &playback).accepted);
        const auto effects = playback.completion_effects(memory);
        assert(memory.apply(effects).accepted);
        assert(memory.read_dos_owned_byte(driver_segment, 0x82) == 3);
        assert(memory.read_dos_owned_byte(driver_segment, 0x87) == 156);
        assert(memory.read_dos_owned_byte(driver_segment, 0x9c) == 0xff);
        setup = {"test-sibm-sample-corrupt", true, {}};
        put(0x8400, 0, static_cast<std::uint8_t>(voc[32] ^ 1U));
        assert(memory.apply(setup).accepted);
        assert(!prepare_millennium_dos_sibm_sample_playback(sound, driver_segment, voc, 1, memory, 3).playback);
    }
    static_assert(millennium_dos_console_key(0x3b, false)->bytes[0] == 0
        && millennium_dos_console_key(0x3b, false)->bytes[1] == 0x3b);
    static_assert(millennium_dos_console_key(0x39, false)->bytes[0] == 32);
    static_assert(!millennium_dos_console_key(0x3b, true));
    {
        std::vector<std::uint8_t> console;
        assert(!enqueue_millennium_dos_console_key(console, 0x1e, false));
        assert(!enqueue_millennium_dos_console_key(console, 0x3b, true));
        assert(console.empty());
        assert(enqueue_millennium_dos_console_key(console, 0x3b, false));
        assert(console == (std::vector<std::uint8_t>{0, 0x3b}));
        console.resize(29);
        assert(!enqueue_millennium_dos_console_key(console, 0x3c, false));
        assert(console.size() == 29);
        assert(enqueue_millennium_dos_console_key(console, 0x39, false));
        assert(console.size() == 30);
        console.clear();
        assert(!enqueue_millennium_dos_console_control_k(console, 0x25, false, false));
        assert(!enqueue_millennium_dos_console_control_k(console, 0x25, true, true));
        assert(enqueue_millennium_dos_console_control_k(console, 0x25, true, false));
        assert(console == (std::vector<std::uint8_t>{0x0b}));
    }
    MillenniumDosPostGxLocalReturnCheckpoint previous;
    previous.generation = 1; previous.game_segment = 0x4000; previous.ax = 0x34;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch batch{"test-table-call", true, {}};
    for (const auto& [address, length] : {std::pair{0xd3a6, 3}, std::pair{0x6178, 17}})
        for (int i = 0; i < length; ++i)
            batch.effects.push_back({batch.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, previous.game_segment,
                    static_cast<std::uint16_t>(address + i)},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian,
                game[static_cast<std::size_t>(address - 0x100 + i)]});
    assert(memory.apply(batch).accepted);
    const auto result = MillenniumDosPostGxTableCallEon::execute(game, previous, memory);
    assert(result.accepted && result.checkpoint.ds == previous.game_segment
        && result.checkpoint.saved_ds == previous.game_segment && result.checkpoint.ax == 0x34
        && result.checkpoint.si == 0x5f9a && result.checkpoint.bx == 0x5fe6 && result.checkpoint.cx == 9
        && result.checkpoint.next_call == 0x6184 && result.checkpoint.next_target == 0x613c);
    // Exercise carry propagation and the read-only branch using owned test
    // records while retaining the admitted code bytes.
    NativeRuntimeMemory prefix_memory;
    NativeRuntimeEffectBatch prefix_batch{"test-table-prefix", true, {}};
    const auto put = [&](const std::uint16_t address, const std::uint8_t value) {
        prefix_batch.effects.push_back({prefix_batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, previous.game_segment, address},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [address, length] : {std::pair{0x613c, 0x3c}, std::pair{0x7908, 13},
             std::pair{0x6178, 17}})
        for (int i = 0; i < length; ++i)
            put(static_cast<std::uint16_t>(address + i), game[address - 0x100 + i]);
    put(0x613a, 0);
    put(0x5f9a, 0); put(0x5f9b, 0x80);
    put(0x8000, 0xfe); put(0x8001, 3); put(0x8002, 1);
    put(0x8003, 2); put(0x8004, 0); put(0x8005, 0xff); put(0x8006, 1);
    put(0x78e0, 0x34); put(0x78e1, 0x12);
    assert(prefix_memory.apply(prefix_batch).accepted);
    const auto prefix = execute_millennium_dos_post_gx_table_prefix(game, result.checkpoint, prefix_memory);
    assert(prefix.accepted && prefix.checkpoint.cx == 1 && prefix.checkpoint.dx == 2
        && prefix.checkpoint.ax == 0x1234 && prefix.effects.effects.size() == 2);
    assert(prefix_memory.apply(prefix.effects).accepted);
    const auto updated = prefix_memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
        previous.game_segment, 0x8006});
    assert(updated == 0);
    // A replay of the same batch is rejected, while a later visit to the
    // same original table routine receives a fresh identity.
    assert(!prefix_memory.apply(prefix.effects).accepted);
    const auto repeated_prefix = execute_millennium_dos_post_gx_table_prefix(
        game, result.checkpoint, prefix_memory);
    assert(repeated_prefix.accepted && repeated_prefix.effects.id != prefix.effects.id
        && prefix_memory.apply(repeated_prefix.effects).accepted);
    assert(prefix_memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
        previous.game_segment, 0x8006}) == 0xff);
    prefix_batch = {"test-table-prefix-read-only", true, {}};
    put(0x613a, 1);
    assert(prefix_memory.apply(prefix_batch).accepted);
    const auto read_only = execute_millennium_dos_post_gx_table_prefix(game, result.checkpoint, prefix_memory);
    assert(read_only.accepted && !read_only.checkpoint.dx && read_only.effects.effects.empty());
    prefix_batch = {"test-drawing-prefix", true, {}};
    for (const auto& [address, length] : {std::pair{0x3f6a, 0x56}, std::pair{0x3d8a, 0x3e}})
        for (int i = 0; i < length; ++i)
            put(static_cast<std::uint16_t>(address + i), game[address - 0x100 + i]);
    for (unsigned i = 0; i < 10; ++i)
        put(static_cast<std::uint16_t>(0x6000 + i), i == 1 ? 0x10 : i == 4 ? 4 : i == 8 ? 2 : 0);
    put(0x3368, 0); put(0x3369, 0x80);
    put(0x3562, 0x78); put(0x3563, 0x56);
    assert(prefix_memory.apply(prefix_batch).accepted);
    auto drawing_call = prefix.checkpoint;
    drawing_call.ax = 0x6000; drawing_call.cx = 0x200;
    const auto drawing = execute_millennium_dos_post_gx_drawing_prefix(game, drawing_call, prefix_memory);
    assert(drawing.accepted && drawing.checkpoint.ax == 0x5678 && drawing.checkpoint.bx == 0x200
        && drawing.checkpoint.cx == 2 && drawing.checkpoint.direction == 2);
    assert(prefix_memory.apply(drawing.effects).accepted);
    assert(!prefix_memory.apply(drawing.effects).accepted);
    const auto repeated_drawing = execute_millennium_dos_post_gx_drawing_prefix(
        game, drawing_call, prefix_memory);
    assert(repeated_drawing.accepted && repeated_drawing.effects.id != drawing.effects.id
        && prefix_memory.apply(repeated_drawing.effects).accepted);
    assert(prefix_memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
        previous.game_segment, 0x3ec9}) == 0xfe);
    assert(prefix_memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
        previous.game_segment, 0x3eca}) == 0x0f);
    prefix_batch = {"test-drawing-return", true, {}};
    for (unsigned i = 0; i < 0x34; ++i)
        put(static_cast<std::uint16_t>(0x3fc0 + i), game[0x3fc0 - 0x100 + i]);
    assert(prefix_memory.apply(prefix_batch).accepted);
    const auto returned = execute_millennium_dos_post_gx_drawing_return(
        game, drawing_call, drawing.checkpoint, prefix_memory);
    assert(returned.accepted && returned.effects.effects.size() == 2 && returned.ax == 1);
    assert(returned.effects.effects[0].value == 0x0ffe && returned.effects.effects[1].value == 1);
    assert(prefix_memory.apply(returned.effects).accepted);
    prefix_batch = {"test-status-animation-setup", true, {}};
    for (const auto& [address, length] : {std::pair{0x7b7f, 6}, {0x61a6, 6},
             {0x619e, 8}, {0x6189, 0x15}, {0x6baa, 0x18}})
        for (int i = 0; i < length; ++i)
            put(static_cast<std::uint16_t>(address + i), game[address - 0x100 + i]);
    for (unsigned i = 0; i < 0xda; ++i) put(static_cast<std::uint16_t>(0x5fac + i), i == 0x3a ? 7 : 0);
    // The animation fixture's zero pointer selects CS:0000.
    for (unsigned i = 0; i < 7; ++i) put(static_cast<std::uint16_t>(i), 0);
    put(0x78de, 0); put(0x78df, 0);
    assert(prefix_memory.apply(prefix_batch).accepted);
    MillenniumDosPostGxSequenceCheckpoint status;
    status.generation = 1; status.game_segment = previous.game_segment;
    status.next_instruction = 0xd3b1; status.next_target = 0x7b7f;
    const auto animation = prepare_millennium_dos_status_animation(game, status, prefix_memory);
    assert(animation.accepted && animation.checkpoint.cx == 29 && animation.checkpoint.si == 0x5fac
        && animation.checkpoint.bx == 0x600a && animation.checkpoint.next_call == 0x6196);
    assert(prefix_memory.apply(animation.effects).accepted);
    assert(prefix_memory.read_dos_owned_byte(previous.game_segment, 0x6092) == 7);
    const auto animated = execute_millennium_dos_post_gx_table_prefix(game, animation.checkpoint, prefix_memory);
    assert(animated.accepted && animated.checkpoint.remaining == 29 && animated.checkpoint.status_animation_phase == 1);
    auto final_call = animation.checkpoint;
    final_call.si = 0x5fe4; final_call.bx = 0x607a; final_call.cx = 1; final_call.next_call = 0x6175;
    const auto final_prefix = execute_millennium_dos_post_gx_table_prefix(game, final_call, prefix_memory);
    assert(final_prefix.accepted && final_prefix.checkpoint.remaining == 1);
    final_call.si++;
    assert(!execute_millennium_dos_post_gx_table_prefix(game, final_call, prefix_memory).accepted);
    status.next_instruction = 0x61a9; status.next_target = 0;
    const auto second = prepare_millennium_dos_status_animation(game, status, prefix_memory);
    assert(second.accepted && second.checkpoint.cx == 9 && second.checkpoint.status_animation_phase == 2);
    {
        auto dispatch_memory = prefix_memory;
        prefix_batch = {"test-dispatched-animation-code", true, {}};
        for (const auto& [address, length] : {std::pair{0x7bc7, 2}, {0x7bcb, 0x17}})
            for (int i = 0; i < length; ++i)
                put(static_cast<std::uint16_t>(address + i), game[address - 0x100 + i]);
        put(0xda1d, 2);
        assert(dispatch_memory.apply(prefix_batch).accepted);
        status.next_instruction = 0x7be1; status.next_target = 0x7b7f;
        const auto first_dispatch = prepare_millennium_dos_status_animation(game, status, dispatch_memory);
        assert(first_dispatch.accepted && first_dispatch.checkpoint.status_update_dispatch);
        status.next_instruction = 0x61a9; status.next_target = 0; status.status_update_dispatch = true;
        const auto second_dispatch = prepare_millennium_dos_status_animation(game, status, dispatch_memory);
        assert(second_dispatch.accepted && second_dispatch.checkpoint.status_update_dispatch);
        prefix_batch = {"test-selector-one-animation-code", true, {}};
        for (const auto& [address, length] : {std::pair{0x7bc5, 2}, {0x7b72, 13}})
            for (int i = 0; i < length; ++i)
                put(static_cast<std::uint16_t>(address + i), game[address - 0x100 + i]);
        put(0xda1d, 1);
        assert(dispatch_memory.apply(prefix_batch).accepted);
        status.next_instruction = 0x7be1; status.next_target = 0x7b72;
        const auto first_one = prepare_millennium_dos_status_animation(game, status, dispatch_memory);
        assert(first_one.accepted && first_one.checkpoint.status_update_selector_one
            && first_one.checkpoint.cx == 29 && dispatch_memory.apply(first_one.effects).accepted);
        status.status_update_dispatch = false;
    }
    prefix_batch = {"test-status-input-code", true, {}};
    for (const auto& [address, length] : {std::pair{0x7b82, 4}, {0x6bc2, 8}, {0xd3b4, 0x12}, {0x09e4, 6},
             {0x11a4, 0x1e}, {0x0666, 28}, {0x05f7, 27}, {0xd3c9, 3}, {0x0b0c, 0x2f}})
        for (int i = 0; i < length; ++i)
            put(static_cast<std::uint16_t>(address + i), game[address - 0x100 + i]);
    put(0xda09, 0); put(0x07f9, 0); put(0x0116, 0); put(0x0117, 0x80);
    assert(prefix_memory.apply(prefix_batch).accepted);
    status.next_instruction = 0x7b82; status.next_target = 0x6bc2;
    {
        auto gated_memory = prefix_memory;
        NativeRuntimeEffectBatch gate{"test-status-nonzero-gate", true, {{1,
            {NativeRuntimeAddressSpace::dos_segmented, status.game_segment, 0xda09},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 1}}};
        assert(gated_memory.apply(gate).accepted);
        NativeRuntimeEffectBatch code{"test-status-nonzero-code", true, {}};
        for (const auto& [start, size] : {std::pair{0x6bcaU, 0x28U}, {0x0edbU, 0x0fU},
                 {0x0eeaU, 0x16U}, {0x6a76U, 0x9cU}, {0x7b75U, 10U}, {0x86d0U, 0x15U}})
            for (unsigned i = 0; i < size; ++i)
                code.effects.push_back({code.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::dos_segmented, status.game_segment, start + i},
                    MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian,
                    game[start - 0x100U + i]});
        for (const auto& [offset, value] : {std::pair{0xda07U, 0U}, {0xda08U, 0x50U},
                 {0xda20U, 0x67U}, {0xda21U, 0x45U},
                 {0x07d8U, 0U}, {0x5000U, 0U}})
            code.effects.push_back({code.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, status.game_segment, offset},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
        assert(gated_memory.apply(code).accepted);
        const auto nonzero = advance_millennium_dos_status_input(game, status, gated_memory, true);
        assert(nonzero.accepted && nonzero.checkpoint.next_instruction == 0x6bca
            && !nonzero.checkpoint.next_target && nonzero.effects.effects.empty()
            && gated_memory.read_dos_owned_byte(status.game_segment, 0xda09) == 1);
        const auto first_pass = prepare_millennium_dos_post_gx_sprite_postlude(game, nonzero.checkpoint, gated_memory);
        assert(first_pass.accepted && first_pass.checkpoint.next_instruction == 0x6bde
            && gated_memory.apply(first_pass.effects).accepted);
        assert(gated_memory.read_dos_owned_byte(status.game_segment, 0x6133) == 0x60);
        const auto second_pass = prepare_millennium_dos_post_gx_sprite_postlude(game, first_pass.checkpoint, gated_memory);
        assert(second_pass.accepted && second_pass.checkpoint.next_instruction == 0x6be7
            && gated_memory.apply(second_pass.effects).accepted);
        assert(gated_memory.read_dos_owned_byte(status.game_segment, 0x6133) == 0x5f);
        auto selector_one = status;
        selector_one.next_instruction = 0x7b75; selector_one.next_target = 0x6bc2;
        selector_one.status_update_dispatch = selector_one.status_update_selector_one = true;
        const auto restore = advance_millennium_dos_status_input(game, selector_one, gated_memory, true);
        assert(restore.accepted && restore.checkpoint.next_instruction == 0x6bca
            && restore.checkpoint.status_sprite_restore_phase == 1);
        assert(!begin_millennium_dos_research_timer(game, selector_one, gated_memory).accepted);
        auto restore_end = restore.checkpoint;
        restore_end.status_sprite_restore_phase = 3;
        restore_end.next_instruction = 0x6bea; restore_end.next_target = 0x0eea;
        const auto restored = finish_millennium_dos_status_sprite_restore(game, restore_end, gated_memory);
        assert(restored.accepted && restored.checkpoint.status_sprite_restore_phase == 4
            && restored.checkpoint.next_instruction == 0x7b75
            && restored.checkpoint.next_target == 0x6bc2);
        assert(gated_memory.apply(restored.effects).accepted);
        const auto timer = begin_millennium_dos_research_timer(game, restored.checkpoint, gated_memory);
        assert(timer.accepted && timer.saved_da20 == 0x4567);
    }
    assert(!advance_millennium_dos_status_input(game, status, prefix_memory, false).accepted);
    status.status_update_dispatch = true;
    const auto dispatched_input_return = advance_millennium_dos_status_input(game, status, prefix_memory, true);
    assert(dispatched_input_return.accepted && dispatched_input_return.checkpoint.next_instruction == 0x7be2
        && dispatched_input_return.checkpoint.status_update_dispatch);
    status.status_update_dispatch = false;
    const auto reset = advance_millennium_dos_status_input(game, status, prefix_memory, true);
    assert(reset.accepted && reset.checkpoint.next_instruction == 0xd3c6 && reset.checkpoint.ax == 0xffff);
    const auto selector = advance_millennium_dos_status_input(game, reset.checkpoint, prefix_memory, true);
    assert(selector.accepted && selector.checkpoint.ax == 0x018f && selector.checkpoint.status_input_stream);
    assert(prefix_memory.apply(selector.effects).accepted);
    assert(prefix_memory.read_dos_owned_byte(previous.game_segment, 0x07f9) == 1);
    NativeRuntimeEffectBatch stream{"test-status-input-stream", true, {
        {1, {NativeRuntimeAddressSpace::dos_segmented, 0x8000, 0x031e}, MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian, 0x1000},
        {2, {NativeRuntimeAddressSpace::dos_segmented, 0x8000, 0x1000}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, 0}}};
    assert(prefix_memory.apply(stream).accepted);
    const auto helper = prepare_millennium_dos_post_gx_stream_helper(game, selector.checkpoint, prefix_memory);
    assert(helper.accepted && prefix_memory.apply(helper.effects).accepted);
    const auto input_return = advance_millennium_dos_post_gx_stream(game, helper.checkpoint, prefix_memory, {}, 0, nullptr);
    assert(input_return.accepted && input_return.checkpoint.next_instruction == 0xd3c9
        && input_return.checkpoint.next_target == 0x0b0c && !input_return.checkpoint.status_input_stream);
    auto toggle_memory = prefix_memory;
    NativeRuntimeEffectBatch toggle_code{"test-console-toggle-code", true, {}};
    for (const auto& [start, size] : {std::pair{0x0f05U, 7U}, {0xd3dbU, 0x31U}})
        for (unsigned i = 0; i < size; ++i)
            toggle_code.effects.push_back({toggle_code.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, status.game_segment, start + i},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian,
                game[start - 0x100U + i]});
    assert(toggle_memory.apply(toggle_code).accepted);
    NativeRuntimeEffectBatch empty_toggle{"test-empty-toggle-stream", true, {
        {1, {NativeRuntimeAddressSpace::dos_segmented, 0x8000, 0x031c}, MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian, 0x1000}}};
    assert(toggle_memory.apply(empty_toggle).accepted);
    auto console_caller = reset.checkpoint;
    console_caller.next_instruction = 0xd3db; console_caller.next_target = 0x0f05;
    const auto toggle = advance_millennium_dos_console_poll(game, console_caller, toggle_memory, 0x0b);
    assert(toggle.accepted && toggle.checkpoint.console_toggle_stream);
    const auto selected = advance_millennium_dos_status_input(game, toggle.checkpoint, toggle_memory, true);
    assert(selected.accepted && selected.checkpoint.ax == 0x018e && selected.checkpoint.console_toggle_stream);
    assert(toggle_memory.apply(selected.effects).accepted);
    const auto entered = prepare_millennium_dos_post_gx_stream_helper(game, selected.checkpoint, toggle_memory);
    assert(entered.accepted && toggle_memory.apply(entered.effects).accepted);
    const auto toggle_return = advance_millennium_dos_post_gx_stream(game, entered.checkpoint, toggle_memory, {}, 0, nullptr);
    assert(toggle_return.accepted && toggle_return.checkpoint.next_instruction == 0xd3d2
        && toggle_return.checkpoint.next_target == 0x0ebb && !toggle_return.checkpoint.console_toggle_stream);
    const auto bounds = advance_millennium_dos_mouse_bounds(game, input_return.checkpoint, prefix_memory);
    assert(bounds.accepted && bounds.checkpoint.next_instruction == 0xd3cc
        && bounds.checkpoint.next_target == 0x0ea4 && prefix_memory.apply(bounds.effects).accepted);
    assert(prefix_memory.read_dos_owned_byte(previous.game_segment, 0x07e8) == 0xbc
        && prefix_memory.read_dos_owned_byte(previous.game_segment, 0x07e4) == 0x70
        && prefix_memory.read_dos_owned_byte(previous.game_segment, 0x07e5) == 2);
    NativeRuntimeMemory cursor_memory;
    prefix_batch = {"test-status-cursor-input", true, {}};
    for (const auto& [address, length] : {std::pair{0xd3cc, 0x0c}, {0x0b5b, 0x0c},
             {0x0ebb, 0x1f}, {0x0ea4, 0x16}, {0x0ae3, 0x1a},
             {0x0ef7, 9}, {0x0bdf, 0x72}, {0x09fa, 0x12}, {0x0a0c, 0xd7},
             {0x04ef, 0x2a}, {0x0caa, 10}, {0x0d68, 0xc1}})
        for (int i = 0; i < length; ++i)
            put(static_cast<std::uint16_t>(address + i), game[address - 0x100 + i]);
    for (unsigned i = 0; i < 64; ++i) put(static_cast<std::uint16_t>(0x09a2 + i), i == 0 ? 1 : 0);
    put(0x07d9, 1); put(0xda05, 4); put(0x0107, 0); put(0x0108, 0xa0);
    put(0x07f9, 0);
    for (const auto& [offset, value] : {std::pair{0x07e2, 0}, {0x07e4, 624},
             {0x07e6, 8}, {0x07e8, 188}}) {
        put(static_cast<std::uint16_t>(offset), static_cast<std::uint8_t>(value));
        put(static_cast<std::uint16_t>(offset + 1), static_cast<std::uint8_t>(value >> 8));
    }
    for (unsigned plane = 0; plane < 4; ++plane)
        for (unsigned row = 0; row < 16; ++row)
            for (unsigned col = 0; col < 3; ++col)
                prefix_batch.effects.push_back({prefix_batch.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane), 6437U + row * 80U + col},
                    MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0x55});
    assert(cursor_memory.apply(prefix_batch).accepted);
    MillenniumDosVirtualVgaEonCheckpoint vga;
    vga.generation = 1; vga.current_mode = 0x0e; vga.function_zero_complete = true;
    vga.ega_mode_graphics_controller_known_mask = 0x13f;
    vga.ega_mode_graphics_controller_registers[8] = 0xff;
    auto cursor_sequence = bounds.checkpoint;
    cursor_sequence.status_video_segment = 0xa000;
    const auto cursor = draw_millennium_dos_status_cursor(game, cursor_sequence, cursor_memory, vga);
    assert(cursor.accepted && cursor.checkpoint.next_instruction == 0xd3cf);
    assert(cursor_memory.apply(cursor.effects).accepted);
    for (unsigned plane = 0; plane < 4; ++plane) {
        assert(cursor_memory.read_byte({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane), 6437}) == 0x50);
        assert(cursor_memory.read_byte({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane), 6439}) == 0x15);
    }
    assert(cursor_memory.read_dos_owned_byte(previous.game_segment, 0x07fa) == 0x55);
    const auto polled = advance_millennium_dos_mouse_poll(
        game, cursor.checkpoint, cursor_memory, MillenniumDosMouseState{300, 80, 0});
    assert(polled.accepted && polled.checkpoint.next_instruction == 0xd3d5
        && polled.checkpoint.next_target == 0x7601);
    {
        auto mouse_memory = cursor_memory;
        prefix_batch = {"test-mouse-move-code", true, {}};
        for (unsigned i = 0; i < 0x0dU; ++i)
            put(static_cast<std::uint16_t>(0x0ecdU + i), game[0x0dcdU + i]);
        assert(mouse_memory.apply(prefix_batch).accepted);
        auto repeat = cursor.checkpoint;
        repeat.next_instruction = 0xd3d2;
        repeat.next_target = 0x0ebb;
        const auto mouse_poll = advance_millennium_dos_mouse_poll(
            game, repeat, mouse_memory, MillenniumDosMouseState{302, 80, 1});
        assert(mouse_poll.accepted && mouse_poll.checkpoint.next_instruction == 0x0ecd
            && mouse_memory.apply(mouse_poll.effects).accepted);
        {
            auto hidden_memory = mouse_memory;
            NativeRuntimeEffectBatch hide{"test-hidden-pointer-move", true, {{1,
                {NativeRuntimeAddressSpace::dos_segmented, previous.game_segment, 0x07d8},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0}}};
            assert(hidden_memory.apply(hide).accepted);
            const auto hidden_move = draw_millennium_dos_status_cursor(
                game, mouse_poll.checkpoint, hidden_memory, vga);
            assert(hidden_move.accepted && hidden_move.checkpoint.next_instruction == 0xd3d2);
            for (const auto& effect : hidden_move.effects.effects)
                assert(effect.location.address_space != NativeRuntimeAddressSpace::ega_planar);
            assert(hidden_memory.apply(hidden_move.effects).accepted);
            assert(hidden_memory.read_dos_owned_byte(previous.game_segment, 0x07d8) == 0);
            assert(hidden_memory.read_dos_owned_byte(previous.game_segment, 0x07da) == 151);
        }
        const auto mouse_draw = draw_millennium_dos_status_cursor(
            game, mouse_poll.checkpoint, mouse_memory, vga);
        assert(mouse_draw.accepted && mouse_draw.checkpoint.next_instruction == 0xd3d2
            && mouse_memory.apply(mouse_draw.effects).accepted);
        assert(mouse_memory.read_dos_owned_byte(previous.game_segment, 0x07da) == 151);
        const auto still = advance_millennium_dos_mouse_poll(
            game, mouse_draw.checkpoint, mouse_memory, MillenniumDosMouseState{302, 80, 0});
        assert(still.accepted && still.checkpoint.next_instruction == 0xd3d5);
    }
    prefix_batch = {"test-status-dispatch", true, {}};
    for (const auto& [address, length] : {std::pair{0x7601, 0x0f}, {0x75af, 2}})
        for (int i = 0; i < length; ++i)
            put(static_cast<std::uint16_t>(address + i), game[address - 0x100 + i]);
    put(0xda1e, 0);
    assert(cursor_memory.apply(prefix_batch).accepted);
    const auto dispatch = dispatch_millennium_dos_game_state(game, polled.checkpoint, cursor_memory);
    assert(dispatch.accepted && dispatch.checkpoint.next_instruction == 0x760f
        && dispatch.checkpoint.next_target == 0x7610);
    prefix_batch = {"test-map-input-idle", true, {}};
    for (const auto& [address, length] : {std::pair{0x7610, 0xbf}, {0x75c8, 0x2b}, {0x2fbf, 80}})
        for (int i = 0; i < length; ++i)
            put(static_cast<std::uint16_t>(address + i), game[address - 0x100 + i]);
    put(0x07f9, 1); put(0xda3a, 0); put(0x75a8, 0); put(0x75ae, 0); put(0x75a9, 0);
    put(0x2f23, 0); put(0x41aa, 0); put(0x09f0, 0); put(0x09f1, 0);
    for (const auto& [address, value] : {std::pair{0x07deU, 80U}, {0x07dfU, 0U},
             {0x07e0U, 50U}, {0x07e1U, 0U}, {0x07e2U, 0U}, {0x07e3U, 0U},
             {0x07e4U, 0x80U}, {0x07e5U, 2U}, {0x07e6U, 0U}, {0x07e7U, 0U},
             {0x07e8U, 0xbfU}, {0x07e9U, 0U}})
        put(static_cast<std::uint16_t>(address), static_cast<std::uint8_t>(value));
    for (unsigned i = 0; i < 13; ++i) put(static_cast<std::uint16_t>(0x2f31 + i), 0);
    for (unsigned i = 0; i < 13; ++i)
        put(static_cast<std::uint16_t>(0x07ec + i), game[0x06ec + i]);
    assert(cursor_memory.apply(prefix_batch).accepted);
    {
        auto moving = cursor_memory;
        prefix_batch = {"test-map-mouse-input", true, {}};
        put(0x07f9, 0); put(0x75aa, 0); put(0x75ab, 0);
        assert(moving.apply(prefix_batch).accepted);
        const auto input = advance_millennium_dos_map_input_idle(
            game, dispatch.checkpoint, moving, MillenniumDosMouseState{302, 81, 0});
        assert(input.accepted && moving.apply(input.effects).accepted);
        assert(moving.read_dos_owned_byte(previous.game_segment, 0x07de) == 0x2e);
        assert(moving.read_dos_owned_byte(previous.game_segment, 0x07df) == 1);
        assert(moving.read_dos_owned_byte(previous.game_segment, 0x07e0) == 81);
        auto repeat = input.checkpoint;
        repeat.next_instruction = 0xd3d2;
        repeat.next_target = 0x0ebb;
        const auto poll = advance_millennium_dos_mouse_poll(
            game, repeat, moving, MillenniumDosMouseState{302, 81, 0});
        assert(poll.accepted && poll.checkpoint.next_instruction == 0x0ecd
            && poll.checkpoint.next_target == 0x0124);
    }
    {
        auto keyboard = cursor_memory;
        prefix_batch = {"test-map-keypad-fire", true, {}};
        put(0x09f0, 1); put(0x2f36, 1); put(0x75aa, 0x34); put(0x75ab, 0x12);
        assert(keyboard.apply(prefix_batch).accepted);
        const auto fire = advance_millennium_dos_map_input_idle(game, dispatch.checkpoint, keyboard);
        assert(fire.accepted && fire.checkpoint.next_instruction == 0x76dc
            && fire.checkpoint.cx == 0x1234 && keyboard.apply(fire.effects).accepted);
        assert(keyboard.read_dos_owned_byte(previous.game_segment, 0x09f0) == 0);
    }
    {
        auto keyboard = cursor_memory;
        prefix_batch = {"test-map-keyboard-move", true, {}};
        put(0x07de, 83); put(0x07da, 80); put(0x07db, 0); put(0x07dc, 50);
        put(0x2f37, 1); // Right arrow, mask $08.
        put(0xda3a, 1); put(0x75a8, 1); put(0x75a6, 0); put(0x75a7, 0x32);
        for (const auto& [address, value] : {std::pair{0x3200U, 21U}, {0x3201U, 22U},
                 {0x3202U, 49U}, {0x3203U, 52U}, {0x3204U, 1U}, {0x3205U, 3U},
                 {0x3206U, 0x34U}, {0x3207U, 0x12U}})
            put(static_cast<std::uint16_t>(address), static_cast<std::uint8_t>(value));
        assert(keyboard.apply(prefix_batch).accepted);
        const auto moved = advance_millennium_dos_map_input_idle(game, dispatch.checkpoint, keyboard);
        assert(moved.accepted && !moved.checkpoint.map_hover_phase && keyboard.apply(moved.effects).accepted);
        assert(keyboard.read_dos_owned_byte(previous.game_segment, 0x07de) == 84);
        // The hit test at $75c8 uses the displayed position. The cursor
        // draw copies the new logical position there before the next poll.
        prefix_batch = {"test-map-keyboard-cursor-drawn", true, {}};
        put(0x07da, 84);
        assert(keyboard.apply(prefix_batch).accepted);
        const auto hovered = advance_millennium_dos_map_input_idle(game, dispatch.checkpoint, keyboard);
        assert(hovered.accepted && hovered.checkpoint.map_hover_phase == 1
            && keyboard.apply(hovered.effects).accepted);
        assert(keyboard.read_dos_owned_byte(previous.game_segment, 0x75a9) == 1);
    }
    {
        auto keyboard = cursor_memory;
        prefix_batch = {"test-map-keyboard-left-edge", true, {}};
        put(0x07de, 0); put(0x07df, 0);
        put(0x2f35, 1); // Left arrow, mask $04.
        assert(keyboard.apply(prefix_batch).accepted);
        const auto moved = advance_millennium_dos_map_input_idle(game, dispatch.checkpoint, keyboard);
        assert(moved.accepted && keyboard.apply(moved.effects).accepted);
        assert(keyboard.read_dos_owned_byte(previous.game_segment, 0x07de) == 0);
        assert(keyboard.read_dos_owned_byte(previous.game_segment, 0x07df) == 0);
    }
    {
        auto lists = cursor_memory;
        prefix_batch = {"test-map-supplemental-rectangles", true, {}};
        put(0xda3a, 1); put(0x75a8, 1); put(0x75ae, 1);
        put(0x75a6, 0x00); put(0x75a7, 0x32); put(0x75ac, 0x00); put(0x75ad, 0x33);
        put(0x07da, 80); put(0x07db, 0); put(0x07dc, 50); put(0x75a9, 0);
        for (const auto& base : {0x3200U, 0x3300U}) {
            put(base, 19); put(base + 1U, 22); put(base + 2U, 49); put(base + 3U, 52);
            put(base + 4U, base == 0x3200U ? 1 : 2); put(base + 5U, 3);
            put(base + 6U, 0x34); put(base + 7U, 0x12);
        }
        assert(lists.apply(prefix_batch).accepted);
        const auto second = advance_millennium_dos_map_input_idle(game, dispatch.checkpoint, lists);
        assert(second.accepted && second.checkpoint.map_hover_phase == 1 && lists.apply(second.effects).accepted);
        assert(lists.read_dos_owned_byte(previous.game_segment, 0x75a9) == 1);
        prefix_batch = {"test-map-tertiary-rectangle", true, {}};
        put(0x3201, 20); put(0x75a9, 0);
        assert(lists.apply(prefix_batch).accepted);
        const auto third = advance_millennium_dos_map_input_idle(game, dispatch.checkpoint, lists);
        assert(third.accepted && third.checkpoint.map_hover_phase == 1 && lists.apply(third.effects).accepted);
        assert(lists.read_dos_owned_byte(previous.game_segment, 0x75a9) == 2);
    }
    {
        auto mouse_memory = cursor_memory;
        prefix_batch = {"test-map-mouse-click", true, {}};
        put(0x07f9, 0); put(0x75aa, 0x34); put(0x75ab, 0x12);
        assert(mouse_memory.apply(prefix_batch).accepted);
        const auto click = advance_millennium_dos_map_input_idle(
            game, dispatch.checkpoint, mouse_memory, MillenniumDosMouseState{302, 80, 1});
        assert(click.accepted && click.checkpoint.next_instruction == 0x76dc
            && click.checkpoint.next_target == 0x0bd7 && click.checkpoint.cx == 0x1234);
        prefix_batch = {"test-map-right-button", true, {}};
        put(0xda3a, 0); put(0xda30, 0); put(0xda1f, 9); put(0xda20, 0); put(0xda21, 0);
        assert(mouse_memory.apply(prefix_batch).accepted);
        const auto both = advance_millennium_dos_map_input_idle(
            game, dispatch.checkpoint, mouse_memory, MillenniumDosMouseState{302, 80, 3});
        assert(both.accepted && both.checkpoint.cx == 0x1234);
        const auto right = advance_millennium_dos_map_input_idle(
            game, dispatch.checkpoint, mouse_memory, MillenniumDosMouseState{302, 80, 2});
        assert(right.accepted && right.checkpoint.next_instruction == 0x76dc
            && right.checkpoint.cx == 0x7f75 && mouse_memory.apply(right.effects).accepted);
        assert(mouse_memory.read_dos_owned_byte(previous.game_segment, 0xda1f) == 0);
        assert(mouse_memory.read_dos_owned_byte(previous.game_segment, 0xda20) == 0xcc);
        assert(mouse_memory.read_dos_owned_byte(previous.game_segment, 0xda21) == 0x12);
        prefix_batch = {"test-map-right-action-code", true, {}};
        for (unsigned i = 0; i < 0x23U; ++i)
            put(static_cast<std::uint16_t>(0x7f75U + i), game[0x7e75U + i]);
        put(0xda30, 1); put(0xabc4, 1);
        assert(mouse_memory.apply(prefix_batch).accepted);
        auto returned = right.checkpoint;
        returned.next_instruction = 0x76e8;
        returned.next_target = 0x7f75;
        const auto action = begin_millennium_dos_map_right_action(game, returned, mouse_memory);
        assert(action.accepted && action.checkpoint.map_navigation && action.checkpoint.next_instruction == 0x7f85
            && action.checkpoint.next_target == 0xd0c9 && mouse_memory.apply(action.effects).accepted);
        assert(mouse_memory.read_dos_owned_byte(previous.game_segment, 0xda30) == 0);
        assert(mouse_memory.read_dos_owned_byte(previous.game_segment, 0xabc4) == 0);
        prefix_batch = {"test-map-right-sound-code", true, {}};
        for (const auto& [start, size] : {std::pair{0xd0c9U, 0x3bU}, {0x0124U, 13U},
                 {0x0b0cU, 0x2fU}, {0x75f3U, 0x0bU}})
            for (unsigned i = 0; i < size; ++i)
                put(static_cast<std::uint16_t>(start + i), game[start - 0x100U + i]);
        put(0x0121, 0); put(0x07d8, 0);
        assert(mouse_memory.apply(prefix_batch).accepted);
        const auto sound = advance_millennium_dos_map_right_sound(game, action.checkpoint, mouse_memory);
        assert(sound.accepted && sound.checkpoint.next_instruction == 0x0129
            && sound.checkpoint.status_action_video);
        auto hidden = action.checkpoint;
        hidden.next_target = 0x0bd7;
        const auto bounded = advance_millennium_dos_map_right_sound(game, hidden, mouse_memory);
        assert(bounded.accepted && bounded.checkpoint.next_instruction == 0x7f88
            && bounded.checkpoint.next_target == 0x0b0c);
        const auto bounds = advance_millennium_dos_mouse_bounds(game, bounded.checkpoint, mouse_memory);
        assert(bounds.accepted && bounds.checkpoint.next_instruction == 0x7f8b
            && mouse_memory.apply(bounds.effects).accepted);
        prefix_batch = {"test-map-right-reset-stream", true, {}};
        for (const auto& [start, size] : {std::pair{0x7f8bU, 0x10U}, {0x0666U, 28U},
                 {0x6f9aU, 0x10U}, {0x771dU, 0x33U}, {0x05f7U, 27U}})
            for (unsigned i = 0; i < size; ++i)
                put(static_cast<std::uint16_t>(start + i), game[start - 0x100U + i]);
        put(0x0116, 0); put(0x0117, 0x80);
        put(0x75a9, 8); put(0x75aa, 1); put(0x75ab, 2);
        for (const auto& [offset, value] : {std::pair{0x5eU, 0U}, {0x5fU, 0x10U},
                 {0x1000U, 0U}})
            prefix_batch.effects.push_back({prefix_batch.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, 0x8000, offset},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
        assert(mouse_memory.apply(prefix_batch).accepted);
        const auto reset = advance_millennium_dos_map_right_reset(game, bounds.checkpoint, mouse_memory);
        assert(reset.accepted && reset.checkpoint.status_panel_init_phase == 4
            && mouse_memory.apply(reset.effects).accepted);
        assert(mouse_memory.read_dos_owned_byte(previous.game_segment, 0x75a9) == 0);
        assert(mouse_memory.read_dos_owned_byte(previous.game_segment, 0x75aa) == 0);
        assert(mouse_memory.read_dos_owned_byte(previous.game_segment, 0x75ab) == 0);
        const auto stream_end = advance_millennium_dos_post_gx_stream(
            game, reset.checkpoint, mouse_memory, {}, 0, nullptr);
        assert(stream_end.accepted && stream_end.checkpoint.next_instruction == 0x7728
            && mouse_memory.apply(stream_end.effects).accepted);
        const auto panel = prepare_millennium_dos_first_status_panel(game, stream_end.checkpoint, mouse_memory);
        assert(panel.accepted && panel.checkpoint.next_instruction == 0x774d);
        prefix_batch = {"test-map-alternate-panel-selector", true, {}};
        put(0xda1f, 1);
        assert(mouse_memory.apply(prefix_batch).accepted);
        const auto alternate = prepare_millennium_dos_first_status_panel(game, stream_end.checkpoint, mouse_memory);
        assert(alternate.accepted && alternate.checkpoint.ax == 0x6d
            && mouse_memory.apply(alternate.effects).accepted);
        assert(mouse_memory.read_dos_owned_byte(previous.game_segment, 0x75a8) == 5);
        assert(mouse_memory.read_dos_owned_byte(previous.game_segment, 0x75a6) == 0x47);
        assert(mouse_memory.read_dos_owned_byte(previous.game_segment, 0x75a7) == 0x30);
    }
    const auto idle = advance_millennium_dos_map_input_idle(game, dispatch.checkpoint, cursor_memory);
    assert(idle.accepted && idle.checkpoint.next_instruction == 0xd3d8
        && idle.checkpoint.next_target == 0x7bcb && cursor_memory.apply(idle.effects).accepted);
    prefix_batch = {"test-status-update-idle", true, {}};
    for (const auto& [address, length] : {std::pair{0xd3d8, 6}, {0x7bcb, 0x2f},
             {0xa337, 0x0a}, {0xa370, 7}, {0xa386, 9}})
        for (int i = 0; i < length; ++i)
            put(static_cast<std::uint16_t>(address + i), game[address - 0x100 + i]);
    put(0xda1d, 0); put(0xda03, 0); put(0xa1a0, 0); put(0xda30, 0);
    put(0x40f7, 3); put(0x40f8, 0);
    assert(cursor_memory.apply(prefix_batch).accepted);
    const auto update = advance_millennium_dos_status_update_idle(game, idle.checkpoint, cursor_memory);
    assert(update.accepted && update.checkpoint.next_instruction == 0xd3db
        && update.checkpoint.next_target == 0x0f05 && update.checkpoint.ax == 3);
    prefix_batch = {"test-status-update-dispatch", true, {}};
    for (unsigned i = 0; i < 2; ++i) put(static_cast<std::uint16_t>(0x7bc7U + i), game[0x7ac7U + i]);
    for (unsigned i = 0; i < 0x13U; ++i) put(static_cast<std::uint16_t>(0x7bcfU + i), game[0x7acfU + i]);
    put(0xda1d, 2);
    assert(cursor_memory.apply(prefix_batch).accepted);
    const auto dispatched = advance_millennium_dos_status_update_idle(game, idle.checkpoint, cursor_memory);
    assert(dispatched.accepted && dispatched.checkpoint.next_instruction == 0x7be1
        && dispatched.checkpoint.status_update_dispatch);
    const auto dispatch_animation = prepare_millennium_dos_status_animation(game, dispatched.checkpoint, cursor_memory);
    assert(!dispatch_animation.accepted);
    auto dispatched_return = dispatched.checkpoint;
    dispatched_return.next_instruction = 0x7be2; dispatched_return.next_target = 0;
    const auto dispatch_done = advance_millennium_dos_status_update_idle(game, dispatched_return, cursor_memory);
    assert(dispatch_done.accepted && !dispatch_done.checkpoint.status_update_dispatch
        && cursor_memory.apply(dispatch_done.effects).accepted);
    assert(cursor_memory.read_dos_owned_byte(previous.game_segment, 0xda1d) == 0);
    prefix_batch = {"test-status-update-pending-clock", true, {}};
    for (unsigned i = 0; i < 0x12U; ++i)
        put(static_cast<std::uint16_t>(0x4f26U + i), game[0x4e26U + i]);
    put(0xda03, 1); put(0xda1b, 0);
    assert(cursor_memory.apply(prefix_batch).accepted);
    const auto clock_update = advance_millennium_dos_status_update_idle(game, idle.checkpoint, cursor_memory);
    assert(clock_update.accepted && cursor_memory.apply(clock_update.effects).accepted);
    assert(cursor_memory.read_dos_owned_byte(previous.game_segment, 0xda03) == 0);
    prefix_batch = {"test-idle-map-pending-clock-display", true, {}};
    for (unsigned i = 0; i < 0x18U; ++i) put(0x7be2U + i, game[0x7ae2U + i]);
    for (unsigned i = 0; i < 0x1fU; ++i) put(0x4f26U + i, game[0x4e26U + i]);
    put(0xda03, 1); put(0xda1b, 1);
    assert(cursor_memory.apply(prefix_batch).accepted);
    const auto idle_clock = advance_millennium_dos_status_update_idle(game, idle.checkpoint, cursor_memory);
    assert(idle_clock.accepted && idle_clock.checkpoint.next_instruction == 0x7be2
        && idle_clock.checkpoint.status_update_dispatch);
    prefix_batch = {"test-status-update-counter-wrap", true, {}};
    for (unsigned i = 0; i < 0x0eU; ++i)
        put(static_cast<std::uint16_t>(0xa38fU + i), game[0xa28fU + i]);
    put(0xda03, 0); put(0xda1b, 0);
    put(0xa1a1, 0); put(0x40f7, 10); put(0x40f8, 0);
    assert(cursor_memory.apply(prefix_batch).accepted);
    const auto wrapped = advance_millennium_dos_status_update_idle(game, idle.checkpoint, cursor_memory);
    assert(wrapped.accepted && wrapped.checkpoint.ax == 0 && cursor_memory.apply(wrapped.effects).accepted);
    assert(cursor_memory.read_dos_owned_byte(previous.game_segment, 0x40f7) == 0);
    prefix_batch = {"test-status-update-animation-step", true, {}};
    for (unsigned i = 0; i < 0x1aU; ++i)
        put(static_cast<std::uint16_t>(0xa39dU + i), game[0xa29dU + i]);
    put(0xa1a1, 3); put(0x40f7, 10); put(0x40f8, 0);
    assert(cursor_memory.apply(prefix_batch).accepted);
    const auto animation_step = advance_millennium_dos_status_update_idle(game, idle.checkpoint, cursor_memory);
    assert(animation_step.accepted && animation_step.checkpoint.ax == 0xcd
        && cursor_memory.apply(animation_step.effects).accepted);
    assert(cursor_memory.read_dos_owned_byte(previous.game_segment, 0xa1a1) == 4);
    prefix_batch = {"test-status-animation-reset", true, {}};
    for (const auto& [start, count] : {std::pair{0xa3b7U, 0x20U}, {0xa3f3U, 0x0fU},
             {0x4111U, 0x13U}, {0x4193U, 0x17U}, {0x4241U, 0x14U},
             {0xa553U, 0x19U}, {0xa595U, 0x3aU}, {0xa347U, 8U}})
        for (unsigned i = 0; i < count; ++i)
            put(static_cast<std::uint16_t>(start + i), game[start - 0x100U + i]);
    for (const auto offset : {0x40f5U, 0x40d9U, 0x40dbU, 0x40edU, 0x1046U, 0xda31U, 0xa19eU})
        { put(static_cast<std::uint16_t>(offset), 0); put(static_cast<std::uint16_t>(offset + 1U), 0); }
    put(0x1048, 0); put(0x1049, 0xb0);
    put(0x27c4, 0); put(0x27c5, 0x60);
    put(0xda16, 12); put(0xda17, 7);
    for (unsigned i = 0; i < 2; ++i)
        prefix_batch.effects.push_back({prefix_batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, 0xb000, i}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, 0});
    put(0xa1a1, 5); put(0x40f7, 10); put(0x40f8, 0);
    assert(cursor_memory.apply(prefix_batch).accepted);
    const auto animation_reset = advance_millennium_dos_status_update_idle(game, idle.checkpoint, cursor_memory);
    assert(animation_reset.accepted && animation_reset.checkpoint.ax == 0
        && cursor_memory.apply(animation_reset.effects).accepted);
    assert(cursor_memory.read_dos_owned_byte(previous.game_segment, 0xa1a1) == 0);
    assert(cursor_memory.read_dos_owned_byte(previous.game_segment, 0x601a) == 3);
    {
        auto selector_memory = cursor_memory;
        prefix_batch = {"test-status-selector-one", true, {}};
        for (const auto& [start, count] : {std::pair{0x7bc5U, 2U}, {0x7b72U, 13U},
                 {0x6bc2U, 8U}, {0x86b6U, 0x11U}, {0x86d0U, 0x104U}, {0x87d4U, 0x49U},
                 {0x8846U, 0x5fU}, {0xb290U, 0x24U}})
            for (unsigned i = 0; i < count; ++i)
                put(static_cast<std::uint16_t>(start + i), game[start - 0x100U + i]);
        put(0xda1d, 1); put(0xda09, 0); put(0xda26, 1); put(0xda27, 0); put(0xda28, 0);
        put(0xdb44, 0); put(0x27c4, 0xcc); put(0x27c5, 0x12);
        put(0x12fa, 0); put(0x12fb, 0); put(0x12f7, 1);
        put(0x1302, 0); put(0x1303, 0);
        put(0x12dc, 20); put(0x12dd, 0); put(0x12d8, 1); put(0x12d9, 2);
        put(0xda20, 0xcc); put(0xda21, 0x12);
        assert(selector_memory.apply(prefix_batch).accepted);
        const auto dispatch = advance_millennium_dos_status_update_idle(game, idle.checkpoint, selector_memory);
        assert(dispatch.accepted && dispatch.checkpoint.next_target == 0x7b72
            && dispatch.checkpoint.status_update_selector_one);
        {
            // F9/F10 call the same $7bcb dispatcher at $73cc. A pending
            // selector must be serviced before returning to $73cf.
            auto map_memory = selector_memory;
            prefix_batch = {"test-map-status-dispatch-code", true, {}};
            for (const auto& [start, count] : {std::pair{0x73ccU, 3U}, {0x7bcbU, 0x2fU},
                     {0x7bc7U, 4U}})
                for (unsigned i = 0; i < count; ++i)
                    put(static_cast<std::uint16_t>(start + i), game[start - 0x100U + i]);
            assert(map_memory.apply(prefix_batch).accepted);
            {
                auto fixture = map_memory;
                prefix_batch = {"test-map-pending-calendar", true, {}};
                for (unsigned i = 0; i < 0x1fU; ++i)
                    put(static_cast<std::uint16_t>(0x4f26U + i), game[0x4e26U + i]);
                put(0xda1d, 0); put(0xda03, 1); put(0xda1b, 1);
                assert(fixture.apply(prefix_batch).accepted);
                auto waiting = idle.checkpoint;
                waiting.next_instruction = 0x73cc; waiting.next_target = 0x7bcb;
                waiting.map_navigation = waiting.map_function_nine = true;
                waiting.map_function_ten = false;
                const auto pending = advance_millennium_dos_status_update_idle(game, waiting, fixture);
                assert(pending.accepted && pending.checkpoint.next_instruction == 0x7be2
                    && pending.checkpoint.status_update_dispatch && pending.effects.effects.empty());
                assert(fixture.read_dos_owned_byte(waiting.game_segment, 0xda1b) == 1);
            }
            for (const bool nine : {false, true}) {
                for (const unsigned selector : {1U, 2U, 3U}) {
                    auto fixture = map_memory;
                    prefix_batch = {"test-map-status-selector", true, {}};
                    put(0xda1d, static_cast<std::uint8_t>(selector));
                    assert(fixture.apply(prefix_batch).accepted);
                    auto waiting = idle.checkpoint;
                    waiting.next_instruction = 0x73cc; waiting.next_target = 0x7bcb;
                    waiting.map_navigation = true;
                    waiting.map_function_nine = nine; waiting.map_function_ten = !nine;
                    const auto routed = advance_millennium_dos_status_update_idle(game, waiting, fixture);
                    assert(routed.accepted && routed.checkpoint.next_instruction == 0x7be1
                        && routed.checkpoint.next_target == (selector == 1 ? 0x7b72 : selector == 2 ? 0x7b7f : 0x7b86)
                        && routed.checkpoint.status_update_dispatch
                        && routed.checkpoint.status_update_selector_one == (selector == 1)
                        && routed.checkpoint.map_function_nine == nine
                        && routed.checkpoint.map_function_ten == !nine);
                    prefix_batch = {"test-map-status-detach", true, {}};
                    put(0x73cc, static_cast<std::uint8_t>(game[0x72cc] ^ 1U));
                    assert(fixture.apply(prefix_batch).accepted);
                    assert(!advance_millennium_dos_status_update_idle(game, waiting, fixture).accepted);
                }
            }
        }
        auto after_animation = dispatch.checkpoint;
        after_animation.next_instruction = 0x7b75; after_animation.next_target = 0x6bc2;
        const auto finished = finish_millennium_dos_status_selector_one(game, after_animation, selector_memory);
        assert(finished.accepted && finished.checkpoint.next_instruction == 0x7be2
            && selector_memory.apply(finished.effects).accepted);
        assert(selector_memory.read_dos_owned_byte(previous.game_segment, 0x12d9) == 3);
        const auto resumed = advance_millennium_dos_status_update_idle(game, finished.checkpoint, selector_memory);
        assert(resumed.accepted && resumed.checkpoint.next_instruction == 0xd3db);
        {
            auto pending = selector_memory;
            prefix_batch = {"test-status-pending-base-sound", true, {}};
            for (const auto& [start, count] : {std::pair{0xbcadU, 0x18U}, {0xbcc5U, 0x2fU},
                     {0xbcf4U, 0x38U}, {0xbd2cU, 0x19U}, {0xbe1eU, 0x0aU}})
                for (unsigned i = 0; i < count; ++i)
                    put(static_cast<std::uint16_t>(start + i), game[start - 0x100U + i]);
            put(0xdb44, 2); put(0xdb45, 0); put(0x0116, 0); put(0x0117, 0xb0);
            put(0xdad7, 1); put(0xda41, 0);
            for (unsigned i = 0; i < 0x2a; ++i) put(0xda6fU + i, static_cast<std::uint8_t>(i + 1U));
            for (unsigned i = 0; i < 2; ++i)
                prefix_batch.effects.push_back({prefix_batch.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::dos_segmented, 0xb000, 4U + i},
                    MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian,
                    static_cast<std::uint16_t>(i ? 0x12 : 0x34)});
            assert(pending.apply(prefix_batch).accepted);
            const auto queued = finish_millennium_dos_status_selector_one(game, after_animation, pending);
            assert(queued.accepted && pending.apply(queued.effects).accepted);
            const auto read = [&](std::uint16_t at) { return pending.read_dos_owned_byte(previous.game_segment, at); };
            assert(read(0xdb44) == 0 && read(0xdb45) == 0 && read(0xda2e) == 2);
            assert(read(0xda41) == 1 && read(0xdad7) == 2 && read(0xda46) == 11);
            assert(read(0xda48) == 0x34 && read(0xda49) == 0x12 && read(0xda4a) == 0x5a);
            assert(read(0xda75) == 1 && read(0xda9e) == 0x2a);
        }
        {
            auto after_events_memory = selector_memory;
            prefix_batch = {"test-status-selector-after-events", true, {}};
            put(0x86b4, 1); put(0x86b5, 0);
            put(0xda20, 0xcc); put(0xda21, 0x12);
            put(0x12fa, 1); put(0x12fb, 0);
            put(0x2823, 10); put(0x2834, 200);
            assert(after_events_memory.apply(prefix_batch).accepted);
            auto event_return = after_animation;
            event_return.next_instruction = 0x86e2; event_return.next_target = 0;
            {
                auto allocated = after_events_memory;
                prefix_batch = {"test-status-object-scan", true, {}};
                put(0xda27, 1); put(0xda28, 0);
                put(0x93bb, 0x80); put(0x93bc, 0); put(0x93bd, 0); put(0x93be, 0);
                assert(allocated.apply(prefix_batch).accepted);
                assert(!finish_millennium_dos_status_selector_one_after_events(
                    game, event_return, allocated, 0x1234).accepted);
                const auto scan = finish_millennium_dos_status_before_object_scan(
                    game, event_return, allocated, 0x1234);
                assert(scan.accepted && scan.checkpoint.next_instruction == 0xb2b4
                    && !scan.checkpoint.next_target && allocated.apply(scan.effects).accepted);
                assert(allocated.read_dos_owned_byte(previous.game_segment, 0xda20) == 0x34);
                prefix_batch = {"test-status-object-scan-bad-bitmap", true, {}};
                put(0x93bb, 0);
                assert(allocated.apply(prefix_batch).accepted);
                assert(!finish_millennium_dos_status_before_object_scan(
                    game, event_return, allocated, 0x1234).accepted);
            }
            assert(!finish_millennium_dos_status_selector_one(game, event_return, after_events_memory).accepted);
            const auto continuation = finish_millennium_dos_status_selector_one_after_events(
                game, event_return, after_events_memory, 0x1234);
            assert(continuation.accepted && after_events_memory.apply(continuation.effects).accepted);
            assert(after_events_memory.read_dos_owned_byte(previous.game_segment, 0xda20) == 0x34);
            assert(after_events_memory.read_dos_owned_byte(previous.game_segment, 0xda21) == 0x12);
            assert(after_events_memory.read_dos_owned_byte(previous.game_segment, 0x2823) == 10);
            assert(after_events_memory.read_dos_owned_byte(previous.game_segment, 0x2834) == 200);
        }
        prefix_batch = {"test-status-selector-one-carry", true, {}};
        put(0x12d8, 200); put(0x12d9, 100); put(0x12da, 1);
        put(0x12d0, 5); put(0x12d1, 0); put(0x12dc, 20); put(0x12dd, 0);
        assert(selector_memory.apply(prefix_batch).accepted);
        const auto carry = finish_millennium_dos_status_selector_one(game, after_animation, selector_memory);
        assert(carry.accepted && selector_memory.apply(carry.effects).accepted);
        assert(selector_memory.read_dos_owned_byte(previous.game_segment, 0x12d9) == 44);
        assert(selector_memory.read_dos_owned_byte(previous.game_segment, 0x12dc) == 19);
        assert(selector_memory.read_dos_owned_byte(previous.game_segment, 0x12d0) == 0);
        prefix_batch = {"test-status-selector-one-carry-scale", true, {}};
        put(0x12d8, 200); put(0x12d9, 100); put(0x12da, 0);
        put(0x12d4, 2); put(0x12d5, 1);
        assert(selector_memory.apply(prefix_batch).accepted);
        const auto scaled = finish_millennium_dos_status_selector_one(game, after_animation, selector_memory);
        assert(scaled.accepted && selector_memory.apply(scaled.effects).accepted);
        assert(selector_memory.read_dos_owned_byte(previous.game_segment, 0x12dc) == 20);
        prefix_batch = {"test-status-selector-inactive-events", true, {}};
        put(0x12fa, 1); put(0x12fb, 0); put(0x2823, 0);
        put(0x1302, 1); put(0x1303, 0); put(0x1300, 1); put(0x1301, 2);
        put(0x2822, 10); put(0x2834, 0); put(0x2835, 0);
        assert(selector_memory.apply(prefix_batch).accepted);
        const auto inactive = finish_millennium_dos_status_selector_one(game, after_animation, selector_memory);
        assert(inactive.accepted);
        prefix_batch = {"test-status-selector-event-carry", true, {}};
        put(0x12fa, 1); put(0x12fb, 0); put(0x281d, 0);
        put(0x1302, 0);
        put(0x2823, 10); put(0x2834, 20); put(0x2835, 250);
        auto event_memory = selector_memory;
        assert(event_memory.apply(prefix_batch).accepted);
        const auto event = finish_millennium_dos_status_selector_one(game, after_animation, event_memory);
        assert(event.accepted && event_memory.apply(event.effects).accepted);
        assert(event_memory.read_dos_owned_byte(previous.game_segment, 0x2835) == 14);
        assert(event_memory.read_dos_owned_byte(previous.game_segment, 0x2823) == 11);
        assert(event_memory.read_dos_owned_byte(previous.game_segment, 0x12ff) == 11);
        prefix_batch = {"test-status-selector-event-limit", true, {}};
        put(0x2823, 99); put(0x2834, 20); put(0x2835, 250);
        assert(event_memory.apply(prefix_batch).accepted);
        assert(!finish_millennium_dos_status_selector_one(game, after_animation, event_memory).accepted);
        prefix_batch = {"test-status-selector-second-event", true, {}};
        put(0x12fa, 0); put(0x1302, 2); put(0x2823, 10);
        put(0x2835, 20); put(0x2836, 250);
        auto second_memory = selector_memory;
        assert(second_memory.apply(prefix_batch).accepted);
        const auto second = finish_millennium_dos_status_selector_one(game, after_animation, second_memory);
        assert(second.accepted && second_memory.apply(second.effects).accepted);
        assert(second_memory.read_dos_owned_byte(previous.game_segment, 0x2836) == 14);
        assert(second_memory.read_dos_owned_byte(previous.game_segment, 0x2823) == 11);
        assert(second_memory.read_dos_owned_byte(previous.game_segment, 0x1306) == 11);
        prefix_batch = {"test-status-selector-second-event-limit", true, {}};
        put(0x2823, 99); put(0x2835, 20); put(0x2836, 250);
        assert(second_memory.apply(prefix_batch).accepted);
        assert(!finish_millennium_dos_status_selector_one(game, after_animation, second_memory).accepted);
        prefix_batch = {"test-status-selector-reset-event", true, {}};
        put(0x1301, 3); put(0x12dc, 5); put(0x12dd, 0);
        auto reset_memory = selector_memory;
        assert(reset_memory.apply(prefix_batch).accepted);
        const auto reset = finish_millennium_dos_status_selector_one(game, after_animation, reset_memory);
        assert(reset.accepted && reset_memory.apply(reset.effects).accepted);
        assert(reset_memory.read_dos_owned_byte(previous.game_segment, 0x1300) == 1);
        assert(reset_memory.read_dos_owned_byte(previous.game_segment, 0x1301) == 7);
        prefix_batch = {"test-status-selector-simultaneous-events", true, {}};
        put(0x12fa, 1); put(0x1302, 1); put(0x281d, 0);
        put(0x2822, 20); put(0x2823, 10); put(0x2834, 20); put(0x2835, 250);
        auto simultaneous_memory = selector_memory;
        assert(simultaneous_memory.apply(prefix_batch).accepted);
        const auto simultaneous = finish_millennium_dos_status_selector_one(game, after_animation, simultaneous_memory);
        assert(simultaneous.accepted && simultaneous_memory.apply(simultaneous.effects).accepted);
        assert(simultaneous_memory.read_dos_owned_byte(previous.game_segment, 0x2835) == 34);
        assert(simultaneous_memory.read_dos_owned_byte(previous.game_segment, 0x2823) == 11);
        prefix_batch = {"test-status-selector-overlapping-counters", true, {}};
        put(0x12fa, 1); put(0x1302, 2); put(0x281d, 0); put(0x2823, 10);
        put(0x2834, 20); put(0x2835, 250); put(0x2836, 250);
        auto overlap_memory = selector_memory;
        assert(overlap_memory.apply(prefix_batch).accepted);
        const auto overlap = finish_millennium_dos_status_selector_one(game, after_animation, overlap_memory);
        assert(overlap.accepted && overlap_memory.apply(overlap.effects).accepted);
        assert(overlap_memory.read_dos_owned_byte(previous.game_segment, 0x2823) == 12);
        prefix_batch = {"test-status-selector-reset-events", true, {}};
        put(0x12fa, 0); put(0x1302, 0);
        assert(selector_memory.apply(prefix_batch).accepted);
        prefix_batch = {"test-status-selector-two-records", true, {}};
        put(0xda26, 2); put(0x27c6, 0x84); put(0x27c7, 0x13);
        put(0x12d8, 1); put(0x12d9, 2); put(0x12da, 0);
        put(0x1390, 250); put(0x1391, 10); put(0x1392, 0);
        put(0x138c, 1); put(0x138d, 1); put(0x1394, 7); put(0x1395, 0); put(0x13af, 0);
        assert(selector_memory.apply(prefix_batch).accepted);
        const auto multiple = finish_millennium_dos_status_selector_one(game, after_animation, selector_memory);
        assert(multiple.accepted && selector_memory.apply(multiple.effects).accepted);
        assert(selector_memory.read_dos_owned_byte(previous.game_segment, 0xda22) == 0x84);
        assert(selector_memory.read_dos_owned_byte(previous.game_segment, 0xda23) == 0x13);
        assert(selector_memory.read_dos_owned_byte(previous.game_segment, 0xda35) == 28);
        assert(selector_memory.read_dos_owned_byte(previous.game_segment, 0x1391) == 4);
        prefix_batch = {"test-status-selector-subrecords", true, {}};
        put(0xda26, 1); put(0x12f7, 1); put(0x12dc, 50); put(0x12dd, 0);
        for (unsigned part = 0; part < 15; ++part) {
            const auto source = static_cast<std::uint16_t>(0x132aU + part * 2U);
            const auto target = static_cast<std::uint16_t>(0x130aU + part * 2U);
            put(source, 252); put(static_cast<std::uint16_t>(source + 1U), 255);
            const std::uint16_t prior = part == 0 ? 49999 : part == 1 ? 50000 : 65535;
            put(target, static_cast<std::uint8_t>(prior));
            put(static_cast<std::uint16_t>(target + 1U), static_cast<std::uint8_t>(prior >> 8U));
        }
        assert(selector_memory.apply(prefix_batch).accepted);
        const auto subrecords = finish_millennium_dos_status_selector_one(game, after_animation, selector_memory);
        assert(subrecords.accepted && selector_memory.apply(subrecords.effects).accepted);
        assert(selector_memory.read_dos_owned_byte(previous.game_segment, 0x132b) == 62);
        assert(selector_memory.read_dos_owned_byte(previous.game_segment, 0x130a) == 0x50);
        assert(selector_memory.read_dos_owned_byte(previous.game_segment, 0x130b) == 0xc3);
        assert(selector_memory.read_dos_owned_byte(previous.game_segment, 0x130c) == 0x50);
        assert(selector_memory.read_dos_owned_byte(previous.game_segment, 0x130d) == 0xc3);
        assert(selector_memory.read_dos_owned_byte(previous.game_segment, 0x130e) == 0);
    }
    assert(cursor_memory.read_dos_owned_byte(previous.game_segment, 0x60a8) == 12);
    prefix_batch = {"test-status-animation-duration", true, {}};
    for (const auto& [start, count] : {std::pair{0xa402U, 0x3cU}, {0xabe6U, 0x1fU},
             {0xacc9U, 0x2dU}, {0x415cU, 0x25U}})
        for (unsigned i = 0; i < count; ++i)
            put(static_cast<std::uint16_t>(start + i), game[start - 0x100U + i]);
    for (const auto offset : {0x40e9U, 0x40ebU})
        { put(static_cast<std::uint16_t>(offset), 0); put(static_cast<std::uint16_t>(offset + 1U), 0); }
    for (unsigned i = 0; i < 256; ++i) put(static_cast<std::uint16_t>(0xa742U + i), 0x5a);
    put(0xda05, 4); put(0xa1a1, 5); put(0x40f7, 10); put(0xa19e, 30); put(0xa19f, 0);
    assert(cursor_memory.apply(prefix_batch).accepted);
    const auto duration_step = advance_millennium_dos_status_update_idle(game, idle.checkpoint, cursor_memory);
    assert(duration_step.accepted && duration_step.checkpoint.ax == 2 && cursor_memory.apply(duration_step.effects).accepted);
    assert(cursor_memory.read_dos_owned_byte(previous.game_segment, 0xa19e) == 27);
    assert(cursor_memory.read_dos_owned_byte(previous.game_segment, 0xa9c2) == 0x5a);
    assert(cursor_memory.read_dos_owned_byte(previous.game_segment, 0xaac2) == 0);
    prefix_batch = {"test-mcga-status-background", true, {}};
    for (unsigned i = 0; i < 0xf1U; ++i)
        put(static_cast<std::uint16_t>(0xac05U + i), game[0xab05U + i]);
    for (unsigned i = 0; i < 256; ++i) put(static_cast<std::uint16_t>(0xa842U + i), 0x6a);
    put(0xda05, 1);
    put(0xa65c, 1); put(0xa65d, 0); put(0xa65e, 0x80); put(0xa65f, 0);
    assert(cursor_memory.apply(prefix_batch).accepted);
    const auto mcga_long = millennium_dos_mcga_timed_status_background(game, cursor_memory, previous.game_segment, 11);
    assert(mcga_long && (*mcga_long)[0] == 0x6a && (*mcga_long)[255] == 0x6a && (*mcga_long)[256] == 0);
    const auto mcga_short = millennium_dos_mcga_timed_status_background(game, cursor_memory, previous.game_segment, 1);
    assert(mcga_short && (*mcga_short)[16] == 0x0c && (*mcga_short)[17] == 0x0c
        && (*mcga_short)[32] == 0x0c && (*mcga_short)[33] == 0x0c && (*mcga_short)[15] == 0);
    prefix_batch = {"test-mcga-status-duration", true, {}};
    put(0xa1a1, 5); put(0x40f7, 10); put(0xa19e, 4); put(0xa19f, 0);
    assert(cursor_memory.apply(prefix_batch).accepted);
    const auto mcga_step = advance_millennium_dos_status_update_idle(game, idle.checkpoint, cursor_memory);
    assert(mcga_step.accepted && mcga_step.checkpoint.ax == 2 && cursor_memory.apply(mcga_step.effects).accepted);
    assert(cursor_memory.read_dos_owned_byte(previous.game_segment, 0xa9d2) == 0x0c);
    prefix_batch = {"test-mcga-zero-mask", true, {}};
    put(0xa65e, 0); assert(cursor_memory.apply(prefix_batch).accepted);
    assert(!millennium_dos_mcga_timed_status_background(game, cursor_memory, previous.game_segment, 1));
    prefix_batch = {"test-status-animation-short-duration", true, {}};
    for (unsigned i = 0; i < 0x38U; ++i)
        put(static_cast<std::uint16_t>(0xac63U + i), game[0xab63U + i]);
    for (unsigned row = 0; row < 7; ++row)
        for (unsigned col = 0; col < 6; ++col)
            put(static_cast<std::uint16_t>(0xa684U + row * 6U + col),
                static_cast<std::uint8_t>(col == 2 ? 0x12 : col == 3 ? 0x34 : col == 4 ? 0x56 : col == 5 ? 0x78 : 0));
    put(0xda05, 4); put(0xa1a1, 5); put(0x40f7, 10); put(0xa19e, 10); put(0xa19f, 0);
    assert(cursor_memory.apply(prefix_batch).accepted);
    const auto short_step = advance_millennium_dos_status_update_idle(game, idle.checkpoint, cursor_memory);
    assert(short_step.accepted && cursor_memory.apply(short_step.effects).accepted);
    assert(cursor_memory.read_dos_owned_byte(previous.game_segment, 0xaa42) == 0x34);
    assert(cursor_memory.read_dos_owned_byte(previous.game_segment, 0xaa43) == 0x12);
    assert(cursor_memory.read_dos_owned_byte(previous.game_segment, 0xaa44) == 0x78);
    assert(cursor_memory.read_dos_owned_byte(previous.game_segment, 0xaa82) == 0x34);
    prefix_batch = {"test-status-animation-duration-exhausted", true, {}};
    put(0xa1a1, 5); put(0x40f7, 10); put(0xa19e, 2); put(0xa19f, 0);
    assert(cursor_memory.apply(prefix_batch).accepted);
    const auto exhausted = advance_millennium_dos_status_update_idle(game, idle.checkpoint, cursor_memory);
    assert(exhausted.accepted && exhausted.checkpoint.ax == 0 && cursor_memory.apply(exhausted.effects).accepted);
    assert(cursor_memory.read_dos_owned_byte(previous.game_segment, 0xa19e) == 0);
    assert(cursor_memory.read_dos_owned_byte(previous.game_segment, 0x601a) == 3);
    prefix_batch = {"test-console-and-cursor-move", true, {}};
    for (const auto& [address, length] : {std::pair{0x0f05, 7}, {0xd3db, 0x31},
             {0x76f0, 0x2d}, {0x76cf, 0x20}, {0x0bd7, 8}})
        for (int i = 0; i < length; ++i)
            put(static_cast<std::uint16_t>(address + i), game[address - 0x100 + i]);
    for (unsigned plane = 0; plane < 4; ++plane)
        for (unsigned row = 0; row < 16; ++row)
            for (unsigned col = 0; col < 3; ++col)
                prefix_batch.effects.push_back({prefix_batch.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane), 1443U + row * 80U + col},
                    MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0x33});
    assert(cursor_memory.apply(prefix_batch).accepted);
    const auto key = advance_millennium_dos_console_poll(game, update.checkpoint, cursor_memory, 0x3b);
    assert(key.accepted && key.checkpoint.next_instruction == 0xd40c && key.checkpoint.si == 0x2fbf);
    const auto moved = draw_millennium_dos_status_cursor(game, key.checkpoint, cursor_memory, vga);
    assert(moved.accepted && cursor_memory.apply(moved.effects).accepted);
    assert(cursor_memory.read_byte({NativeRuntimeAddressSpace::ega_planar, 0, 6437}) == 0x55);
    const auto hover = advance_millennium_dos_map_input_idle(game, dispatch.checkpoint, cursor_memory);
    assert(hover.accepted && hover.checkpoint.next_instruction == 0x769d
        && hover.checkpoint.map_hover_phase == 1 && cursor_memory.apply(hover.effects).accepted);
    assert(cursor_memory.read_dos_owned_byte(previous.game_segment, 0x75a9) == 0x30);
    prefix_batch = {"test-map-hover-streams", true, {}};
    for (const auto& [address, length] : {std::pair{0x0666, 28}, {0x05f7, 27}})
        for (int i = 0; i < length; ++i)
            put(static_cast<std::uint16_t>(address + i), game[address - 0x100 + i]);
    put(0x0116, 0); put(0x0117, 0x80);
    const auto put_stream = [&](unsigned offset, std::uint8_t value) {
        prefix_batch.effects.push_back({prefix_batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, 0x8000, offset},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    put_stream(0x5e, 0); put_stream(0x5f, 0x10); put_stream(0x60, 1); put_stream(0x61, 0x10);
    put_stream(0x1000, 0); put_stream(0x1001, 0);
    assert(cursor_memory.apply(prefix_batch).accepted);
    const auto clear = prepare_millennium_dos_post_gx_stream_helper(game, hover.checkpoint, cursor_memory);
    assert(clear.accepted && cursor_memory.apply(clear.effects).accepted);
    const auto cleared = advance_millennium_dos_post_gx_stream(game, clear.checkpoint, cursor_memory, {}, 0, nullptr);
    assert(cleared.accepted && cleared.checkpoint.next_instruction == 0x76c9
        && cleared.checkpoint.ax == 0x30 && cursor_memory.apply(cleared.effects).accepted);
    const auto label = prepare_millennium_dos_post_gx_stream_helper(game, cleared.checkpoint, cursor_memory);
    assert(label.accepted && cursor_memory.apply(label.effects).accepted);
    const auto labelled = advance_millennium_dos_post_gx_stream(game, label.checkpoint, cursor_memory, {}, 0, nullptr);
    assert(labelled.accepted && labelled.checkpoint.next_instruction == 0xd3d8 && !labelled.checkpoint.map_hover_phase);
    prefix_batch = {"test-map-fire", true, {}};
    put(0x2f23, 1);
    assert(cursor_memory.apply(prefix_batch).accepted);
    const auto fire = advance_millennium_dos_map_input_idle(game, dispatch.checkpoint, cursor_memory);
    assert(fire.accepted && fire.checkpoint.next_instruction == 0x76dc && fire.checkpoint.cx == 0x6f9a
        && cursor_memory.apply(fire.effects).accepted);
    const auto hidden = draw_millennium_dos_status_cursor(game, fire.checkpoint, cursor_memory, vga);
    assert(hidden.accepted && hidden.checkpoint.next_target == 0xd104 && cursor_memory.apply(hidden.effects).accepted);
    assert(cursor_memory.read_byte({NativeRuntimeAddressSpace::ega_planar, 0, 1443}) == 0x33);
    const auto already_hidden = draw_millennium_dos_status_cursor(game, fire.checkpoint, cursor_memory, vga);
    assert(already_hidden.accepted && already_hidden.effects.effects.empty()
        && already_hidden.checkpoint.next_instruction == 0x76e5);
    {
        auto show_memory = cursor_memory;
        prefix_batch = {"test-map-cursor-reshow-code", true, {}};
        put(0x76ef, game[0x76efU - 0x100U]); put(0x07f9, 0);
        assert(show_memory.apply(prefix_batch).accepted);
        auto show = hidden.checkpoint;
        show.map_navigation = true; show.next_instruction = 0x76ec; show.next_target = 0x0bdf;
        assert(!draw_millennium_dos_status_cursor(game, show, show_memory, vga).accepted);
        const auto shown = draw_millennium_dos_status_cursor(
            game, show, show_memory, vga, MillenniumDosMouseState{300, 80, 0});
        assert(shown.accepted && shown.checkpoint.next_instruction == 0x76ef
            && show_memory.apply(shown.effects).accepted);
        assert(show_memory.read_dos_owned_byte(previous.game_segment, 0x07d8) == 1);
        const auto already_shown = draw_millennium_dos_status_cursor(game, show, show_memory, vga);
        assert(already_shown.accepted && already_shown.effects.effects.empty());
    }
    {
        // MCGA uses eight linear pixels per row and saves every background byte.
        auto mcga_memory = cursor_memory;
        auto mcga_vga = vga;
        mcga_vga.current_mode = 0x13;
        prefix_batch = {"test-mcga-cursor", true, {}};
        put(0xda05, 1);
        put(0x07d8, 0);
        put(0x07f9, 0);
        for (unsigned i = 0; i < 128; ++i) {
            put(static_cast<std::uint16_t>(0x08ea + i), i % 2 ? 0x17 : 0);
            prefix_batch.effects.push_back({prefix_batch.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, 0xa000, 80U * 320U + 150U + (i / 8U) * 320U + i % 8U},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0x42});
        }
        assert(mcga_memory.apply(prefix_batch).accepted);
        const auto shown = draw_millennium_dos_status_cursor(game, cursor_sequence, mcga_memory, mcga_vga);
        assert(shown.accepted && mcga_memory.apply(shown.effects).accepted);
        assert(mcga_memory.read_dos_owned_byte(0xa000, 80U * 320U + 150U) == 0x42);
        assert(mcga_memory.read_dos_owned_byte(0xa000, 80U * 320U + 151U) == 0x17);
        assert(mcga_memory.read_dos_owned_byte(previous.game_segment, 0x07fb) == 0x42);
        const auto erased = draw_millennium_dos_status_cursor(game, fire.checkpoint, mcga_memory, mcga_vga);
        assert(erased.accepted && mcga_memory.apply(erased.effects).accepted);
        assert(mcga_memory.read_dos_owned_byte(0xa000, 80U * 320U + 151U) == 0x42);
        assert(mcga_memory.read_dos_owned_byte(previous.game_segment, 0x07d8) == 0);
    }
    prefix_batch = {"test-status-video-request", true, {}};
    for (const auto& [start, size] : {std::pair{0x76dfU, 10U}, {0xd104U, 0x24U},
             {0xd0c9U, 0x3bU}, {0x0124U, 13U}})
        for (unsigned i = 0; i < size; ++i)
            prefix_batch.effects.push_back({prefix_batch.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, hidden.checkpoint.game_segment, start + i},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian,
                game[start - 0x100U + i]});
    for (const auto offset : {0x07d8U, 0xd0c7U, 0xd0c8U})
        prefix_batch.effects.push_back({prefix_batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, hidden.checkpoint.game_segment, offset},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0});
    for (const auto offset : {0x120U, 0x121U})
        prefix_batch.effects.push_back({prefix_batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, hidden.checkpoint.game_segment, offset},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, game[offset - 0x100U]});
    assert(cursor_memory.apply(prefix_batch).accepted);
    const auto request = prepare_millennium_dos_status_video_request(game, hidden.checkpoint, cursor_memory);
    assert(request.accepted && request.checkpoint.next_instruction == 0x129
        && request.checkpoint.next_target == 0x91 && request.checkpoint.ax == 0x13);
    {
        auto energy_memory = cursor_memory;
        NativeRuntimeEffectBatch energy_setup{"test-energy-saved-selector", true, {}};
        const auto put_energy = [&](unsigned at, std::uint8_t value) {
            energy_setup.effects.push_back({energy_setup.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, hidden.checkpoint.game_segment, at},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
        };
        put_energy(0x121, 1); put_energy(0x122, 0);
        put_energy(0xd0c7, 4); put_energy(0xd0c8, 1);
        assert(energy_memory.apply(energy_setup).accepted);
        auto energy_request = hidden.checkpoint;
        energy_request.cx = 0x834e;
        const auto next = prepare_millennium_dos_status_video_request(game, energy_request, energy_memory);
        assert(next.accepted && next.checkpoint.next_instruction == 0x76e8
            && next.checkpoint.next_target == 0x834e);
        energy_setup = {"test-energy-selector-second-call", true, {}};
        put_energy(0x122, 3);
        assert(energy_memory.apply(energy_setup).accepted);
        assert(!prepare_millennium_dos_status_video_request(game, energy_request, energy_memory).accepted);
    }
    prefix_batch = {"test-status-video-retrace", true, {}};
    for (const auto& [start, size] : {std::pair{0xd0e0U, 0x24U}, {0xcf8fU, 0x4eU}})
        for (unsigned i = 0; i < size; ++i)
            prefix_batch.effects.push_back({prefix_batch.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, hidden.checkpoint.game_segment, start + i},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian,
                game[start - 0x100U + i]});
    for (std::size_t i = 0; i < driver.size(); ++i)
        prefix_batch.effects.push_back({prefix_batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, 0x9000, static_cast<std::uint32_t>(i)},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, driver[i]});
    assert(cursor_memory.apply(prefix_batch).accepted);
    const auto retraced = advance_millennium_dos_status_video_retrace(
        game, request.checkpoint, cursor_memory, driver, 0x9000, vga);
    assert(retraced.accepted && retraced.checkpoint.next_instruction == 0xcf98
        && retraced.checkpoint.next_target == 0x95 && retraced.checkpoint.ax == 0x0e);
    assert(!advance_millennium_dos_status_video_retrace(
        game, request.checkpoint, cursor_memory, driver, 0x9001, vga).accepted);
    prefix_batch = {"test-status-sound-request", true, {}};
    for (std::size_t i = 0; i < sound.size(); ++i)
        prefix_batch.effects.push_back({prefix_batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, 0xa000, static_cast<std::uint32_t>(i)},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, sound[i]});
    for (const auto& [start, size] : {std::pair{0xd0c9U, 0x5fU}})
        for (unsigned i = 0; i < size; ++i)
            prefix_batch.effects.push_back({prefix_batch.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, hidden.checkpoint.game_segment, start + i},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian,
                game[start - 0x100U + i]});
    assert(cursor_memory.apply(prefix_batch).accepted);
    const auto sound_return = return_millennium_dos_status_sound_request(
        game, retraced.checkpoint, cursor_memory, sound, 0xa000);
    assert(sound_return.accepted && sound_return.checkpoint.next_instruction == 0x76e8
        && sound_return.checkpoint.next_target == fire.checkpoint.cx);
    {
        // Research leaves $0106. $d104(1) restores it and, below policy 3,
        // calls only $d0c9(1), whose SIBM selector is slot zero.
        auto research_memory = cursor_memory;
        NativeRuntimeEffectBatch setup{"test-completed-research-selector", true, {}};
        const auto put = [&](unsigned at, std::uint8_t value) {
            setup.effects.push_back({setup.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, hidden.checkpoint.game_segment, at},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
        };
        put(0x75aa, 0x19); put(0x75ab, 0x9d); put(0xd0c7, 6); put(0xd0c8, 1);
        put(0x122, 2);
        assert(research_memory.apply(setup).accepted);
        auto completed = hidden.checkpoint;
        completed.cx = 0x9d19;
        const auto request = prepare_millennium_dos_status_video_request(game, completed, research_memory);
        assert(request.accepted);
        if (request.checkpoint.next_instruction == 0x0129) {
            const auto video = advance_millennium_dos_status_video_retrace(
                game, request.checkpoint, research_memory, driver, 0x9000, vga);
            assert(video.accepted);
            const auto returned = return_millennium_dos_status_sound_request(
                game, video.checkpoint, research_memory, sound, 0xa000);
            assert(returned.accepted && returned.checkpoint.next_instruction == 0x76e8
                && returned.checkpoint.next_target == 0x9d19 && returned.checkpoint.map_navigation);
        } else {
            assert(request.checkpoint.next_instruction == 0x76e8 && request.checkpoint.map_navigation);
        }
        setup = {"test-completed-research-second-selector", true, {}};
        put(0x122, 3);
        assert(research_memory.apply(setup).accepted);
        assert(!prepare_millennium_dos_status_video_request(game, completed, research_memory).accepted);
        setup = {"test-completed-research-other-action", true, {}};
        put(0x122, 2); put(0x75aa, 0x1a);
        assert(research_memory.apply(setup).accepted);
        assert(!prepare_millennium_dos_status_video_request(game, completed, research_memory).accepted);
    }
    prefix_batch = {"test-first-action-video", true, {}};
    for (unsigned i = 0; i < 0x10; ++i)
        prefix_batch.effects.push_back({prefix_batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, hidden.checkpoint.game_segment, 0x6f9aU + i},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian,
            game[0x6f9aU - 0x100U + i]});
    assert(cursor_memory.apply(prefix_batch).accepted);
    const auto action = prepare_millennium_dos_status_action_video(game, sound_return.checkpoint, cursor_memory);
    assert(action.accepted && action.checkpoint.status_action_video && action.checkpoint.next_target == 0x91);
    const auto action_video = advance_millennium_dos_status_video_retrace(
        game, action.checkpoint, cursor_memory, driver, 0x9000, vga);
    assert(action_video.accepted && action_video.checkpoint.ax == 0x10);
    const auto action_sound = return_millennium_dos_status_sound_request(
        game, action_video.checkpoint, cursor_memory, sound, 0xa000);
    assert(action_sound.accepted && !action_sound.checkpoint.status_action_video
        && action_sound.checkpoint.next_instruction == 0x6f9f && action_sound.checkpoint.next_target == 0x771d);
    prefix_batch = {"test-first-status-panel", true, {}};
    for (unsigned i = 0; i < 0x33; ++i)
        prefix_batch.effects.push_back({prefix_batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, hidden.checkpoint.game_segment, 0x771dU + i},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian,
            game[0x771dU - 0x100U + i]});
    assert(cursor_memory.apply(prefix_batch).accepted);
    const auto panel = prepare_millennium_dos_first_status_panel(game, action_sound.checkpoint, cursor_memory);
    assert(panel.accepted && panel.checkpoint.next_target == 0x5b1f && panel.effects.effects.size() == 4);
    assert(cursor_memory.apply(panel.effects).accepted);
    assert(cursor_memory.read_dos_owned_byte(hidden.checkpoint.game_segment, 0x75a8) == 7);
    prefix_batch = {"test-first-status-table-return", true, {}};
    for (const auto& [start, size] : {std::pair{0xd535U, 0x3bU}, {0xd50bU, 6U}})
        for (unsigned i = 0; i < size; ++i)
            prefix_batch.effects.push_back({prefix_batch.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, hidden.checkpoint.game_segment, start + i},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian,
                game[start - 0x100U + i]});
    for (const auto& [segment, offset, value] : {
             std::tuple{0U, 0x244U, 0U}, {0U, 0x246U, 0x9000U},
             {static_cast<unsigned>(hidden.checkpoint.game_segment), 0x4109U, 3U},
             {static_cast<unsigned>(hidden.checkpoint.game_segment), 0x55acU, 3U}})
        prefix_batch.effects.push_back({prefix_batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, static_cast<std::uint16_t>(segment), offset},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, value});
    assert(cursor_memory.apply(prefix_batch).accepted);
    MillenniumDosPostGxFinalVideoReturnCheckpoint video;
    video.generation = panel.checkpoint.generation; video.game_segment = panel.checkpoint.game_segment;
    video.driver_segment = 0x9000; video.returned_ax = 0x34;
    const auto finished_panel = finish_millennium_dos_first_status_panel(
        game, driver, panel.checkpoint, video, cursor_memory);
    auto alternate_panel_call = panel.checkpoint;
    alternate_panel_call.ax = 0x6d;
    const auto alternate_finished = finish_millennium_dos_first_status_panel(
        game, driver, alternate_panel_call, video, cursor_memory);
    assert(alternate_finished.accepted && alternate_finished.checkpoint.next_instruction == 0x7750);
    assert(finished_panel.accepted && finished_panel.checkpoint.next_target == 0x7d60
        && finished_panel.effects.effects.size() == 5 && cursor_memory.apply(finished_panel.effects).accepted);
    assert(cursor_memory.read_dos_owned_byte(hidden.checkpoint.game_segment, 0xd4ef) == 0x60);
    {
        NativeRuntimeMemory init_memory;
        const auto cs = hidden.checkpoint.game_segment;
        constexpr std::uint16_t data = 0x9000;
        NativeRuntimeEffectBatch init{"test-panel-init", true, {}};
        const auto byte = [&](std::uint16_t segment, std::uint16_t offset, std::uint8_t value) {
            init.effects.push_back({init.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, segment, offset},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
        };
        const auto word = [&](std::uint16_t segment, std::uint16_t offset, std::uint16_t value) {
            byte(segment, offset, static_cast<std::uint8_t>(value));
            byte(segment, offset + 1U, static_cast<std::uint8_t>(value >> 8U));
        };
        for (const auto& [start, count] : {std::pair{0x0666U, 28U}, {0x05f7U, 27U},
                 {0x7d60U, 0xe2U}, {0x7753U, 0x32U}, {0x0b0cU, 0x2fU}})
            for (unsigned i = 0; i < count; ++i)
                byte(cs, static_cast<std::uint16_t>(start + i), game[start - 0x100U + i]);
        word(cs, 0x0116, data); word(cs, 0x27c4, 0x12cc); word(cs, 0x12ce, 0x11);
        word(cs, 0x12dc, 100); byte(cs, 0x12f0, 0);
        word(cs, 0x12de, 80); word(cs, 0x12e0, 30);
        byte(cs, 0x12e6, 3); word(cs, 0x12ec, 1); word(cs, 0x12ee, 0);
        byte(cs, 0x12f7, 0);
        byte(cs, 0xda1f, 0);
        word(data, 0x140, 0x0a44); word(data, 0x22, 0x0429);
        byte(data, 0x0a44, 0); byte(data, 0x0429, 0);
        assert(init_memory.apply(init).accepted);
        {
            auto real_memory = init_memory;
            init = {"test-panel-real-stream", true, {}};
            for (unsigned i = 0; i < static_data.size(); ++i)
                byte(data, static_cast<std::uint16_t>(i), static_data[i]);
            for (unsigned i = 0; i < text_driver.size(); ++i)
                byte(0x9001, static_cast<std::uint16_t>(i), text_driver[i]);
            for (const auto& [start, count] : {std::pair{0x0131U, 13U}, {0x06c3U, 24U}})
                for (unsigned i = 0; i < count; ++i)
                    byte(cs, static_cast<std::uint16_t>(start + i), game[start - 0x100U + i]);
            word(0, 0x024c, 0); word(0, 0x024e, 0x9001);
            assert(real_memory.apply(init).accepted);
            auto real = begin_millennium_dos_status_panel_initialization(game, finished_panel.checkpoint, real_memory);
            assert(real.accepted && real_memory.apply(real.effects).accepted);
            for (unsigned i = 0; i < 2; ++i) {
                real = advance_millennium_dos_post_gx_stream(game, real.checkpoint, real_memory, text_driver, 0x9001, nullptr);
                assert(real.accepted && real_memory.apply(real.effects).accepted);
            }
            assert(real.checkpoint.helper_offset == 0x0a48);
            init = {"test-panel-init-returns", true, {}};
        }
        const auto first = begin_millennium_dos_status_panel_initialization(
            game, finished_panel.checkpoint, init_memory);
        assert(first.accepted && first.checkpoint.status_panel_init_phase == 1
            && first.checkpoint.helper_offset == 0x0a44 && init_memory.apply(first.effects).accepted);
        const auto second = advance_millennium_dos_post_gx_stream(
            game, first.checkpoint, init_memory, driver, 0x9001, nullptr);
        assert(second.accepted && second.checkpoint.status_panel_init_phase == 2
            && second.checkpoint.helper_offset == 0x0429 && init_memory.apply(second.effects).accepted);
        const auto returned = advance_millennium_dos_post_gx_stream(
            game, second.checkpoint, init_memory, driver, 0x9001, nullptr);
        assert(returned.accepted && returned.checkpoint.next_instruction == 0x7d86
            && !returned.checkpoint.status_panel_init_phase);
        assert(init_memory.apply(returned.effects).accepted);
        const auto geometry = advance_millennium_dos_status_panel_geometry(
            game, returned.checkpoint, init_memory);
        assert(geometry.accepted && geometry.checkpoint.next_target == 0x5ac4
            && geometry.checkpoint.status_panel_init_bx == 0x12d4 && geometry.checkpoint.status_panel_init_level == 2);
        MillenniumDosPostGxEgaReturnCheckpoint returned_geometry;
        returned_geometry.generation = geometry.checkpoint.generation;
        returned_geometry.game_segment = cs;
        returned_geometry.next_instruction = 0x5b94;
        const auto resumed = resume_millennium_dos_post_gx_sequence(
            game, geometry.checkpoint, returned_geometry, init_memory);
        assert(resumed.accepted && resumed.checkpoint.next_instruction == 0x7dab);
        const auto next = advance_millennium_dos_status_panel_geometry(game, resumed.checkpoint, init_memory);
        if (!next.accepted) throw std::runtime_error(next.error);
        assert(next.accepted && next.checkpoint.next_instruction == 0x7dca
            && next.checkpoint.ax == 2 && next.checkpoint.status_panel_init_level == 2);
        const auto resumed_second = resume_millennium_dos_post_gx_sequence(
            game, next.checkpoint, returned_geometry, init_memory);
        assert(resumed_second.accepted && resumed_second.checkpoint.next_instruction == 0x7dcd);
        const auto third = advance_millennium_dos_status_panel_geometry(
            game, resumed_second.checkpoint, init_memory);
        assert(third.accepted && third.checkpoint.next_instruction == 0x7df1
            && third.checkpoint.ax == 3 && third.checkpoint.status_panel_init_level == 2);
        const auto resumed_third = resume_millennium_dos_post_gx_sequence(
            game, third.checkpoint, returned_geometry, init_memory);
        assert(resumed_third.accepted && resumed_third.checkpoint.next_instruction == 0x7df4);
        const auto fourth = advance_millennium_dos_status_panel_geometry(
            game, resumed_third.checkpoint, init_memory);
        assert(fourth.accepted && fourth.checkpoint.next_instruction == 0x7e07 && fourth.checkpoint.ax == 1);
        const auto resumed_fourth = resume_millennium_dos_post_gx_sequence(
            game, fourth.checkpoint, returned_geometry, init_memory);
        init = {"test-panel-extra-geometry", true, {}};
        byte(cs, 0x12ff, 50); byte(cs, 0x1306, 0);
        assert(init_memory.apply(init).accepted);
        const auto extra = advance_millennium_dos_status_panel_geometry(
            game, resumed_fourth.checkpoint, init_memory);
        assert(extra.accepted && extra.checkpoint.next_instruction == 0x7e29
            && extra.checkpoint.ax == 4 && extra.checkpoint.status_panel_init_level == 1);
        const auto extra_return = resume_millennium_dos_post_gx_sequence(
            game, extra.checkpoint, returned_geometry, init_memory);
        assert(extra_return.accepted && extra_return.checkpoint.next_instruction == 0x7e2c);
        const auto last = advance_millennium_dos_status_panel_geometry(game, extra_return.checkpoint, init_memory);
        assert(last.accepted && last.checkpoint.next_instruction == 0x7e3e
            && last.checkpoint.ax == 5 && last.checkpoint.status_panel_init_level == 1);
        const auto last_return = resume_millennium_dos_post_gx_sequence(
            game, last.checkpoint, returned_geometry, init_memory);
        const auto extra_done = advance_millennium_dos_status_panel_geometry(game, last_return.checkpoint, init_memory);
        assert(last_return.accepted && extra_done.accepted && extra_done.checkpoint.next_instruction == 0x7753);
        init = {"test-panel-alternate-selector", true, {}};
        byte(cs, 0xda1f, 1);
        assert(init_memory.apply(init).accepted);
        const auto panel_return = advance_millennium_dos_status_panel_geometry(
            game, resumed_fourth.checkpoint, init_memory);
        assert(panel_return.accepted && panel_return.checkpoint.next_instruction == 0x7753);
        const auto caller_return = finish_millennium_dos_status_panel_caller(
            game, panel_return.checkpoint, init_memory);
        assert(caller_return.accepted && init_memory.apply(caller_return.effects).accepted);
        {
            auto decorated_memory = init_memory;
            init = {"test-panel-decoration-setup", true, {}};
            byte(cs, 0x12f0, 1); byte(cs, 0x07d8, 0); byte(cs, 0xda05, 4);
            for (const auto& [start, count] : {std::pair{0x4d36U, 0x40U},
                     {0x06cfU, 0x0cU}, {0x0131U, 13U}, {0x4e17U, 0x38U},
                     {0x4af6U, 12U}})
                for (unsigned i = 0; i < count; ++i)
                    byte(cs, static_cast<std::uint16_t>(start + i), game[start - 0x100U + i]);
            for (unsigned i = 0; i < text_driver.size(); ++i)
                byte(0x9001, static_cast<std::uint16_t>(i), text_driver[i]);
            word(0, 0x024c, 0); word(0, 0x024e, 0x9001);
            assert(decorated_memory.apply(init).accepted);
            const auto decorated = finish_millennium_dos_status_panel_caller(
                game, panel_return.checkpoint, decorated_memory);
            assert(decorated.accepted && decorated.checkpoint.next_instruction == 0x7771
                && decorated.checkpoint.next_target == 0x4d36 && decorated_memory.apply(decorated.effects).accepted);
            const auto outline = advance_millennium_dos_panel_decoration(
                game, decorated.checkpoint, decorated_memory, text_driver, 0x9001);
            assert(outline.accepted && outline.checkpoint.next_instruction == 0x4e17
                && decorated_memory.apply(outline.effects).accepted);
            assert(decorated_memory.read_dos_owned_byte(cs, 0x011f) == 8);
            init = {"test-panel-rectangle-setup", true, {}};
            for (const auto& [start, count] : {std::pair{0x04d8U, 0x16U}, {0x0498U, 0x20U},
                     {0x0124U, 13U}, {0x4d20U, 12U}})
                for (unsigned i = 0; i < count; ++i)
                    byte(cs, static_cast<std::uint16_t>(start + i), game[start - 0x100U + i]);
            for (unsigned i = 0; i < driver.size(); ++i)
                byte(0xa001, static_cast<std::uint16_t>(i), driver[i]);
            word(0, 0x0244, 0); word(0, 0x0246, 0xa001);
            word(data, 0x02b8, 0x0b00); byte(data, 0x0b00, 0);
            assert(decorated_memory.apply(init).accepted);
            auto panel_vga = vga;
            panel_vga.generation = outline.checkpoint.generation;
            const auto rectangle = render_millennium_dos_panel_rectangle(
                game, outline.checkpoint, decorated_memory, driver, 0xa001, panel_vga);
            assert(rectangle.accepted && rectangle.checkpoint.next_instruction == 0x7774
                && decorated_memory.apply(rectangle.effects).accepted);
            assert(decorated_memory.read_byte({NativeRuntimeAddressSpace::ega_planar, 0, 154U * 80U + 5U}) == 255);
            assert(decorated_memory.read_byte({NativeRuntimeAddressSpace::ega_planar, 3, 187U * 80U + 70U}) == 0);
            const auto stream = advance_millennium_dos_panel_decoration_stream(
                game, rectangle.checkpoint, decorated_memory);
            assert(stream.accepted && stream.checkpoint.status_panel_init_phase == 3);
        }
        const auto bounds = advance_millennium_dos_mouse_bounds(game, caller_return.checkpoint, init_memory);
        assert(bounds.accepted && bounds.checkpoint.next_instruction == 0x7782
            && bounds.checkpoint.next_target == 0x09fa);
        init = {"test-panel-poll", true, {}};
        for (const auto& [start, count] : {std::pair{0x7782U, 8U}, {0x09faU, 0x51U}, {0x6f9aU, 0x10U},
                 {0x777fU, 3U}})
            for (unsigned i = 0; i < count; ++i)
                byte(cs, static_cast<std::uint16_t>(start + i), game[start - 0x100U + i]);
        byte(cs, 0x07d9, 1); byte(cs, 0x07f9, 1);
        word(cs, 0x09f0, 2); word(cs, 0x07de, 120); word(cs, 0x07e0, 80);
        byte(cs, 0x2f23, 1); byte(cs, 0x2f36, 0);
        assert(init_memory.apply(init).accepted);
        const auto held = advance_millennium_dos_status_panel_poll(game, bounds.checkpoint, init_memory);
        assert(held.accepted && held.checkpoint.next_instruction == 0x7782
            && held.checkpoint.cx == 120 && held.checkpoint.dx == 80
            && init_memory.apply(held.effects).accepted);
        init = {"test-panel-poll-release", true, {}};
        byte(cs, 0x2f23, 0);
        assert(init_memory.apply(init).accepted);
        const auto released = advance_millennium_dos_status_panel_poll(game, held.checkpoint, init_memory);
        assert(released.accepted && released.checkpoint.next_instruction == 0x7789
            && init_memory.apply(released.effects).accepted);
        assert(!advance_millennium_dos_status_panel_poll(game, held.checkpoint, init_memory).accepted);
        init = {"test-panel-poll-fresh", true, {}};
        for (unsigned i = 0; i < 0x98U; ++i)
            byte(cs, static_cast<std::uint16_t>(0x0a4bU + i), game[0x094bU + i]);
        byte(cs, 0x41aa, 0); word(cs, 0x09f0, 0);
        word(cs, 0x07e2, 0); word(cs, 0x07e4, 624);
        word(cs, 0x07e6, 8); word(cs, 0x07e8, 188);
        for (unsigned i = 0; i < 13; ++i) {
            byte(cs, static_cast<std::uint16_t>(0x2f31U + i), i == 0 ? 1 : 0);
            byte(cs, static_cast<std::uint16_t>(0x07ecU + i), i == 0 ? 8 : 0);
        }
        assert(init_memory.apply(init).accepted);
        const auto fresh = advance_millennium_dos_status_panel_poll(game, held.checkpoint, init_memory);
        assert(fresh.accepted && fresh.checkpoint.next_instruction == 0x7789
            && fresh.checkpoint.cx == 121 && fresh.checkpoint.dx == 80
            && init_memory.apply(fresh.effects).accepted);
        assert(init_memory.read_dos_owned_byte(cs, 0x09f0) == 4);
        init = {"test-panel-mouse", true, {}};
        byte(cs, 0x07f9, 0);
        assert(init_memory.apply(init).accepted);
        assert(!advance_millennium_dos_status_panel_poll(game, bounds.checkpoint, init_memory).accepted);
        const auto mouse_held = advance_millennium_dos_status_panel_poll(
            game, bounds.checkpoint, init_memory, MillenniumDosMouseState{700, 4, 1});
        assert(mouse_held.accepted && mouse_held.checkpoint.next_instruction == 0x7782
            && mouse_held.checkpoint.cx == 624 && mouse_held.checkpoint.dx == 8
            && init_memory.apply(mouse_held.effects).accepted);
        const auto mouse_released = advance_millennium_dos_status_panel_poll(
            game, mouse_held.checkpoint, init_memory, MillenniumDosMouseState{200, 80, 0});
        assert(mouse_released.accepted && mouse_released.checkpoint.next_instruction == 0x7789
            && mouse_released.checkpoint.cx == 200 && mouse_released.checkpoint.dx == 80);
        const auto panel_done = return_millennium_dos_status_panel(game, mouse_released.checkpoint, init_memory);
        assert(panel_done.accepted && panel_done.checkpoint.next_instruction == 0x6fa2);
        const auto caller_held = advance_millennium_dos_status_panel_poll(
            game, panel_done.checkpoint, init_memory, MillenniumDosMouseState{200, 80, 1});
        assert(caller_held.accepted && caller_held.checkpoint.next_instruction == 0x6fa2);
        const auto caller_done = advance_millennium_dos_status_panel_poll(
            game, panel_done.checkpoint, init_memory, MillenniumDosMouseState{200, 80, 0});
        assert(caller_done.accepted && caller_done.checkpoint.next_instruction == 0x6fa9);
        auto action_return = caller_done.checkpoint;
        assert(!finish_millennium_dos_status_action(game, action_return, init_memory).accepted);
        action_return.status_action_return = true;
        init = {"test-panel-action-return", true, {}};
        for (const auto& [start, count] : {std::pair{0x76e9U, 7U}, {0x0b76U, 0x27U}, {0x0bdfU, 8U}})
            for (unsigned i = 0; i < count; ++i)
                byte(cs, static_cast<std::uint16_t>(start + i), game[start - 0x100U + i]);
        byte(cs, 0x07d8, 0); byte(cs, 0x07f9, 1);
        byte(cs, 0x2f36, 0); byte(cs, 0x2f23, 0);
        assert(init_memory.apply(init).accepted);
        const auto finished = finish_millennium_dos_status_action(game, action_return, init_memory);
        assert(finished.accepted && finished.checkpoint.next_instruction == 0x76ef
            && finished.checkpoint.status_action_return);
        init = {"test-panel-action-mouse", true, {}};
        byte(cs, 0x07f9, 0); byte(cs, 0x07d9, 1);
        assert(init_memory.apply(init).accepted);
        assert(!finish_millennium_dos_status_action(game, action_return, init_memory).accepted);
        const auto mouse_wait = finish_millennium_dos_status_action(
            game, action_return, init_memory, MillenniumDosMouseState{200, 80, 2});
        assert(mouse_wait.accepted && mouse_wait.checkpoint.next_instruction == 0x6fa9);
        const auto mouse_done = finish_millennium_dos_status_action(
            game, mouse_wait.checkpoint, init_memory, MillenniumDosMouseState{200, 80, 0});
        assert(mouse_done.accepted && mouse_done.checkpoint.next_instruction == 0x76ef);
        init = {"test-panel-action-dispatch-return", true, {}};
        for (const auto& [start, count] : {std::pair{0xd3d5U, 3U}, {0x7601U, 15U},
                 {0x7610U, 10U}, {0x76cfU, 0x21U}, {0x75afU, 2U}})
            for (unsigned i = 0; i < count; ++i)
                byte(cs, static_cast<std::uint16_t>(start + i), game[start - 0x100U + i]);
        byte(cs, 0xda1e, 0);
        assert(init_memory.apply(init).accepted);
        const auto dispatch_return = return_millennium_dos_status_action(game, mouse_done.checkpoint, init_memory);
        assert(dispatch_return.accepted && dispatch_return.checkpoint.next_instruction == 0xd3d8
            && dispatch_return.checkpoint.next_target == 0x7bcb && !dispatch_return.checkpoint.status_action_return);
        init = {"test-f4-changed-dispatch-return", true, {}};
        byte(cs, 0xda1e, 9); byte(cs, 0x75c1, 0x77); byte(cs, 0x75c2, 0xba);
        assert(init_memory.apply(init).accepted);
        auto f4_return = mouse_done.checkpoint;
        f4_return.map_navigation = true;
        assert(!return_millennium_dos_status_action(game, f4_return, init_memory).accepted);
        f4_return.f4_draw.call = MillenniumDosF4DrawCall::complete;
        const auto f4_dispatch = return_millennium_dos_status_action(game, f4_return, init_memory);
        assert(f4_dispatch.accepted && f4_dispatch.checkpoint.next_instruction == 0xd3d8
            && !f4_dispatch.checkpoint.map_navigation);
    }
    assert(!return_millennium_dos_status_sound_request(
        game, retraced.checkpoint, cursor_memory, sound, 0xa001).accepted);
    auto invalid_request = hidden.checkpoint;
    invalid_request.next_target = 0;
    assert(!prepare_millennium_dos_status_video_request(game, invalid_request, cursor_memory).accepted);
    previous.ax = 0;
    assert(!MillenniumDosPostGxTableCallEon::execute(game, previous, memory).accepted);
}
