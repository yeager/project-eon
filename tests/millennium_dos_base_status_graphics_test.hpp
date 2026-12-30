#pragma once

#include "engine/millennium_dos_base_status_graphics.hpp"
#include "engine/millennium_dos_base_status_fields.hpp"
#include "engine/millennium_dos_base_status_gx.hpp"
#include "engine/millennium_dos_base_status_gx_return.hpp"
#include "engine/millennium_dos_base_status_text.hpp"
#include "engine/millennium_dos_base_status_number.hpp"
#include "engine/millennium_dos_base_status_indexed.hpp"
#include "engine/millennium_dos_base_status_followup.hpp"
#include "engine/millennium_dos_base_status_remaining.hpp"
#include "engine/millennium_dos_base_status_return.hpp"
#include "engine/millennium_dos_command_queue_entry.hpp"
#include "millennium_dos_command_queue_list_test.hpp"
#include "engine/millennium_dos_base_status_last.hpp"
#include "engine/millennium_dos_post_gx_index_setup_eon.hpp"
#include "engine/millennium_dos_base_status_animation.hpp"
#include "engine/millennium_dos_status_inline_stream.hpp"
#include "engine/millennium_dos_status_inline_number.hpp"
#include "engine/millennium_dos_status_inline_counter.hpp"
#include "engine/millennium_dos_status_animation_text.hpp"
#include "millennium_dos_status_animation_reset_test.hpp"
#include "millennium_dos_status_animation_nonzero_test.hpp"
#include "millennium_dos_status_animation_continue_test.hpp"
#include "millennium_dos_status_animation_rectangle_test.hpp"
#include "millennium_dos_status_animation_controls_test.hpp"
#include "millennium_dos_status_animation_number_stream_test.hpp"
#include "millennium_dos_map_status_refresh_test.hpp"
#include "millennium_dos_map_refresh_sound_test.hpp"
#include "millennium_dos_map_loop_release_test.hpp"
#include "millennium_dos_map_loop_cursor_test.hpp"
#include "millennium_dos_status_animation_table_test.hpp"
#include "millennium_dos_status_animation_sibm_test.hpp"
#include "millennium_dos_status_animation_tail_test.hpp"
#include "engine/millennium_dos_video_function_zero_eon_compatibility.hpp"
#include <cassert>
#include <stdexcept>
#include <tuple>

#if defined(_MSC_VER)
__declspec(noinline)
#else
__attribute__((noinline))
#endif
inline void test_millennium_dos_command_queue_entry(std::span<const std::uint8_t> game,
    const eon::NativeRuntimeMemory& initial) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    auto memory = initial;
    const auto set = [&](std::uint16_t at, std::uint16_t value) {
        NativeRuntimeEffectBatch batch{"f3-fixture-" + std::to_string(memory.revision()), true, {{1,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian, value}}};
        assert(memory.apply(batch).accepted);
    };
    set(0x75aa, 0x6faa); set(0x07d8, 0); set(0x07d9, 1); set(0x07f9, 0);
    set(0xa19e, 0); set(0xda27, 0);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true;
    prior.cx = 0x6faa; prior.next_instruction = 0x76e8; prior.next_target = 0x6faa;
    const auto empty = enter_millennium_dos_command_queue(game, memory, prior);
    assert(empty.accepted && empty.checkpoint.next_instruction == 0x6fbe);
    const auto held = wait_millennium_dos_command_queue(game, memory, empty.checkpoint,
        MillenniumDosMouseState{20, 40, 1});
    assert(held.accepted && held.checkpoint.next_instruction == 0x6fbe);
    const auto released = wait_millennium_dos_command_queue(game, memory, empty.checkpoint,
        MillenniumDosMouseState{20, 40, 0});
    assert(released.accepted && released.checkpoint.next_instruction == 0x76e9);
    assert(!wait_millennium_dos_command_queue(game, memory, empty.checkpoint, std::nullopt).accepted);
    set(0xda27, 1);
    const auto active = enter_millennium_dos_command_queue(game, memory, prior);
    assert(active.accepted && active.checkpoint.next_instruction == 0x6fd7
        && active.checkpoint.next_target == 0x4d2c && active.effects.effects.size() == 2);
    set(0x112, 4); set(0x114, 0x7000); set(0xda27, 3);
    NativeRuntimeEffectBatch pool{"f3-pool-fixture", true, {
        {1, {NativeRuntimeAddressSpace::dos_segmented, 0x7000, 4}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, 0},
        {2, {NativeRuntimeAddressSpace::dos_segmented, 0x7000, 0x54}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, 1},
        {3, {NativeRuntimeAddressSpace::dos_segmented, 0x7000, 0xa4}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, 6}}};
    assert(memory.apply(pool).accepted);
    auto scanning = active.checkpoint;
    scanning.next_instruction = 0x6fdd; scanning.next_target = 0;
    const auto scan = scan_millennium_dos_command_queue(game, memory, scanning);
    assert(scan.accepted && scan.checkpoint.next_instruction == 0x7020
        && scan.checkpoint.next_target == 0x7178);
    auto scanned = memory;
    assert(scanned.apply(scan.effects).accepted);
    assert(scanned.read_dos_owned_byte(cs, 0x6e95) == 3
        && scanned.read_dos_owned_byte(cs, 0x6e99) == 0x54
        && scanned.read_dos_owned_byte(cs, 0x6e9a) == 0
        && scanned.read_dos_owned_byte(cs, 0x6e9b) == 0xa4
        && scanned.read_dos_owned_byte(cs, 0x6e93) == 1
        && scanned.read_dos_owned_byte(cs, 0x6e94) == 1
        && scanned.read_dos_owned_byte(cs, 0x6e96) == 1);
    set(0xda27, 33);
    assert(!scan_millennium_dos_command_queue(game, memory, scanning).accepted);
    set(0xda27, 3); set(0x114, cs);
    assert(!scan_millennium_dos_command_queue(game, memory, scanning).accepted);
    set(0x114, 0x7000);
    set(0xa19e, 1);
    const auto busy = enter_millennium_dos_command_queue(game, memory, prior);
    assert(busy.accepted && busy.checkpoint.next_instruction == 0x76e9);
    ++prior.cx;
    assert(!enter_millennium_dos_command_queue(game, memory, prior).accepted);
}

