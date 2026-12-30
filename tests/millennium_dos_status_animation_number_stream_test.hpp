#pragma once

#include "engine/millennium_dos_status_animation_number_stream.hpp"
#include <cassert>

// Exercises both services against the supplied, hash-admitted images.
inline void test_millennium_dos_status_animation_number_stream(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> driver,
    std::span<const std::uint8_t> title, std::span<const std::uint8_t> video_driver,
    std::span<const eon::AdmittedGameText> admitted) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, bs = 0x5000, ds = 0x6000;
    MillenniumDosVideoDriverEonCheckpoint video;
    video.provenance = MillenniumDosVideoDriverEonProvenance::eon_explicit_profile_preference;
    video.driver_kind = MillenniumDosVideoDriverKind::ega640;
    video.load_segment = video.vector_segment = 0x2300;
    video.admitted_byte_count = video_driver.size();
    video.exact_leaf_hash_admitted = video.driver_bytes_loaded = video.eon_owned_vector_installed = true;
    video.video_mode_request.mode = 0x0e; video.video_mode_request.width = 640; video.video_mode_request.height = 200;
    MillenniumDosVideoFunctionZeroEonCompatibilityService pending(video_driver, video.provenance,
        video.driver_kind, 1, video.load_segment);
    MillenniumDosVirtualVgaEonCompatibilityService vga(1,
        MillenniumDosVirtualVgaEonStartupContract::eon_host_initial_text_mode_03);
    assert(vga.execute_function_zero(video_driver, title, video, pending.checkpoint()).accepted);
    assert(vga.execute_ega_unaligned_bit_mask_write(video_driver, 1, 0x0adc, 0xff).accepted);
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"status-animation-number-stream-fixture", true, {}};
    using W = MemoryTransferElementWidth;
    const auto put = [&](std::uint16_t seg, unsigned at, W width, std::uint16_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (unsigned i = 0; i < game.size(); ++i) put(cs, 0x100U + i, W::byte, game[i]);
    for (unsigned i = 0; i < bank.size(); ++i) put(bs, i, W::byte, bank[i]);
    for (unsigned i = 0; i < driver.size(); ++i) put(ds, i, W::byte, driver[i]);
    // Load images before changing their mutable data fields. One batch
    // cannot contain both the image byte and its runtime replacement.
    const auto loaded = memory.apply(setup);
    if (!loaded.accepted) throw std::runtime_error(loaded.error);
    setup = {"status-animation-number-stream-state", true, {}};
    put(cs, 0x116, W::word, bs); put(cs, 0xda05, W::byte, 4);
    put(cs, 0x5c8, W::byte, 0); put(cs, 0x6db, W::byte, 0);
    put(cs, 0x5ca, W::word, 0xd37); put(cs, 0x5cc, W::word, bs);
    put(0, 0x24c, W::word, 0); put(0, 0x24e, W::word, ds);
    put(ds, 0x20, W::word, 0x1000); put(ds, 0x688, W::word, 0x678);
    put(ds, 0x68a, W::word, 0x608);
    // Text presentation captures the preimage at the two positioned labels.
    // Explicitly initialize the fixture's EGA aperture before drawing.
    for (unsigned plane = 0; plane < 4; ++plane) for (unsigned at = 0; at < 16000; ++at)
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane), at},
            W::byte, NativeRuntimeByteOrder::little_endian, 0});
    const auto initialized = memory.apply(setup);
    if (!initialized.accepted) throw std::runtime_error(initialized.error);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.status_update_dispatch = true;
    prior.status_callsite = MillenniumDosStatusCallsite::main_loop;
    prior.next_instruction = 0xa3ef; prior.next_target = 0x0700; prior.ax = 5;
    auto number = render_millennium_dos_status_animation_number(game, prior, memory, vga, driver, ds, 5);
    if (!number.accepted) throw std::runtime_error(number.error);
    assert(number.memory && number.vga && !number.checkpoint.next_target
        && number.memory->read_dos_owned_byte(cs, 0x6db) == 0
        // EG6 advances its byte-addressed planar cursor by two per glyph.
        // $0700 emits a leading space and the units digit for 5.
        && number.memory->read_dos_owned_byte(ds, 0x20) == 0x04
        && number.memory->read_dos_owned_byte(ds, 0x21) == 0x10);
    prior = number.checkpoint;
    prior.next_instruction = 0xa3f2; prior.next_target = 0x05ce;
    auto stream = resume_millennium_dos_status_animation_stream(game, bank, driver, *number.memory,
        *number.vga, ds, prior, admitted);
    if (!stream.accepted) throw std::runtime_error(stream.error);
    assert(stream.memory && stream.vga && stream.presentation && stream.presentation->selected_text.size() == 2
        && stream.memory->read_dos_owned_byte(cs, 0x5ca) == 0x4e
        && stream.checkpoint.next_instruction == 0xa3f2 && !stream.checkpoint.next_target
        && stream.checkpoint.status_callsite == prior.status_callsite);
    auto progress_memory = *number.memory;
    NativeRuntimeEffectBatch progress_state{"status-progress-fixture", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0xda20}, W::word,
        NativeRuntimeByteOrder::little_endian, 0x8000}, {2,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0x8020}, W::word,
        NativeRuntimeByteOrder::little_endian, 123}}};
    assert(progress_memory.apply(progress_state).accepted);
    auto progress = prior;
    progress.next_instruction = 0xa438; progress.next_target = 0x0700; progress.ax = 99;
    progress.status_animation_stage = MillenniumDosStatusAnimationStage::progress_pending;
    const auto rendered = render_millennium_dos_status_animation_number(game, progress, progress_memory,
        *number.vga, driver, ds, 5, true);
    if (!rendered.accepted) throw std::runtime_error(rendered.error);
    assert(rendered.memory && !rendered.checkpoint.next_target);
    assert(!render_millennium_dos_status_animation_number(game, prior, memory, vga, driver, ds, 5).accepted);
    assert(!resume_millennium_dos_status_animation_stream(game, bank, driver, memory, vga, ds, prior, {}).accepted);
}
