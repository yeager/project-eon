#include "engine/millennium_dos_target_order_category.hpp"
#include "engine/millennium_dos_target_order_value.hpp"
#include "engine/millennium_dos_target_order_date.hpp"
#include "engine/millennium_dos_target_order_eta_tail.hpp"
#include "engine/millennium_dos_target_order_return.hpp"
#include "engine/millennium_dos_target_order_release_wait.hpp"
#include "engine/millennium_dos_target_order_cursor_bounds.hpp"
#include "engine/millennium_dos_target_order_cursor_show.hpp"
#include "engine/millennium_dos_target_order_cursor_position.hpp"
#include "engine/millennium_dos_target_order_cursor_video_mode.hpp"
#include "engine/millennium_dos_target_order_cursor_destination.hpp"
#include "engine/millennium_dos_target_order_cursor_mcga.hpp"
#include "engine/millennium_dos_target_order_cursor_return.hpp"
#include "data/zip_archive.hpp"

#include <cassert>
#include <filesystem>

int main(int argc, char** argv) {
    using namespace eon;
    if (argc != 2 || !std::filesystem::exists(argv[1])) return 77;
    const auto asset = [&](const char* hash) {
        return extract_verified_asset_by_sha256(argv[1],
            "e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123", hash);
    };
    const auto game = asset("427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57");
    const auto bank = asset("1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d");
    const auto ega = asset("063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20");
    const auto mcga = asset("c31cb760d5f62a21b3baf9c09a6be413514780bd88eeac0273620e81b5d69318");
    assert(game && bank && ega && mcga);
    for (const bool is_ega : {true, false}) {
        const auto& driver = is_ega ? *ega : *mcga;
        constexpr std::uint16_t cs = 0x4000, pool = 0x6000, text = 0x7000, video = 0x9000, object = 0x54;
        NativeRuntimeMemory memory;
        NativeRuntimeEffectBatch setup{"target-order-text-source", true, {}};
        const auto put = [&](std::uint16_t seg, unsigned at, std::uint8_t value) {
            setup.effects.push_back({setup.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, seg, at}, MemoryTransferElementWidth::byte,
                NativeRuntimeByteOrder::little_endian, value});
        };
        const auto word = [&](std::uint16_t seg, unsigned at, std::uint16_t value) {
            put(seg, at, static_cast<std::uint8_t>(value));
            put(seg, at + 1U, static_cast<std::uint8_t>(value >> 8U));
        };
        for (const auto& [start, count] : {std::pair{0xb886U, 0x2eU}, {0xb0c0U, 0x41U},
                 {0xb269U, 0x0fU}, {0xae89U, 0x3cU}, {0x0666U, 0x1cU}, {0x05f7U, 27U},
                 {0xaec5U, 0x13U}, {0xaed8U, 0x0fU}, {0xaee7U, 0x27U}, {0xaf0eU, 0x42U},
                 {0x06c3U, 0x79U}, {0x0b76U, 0x27U}, {0x0b1bU, 0x1fU}, {0x0bdfU, 0x38U},
                 {0x09faU, 0x2aU}, {0xae28U, 0x12U},
                 {0x05c2U, 6U}, {0x07bdU, 0x19U},
                 {0x077eU, 0x3fU}, {0x0131U, 13U}, {0x0741U, 0x3dU},
                 {0x04efU, 0x4bU}, {0x0c17U, 0x25U}, {0x0c3cU, 0x6eU},
                 {0x08eaU, 0x80U}, {0x0653U, 0x13U}})
            for (unsigned i = 0; i < count; ++i)
                put(cs, start + i, start + i == 0x06dbU ? 0 : (*game)[start - 0x100U + i]);
        for (unsigned i = 0; i < bank->size(); ++i) put(text, i, (*bank)[i]);
        for (unsigned i = 0; i < driver.size(); ++i) put(video, i, driver[i]);
        word(cs, 0x0112, 4); word(cs, 0x0114, pool); word(cs, 0x0116, text);
        word(cs, 0xda2a, object); word(cs, 0xada6, 9);
        word(cs, 0xada8, 0x1234); word(cs, 0xadaa, 0x5678);
        put(cs, 0xda1e, 7); put(cs, 0xda39, 0); put(cs, 0x05c8, 1);
        put(cs, 0xda05, is_ega ? 4 : 0x13);
        for (unsigned at : {0x740fU, 0x7410U, 0x7411U, 0x7412U,
                 0x75aeU, 0x75acU, 0x75adU, 0x75a8U}) put(cs, at, 0);
        put(pool, object, 6); put(pool, object + 0x0e, 8); word(pool, object + 2U, 0x0800);
        word(pool, object + 0x1a, 3);
        word(pool, object + 0x10, 45); word(pool, object + 0x12, 0);
        word(0, 0x024c, 0); word(0, 0x024e, video);
        assert(memory.apply(setup).accepted);
        MillenniumDosVirtualVgaEonCheckpoint vga;
        vga.generation = 1; vga.function_zero_complete = true; vga.current_mode = is_ega ? 0x0e : 0x13;
        if (is_ega) {
            vga.ega_mode_register_profile = MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults;
            vga.ega_mode_graphics_controller_known_mask = 0x13a;
            vga.ega_mode_graphics_controller_registers[8] = 0xff;
            NativeRuntimeEffectBatch screen{"target-order-date-screen", true, {}};
            for (unsigned plane = 0; plane < 4; ++plane)
                for (unsigned offset = 0; offset < 16000; ++offset)
                    screen.effects.push_back({screen.effects.size() + 1U,
                        {NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane), offset},
                        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0});
            assert(memory.apply(screen).accepted);
        }
        MillenniumDosPostGxSequenceCheckpoint prior;
        prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true;
        prior.map_navigation = true; prior.next_instruction = 0xb8ac;
        const auto confirm = finish_millennium_dos_target_confirmation(*game, memory, prior, pool);
        assert(confirm.accepted && memory.apply(confirm.effects).accepted);
        const auto frame = MillenniumDosTargetOrderCallerFrame::begin(*game, memory, confirm.checkpoint);
        assert(frame);
        const auto redraw = begin_millennium_dos_target_order_redraw(*game, memory, confirm.checkpoint);
        assert(redraw.accepted && memory.apply(redraw.effects).accepted);
        auto start = start_millennium_dos_target_order_text(*game, *bank, memory, redraw.checkpoint);
        assert(start.result.accepted && memory.apply(start.result.effects).accepted);
        unsigned writes = 0;
        const auto render = [&](MillenniumDosHomeOrderTextCursor cursor) {
            for (unsigned i = 0; i < 128; ++i) {
                const auto step = advance_millennium_dos_target_order_text(
                    *game, *bank, driver, memory, vga, video, cursor);
                if (!step.result.accepted) throw std::runtime_error(step.result.error);
                for (const auto& effect : step.result.effects.effects)
                    writes += effect.location.address_space == NativeRuntimeAddressSpace::ega_planar
                        || (effect.location.address_space == NativeRuntimeAddressSpace::dos_segmented
                            && effect.location.segment == 0xa000);
                if (!step.result.effects.effects.empty()) assert(memory.apply(step.result.effects).accepted);
                if (step.complete) return step.result.checkpoint;
                cursor = step.cursor;
            }
            throw std::runtime_error("Target order text exceeded step bound");
        };
        const auto first = render(start.cursor);
        assert(first.next_instruction == 0xaebd && !first.next_target && first.cx == 0x0309);
        const auto name = begin_millennium_dos_target_order_name(*game, *bank, memory, first);
        assert(name.accepted && memory.apply(name.effects).accepted);
        const auto second = begin_millennium_dos_target_order_text(*game, *bank, memory, name.checkpoint);
        assert(second && second->index == 0x47);
        const auto done = render(*second);
        assert(done.next_instruction == 0xaec5 && !done.next_target && writes);
        auto inline_cursor = begin_millennium_dos_target_order_inline(*game, *bank, memory, done);
        assert(inline_cursor);
        const auto initial_inline = *inline_cursor;
        bool inline_complete = false;
        MillenniumDosPostGxSequenceCheckpoint object_caller;
        for (unsigned i = 0; i < 8; ++i) {
            const auto step = advance_millennium_dos_target_order_inline(
                *game, *bank, driver, memory, vga, video, *inline_cursor);
            if (!step.result.accepted) throw std::runtime_error(step.result.error);
            if (!step.result.effects.effects.empty()) assert(memory.apply(step.result.effects).accepted);
            if (step.complete) {
                assert(step.result.checkpoint.next_instruction == 0xaecf && !step.result.checkpoint.next_target);
                assert(step.result.checkpoint.ax == 0x47 && step.result.checkpoint.cx == 0x0309);
                assert(memory.read_dos_owned_byte(cs, 0x05ca) == 0xcf);
                assert(memory.read_dos_owned_byte(cs, 0x05cb) == 0xae);
                object_caller = step.result.checkpoint;
                inline_complete = true;
                break;
            }
            inline_cursor = step.cursor;
        }
        assert(inline_complete);
        auto foreign_inline = initial_inline;
        foreign_inline.caller.cx = 0x0e09;
        assert(!advance_millennium_dos_target_order_inline(
            *game, *bank, driver, memory, vga, video, foreign_inline).result.accepted);
        setup = {"target-order-object-source", true, {}};
        put(pool, object + 1U, 0x1a);
        for (unsigned i = 0; i < 5; ++i) put(pool, object + 4U + i, (*game)[0x8b5a + i]);
        put(pool, object + 9U, 0);
        assert(memory.apply(setup).accepted);
        std::vector<AdmittedGameText> tokens;
        for (const auto& d : game_text_definitions()) {
            if (d.id != "millennium.dos.home-order.base" && d.id != "millennium.dos.target-order.transit"
                && !d.id.starts_with("millennium.dos.celestial.")
                && !d.id.starts_with("millennium.dos.home-order.date-")
                && d.id != "millennium.dos.home-order.eta") continue;
            if (d.source_sha256 != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
                && d.source_sha256 != "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d") continue;
            tokens.push_back({std::string(d.id), std::string(d.original_text), std::string(d.canonical_english),
                std::string(d.source_leaf), std::string(d.source_sha256), d.source_offset, d.source_size, "en"});
        }
        const auto presented = render_millennium_dos_target_order_object(
            *game, *bank, driver, memory, vga, video, object_caller, tokens);
        if (!presented.accepted) throw std::runtime_error(presented.error);
        assert(presented.memory && presented.presentation && presented.presentation->selected_text.size() == 2);
        assert(presented.checkpoint.next_instruction == 0xaed8 && presented.checkpoint.cx == 0x0309);
        const auto status = render_millennium_dos_target_order_status_prefix(
            *game, *bank, driver, *presented.memory, vga, video, presented.checkpoint);
        if (!status.accepted) throw std::runtime_error(status.error);
        assert(status.memory && status.checkpoint.next_instruction == 0xaede && status.checkpoint.ax == 0x6a);
        assert(status.memory->read_dos_owned_byte(cs, 0x05ca) == 0x7e);
        assert(status.memory->read_dos_owned_byte(cs, 0x05cb) == 0x07);
        const auto transit = render_millennium_dos_target_order_transit(
            *game, *bank, driver, *status.memory, vga, video, status.checkpoint, tokens);
        if (!transit.accepted) throw std::runtime_error(transit.error);
        assert(transit.memory && transit.label && transit.checkpoint.next_instruction == 0xaee7);
        assert(transit.checkpoint.ax == 0x113 && transit.label->text.id == "millennium.dos.target-order.transit");
        const auto category = render_millennium_dos_target_order_category(
            *game, *bank, driver, *transit.memory, vga, video, transit.checkpoint, tokens);
        if (!category.accepted) throw std::runtime_error(category.error);
        assert(category.memory && category.label && category.checkpoint.next_instruction == 0xaf0e);
        assert(category.checkpoint.ax == 9);
        const auto value = advance_millennium_dos_target_order_value(*game, *category.memory, category.checkpoint);
        if (!value.accepted) throw std::runtime_error(value.error);
        assert(value.checkpoint.next_instruction == 0xaf28 && value.checkpoint.dx == 0x56be
            && value.checkpoint.si == object + 0x10 && value.checkpoint.ax == 0x6c);
        auto invalid_value = category.checkpoint; invalid_value.cx = 0x0e09;
        assert(!advance_millennium_dos_target_order_value(*game, *category.memory, invalid_value).accepted);
        const auto date = render_millennium_dos_target_order_date(
            *game, *bank, driver, *category.memory, vga, video, value.checkpoint, tokens);
        if (!date.accepted) throw std::runtime_error(date.error);
        assert(date.checkpoint.next_instruction == 0xaf2d && date.checkpoint.dx == 0x56be);
        const auto eta = render_millennium_dos_target_order_eta_prefix(
            *game, *bank, driver, *date.memory, vga, video, date.checkpoint);
        if (!eta.accepted) throw std::runtime_error(eta.error);
        assert(eta.checkpoint.next_instruction == 0xaf4d && eta.checkpoint.ax == 0x34);
        const auto tail = advance_millennium_dos_target_order_eta_tail(
            *game, *bank, driver, *eta.memory, vga, video, eta.checkpoint);
        if (!tail.accepted) throw std::runtime_error(tail.error);
        assert(tail.checkpoint.next_instruction == 0x712 && tail.checkpoint.ax == '2'
            && tail.checkpoint.dx == 2 && tail.drawn == " 5");
        const auto returned = finish_millennium_dos_target_order_return(
            *game, *bank, driver, *tail.memory, vga, video, tail.checkpoint, *frame);
        if (!returned.accepted) throw std::runtime_error(returned.error);
        assert(returned.checkpoint.next_instruction == 0xb26e && returned.memory);
        auto wait_memory = *returned.memory;
        NativeRuntimeEffectBatch input{"target-order-release-input", true, {
            {1, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x07f9}, MemoryTransferElementWidth::byte,
                NativeRuntimeByteOrder::little_endian, 0},
            {2, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x07d9}, MemoryTransferElementWidth::byte,
                NativeRuntimeByteOrder::little_endian, 1}}};
        assert(wait_memory.apply(input).accepted);
        const auto held = advance_millennium_dos_target_order_release_wait(
            *game, wait_memory, returned.checkpoint, MillenniumDosMouseState{0, 0, 1});
        assert(held.accepted && held.checkpoint.next_target == 0x0b76);
        const auto released = advance_millennium_dos_target_order_release_wait(
            *game, wait_memory, held.checkpoint, MillenniumDosMouseState{0, 0, 0});
        assert(released.accepted && released.checkpoint.next_instruction == 0xb271
            && !released.checkpoint.next_target);
        const auto bounds = advance_millennium_dos_target_order_cursor_bounds(
            *game, released.checkpoint, wait_memory);
        assert(bounds.accepted && bounds.checkpoint.next_instruction == 0xb274);
        assert(wait_memory.apply(bounds.effects).accepted);
        assert(wait_memory.read_dos_owned_byte(cs, 0x07e4) == 0x6e);
        assert(wait_memory.read_dos_owned_byte(cs, 0x07e9) == 0);
        NativeRuntimeEffectBatch cursor_state{"target-order-cursor-state", true, {
            {1, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x0107}, MemoryTransferElementWidth::word,
                NativeRuntimeByteOrder::little_endian, 0xa000},
            {2, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x07d6}, MemoryTransferElementWidth::word,
                NativeRuntimeByteOrder::little_endian, 0x1234},
            {3, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x07d8}, MemoryTransferElementWidth::byte,
                NativeRuntimeByteOrder::little_endian, 0}}};
        assert(wait_memory.apply(cursor_state).accepted);
        const auto show = advance_millennium_dos_target_order_cursor_show(*game, bounds.checkpoint, wait_memory);
        assert(show.accepted && show.checkpoint.next_instruction == 0xc0a && show.checkpoint.next_target == 0x9fa
            && show.checkpoint.si == 0x1234 && wait_memory.apply(show.effects).accepted);
        assert(wait_memory.read_dos_owned_byte(cs, 0x07d8) == 1);
        assert(!advance_millennium_dos_target_order_cursor_show(*game, bounds.checkpoint, wait_memory).accepted);
        NativeRuntimeEffectBatch mouse_state{"target-order-mouse-state", true, {
            {1, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x07d9}, MemoryTransferElementWidth::byte,
                NativeRuntimeByteOrder::little_endian, 1},
            {2, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x07f9}, MemoryTransferElementWidth::byte,
                NativeRuntimeByteOrder::little_endian, 0}}};
        assert(wait_memory.apply(mouse_state).accepted);
        auto keyboard_memory = wait_memory;
        NativeRuntimeEffectBatch keys{"target-order-keyboard-state", true, {}};
        const auto key_byte = [&](unsigned at, unsigned value) {
            keys.effects.push_back({keys.effects.size()+1,
                {NativeRuntimeAddressSpace::dos_segmented,cs,at}, MemoryTransferElementWidth::byte,
                NativeRuntimeByteOrder::little_endian,value});
        };
        for (const auto& [at,value] : {std::pair{0x7f9U,1U},{0x9f0U,0U},{0x9f1U,0U},
                 {0x7deU,0x40U},{0x7dfU,1U},{0x7e0U,0x96U},{0x7e1U,0U},
                 {0x41aaU,0U},{0x2f23U,0U}})
            key_byte(at,value);
        for (unsigned i=0;i<13;++i) {
            key_byte(0x2f31U+i,i==0 ? 1 : 0);
            key_byte(0x7ecU+i,i==0 ? 8 : 0);
        }
        assert(keyboard_memory.apply(keys).accepted);
        const auto keyboard_position=advance_millennium_dos_target_order_cursor_position(
            *game,show.checkpoint,keyboard_memory,{});
        assert(keyboard_position.accepted && keyboard_position.checkpoint.cx==0xa0
            && keyboard_position.checkpoint.dx==0x96 && keyboard_memory.apply(keyboard_position.effects).accepted);
        const auto position = advance_millennium_dos_target_order_cursor_position(
            *game, show.checkpoint, wait_memory, MillenniumDosMouseState{321, 150, 0});
        if (!position.accepted) throw std::runtime_error(position.error);
        assert(position.accepted && position.checkpoint.next_instruction == 0xc17
            && position.checkpoint.cx == 160 && position.checkpoint.dx == 150
            && wait_memory.apply(position.effects).accepted);
        for (const auto& [mode, expected] : {std::pair{1U, 160U}, {2U, 160U}, {3U, 20U}, {4U, 40U}}) {
            auto mode_memory = wait_memory;
            NativeRuntimeEffectBatch video_mode{"target-order-video-mode-" + std::to_string(mode), true, {{
                1, {NativeRuntimeAddressSpace::dos_segmented, cs, 0xda05}, MemoryTransferElementWidth::byte,
                NativeRuntimeByteOrder::little_endian, mode}}};
            assert(mode_memory.apply(video_mode).accepted);
            const auto mapped = advance_millennium_dos_target_order_cursor_video_mode(
                *game, position.checkpoint, mode_memory);
            assert(mapped.accepted && mapped.checkpoint.next_instruction == 0xc34
                && mapped.checkpoint.next_target == 0x4ef && mapped.checkpoint.ax == expected
                && mapped.checkpoint.cx == mode && mapped.checkpoint.dx == 150);
            const auto destination = advance_millennium_dos_target_order_cursor_destination(
                *game, mapped.checkpoint, mode_memory);
            const auto expected_destination = mode == 1 ? 48160U : mode == 2 ? 22384U
                : mode == 3 ? 6020U : 12040U;
            if (!destination.accepted || destination.destination != expected_destination)
                throw std::runtime_error("Destination mode " + std::to_string(mode) + ": "
                    + destination.error + " value " + std::to_string(destination.destination));
            assert(destination.accepted && destination.destination == expected_destination
                && destination.checkpoint.next_instruction == 0xc3c
                && destination.checkpoint.ax == expected_destination && destination.checkpoint.cx == 16
                && destination.checkpoint.target_order_cursor_destination == expected_destination);
            if (mode == 1 && !is_ega) {
                NativeRuntimeEffectBatch screen{"target-order-cursor-background", true, {}};
                for (unsigned row = 0; row < 16; ++row) for (unsigned col = 0; col < 8; ++col)
                    screen.effects.push_back({screen.effects.size() + 1U,
                        {NativeRuntimeAddressSpace::dos_segmented, 0xa000, expected_destination + row * 320U + col},
                        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0x35});
                assert(mode_memory.apply(screen).accepted);
                const auto drawn = advance_millennium_dos_target_order_cursor_mcga(
                    *game, destination.checkpoint, mode_memory, vga);
                if (!drawn.accepted) throw std::runtime_error(drawn.error);
                auto key_draw_memory=mode_memory;
                NativeRuntimeEffectBatch key_mode{"target-order-key-draw",true,{{1,
                    {NativeRuntimeAddressSpace::dos_segmented,cs,0x7f9},MemoryTransferElementWidth::byte,
                    NativeRuntimeByteOrder::little_endian,1}}};
                assert(key_draw_memory.apply(key_mode).accepted);
                const auto key_draw=advance_millennium_dos_target_order_cursor_mcga(
                    *game,destination.checkpoint,key_draw_memory,vga);
                assert(key_draw.accepted && key_draw_memory.apply(key_draw.effects).accepted);
                assert(finish_millennium_dos_target_order_cursor_mcga(
                    *game,key_draw.checkpoint,key_draw_memory).accepted);
                assert(drawn.checkpoint.next_instruction == 0xc86 && mode_memory.apply(drawn.effects).accepted);
                const auto returned_cursor = finish_millennium_dos_target_order_cursor_mcga(
                    *game, drawn.checkpoint, mode_memory);
                assert(returned_cursor.accepted && returned_cursor.checkpoint.next_instruction == 0xb277
                    && returned_cursor.checkpoint.si == bounds.checkpoint.si
                    && !returned_cursor.checkpoint.target_order_cursor_destination
                    && !returned_cursor.checkpoint.target_order_cursor_saved_si);
                auto detached_cursor = drawn.checkpoint;
                detached_cursor.target_order_cursor_saved_si.reset();
                assert(!finish_millennium_dos_target_order_cursor_mcga(*game, detached_cursor, mode_memory).accepted);
                for (unsigned row = 0; row < 16; ++row) for (unsigned col = 0; col < 8; ++col) {
                    const auto ink = (*game)[0x7eaU + row * 8U + col];
                    assert(mode_memory.read_dos_owned_byte(cs, 0x7faU + row * 8U + col) == 0x35);
                    assert(mode_memory.read_dos_owned_byte(0xa000, expected_destination + row * 320U + col)
                        == (ink ? ink : 0x35));
                }
            }
            auto detached_destination = mapped.checkpoint;
            detached_destination.target_order_cursor_destination = 0;
            assert(!advance_millennium_dos_target_order_cursor_destination(
                *game, detached_destination, mode_memory).accepted);
            auto detached = position.checkpoint;
            ++detached.cx;
            assert(!advance_millennium_dos_target_order_cursor_video_mode(*game, detached, mode_memory).accepted);
        }
        auto wrong_return = tail.checkpoint; wrong_return.dx = 9;
        assert(!finish_millennium_dos_target_order_return(
            *game, *bank, driver, *tail.memory, vga, video, wrong_return, *frame).accepted);
        auto wrong = object_caller; wrong.cx = 0x0e09;
        assert(!render_millennium_dos_target_order_object(
            *game, *bank, driver, memory, vga, video, wrong, tokens).accepted);
        auto detached = redraw.checkpoint; detached.cx = 0x0e09;
        assert(!begin_millennium_dos_target_order_text(*game, *bank, memory, detached));
        auto damaged = *bank; damaged[0] ^= 1;
        assert(!begin_millennium_dos_target_order_text(*game, damaged, memory, name.checkpoint));
    }
}