#include "engine/millennium_dos_f4_ega_rectangle.hpp"

#if defined(_MSC_VER)
__declspec(noinline)
#else
__attribute__((noinline))
#endif
inline void test_millennium_dos_command_queue_panel(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> text, std::span<const std::uint8_t> video,
    const eon::NativeRuntimeMemory& initial, eon::MillenniumDosVirtualVgaEonCompatibilityService vga) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, ts = 0x6000, vs = 0x2300;
    auto memory = initial;
    NativeRuntimeEffectBatch setup{"f3-panel-fixture", true, {}};
    const auto put = [&](NativeRuntimeLocation loc, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U, loc, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    const auto byte = [&](std::uint16_t seg, unsigned at, std::uint8_t value) {
        put({NativeRuntimeAddressSpace::dos_segmented, seg, at}, value);
    };
    const auto word = [&](std::uint16_t seg, unsigned at, std::uint16_t value) {
        byte(seg, at, static_cast<std::uint8_t>(value));
        byte(seg, at + 1U, static_cast<std::uint8_t>(value >> 8U));
    };
    for (unsigned i = 0; i < video.size(); ++i) byte(vs, i, video[i]);
    word(cs, 0x010a, 0); word(cs, 0x010c, 0x8000);
    byte(cs, 0x07d9, 1);
    word(0, 0x0244, 0); word(0, 0x0246, vs);
    for (unsigned p = 0; p < 4; ++p)
        for (unsigned i = 0; i < 0x2f80; ++i)
            put({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(p), 0x0b40U + i}, 0);
    assert(memory.apply(setup).accepted);
    auto save = save_millennium_dos_f4_ega_screen(game, memory, vga.checkpoint(), cs, 0x6fd7, 0x4d2c, 0x16);
    assert(save.accepted && save.queue_panel);
    assert(vga.execute_ega_f4_screen_save(video, 1).accepted);
    assert(memory.apply(save.effects).accepted);
    save.effects = {};
    for (const bool body : {false, true}) {
        save.queue_body = body;
        const auto rectangle = draw_millennium_dos_f4_ega_rectangle(game, memory, vga.checkpoint(),
            cs, text, ts, video, vs, save);
        assert(rectangle.accepted);
        assert(rectangle.next_instruction == (body ? 0x6fdd : 0x6fd7));
        assert(vga.execute_ega_command_queue_rectangle(video, 1, body).accepted);
        assert(memory.apply(rectangle.effects).accepted);
    }
    assert(memory.read_dos_owned_byte(cs, 0x07e6) == 64);
    assert(memory.read_dos_owned_byte(cs, 0x07e8) == 164);
    assert(memory.read_byte({NativeRuntimeAddressSpace::ega_planar, 0, 36U * 80U + 1U}) == 255);
    assert(memory.read_byte({NativeRuntimeAddressSpace::ega_planar, 0, 173U * 80U + 78U}) == 255);
}

