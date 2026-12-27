#include "millennium_dos_base_probe_detail_test.hpp"
#include "engine/millennium_dos_research_projects.hpp"
#include "engine/millennium_dos_research_completed_list.hpp"
#include "engine/millennium_dos_research_secondary_selection.hpp"
#include "engine/millennium_dos_research_completion.hpp"
#include "engine/millennium_dos_research_secondary_clock.hpp"
#include "engine/millennium_dos_research_kind_one_production.hpp"
#include "engine/millennium_dos_research_kind_zero_production.hpp"
#include "engine/millennium_dos_research_kind_one_return.hpp"
#include "engine/millennium_dos_base_probe_selection.hpp"
#include "engine/millennium_dos_base_probe_recycle.hpp"
#include "engine/millennium_dos_base_view_entry.hpp"
#include "engine/millennium_dos_base_status_entry.hpp"
#include "engine/millennium_dos_base_probe_sprite_entry.hpp"

#include <algorithm>
#include <cassert>

// The caller supplies the hash-admitted English executable. Project records,
// rates, code and initial base values come directly from its loaded image.
// The host arena, empty object pool, lookup and mouse/list returns are test
// fixtures. This exercises the adapters, not the live UI or startup.
void test_millennium_dos_research_production_chain(std::span<const std::uint8_t> game) {
    test_millennium_dos_base_probe_detail(game);
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, pool = 0x6000, lookup = 0x7000, bank = 0x8000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"research-source-image", true, {}};
    const auto put = [&](std::uint16_t seg, unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    const auto word = [&](std::uint16_t seg, unsigned at, std::uint16_t value) {
        put(seg, at, static_cast<std::uint8_t>(value));
        put(seg, at + 1U, static_cast<std::uint8_t>(value >> 8U));
    };
    assert(game.size() == 54391 && to_hex(sha256(game))
        == "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57");
    for (unsigned i = 0; i < 65536; ++i)
        put(cs, i, i >= 0x100 && i - 0x100 < game.size() ? game[i - 0x100] : 0);
    assert(memory.apply(setup).accepted);

    // The first completed project is kind zero in the original image.
    // List construction is source-backed. The caller and hover are fixtures,
    // so this does not establish a live SDL click.
    {
        auto first = memory;
        setup = {"research-kind-zero-list-caller", true, {}};
        word(cs, 0xda20, 0x12cc); put(cs, 0xda13, 0); put(cs, 0xda1e, 0);
        put(cs, 0x07d8, 0); put(cs, 0x75a9, 0x40); word(cs, 0x75aa, 0x9d19);
        assert(first.apply(setup).accepted);
        const auto list = begin_millennium_dos_completed_list(game, first, 1, cs, 0x9d19, 0x76e9);
        assert(list.accepted && first.apply(list.effects).accepted);
        const auto copied = prepare_millennium_dos_completed_list(game, first, 1, cs, list);
        assert(copied.accepted && first.apply(copied.effects).accepted);
        assert(first.read_dos_owned_byte(cs, 0x9a22) == 0);
        assert(first.read_dos_owned_byte(cs, 0x2823) == 100);
        setup = {"research-kind-zero-hover", true, {}};
        word(cs, 0x9726, 1); word(cs, 0x972c, 0x9a22);
        assert(first.apply(setup).accepted);
        assert(!select_millennium_dos_secondary_event(game, first, 1, cs, 0x4bf7, 0x9f1a).accepted);
        const auto selected = select_millennium_dos_secondary_event(game, first, 1, cs, 0x4bf7, 0x9f1d);
        assert(selected.accepted && selected.project == 1 && selected.next_instruction == 0x7fcd);
        assert(first.apply(selected.effects).accepted);
        assert(first.read_dos_owned_byte(cs, 0x1302) == 1);
        assert(first.read_dos_owned_byte(cs, 0x1306) == 0);
        // The secondary clock uses the original project's rate and fraction.
        // The base and lookup below are controlled fixtures, not a live F9.
        setup = {"research-kind-zero-clock-fixture", true, {}};
        word(cs, 0x12dc, 7); word(cs, 0x86b4, 1); word(cs, 0xda22, 0x12cc);
        word(cs, 0x1046, 0); word(cs, 0x1048, lookup); word(lookup, 0, 0);
        word(cs, 0x1354, 0);
        word(cs, 0x0112, 4); word(cs, 0x0114, pool);
        word(cs, 0x0116, bank); word(bank, 132, 0x1234);
        word(cs, 0x27c4, 0x12cc); put(cs, 0xda26, 1); put(cs, 0xdb44, 0);
        word(cs, 0x93bb, 0); word(cs, 0x93bd, 0); word(cs, 0xda27, 0);
        put(cs, 0x12ce, 0x11); put(cs, 0x12d5, 3); put(cs, 0xda0b, 0);
        for (unsigned i = 0; i < 32 * 0x50; ++i) put(pool, 4 + i, 0);
        assert(first.apply(setup).accepted);
        assert(!plan_millennium_dos_kind_zero_production(game, first, 1, cs).accepted);
        unsigned ticks = 0;
        for (; ticks < 256; ++ticks) {
            const auto tick = advance_millennium_dos_research_secondary_clock(game, first, 1, cs);
            if (!tick.accepted) break;
            assert(first.apply(tick.effects).accepted);
        }
        assert(ticks < 256 && first.read_dos_owned_byte(cs, 0x2822) == 99);
        const auto carry = plan_millennium_dos_kind_zero_production(game, first, 1, cs);
        assert(carry.accepted && first.apply(carry.effects).accepted);
        assert(first.read_dos_owned_byte(cs, 0x2822) == 100);
        const auto probe = probe_millennium_dos_kind_zero_production(game, first, carry);
        assert(probe.accepted && probe.source == 0x8be6 && probe.slot == 0x1354
            && probe.next_instruction == 0x89a4 && probe.target == 0x8b09);
        assert(!probe_millennium_dos_kind_zero_production(game, first, {}).accepted);
        auto detached = probe;
        detached.source = 0x8c02;
        assert(!allocate_millennium_dos_kind_zero_production(game, first, carry, detached).accepted);
        auto inconsistent = first;
        setup = {"research-kind-zero-inconsistent-bitmap", true, {}};
        put(cs, 0x93bb, 0x80);
        assert(inconsistent.apply(setup).accepted);
        assert(!allocate_millennium_dos_kind_zero_production(game, inconsistent, carry, probe).accepted);
        const auto allocation = allocate_millennium_dos_kind_zero_production(game, first, carry, probe);
        assert(allocation.accepted && allocation.next_instruction == 0x89a9
            && allocation.destination == 4 && allocation.pool_segment == pool);
        assert(first.apply(allocation.effects).accepted);
        assert(first.read_dos_owned_byte(cs, 0x93bb) == 0x80);
        assert(first.read_dos_owned_byte(cs, 0xda27) == 1);
        auto stale = allocation;
        ++stale.memory_revision;
        assert(!initialize_millennium_dos_kind_zero_object(game, first, carry, stale).accepted);
        const auto initialized = initialize_millennium_dos_kind_zero_object(game, first, carry, allocation);
        assert(initialized.accepted && initialized.next_instruction == 0x89f0);
        assert(first.apply(initialized.effects).accepted);
        assert(first.read_dos_owned_byte(cs, 0x1354) == 4);
        assert(first.read_dos_owned_byte(cs, 0x1356) == 1);
        assert(first.read_dos_owned_byte(cs, 0xda0b) == 1);
        assert(first.read_dos_owned_byte(pool, 4) == 1);
        assert(first.read_dos_owned_byte(pool, 9) == '0');
        assert(first.read_dos_owned_byte(pool, 10) == '1');
        assert(first.read_dos_owned_byte(pool, 4 + 0x0e) == 0x11);
        assert(first.read_dos_owned_byte(pool, 4 + 0x18) == 3);
        assert(first.read_dos_owned_byte(pool, 4 + 0x1a) == 2);
        auto detached_object = initialized;
        ++detached_object.memory_revision;
        assert(!finish_millennium_dos_kind_zero_initialization(game, first, carry, detached_object).accepted);
        const auto finished = finish_millennium_dos_kind_zero_initialization(game, first, carry, initialized);
        assert(finished.accepted && finished.next_instruction == 0x890b && finished.next_target == 0xbcf4);
        assert(first.apply(finished.effects).accepted);
        assert(first.read_dos_owned_byte(cs, 0xdb19) == 1);
        assert(first.read_dos_owned_byte(cs, 0xda29) == 1);
        // $8908 calls $bcf4 with AX=1 after the kind-zero allocation.
        // Exercise the same owned sound service used by the live return.
        const auto sound = return_millennium_dos_research_completion_sound(game, first, finished);
        assert(sound.accepted && sound.returned.return_instruction == 0x890b);
        auto sound_memory = first;
        assert(sound_memory.apply(sound.effects).accepted);
        assert(sound_memory.read_dos_owned_byte(cs, 0xda41) == 1);
        assert(sound_memory.read_dos_owned_byte(cs, 0xda46) == 2);
        assert(sound_memory.read_dos_owned_byte(cs, 0xda4a) == 0x51);
        assert(sound_memory.read_dos_owned_byte(cs, 0xda4b) == 1);
        auto detached_sound = finished;
        ++detached_sound.project;
        assert(!return_millennium_dos_research_completion_sound(game, first, detached_sound).accepted);
        MillenniumDosPostGxSequenceCheckpoint prior;
        prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true;
        prior.status_update_dispatch = true; prior.status_update_selector_one = true;
        prior.research_timer_phase = 5; prior.next_instruction = 0x890b; prior.next_target = 0xbcf4;
        prior.research_timer_project = 1; prior.research_timer_saved_da20 = 0x12cc; prior.si = 0x281c;
        const auto returned = finish_millennium_dos_research_object_return(game, first, prior);
        assert(returned.accepted && returned.memory && returned.checkpoint.research_timer_phase == 6
            && returned.checkpoint.next_instruction == 0xb2b4);
        auto detached_return = prior; ++detached_return.si;
        assert(!finish_millennium_dos_research_object_return(game, first, detached_return).accepted);

        // The map's $a7 button enters the base view. Mouse input is supplied
        // through the same logical state as the SDL host. Screen/cursor
        // service returns remain explicit fixtures.
        {
            auto view = *returned.memory;
            setup = {"research-base-view-map", true, {}};
            word(cs, 0xda20, 0x12cc); put(cs, 0xda3a, 0);
            put(cs, 0x75a8, 7); word(cs, 0x75a6, 0x300f); put(cs, 0x75ae, 0);
            put(cs, 0x75a9, 0); word(cs, 0x75aa, 0); put(cs, 0x07d8, 0);
            put(cs, 0x07d9, 1); put(cs, 0x07f9, 0);
            word(cs, 0x07da, 180); put(cs, 0x07dc, 110);
            word(cs, 0x07e2, 0); word(cs, 0x07e4, 638);
            word(cs, 0x07e6, 0); word(cs, 0x07e8, 188);
            assert(view.apply(setup).accepted);
            {
                // The $301f rectangle is reached through the map dispatcher.
                // The graphics return is an explicit service fixture.
                auto status = view;
                auto caller = prior;
                caller.map_navigation = true;
                caller.next_instruction = 0x760f; caller.next_target = 0x7610;
                const auto hovered = advance_millennium_dos_map_input_idle(game, caller, status,
                    MillenniumDosMouseState{180, 110, 0});
                assert(hovered.accepted && status.apply(hovered.effects).accepted);
                assert(status.read_dos_owned_byte(cs, 0x75aa) == 0xd4);
                caller = hovered.checkpoint;
                caller.next_instruction = 0x760f; caller.next_target = 0x7610;
                const auto clicked = advance_millennium_dos_map_input_idle(game, caller, status,
                    MillenniumDosMouseState{180, 110, 1});
                assert(clicked.accepted && clicked.checkpoint.cx == 0x85d4
                    && status.apply(clicked.effects).accepted);
                caller = clicked.checkpoint; caller.map_navigation = false;
                caller.next_instruction = 0x76e8; caller.next_target = 0x85d4;
                const auto begun = begin_millennium_dos_base_status(game, status, caller);
                assert(begun.accepted && begun.checkpoint.next_instruction == 0x85da
                    && begun.checkpoint.next_target == 0x5b1f && begun.checkpoint.ax == 0x72);
                auto wrong = caller; ++wrong.cx;
                assert(!begin_millennium_dos_base_status(game, status, wrong).accepted);
                MillenniumDosPostGxEgaReturnCheckpoint receipt;
                receipt.generation = caller.generation; receipt.game_segment = cs;
                receipt.next_instruction = 0x5b94; receipt.ax = receipt.previous_value = 3;
                auto detached = receipt; ++detached.generation;
                assert(!finish_millennium_dos_base_status_icon(game, status, begun, detached).accepted);
                const auto icon = finish_millennium_dos_base_status_icon(game, status, begun, receipt);
                assert(icon.accepted && icon.checkpoint.next_instruction == 0x85e8
                    && status.apply(icon.effects).accepted);
                assert(status.read_dos_owned_byte(cs, 0x75a8) == 3);
                assert(status.read_dos_owned_byte(cs, 0x75a6) == 0xcf);
                assert(status.read_dos_owned_byte(cs, 0x75a7) == 0x30);
            }
            setup = {"research-base-view-cursor", true, {}};
            word(cs, 0x07da, 116); put(cs, 0x07dc, 90);
            assert(view.apply(setup).accepted);
            auto input = prior;
            input.map_navigation = true; input.next_instruction = 0x760f; input.next_target = 0x7610;
            const auto hover = advance_millennium_dos_map_input_idle(game, input, view,
                MillenniumDosMouseState{116, 90, 0});
            assert(hover.accepted && view.apply(hover.effects).accepted);
            assert(view.read_dos_owned_byte(cs, 0x75a9) == 0xa7);
            input = hover.checkpoint; input.next_instruction = 0x760f; input.next_target = 0x7610;
            const auto click = advance_millennium_dos_map_input_idle(game, input, view,
                MillenniumDosMouseState{116, 90, 1});
            assert(click.accepted && click.checkpoint.cx == 0x8528 && view.apply(click.effects).accepted);
            auto callback = click.checkpoint;
            callback.next_instruction = 0x76e8; callback.next_target = 0x8528;
            callback.map_navigation = false; // The original map caller has not entered the base view.
            const auto begun = begin_millennium_dos_base_view(game, view, callback);
            assert(begun.accepted && begun.checkpoint.next_instruction == 0x852e);
            MillenniumDosPostGxEgaReturnCheckpoint receipt;
            receipt.generation = callback.generation; receipt.game_segment = cs;
            receipt.next_instruction = 0x5b94; receipt.ax = receipt.previous_value = 3;
            auto detached = receipt; ++detached.generation;
            assert(!finish_millennium_dos_base_view_icon(game, view, begun, detached).accepted);
            const auto icon = finish_millennium_dos_base_view_icon(game, view, begun, receipt);
            assert(icon.accepted && icon.checkpoint.next_instruction == 0x8562
                && icon.checkpoint.next_target == 0x068a && view.apply(icon.effects).accepted);
            assert(view.read_dos_owned_byte(cs, 0x75a6) == 0x7f);
            assert(view.read_dos_owned_byte(cs, 0x75a7) == 0x31);
            assert(view.read_dos_owned_byte(cs, 0x75a8) == 9);
        }

        // The base inventory's drawing service is a fixture here. The hover
        // and click use the original map input dispatcher, with the displayed
        // cursor position supplied by the host. Graphics returns are fixtures.
        {
            auto inventory = *returned.memory;
            setup = {"research-probe-inventory-display", true, {}};
            word(cs, 0xda20, 0x12cc); put(cs, 0xda3a, 0); put(cs, 0xda1e, 0);
            put(cs, 0x75a8, 9); word(cs, 0x75a6, 0x317f); put(cs, 0x75ae, 0);
            put(cs, 0x75a9, 0); word(cs, 0x75aa, 0); put(cs, 0x07d8, 0);
            put(cs, 0x07d9, 1); put(cs, 0x07f9, 0);
            word(cs, 0x07da, 200); put(cs, 0x07dc, 50);
            word(cs, 0x07e2, 0); word(cs, 0x07e4, 638);
            word(cs, 0x07e6, 0); word(cs, 0x07e8, 188);
            assert(inventory.apply(setup).accepted);
            auto input = prior;
            input.map_navigation = true; input.next_instruction = 0x760f; input.next_target = 0x7610;
            const auto hover = advance_millennium_dos_map_input_idle(game, input, inventory,
                MillenniumDosMouseState{200, 50, 0});
            assert(hover.accepted && hover.checkpoint.next_instruction == 0x769d
                && inventory.apply(hover.effects).accepted);
            assert(inventory.read_dos_owned_byte(cs, 0x75a9) == 0x98);
            input = hover.checkpoint;
            // Cursor highlight and video return are the fixture boundary.
            input.next_instruction = 0x760f; input.next_target = 0x7610;
            const auto click = advance_millennium_dos_map_input_idle(game, input, inventory,
                MillenniumDosMouseState{200, 50, 1});
            assert(click.accepted && click.checkpoint.next_instruction == 0x76dc
                && click.checkpoint.cx == 0x8cf9 && inventory.apply(click.effects).accepted);
            auto callback = click.checkpoint;
            callback.next_instruction = 0x76e8; callback.next_target = 0x8cf9;
            const auto selected_probe = select_millennium_dos_base_probe(game, inventory, callback);
            assert(selected_probe.accepted && selected_probe.checkpoint.next_instruction == 0x8d4f);
            assert(inventory.apply(selected_probe.effects).accepted);
            assert(inventory.read_dos_owned_byte(cs, 0xda24) == 0x54);
            assert(inventory.read_dos_owned_byte(cs, 0xda2a) == 4);
            const auto selected_inventory = inventory;

            // The object and its appearance came from the actual kind-zero
            // allocation above. Only the code image and graphics-service
            // receipt below are fixtures; no object fields are supplied here.
            auto detail = inventory;
            setup = {"research-probe-detail-code", true, {}};
            for (const auto& [start, count] : {std::pair{0x8d4fU, 0x2dU}, {0x5a7bU, 0x21U},
                     {0x5b04U, 0x0bU}, {0x58f8U, 0x0eU}, {0x44a6U, 3U}})
                for (unsigned i = 0; i < count; ++i) put(cs, start + i, game[start - 0x100U + i]);
            put(cs, 0xda05, 4); put(cs, 0x55ae, 0);
            assert(detail.apply(setup).accepted);
            const auto icon = begin_millennium_dos_base_probe_detail(game, detail, selected_probe.checkpoint);
            assert(icon.accepted && icon.checkpoint.next_target == 0x5b1f);
            MillenniumDosPostGxEgaReturnCheckpoint receipt;
            receipt.generation = icon.checkpoint.generation; receipt.game_segment = cs;
            receipt.next_instruction = 0x5b94; receipt.ax = receipt.previous_value = 3;
            auto detached_icon = receipt; ++detached_icon.generation;
            assert(!finish_millennium_dos_base_probe_icon(game, detail, icon.checkpoint, detached_icon).accepted);
            const auto appearance = finish_millennium_dos_base_probe_icon(game, detail, icon.checkpoint, receipt);
            assert(appearance.accepted && appearance.checkpoint.ax == 1);
            const auto graphic = advance_millennium_dos_base_probe_appearance(game, detail, appearance.checkpoint);
            assert(graphic.accepted && graphic.checkpoint.next_instruction == 0x5b04
                && graphic.checkpoint.ax == 0x7c && graphic.checkpoint.si == 0x5902);
            const auto sprite = enter_millennium_dos_base_probe_sprite(game, detail, graphic.checkpoint);
            assert(sprite.accepted && sprite.checkpoint.next_instruction == 0x5b05
                && sprite.checkpoint.next_target == 0x44a6);
            auto detached_sprite = graphic.checkpoint; detached_sprite.si = 0x5906;
            assert(!enter_millennium_dos_base_probe_sprite(game, detail, detached_sprite).accepted);

            // The base controls and confirmation graphics are rendered by
            // separate services. Their returns are fixtures in this test.
            setup = {"research-probe-controls", true, {}};
            put(cs, 0x75a8, 7); word(cs, 0x75a6, 0x313f); put(cs, 0x75a9, 0);
            word(cs, 0x75aa, 0); word(cs, 0x07da, 140); put(cs, 0x07dc, 185);
            assert(inventory.apply(setup).accepted);
            input = selected_probe.checkpoint;
            input.next_instruction = 0x760f; input.next_target = 0x7610;
            const auto recycle_hover = advance_millennium_dos_map_input_idle(game, input, inventory,
                MillenniumDosMouseState{140, 185, 0});
            assert(recycle_hover.accepted && inventory.apply(recycle_hover.effects).accepted);
            assert(inventory.read_dos_owned_byte(cs, 0x75a9) == 0x96);
            input = recycle_hover.checkpoint;
            input.next_instruction = 0x760f; input.next_target = 0x7610;
            const auto recycle_click = advance_millennium_dos_map_input_idle(game, input, inventory,
                MillenniumDosMouseState{140, 185, 1});
            assert(recycle_click.accepted && recycle_click.checkpoint.cx == 0x9252
                && inventory.apply(recycle_click.effects).accepted);
            callback = recycle_click.checkpoint;
            callback.next_instruction = 0x76e8; callback.next_target = 0x9252;
            const auto recycle = begin_millennium_dos_base_probe_recycle(game, inventory, callback);
            assert(recycle.accepted && recycle.checkpoint.next_instruction == 0x929b);
            auto dialog_return = recycle.checkpoint;
            dialog_return.next_instruction = 0x92a1;
            const auto prompt = install_millennium_dos_base_probe_recycle_prompt(game, inventory, dialog_return);
            assert(prompt.accepted && inventory.apply(prompt.effects).accepted);
            setup = {"research-probe-confirmation-cursor", true, {}};
            word(cs, 0x07da, 184); put(cs, 0x07dc, 130);
            assert(inventory.apply(setup).accepted);
            input = prompt.checkpoint; input.next_instruction = 0x760f; input.next_target = 0x7610;
            const auto yes_hover = advance_millennium_dos_map_input_idle(game, input, inventory,
                MillenniumDosMouseState{184, 130, 0});
            assert(yes_hover.accepted && inventory.apply(yes_hover.effects).accepted);
            input = yes_hover.checkpoint; input.next_instruction = 0x760f; input.next_target = 0x7610;
            const auto yes_click = advance_millennium_dos_map_input_idle(game, input, inventory,
                MillenniumDosMouseState{184, 130, 1});
            assert(yes_click.accepted && yes_click.checkpoint.cx == 0x92e0
                && inventory.apply(yes_click.effects).accepted);
            callback = yes_click.checkpoint;
            callback.next_instruction = 0x76e8; callback.next_target = 0x92e0;
            auto cancelled = callback; cancelled.cx = 0x92e4; cancelled.next_target = 0x92e4;
            assert(!confirm_millennium_dos_base_probe_recycle(game, inventory, cancelled).accepted);
            const auto confirmation = confirm_millennium_dos_base_probe_recycle(game, inventory, callback);
            assert(confirmation.accepted && inventory.apply(confirmation.effects).accepted);
            auto restored = confirmation.checkpoint;
            restored.next_instruction = 0x9304; restored.next_target = 0;
            const auto read_word = [&](unsigned at) {
                return static_cast<unsigned>(inventory.read_dos_owned_byte(cs, at).value())
                    | (static_cast<unsigned>(inventory.read_dos_owned_byte(cs, at + 1).value()) << 8);
            };
            const auto stock6 = read_word(0x1316), refund6 = read_word(0x2826);
            const auto energy = read_word(0x12dc);
            const auto probe_energy = inventory.read_dos_owned_byte(pool, 4 + 0x0d).value();
            const auto recycled = finish_millennium_dos_base_probe_recycle(game, inventory, confirmation, restored);
            assert(recycled.accepted && inventory.apply(recycled.effects).accepted);
            assert(read_word(0x1316) == std::min((stock6 + refund6) & 0xffffU, 50000U));
            assert(read_word(0x12dc) == std::min((energy + probe_energy) & 0xffffU, 50000U));
            assert(inventory.read_dos_owned_byte(pool, 4) == 0);
            assert(inventory.read_dos_owned_byte(cs, 0x93bb) == 0);
            assert(inventory.read_dos_owned_byte(cs, 0xda27) == 0);
            assert(inventory.read_dos_owned_byte(cs, 0x1354) == 0);
            auto invalid = selected_inventory;
            setup = {"research-probe-invalid-state", true, {}};
            put(pool, 4 + 0x1a, 3);
            assert(invalid.apply(setup).accepted);
            assert(!select_millennium_dos_base_probe(game, invalid, callback).accepted);
        }

        // A second completed-project selection can produce another probe.
        // The list caller and hover are fixtures. The existing allocation,
        // base slots, number and completion flags are carried from the first run.
        first = *returned.memory;
        setup = {"research-repeat-list-caller", true, {}};
        word(cs, 0xda20, 0x12cc); put(cs, 0xda13, 0); put(cs, 0xda1e, 0);
        put(cs, 0x07d8, 0); put(cs, 0x75a9, 0x40); word(cs, 0x75aa, 0x9d19);
        assert(first.apply(setup).accepted);
        const auto repeated_list = begin_millennium_dos_completed_list(game, first, 1, cs, 0x9d19, 0x76e9);
        assert(repeated_list.accepted && first.apply(repeated_list.effects).accepted);
        const auto repeated_rows = prepare_millennium_dos_completed_list(game, first, 1, cs, repeated_list);
        assert(repeated_rows.accepted && first.apply(repeated_rows.effects).accepted);
        setup = {"research-repeat-hover", true, {}};
        word(cs, 0x9726, 1); word(cs, 0x972c, 0x9a22);
        assert(first.apply(setup).accepted);
        const auto reselected = select_millennium_dos_secondary_event(game, first, 1, cs, 0x4bf7, 0x9f1d);
        assert(reselected.accepted && reselected.project == 1 && first.apply(reselected.effects).accepted);
        unsigned repeat_ticks = 0;
        for (; repeat_ticks < 256; ++repeat_ticks) {
            const auto tick = advance_millennium_dos_research_secondary_clock(game, first, 1, cs);
            if (!tick.accepted) break;
            assert(first.apply(tick.effects).accepted);
        }
        assert(repeat_ticks < 256 && first.read_dos_owned_byte(cs, 0x2822) == 99);
        const auto repeat_carry = plan_millennium_dos_kind_zero_production(game, first, 1, cs);
        assert(repeat_carry.accepted && first.apply(repeat_carry.effects).accepted);
        const auto repeat_probe = probe_millennium_dos_kind_zero_production(game, first, repeat_carry);
        assert(repeat_probe.accepted && repeat_probe.slot == 0x1358);
        const auto repeat_alloc = allocate_millennium_dos_kind_zero_production(game, first, repeat_carry, repeat_probe);
        assert(repeat_alloc.accepted && repeat_alloc.destination == 0x54 && first.apply(repeat_alloc.effects).accepted);
        const auto repeat_init = initialize_millennium_dos_kind_zero_object(game, first, repeat_carry, repeat_alloc);
        assert(repeat_init.accepted && first.apply(repeat_init.effects).accepted);
        assert(first.read_dos_owned_byte(cs, 0x1354) == 4);
        assert(first.read_dos_owned_byte(cs, 0x1358) == 0x54);
        assert(first.read_dos_owned_byte(pool, 0x54) == 1);
        assert(first.read_dos_owned_byte(pool, 0x59) == '0');
        assert(first.read_dos_owned_byte(pool, 0x5a) == '2');
        const auto repeat_finished = finish_millennium_dos_kind_zero_initialization(game, first, repeat_carry, repeat_init);
        assert(repeat_finished.accepted && first.apply(repeat_finished.effects).accepted);
        assert(first.read_dos_owned_byte(cs, 0xda29) == 1);
        const auto repeat_returned = finish_millennium_dos_research_object_return(game, first, prior);
        assert(repeat_returned.accepted && repeat_returned.memory);
    }

    setup = {"research-host-fixture", true, {}};
    word(cs, 0x0112, 4); word(cs, 0x0114, pool); word(cs, 0x0116, bank);
    word(cs, 0x1046, 0); word(cs, 0x1048, lookup); word(lookup, 0, 0);
    word(cs, 0xda20, 0x12cc); word(cs, 0xda22, 0x12cc); word(cs, 0xda27, 0);
    word(cs, 0x86b4, 1); put(cs, 0xda13, 1); put(cs, 0xda1e, 0);
    word(cs, 0x9726, 2); word(cs, 0x972a, 0x281c);
    word(cs, 0x972c, 0x2838); word(cs, 0x972e, 5);
    for (unsigned i = 0; i < 32 * 0x50; ++i) put(pool, 4 + i, 0);
    // The sound adapter only reads the selected item's pointer from this bank.
    for (unsigned i = 0; i < 0x100; ++i) put(bank, i, 0);
    assert(memory.apply(setup).accepted);

    assert(memory.read_dos_owned_byte(cs, 0x283f) == 1);
    assert(!select_millennium_dos_research_project(game, memory, cs, 0x9ebc, 0x9eda).accepted);
    const auto selected = select_millennium_dos_research_project(game, memory, cs, 0x9ebc, 0x9edb);
    assert(selected.accepted && selected.project == 0x1d && selected.progress == 1);
    assert(memory.apply(selected.effects).accepted);
    unsigned ticks = 0;
    while (memory.read_dos_owned_byte(cs, 0x283f) != 100 && ticks < 250) {
        auto step = advance_millennium_dos_research_clock_first(game, memory, 1, cs);
        if (!step.accepted) {
            step = plan_millennium_dos_research_completion(game, memory, 1, cs);
            assert(step.accepted && memory.apply(step.effects).accepted);
            const auto sound = return_millennium_dos_research_completion_sound(game, memory, step);
            assert(sound.accepted && memory.apply(sound.effects).accepted);
            const auto done = finish_millennium_dos_research_completion(game, memory, step, sound.returned);
            assert(done.accepted && memory.apply(done.effects).accepted);
            assert(!finish_millennium_dos_research_completion(game, memory, step, sound.returned).accepted);
        } else {
            assert(memory.apply(step.effects).accepted);
        }
        ++ticks;
    }
    assert(ticks == 198 && memory.read_dos_owned_byte(cs, 0x283f) == 100);

    setup = {"research-completed-list-caller", true, {}};
    put(cs, 0xda13, 0); put(cs, 0x75a9, 0x40); put(cs, 0x75aa, 0x19); put(cs, 0x75ab, 0x9d);
    assert(memory.apply(setup).accepted);
    const auto list = begin_millennium_dos_completed_list(game, memory, 1, cs, 0x9d19, 0x76e9);
    assert(list.accepted && memory.apply(list.effects).accepted);
    const auto copied = prepare_millennium_dos_completed_list(game, memory, 1, cs, list);
    assert(copied.accepted && memory.apply(copied.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0x9a22) == 0);
    assert(memory.read_dos_owned_byte(cs, 0x9a3e) == 1);
    setup = {"research-completed-list-input", true, {}};
    word(cs, 0x9726, 2); word(cs, 0x972c, 0x9a3e);
    assert(memory.apply(setup).accepted);
    assert(!select_millennium_dos_secondary_event(game, memory, 1, cs, 0x4bf7, 0x9f1a).accepted);
    const auto second = select_millennium_dos_secondary_event(game, memory, 1, cs, 0x4bf7, 0x9f1d);
    assert(second.accepted && second.project == 0x1d && memory.apply(second.effects).accepted);

    // Both selections reference the same record and share its fractional
    // byte. Advance the first clock before the second on every tick.
    ticks = 0;
    while (ticks < 250) {
        const auto first = advance_millennium_dos_research_clock_first(game, memory, 1, cs);
        assert(first.accepted && memory.apply(first.effects).accepted);
        const auto step = advance_millennium_dos_research_secondary_clock(game, memory, 1, cs);
        if (!step.accepted) break;
        assert(memory.apply(step.effects).accepted);
        ++ticks;
    }
    assert(ticks == 99);
    const auto carry = plan_millennium_dos_kind_one_production(game, memory, 1, cs);
    assert(carry.accepted && memory.apply(carry.effects).accepted);
    const auto probe = probe_millennium_dos_kind_one_allocation(game, memory, carry);
    assert(probe.accepted && probe.target == 0x8b09);
    auto detached = probe;
    ++detached.slot;
    assert(!allocate_millennium_dos_kind_one_object(game, memory, carry, detached).accepted);
    const auto allocation = allocate_millennium_dos_kind_one_object(game, memory, carry, probe);
    assert(allocation.accepted && memory.apply(allocation.effects).accepted);
    assert(!allocate_millennium_dos_kind_one_object(game, memory, carry, probe).accepted);
    const auto object = initialize_millennium_dos_kind_one_object(game, memory, carry, allocation);
    assert(object.accepted && memory.apply(object.effects).accepted);
    const auto finish = finish_millennium_dos_kind_one_initialization(game, memory, carry, object);
    assert(finish.accepted && memory.apply(finish.effects).accepted);
    assert(memory.read_dos_owned_byte(pool, allocation.destination) == 2);
    assert(memory.read_dos_owned_byte(cs, 0x93bb) == 0x80);
    assert(memory.read_dos_owned_byte(cs, 0xda27) == 1);
}