inline void test_millennium_dos_base_status_graphics(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> driver,
    std::span<const std::uint8_t> title, std::span<const std::uint8_t> video_driver,
    std::span<const std::uint8_t> sound_driver) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, bs = 0x5000, ds = 0x6000;
    test_millennium_dos_status_animation_reset(game);
    test_millennium_dos_status_animation_sibm(game, sound_driver);
    test_millennium_dos_status_animation_nonzero(game);
    test_millennium_dos_status_animation_continue(game);
    test_millennium_dos_status_animation_rectangle(game, driver);
    constexpr std::uint64_t generation = 1;
    MillenniumDosVideoDriverEonCheckpoint video;
    video.provenance = MillenniumDosVideoDriverEonProvenance::eon_explicit_profile_preference;
    video.driver_kind = MillenniumDosVideoDriverKind::ega640;
    video.load_segment = video.vector_segment = 0x2300;
    video.admitted_byte_count = video_driver.size();
    video.exact_leaf_hash_admitted = video.driver_bytes_loaded = video.eon_owned_vector_installed = true;
    video.video_mode_request.mode = 0x0e; video.video_mode_request.width = 640; video.video_mode_request.height = 200;
    MillenniumDosVideoFunctionZeroEonCompatibilityService pending(video_driver, video.provenance,
        video.driver_kind, generation, 0x2300);
    MillenniumDosVirtualVgaEonCompatibilityService vga(generation,
        MillenniumDosVirtualVgaEonStartupContract::eon_host_initial_text_mode_03);
    assert(vga.execute_function_zero(video_driver, title, video, pending.checkpoint()).accepted);
    assert(vga.execute_ega_unaligned_bit_mask_write(video_driver, generation, 0x0adc, 0xff).accepted);
    test_millennium_dos_status_animation_tail(game, driver, vga.checkpoint());
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"base-status-graphics-fixture", true, {}};
    const auto put = [&](NativeRuntimeLocation loc, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U, loc, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    const auto byte = [&](std::uint16_t seg, unsigned at, std::uint8_t value) {
        put({NativeRuntimeAddressSpace::dos_segmented, seg, at}, value);
    };
    const auto word = [&](std::uint16_t seg, unsigned at, std::uint16_t value) {
        byte(seg, at, static_cast<std::uint8_t>(value)); byte(seg, at + 1U, static_cast<std::uint8_t>(value >> 8U));
    };
    for (unsigned i = 0; i < game.size(); ++i) byte(cs, 0x100U + i, game[i]);
    for (unsigned i = 0; i < bank.size(); ++i) byte(bs, i, bank[i]);
    for (unsigned i = 0; i < driver.size(); ++i) byte(ds, i, driver[i]);
    assert(memory.apply(setup).accepted);
    setup = {"base-status-graphics-fixture-state", true, {}};
    word(cs, 0x0116, bs); word(cs, 0x0107, 0xa000); word(cs, 0xda20, 0x12cc);
    word(cs, 0x75a6, 0x30cf); byte(cs, 0x75a8, 3); byte(cs, 0x07d8, 0); byte(cs, 0x12e6, 1);
    byte(cs, 0xda05, 4);
    word(0, 0x024c, 0); word(0, 0x024e, ds);
    for (unsigned p = 0; p < 4; ++p) for (unsigned row = 0; row < 8; ++row)
        for (unsigned col = 0; col < 18; ++col)
            put({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(p),
                (168U + row) * 80U + 26U + col}, 0);
    assert(memory.apply(setup).accepted);
    test_millennium_dos_command_queue_entry(game, memory);
    test_millennium_dos_map_status_refresh(game, memory);
    test_millennium_dos_map_refresh_sound(game, memory);
    test_millennium_dos_map_loop_release(game, memory);
    test_millennium_dos_map_loop_cursor(game, memory, vga.checkpoint());
    test_millennium_dos_command_queue_list(game, bank, driver, video_driver, sound_driver, vga.checkpoint());
    test_millennium_dos_command_queue_panel(game, driver, video_driver, memory, vga);
    const auto definitions = game_text_definitions();
    const auto def = std::ranges::find_if(definitions, [](const auto& d) {
        return d.id == "millennium.dos.base-status.tracking";
    });
    assert(def != definitions.end());
    const AdmittedGameText token{std::string(def->id), std::string(def->original_text),
        std::string(def->canonical_english), std::string(def->source_leaf), std::string(def->source_sha256),
        def->source_offset, def->source_size, std::string(def->source_language)};
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = generation; prior.game_segment = cs; prior.eon_owned = true;
    prior.map_navigation = true; prior.cx = 0x85d4; prior.ax = 0x72; prior.next_instruction = 0x85f9;
    const auto result = render_millennium_dos_base_status_heading(game, bank, driver, memory, vga, ds, prior,
        std::span<const AdmittedGameText>(&token, 1));
    if (!result.accepted) throw std::runtime_error(result.error);
    assert(result.accepted && result.memory && result.vga && result.presentation
        && result.checkpoint.next_instruction == 0xa265 && result.checkpoint.ax == 0xc8);
    assert(result.presentation->selected_text.size() == 1
        && result.presentation->selected_text[0].text.id == token.id);
    assert(result.memory->read_dos_owned_byte(cs, 0x05cc) == 0);
    assert(result.memory->read_dos_owned_byte(cs, 0x05cd) == 0x50);
    test_millennium_dos_status_animation_table(game, *result.memory);
    {
        const auto tokens = admit_all_game_text_from_source(Game::millennium, Platform::dos, "2200AD4.BIN", bank);
        test_millennium_dos_status_animation_controls(game, bank, driver, *result.memory, result.vga->checkpoint(), cs, bs, ds);
        test_millennium_dos_status_animation_number_stream(game, bank, driver, title, video_driver, tokens);
        auto animation_memory = *result.memory;
        NativeRuntimeEffectBatch screen{"test-status-animation-screen", true, {}};
        for (unsigned plane = 0; plane < 4; ++plane)
            for (unsigned at = 0; at < 16000; ++at)
                screen.effects.push_back({screen.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane), at},
                    MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0});
        assert(animation_memory.apply(screen).accepted);
        auto caller = result.checkpoint;
        caller.status_update_dispatch = true;
        caller.status_callsite = MillenniumDosStatusCallsite::main_loop;
        caller.next_instruction = 0xa3b6; caller.next_target = 0x0666;
        for (std::uint16_t index = 0xcb; index <= 0xce; ++index) {
            caller.ax = index;
            const auto rendered = render_millennium_dos_status_animation_text(game, bank, driver, animation_memory,
                *result.vga, ds, caller, tokens);
            if (!rendered.accepted) throw std::runtime_error(rendered.error);
            assert(rendered.memory && rendered.vga && rendered.presentation
                && rendered.checkpoint.next_instruction == 0xa3b6 && !rendered.checkpoint.next_target
                && rendered.checkpoint.status_callsite == caller.status_callsite);
            assert(rendered.presentation->selected_text.size() == (index == 0xce ? 1 : 2));
            const auto finished = finish_millennium_dos_status_animation_text(game, rendered.checkpoint, *rendered.memory);
            assert(finished.accepted && finished.checkpoint.next_instruction == 0xa367
                && finished.checkpoint.status_callsite == caller.status_callsite);
            assert(!render_millennium_dos_status_animation_text(game, bank, driver, *result.memory,
                *result.vga, ds, caller, {}).accepted);
        }
    }
    auto fields_memory = *result.memory;
    NativeRuntimeEffectBatch fields_fixture{"base-status-field-values", true, {
        {1, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x12ec}, MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian, 7},
        {2, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x12ee}, MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian, 120},
        {3, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x06db}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, 0}}};
    assert(fields_memory.apply(fields_fixture).accepted);
    const auto fields = render_millennium_dos_base_status_fields(game, driver, fields_memory, *result.vga,
        ds, result.checkpoint);
    assert(fields.accepted && fields.memory && fields.vga && fields.checkpoint.next_instruction == 0x8603
        && fields.checkpoint.ax == 1 && fields.memory->read_dos_owned_byte(cs, 0xda30) == 1
        && fields.memory->read_dos_owned_byte(cs, 0x06db) == 0);
    auto inline_memory = *fields.memory;
    NativeRuntimeEffectBatch inline_setup{"test-status-inline-code", true, {}};
    for (unsigned i = 0; i < 0x18; ++i)
        inline_setup.effects.push_back({inline_setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, 0xa368U + i},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, game[0xa268U + i]});
    assert(inline_memory.apply(inline_setup).accepted);
    auto inline_prior = fields.checkpoint;
    inline_prior.status_update_dispatch = true; inline_prior.si = 0xa368;
    inline_prior.next_instruction = 0xa37a;
    const auto inline_result = render_millennium_dos_status_inline_stream(game, inline_prior, inline_memory,
        driver, ds, fields.vga->checkpoint());
    assert(inline_result.accepted && inline_result.memory && inline_result.checkpoint.next_instruction == 0xa380
        && inline_result.memory->read_dos_owned_byte(cs, 0x05ca) == 0x70
        && inline_result.memory->read_dos_owned_byte(cs, 0x05cb) == 0xa3);
    auto inline_number_memory = *inline_result.memory;
    NativeRuntimeEffectBatch number_setup{"test-status-inline-number", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0xa19e}, MemoryTransferElementWidth::word,
        NativeRuntimeByteOrder::little_endian, 42}, {2,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0x06db}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::little_endian, 0}}};
    assert(inline_number_memory.apply(number_setup).accepted);
    auto number_prior = inline_result.checkpoint; number_prior.ax = 42;
    const auto inline_number = render_millennium_dos_status_inline_number(game, number_prior, inline_number_memory,
        *fields.vga, driver, ds);
    assert(inline_number.accepted && inline_number.memory && inline_number.vga && inline_number.checkpoint.next_instruction == 0xa386
        && inline_number.memory->read_dos_owned_byte(cs, 0x06db) == 0);
    {
        auto fixture = *inline_number.memory;
        NativeRuntimeEffectBatch code{"test-status-counter-code", true, {}};
        for (const auto& [start, count] : {std::pair{0xa386U, 0x31U}, {0xa367U, 1U}, {0xa383U, 3U}})
            for (unsigned i = 0; i < count; ++i)
                code.effects.push_back({code.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::dos_segmented, cs, start + i},
                    MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian,
                    game[start - 0x100U + i]});
        assert(fixture.apply(code).accepted);
        for (const auto& [counter, animation, busy, instruction, target] : {
                 std::tuple{9U, 1U, 1U, 0xa367U, 0U},
                 std::tuple{10U, 0U, 1U, 0xa367U, 0U},
                 std::tuple{10U, 1U, 1U, 0xa3b6U, 0x0666U},
                 std::tuple{10U, 1U, 0U, 0xa367U, 0U},
                 std::tuple{10U, 5U, 1U, 0xa3b7U, 0U}}) {
            auto state = fixture;
            NativeRuntimeEffectBatch setup{"test-status-counter-state", true, {{1,
                {NativeRuntimeAddressSpace::dos_segmented, cs, 0x40f7}, MemoryTransferElementWidth::word,
                NativeRuntimeByteOrder::little_endian, static_cast<std::uint16_t>(counter)}, {2,
                {NativeRuntimeAddressSpace::dos_segmented, cs, 0xa1a1}, MemoryTransferElementWidth::byte,
                NativeRuntimeByteOrder::little_endian, static_cast<std::uint16_t>(animation)}, {3,
                {NativeRuntimeAddressSpace::dos_segmented, cs, 0xda30}, MemoryTransferElementWidth::byte,
                NativeRuntimeByteOrder::little_endian, static_cast<std::uint16_t>(busy)}}};
            assert(state.apply(setup).accepted);
            const auto step = advance_millennium_dos_status_inline_counter(game, inline_number.checkpoint, state);
            assert(step.accepted && step.checkpoint.next_instruction == instruction && step.checkpoint.next_target == target);
            if (counter >= 10) {
                assert(state.apply(step.effects).accepted);
                assert(state.read_dos_owned_byte(cs, 0x40f7) == 0);
                assert(state.read_dos_owned_byte(cs, 0xa1a1) == (animation == 1 ? 2 : animation));
            } else assert(step.effects.effects.empty());
        }
    }
    for (const std::uint16_t value : {0, 100, 110, 999, 1000}) {
        auto fixture = *inline_result.memory;
        NativeRuntimeEffectBatch setup_number{"test-inline-decimal-" + std::to_string(value), true, {{1,
            {NativeRuntimeAddressSpace::dos_segmented, cs, 0xa19e}, MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian, value}, {2,
            {NativeRuntimeAddressSpace::dos_segmented, cs, 0x06db}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, 0}}};
        assert(fixture.apply(setup_number).accepted);
        auto caller = inline_result.checkpoint; caller.ax = value;
        const auto rendered = render_millennium_dos_status_inline_number(game, caller, fixture, *fields.vga, driver, ds);
        assert(rendered.accepted == (value < 1000));
        if (rendered.accepted) assert(rendered.memory->read_dos_owned_byte(cs, 0x06db) == 0);
    }
    ++number_prior.ax;
    assert(!render_millennium_dos_status_inline_number(game, number_prior, inline_number_memory, *fields.vga,
        driver, ds).accepted);
    ++inline_prior.si;
    assert(!render_millennium_dos_status_inline_stream(game, inline_prior, inline_memory,
        driver, ds, fields.vga->checkpoint()).accepted);
    // The active status callback uses the same $a248 fields without the
    // Moon Base map selector. Its return is the distinct $a35b caller.
    auto active_fields = result.checkpoint;
    active_fields.status_update_dispatch = true;
    active_fields.next_instruction = 0xa265;
    active_fields.cx = 0;
    NativeRuntimeEffectBatch active_state{"test-active-status-fields", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0x75a8}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::little_endian, 0}, {2,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0xda30}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::little_endian, 1}}};
    auto active_memory = fields_memory;
    assert(active_memory.apply(active_state).accepted);
    const auto active_result = render_millennium_dos_base_status_fields(game, driver, active_memory,
        *result.vga, ds, active_fields);
    assert(active_result.accepted && active_result.memory && active_result.vga
        && active_result.checkpoint.next_instruction == 0xa35b && active_result.checkpoint.next_target == 0xa1a8
        && active_result.checkpoint.ax == 1);
    active_fields.status_update_dispatch = false;
    assert(!render_millennium_dos_base_status_fields(game, driver, active_memory,
        *result.vga, ds, active_fields).accepted);
    const auto animation = begin_millennium_dos_base_status_animation(game, *fields.memory, fields.checkpoint);
    assert(animation.accepted && animation.checkpoint.next_instruction == 0xa1cb
        && animation.checkpoint.next_target == 0x5b1f && animation.checkpoint.ax == 0x8b);
    auto guarded = *fields.memory;
    NativeRuntimeEffectBatch animation_guard{"base-status-animation-guard", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0xa19e}, MemoryTransferElementWidth::word,
        NativeRuntimeByteOrder::little_endian, 1}}};
    assert(guarded.apply(animation_guard).accepted);
    const auto animated = begin_millennium_dos_base_status_animation(game, guarded, fields.checkpoint);
    assert(animated.accepted && animated.checkpoint.next_instruction == 0xa1bf
        && animated.checkpoint.next_target == 0x5b1f && animated.checkpoint.ax == 0x6c);
    auto wrong_animation = fields.checkpoint; wrong_animation.ax = 0;
    assert(!begin_millennium_dos_base_status_animation(game, guarded, wrong_animation).accepted);
    wrong_animation = fields.checkpoint; ++wrong_animation.cx;
    assert(!begin_millennium_dos_base_status_animation(game, guarded, wrong_animation).accepted);
    auto damaged = guarded;
    NativeRuntimeEffectBatch damaged_code{"base-status-animation-code", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0xa1a8}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::little_endian, 0}}};
    assert(damaged.apply(damaged_code).accepted);
    assert(!begin_millennium_dos_base_status_animation(game, damaged, fields.checkpoint).accepted);
    auto gx_memory = guarded;
    NativeRuntimeEffectBatch gx_fixture{"base-status-gx-directory", true, {
        {1, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x105c}, MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian, 180},
        {2, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x55ae}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, 0}}};
    assert(gx_memory.apply(gx_fixture).accepted);
    const auto ordinary = MillenniumDosPostGxIndexSetupEon::execute_sequence(game, animation.checkpoint, gx_memory);
    const auto alternate = MillenniumDosPostGxIndexSetupEon::execute_sequence(game, animated.checkpoint, gx_memory);
    assert(ordinary.accepted && ordinary.checkpoint.index == 0x8b && ordinary.checkpoint.scaled_offset == 0x342);
    assert(alternate.accepted && alternate.checkpoint.index == 0x6c && alternate.checkpoint.scaled_offset == 0x288);
    assert(millennium_dos_base_status_gx_geometry(0x8b)->plane_stride() == 3936);
    assert(millennium_dos_base_status_gx_geometry(0x6c)->plane_stride() == 3968);
    assert(!millennium_dos_base_status_gx_geometry(0x8a));
    auto invalid_gx = animation.checkpoint; ++invalid_gx.cx;
    assert(!MillenniumDosPostGxIndexSetupEon::execute_sequence(game, invalid_gx, gx_memory).accepted);
    NativeRuntimeEffectBatch corrupt_gx{"base-status-gx-descriptor", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0x58f2}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::little_endian, 0}}};
    assert(gx_memory.apply(corrupt_gx).accepted);
    assert(!MillenniumDosPostGxIndexSetupEon::execute_sequence(game, animation.checkpoint, gx_memory).accepted);
    MillenniumDosPostGxEgaReturnCheckpoint returned;
    returned.generation = generation; returned.game_segment = cs; returned.ax = returned.previous_value = 3;
    returned.next_instruction = 0x5b94;
    const auto text_call = finish_millennium_dos_base_status_gx(game, *fields.memory, animation.checkpoint, returned);
    assert(text_call.accepted && text_call.checkpoint.next_instruction == 0xa1d1
        && text_call.checkpoint.next_target == 0x068a && text_call.checkpoint.ax == 0x17d
        && text_call.effects.effects.empty());
    const auto mouse_call = finish_millennium_dos_base_status_gx(game, guarded, animated.checkpoint, returned);
    assert(mouse_call.accepted && mouse_call.checkpoint.next_instruction == 0x8619
        && mouse_call.checkpoint.next_target == 0x0b2b && mouse_call.effects.effects.size() == 1);
    auto returned_memory = guarded;
    assert(returned_memory.apply(mouse_call.effects).accepted);
    assert(returned_memory.read_dos_owned_byte(cs, 0xda30) == 2);
    auto changed_return = returned; changed_return.value_changed = true;
    changed_return.next_instruction = 0xd52c; changed_return.ax = 1; changed_return.previous_value = 3;
    assert(!finish_millennium_dos_base_status_gx(game, guarded, animated.checkpoint, changed_return).accepted);
    MillenniumDosPostGxFinalVideoReturnCheckpoint video_return;
    video_return.generation = generation; video_return.game_segment = cs; video_return.driver_segment = ds; video_return.returned_ax = 0x34;
    assert(finish_millennium_dos_base_status_gx(game, guarded, animated.checkpoint, changed_return, &video_return).accepted);
    assert(!finish_millennium_dos_base_status_gx(game, returned_memory, animated.checkpoint, returned).accepted);
    auto text_memory = *fields.memory;
    NativeRuntimeEffectBatch text_fixture{"base-status-text-preimage", true, {}};
    for (unsigned p = 0; p < 4; ++p) for (unsigned row = 48; row < 56; ++row)
        for (unsigned col = 26; col < 54; ++col)
            text_fixture.effects.push_back({text_fixture.effects.size() + 1U,
                {NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(p), row * 80U + col},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0});
    text_fixture.effects.push_back({text_fixture.effects.size() + 1U,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0x1374}, MemoryTransferElementWidth::word,
        NativeRuntimeByteOrder::little_endian, 0});
    assert(text_memory.apply(text_fixture).accepted);
    const auto damage_def = std::ranges::find_if(definitions, [](const auto& d) {
        return d.id == "millennium.dos.base-status.damage-report";
    });
    assert(damage_def != definitions.end() && verify_game_text_source(*damage_def, bank));
    const AdmittedGameText damage_token{std::string(damage_def->id), std::string(damage_def->original_text),
        std::string(damage_def->canonical_english), std::string(damage_def->source_leaf),
        std::string(damage_def->source_sha256), damage_def->source_offset, damage_def->source_size,
        std::string(damage_def->source_language)};
    const auto rendered_text = render_millennium_dos_base_status_text(game, bank, driver, text_memory,
        fields.vga->checkpoint(), ds, text_call.checkpoint, std::span<const AdmittedGameText>(&damage_token, 1));
    if (!rendered_text.accepted) throw std::runtime_error(rendered_text.error);
    assert(rendered_text.memory && rendered_text.presentation && rendered_text.checkpoint.next_instruction == 0x8606
        && rendered_text.checkpoint.next_target == 0x068a && rendered_text.checkpoint.ax == 0xbf
        && rendered_text.presentation->selected_text.size() == 1);
    assert(!render_millennium_dos_base_status_text(game, bank, driver, text_memory,
        fields.vga->checkpoint(), ds, text_call.checkpoint, {}).accepted);
    NativeRuntimeEffectBatch damage_value{"base-status-text-damage", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0x1374}, MemoryTransferElementWidth::word,
        NativeRuntimeByteOrder::little_endian, 7}}};
    assert(text_memory.apply(damage_value).accepted);
    const auto numeric_text = render_millennium_dos_base_status_text(game, bank, driver, text_memory,
        fields.vga->checkpoint(), ds, text_call.checkpoint, std::span<const AdmittedGameText>(&damage_token, 1));
    assert(numeric_text.accepted && numeric_text.checkpoint.next_instruction == 0xa1ec
        && numeric_text.checkpoint.next_target == 0x06f6 && numeric_text.checkpoint.ax == 7);
    auto number_memory = *numeric_text.memory;
    NativeRuntimeEffectBatch number_preimage{"base-status-number-preimage", true, {}};
    for (unsigned p = 0; p < 4; ++p) for (unsigned row = 64; row < 72; ++row)
        for (unsigned col = 34; col < 42; ++col)
            number_preimage.effects.push_back({number_preimage.effects.size() + 1U,
                {NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(p), row * 80U + col},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0});
    assert(number_memory.apply(number_preimage).accepted);
    const auto number = render_millennium_dos_base_status_number(game, bank, driver, number_memory,
        *fields.vga, ds, numeric_text.checkpoint);
    if (!number.accepted) throw std::runtime_error(number.error);
    assert(number.memory && number.vga && number.checkpoint.next_instruction == 0xa1fc
        && number.checkpoint.next_target == 0x068a && number.checkpoint.ax == 0x1a2
        && number.memory->read_dos_owned_byte(cs, 0x06db) == 0);
    auto invalid_number = numeric_text.checkpoint; ++invalid_number.ax;
    assert(!render_millennium_dos_base_status_number(game, bank, driver, number_memory,
        *fields.vga, ds, invalid_number).accepted);
    NativeRuntimeEffectBatch high_byte{"base-status-number-high", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0x1374}, MemoryTransferElementWidth::word,
        NativeRuntimeByteOrder::little_endian, 0x107}}};
    assert(number_memory.apply(high_byte).accepted);
    const auto high = render_millennium_dos_base_status_number(game, bank, driver, number_memory,
        *fields.vga, ds, numeric_text.checkpoint);
    assert(high.accepted && high.checkpoint.ax == 0x1a3);
    std::vector<AdmittedGameText> indexed_tokens;
    for (const auto& d : game_text_definitions()) {
        if (!d.id.starts_with("millennium.dos.control-log.") && !d.id.starts_with("millennium.dos.file-panel.")
            && !d.id.starts_with("millennium.dos.base-status.followup.")
            && !d.id.starts_with("millennium.dos.resources.") && d.id != "millennium.dos.analysis.none") continue;
        indexed_tokens.push_back({std::string(d.id), std::string(d.original_text), std::string(d.canonical_english),
            std::string(d.source_leaf), std::string(d.source_sha256), d.source_offset, d.source_size,
            std::string(d.source_language)});
    }
    for (unsigned month = 0; month <= 12; ++month) {
        auto indexed_memory = *number.memory;
        NativeRuntimeEffectBatch indexed_setup{"base-status-indexed-fixture", true, {}};
        const auto add = [&](NativeRuntimeLocation loc, MemoryTransferElementWidth width, std::uint16_t value) {
            indexed_setup.effects.push_back({indexed_setup.effects.size() + 1U, loc, width,
                NativeRuntimeByteOrder::little_endian, value});
        };
        add({NativeRuntimeAddressSpace::dos_segmented, cs, 0x1374}, MemoryTransferElementWidth::word,
            static_cast<std::uint16_t>((month << 8U) | 7U));
        add({NativeRuntimeAddressSpace::dos_segmented, cs, 0x1376}, MemoryTransferElementWidth::word, month ? 2 : 0);
        for (unsigned p = 0; p < 4; ++p) for (unsigned row = 48; row < (month == 1 ? 160U : 96U); ++row)
            for (unsigned col = 0; col < 80; ++col)
                add({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(p), row * 80U + col},
                    MemoryTransferElementWidth::byte, 0);
        assert(indexed_memory.apply(indexed_setup).accepted);
        auto indexed_prior = number.checkpoint;
        indexed_prior.ax = static_cast<std::uint16_t>(0x1a2U + month);
        const auto indexed = render_millennium_dos_base_status_indexed(game, bank, driver, indexed_memory,
            *number.vga, ds, indexed_prior, indexed_tokens);
        if (!indexed.accepted) throw std::runtime_error(indexed.error);
        assert(indexed.presentation && indexed.memory && indexed.vga);
        assert(indexed.presentation->selected_text.size() == (month ? 1U : 3U));
        assert(indexed.checkpoint.next_instruction == (month ? 0xa211 : 0xa245)
            && indexed.checkpoint.ax == (month ? 0x178 : 0x4d));
        if (month <= 1) {
            const auto followup = render_millennium_dos_base_status_followup(game, bank, driver,
                *indexed.memory, *indexed.vga, ds, indexed.checkpoint, indexed_tokens);
            if (!followup.accepted) throw std::runtime_error(followup.error);
            assert(followup.memory && followup.vga && followup.presentation);
            assert(followup.presentation->selected_text.size() == (month ? 1U : 2U));
            assert(followup.checkpoint.next_instruction == (month ? 0xa215 : 0x863c));
            assert(followup.checkpoint.next_target == (month ? 0x06f6 : 0));
            assert(followup.checkpoint.ax == (month ? 2 : 0x4d));
            assert(!render_millennium_dos_base_status_followup(game, bank, driver,
                *indexed.memory, *indexed.vga, ds, indexed.checkpoint, {}).accepted);
            auto remaining_memory = *followup.memory;
            if (!month) {
                NativeRuntimeEffectBatch energy_setup{"base-status-energy-fixture", true, {}};
                const auto put = [&](unsigned at, MemoryTransferElementWidth width, std::uint16_t value) {
                    energy_setup.effects.push_back({energy_setup.effects.size() + 1U,
                        {NativeRuntimeAddressSpace::dos_segmented, cs, at}, width,
                        NativeRuntimeByteOrder::little_endian, value});
                };
                put(0x7bfc, MemoryTransferElementWidth::word, 10);
                put(0x12e5, MemoryTransferElementWidth::byte, 0);
                put(0x12f7, MemoryTransferElementWidth::byte, 0);
                put(0x1306, MemoryTransferElementWidth::byte, 100);
                assert(remaining_memory.apply(energy_setup).accepted);
            }
            if (month) {
                NativeRuntimeEffectBatch selections{"base-status-last-selections", true, {{1,
                    {NativeRuntimeAddressSpace::dos_segmented, cs, 0x1378}, MemoryTransferElementWidth::word,
                    NativeRuntimeByteOrder::little_endian, 1}, {2,
                    {NativeRuntimeAddressSpace::dos_segmented, cs, 0x137a}, MemoryTransferElementWidth::word,
                    NativeRuntimeByteOrder::little_endian, 0}}};
                assert(remaining_memory.apply(selections).accepted);
            }
            const auto remaining = render_millennium_dos_base_status_remaining(game, bank, driver,
                remaining_memory, *followup.vga, ds, followup.checkpoint, indexed_tokens);
            if (!remaining.accepted) throw std::runtime_error(remaining.error);
            assert(remaining.memory && remaining.vga && remaining.presentation);
            assert(remaining.checkpoint.next_instruction == (month ? 0xa22d : 0x86b3));
            assert(remaining.presentation->selected_text.size() == (month ? 1U : 0U));
            if (!month) {
                auto returned_memory = *remaining.memory;
                NativeRuntimeEffectBatch caller{"base-status-return-caller", true, {{1,
                    {NativeRuntimeAddressSpace::dos_segmented, cs, 0x75aa}, MemoryTransferElementWidth::word,
                    NativeRuntimeByteOrder::little_endian, 0x85d4}}};
                assert(returned_memory.apply(caller).accepted);
                const auto returned = finish_millennium_dos_base_status(game, returned_memory, remaining.checkpoint);
                if (!returned.accepted) throw std::runtime_error(returned.error);
                assert(returned.checkpoint.next_instruction == 0x76e9
                    && returned.checkpoint.next_target == 0x0b76 && returned.checkpoint.map_navigation);
                auto detached = remaining.checkpoint; ++detached.cx;
                assert(!finish_millennium_dos_base_status(game, returned_memory, detached).accepted);
                NativeRuntimeEffectBatch wrong_caller{"base-status-wrong-caller", true, {{1,
                    {NativeRuntimeAddressSpace::dos_segmented, cs, 0x75aa}, MemoryTransferElementWidth::word,
                    NativeRuntimeByteOrder::little_endian, 0x834e}}};
                assert(returned_memory.apply(wrong_caller).accepted);
                assert(!finish_millennium_dos_base_status(game, returned_memory, remaining.checkpoint).accepted);
            }
            if (month) assert(remaining.presentation->selected_text[0].text.id == "millennium.dos.base-status.followup.materials");
            if (month) {
                assert(remaining.checkpoint.ax == 0xe1);
                const auto last = render_millennium_dos_base_status_last(game, bank, driver,
                    *remaining.memory, *remaining.vga, ds, remaining.checkpoint, indexed_tokens);
                if (!last.accepted) throw std::runtime_error(last.error);
                assert(last.presentation && last.memory && last.vga && last.presentation->selected_text.size() == 2);
                assert(last.checkpoint.next_instruction == 0xa245 && last.checkpoint.ax == 0xbf);
                const auto none = render_millennium_dos_base_status_last(game, bank, driver,
                    *last.memory, *last.vga, ds, last.checkpoint, indexed_tokens);
                if (!none.accepted) throw std::runtime_error(none.error);
                assert(none.checkpoint.next_instruction == 0x863c && none.checkpoint.ax == 0xbf
                    && none.presentation->selected_text.size() == 1);
                assert(!render_millennium_dos_base_status_last(game, bank, driver,
                    *remaining.memory, *remaining.vga, ds, remaining.checkpoint, {}).accepted);
                auto detached = remaining.checkpoint; ++detached.ax;
                assert(!render_millennium_dos_base_status_last(game, bank, driver,
                    *remaining.memory, *remaining.vga, ds, detached, indexed_tokens).accepted);
            }
            auto detached_remaining = followup.checkpoint; ++detached_remaining.cx;
            assert(!render_millennium_dos_base_status_remaining(game, bank, driver,
                remaining_memory, *followup.vga, ds, detached_remaining, indexed_tokens).accepted);
            auto detached_followup = indexed.checkpoint; ++detached_followup.ax;
            assert(!render_millennium_dos_base_status_followup(game, bank, driver,
                *indexed.memory, *indexed.vga, ds, detached_followup, indexed_tokens).accepted);
        }
        assert(!render_millennium_dos_base_status_indexed(game, bank, driver, indexed_memory,
            *number.vga, ds, indexed_prior, {}).accepted);
        ++indexed_prior.ax;
        assert(!render_millennium_dos_base_status_indexed(game, bank, driver, indexed_memory,
            *number.vga, ds, indexed_prior, indexed_tokens).accepted);
    }
    auto wrong_fields = result.checkpoint; ++wrong_fields.cx;
    assert(!render_millennium_dos_base_status_fields(game, driver, fields_memory, *result.vga, ds, wrong_fields).accepted);
    auto detached = prior; ++detached.cx;
    assert(!render_millennium_dos_base_status_heading(game, bank, driver, memory, vga, ds, detached,
        std::span<const AdmittedGameText>(&token, 1)).accepted);
    assert(!render_millennium_dos_base_status_heading(game, bank, driver, memory, vga, ds, prior, {}).accepted);
}
