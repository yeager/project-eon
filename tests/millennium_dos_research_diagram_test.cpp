#include "engine/millennium_dos_research_diagram.hpp"
#include "engine/millennium_dos_research_text_admission.hpp"
#include "engine/millennium_dos_research_executor.hpp"
#include "engine/millennium_dos_research_prelude.hpp"
#include "engine/millennium_dos_research_sound.hpp"

#include <cassert>

void test_millennium_dos_research_diagram(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> driver,
    std::span<const std::uint8_t> title, std::span<const std::uint8_t> video_driver) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-research-diagram-source", true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0x7e42U, 0x76U}, {0x7c20U, 12U},
             {0x05f1U, 0x21U}, {0x0741U, 0x3dU}, {0x06c3U, 12U}, {0x7c12U, 6U}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
    put(0xda05, 4); put(0xda20, 0xcc); put(0xda21, 0x12);
    put(0x12fa, 17); put(0x12fb, 0);
    put(0x282e, 191); put(0x282f, 0); put(0x2833, 100);
    assert(memory.apply(setup).accepted);
    const auto prefix = prepare_millennium_dos_research_diagram(game, memory, cs, 0x7ea7);
    assert(prefix.accepted && prefix.stream_segment == cs && prefix.stream_offset == 0x7c12
        && prefix.return_instruction == 0x7eb8 && prefix.effects.effects.size() == 2);
    assert(memory.apply(prefix.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0x7c13) == 0x10);
    assert(memory.read_dos_owned_byte(cs, 0x7c14) == 0x0b);
    assert(memory.read_dos_owned_byte(cs, 0x7c16) == 0x0c);
    setup = {"test-research-diagram-dispatch-source", true, {}};
    for (const auto& [start, count] : {std::pair{0x7eb8U, 0x47U}, {0xbaddU, 0x3bU}, {0xbaccU, 3U}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
    put(0x5fac, 0); put(0x5fad, 0x60);
    put(0x6008, 1); put(0x6009, 2); put(0x2ae5, 7);
    assert(memory.apply(setup).accepted);
    auto route = dispatch_millennium_dos_research_diagram(game, memory, cs, 0x7eb8);
    assert(route.accepted && route.diagram && route.index == 17
        && route.next_instruction == 0xbb15 && route.next_target == 0x05f1 && route.stream_offset == 0xbacc);
    assert(memory.apply(route.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0xbad9) == 1);
    assert(memory.read_dos_owned_byte(cs, 0xbada) == 7);
    assert(memory.read_dos_owned_byte(cs, 0x7bfa) == 0x0d);
    setup = {"test-research-fallback-source", true, {}};
    put(0x12fa, 46); put(0x284b, 0); put(0x284c, 0);
    put(0x284d, 0x34); put(0x284e, 0x12); put(0x2850, 100);
    put(0x0116, 0); put(0x0117, 0x50);
    assert(memory.apply(setup).accepted);
    setup = {"test-research-fallback-bank", true, {}};
    for (unsigned i = 0; i < bank.size(); ++i)
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, 0x5000, i},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, bank[i]});
    assert(memory.apply(setup).accepted);
    {
        const auto offset = static_cast<std::uint16_t>(bank[0xda] | (static_cast<unsigned>(bank[0xdb]) << 8U));
        MillenniumDosResearchDrawPlan repeated;
        repeated.accepted = true;
        repeated.operations.push_back({MillenniumDosResearchDrawKind::bank_text, 0x6d, offset});
        const auto ranges = admit_millennium_dos_research_text(game, bank, memory, cs, 0x5000, repeated, {});
        assert(!ranges.ranges.empty());
        for (std::size_t i = 0; i < ranges.ranges.size(); ++i)
            for (std::size_t j = i + 1; j < ranges.ranges.size(); ++j)
                assert(ranges.ranges[i].offset != ranges.ranges[j].offset);
    }
    route = dispatch_millennium_dos_research_diagram(game, memory, cs, 0x7eb8);
    assert(route.accepted && !route.diagram && route.next_instruction == 0x7ee2);
    const auto heading = plan_millennium_dos_research_fallback_heading(game, bank, memory, cs, 0x7ee2);
    assert(heading.accepted && heading.position == 0x0b10 && heading.bank_index == 0x130
        && heading.bank_offset == 0x165d && heading.after_heading == 0x7efb);
    const auto finish = finish_millennium_dos_research_fallback_heading(game, memory, cs, 0x7efb);
    assert(finish.effects.size() == 1 && memory.apply(finish).accepted);
    assert(memory.read_dos_owned_byte(cs, 0x7bfa) == 0x34);
    assert(memory.read_dos_owned_byte(cs, 0x7bfb) == 0x12);
    setup = {"test-research-draw-source", true, {}};
    for (const auto& [start, count] : {std::pair{0x7ee2U, 0x90U}, {0x06dcU, 0x60U},
             {0x7c68U, 0xaaU}, {0xbb18U, 0x47U}, {0xbc7bU, 0x32U}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
    put(0x2851, 0); put(0x2852, 0); put(0x2853, 0); put(0x2854, 0);
    put(0x285f, 42); put(0x2860, 0); put(0x2863, 0x34); put(0x2864, 0x12);
    assert(memory.apply(setup).accepted);
    auto draw = plan_millennium_dos_research_draw(game, bank, memory, cs, 0x7ee2);
    assert(draw.accepted && draw.return_instruction == 0x7f5e);
    unsigned decimals = 0, headings = 0;
    for (const auto& op : draw.operations) {
        if (op.kind == MillenniumDosResearchDrawKind::decimal_word) {
            if (!decimals) assert(op.value == 42 && op.initialize_decimal);
            else assert(op.value == 0x1234 && !op.initialize_decimal);
            ++decimals;
        }
        if (op.kind == MillenniumDosResearchDrawKind::bank_text && op.value == 0x130) ++headings;
    }
    assert(decimals == 2 && headings == 1);
    setup = {"test-research-draw-graph", true, {}};
    put(0x12fa, 17); put(0xbacf, 0x10); put(0xbad0, 0x0b); put(0x2adf, 0); put(0x2ae5, 7);
    assert(memory.apply(setup).accepted);
    draw = plan_millennium_dos_research_draw(game, bank, memory, cs, 0xbb18);
    assert(draw.accepted && draw.return_instruction == 0x7f5e);
    setup = {"test-research-draw-unowned-branch", true, {}};
    put(0xbada, 100); put(0x2ae5, 100);
    assert(memory.apply(setup).accepted);
    assert(!plan_millennium_dos_research_draw(game, bank, memory, cs, 0xbb18).accepted);
    setup = {"test-research-draw-bitmap", true, {}};
    for (const auto& [start, count] : {std::pair{0xbb5fU, 0x11cU}, {0xbad1U, 6U}})
        for (unsigned i = 0; i < count; ++i) put(start + i, game[start - 0x100U + i]);
    put(0x2ae2, 0); put(0x2ae3, 0); put(0x2ae6, 0x80); put(0x2ae7, 0);
    assert(memory.apply(setup).accepted);
    draw = plan_millennium_dos_research_draw(game, bank, memory, cs, 0xbb18);
    assert(draw.accepted && draw.return_instruction == 0x7f5e);
    unsigned markers = 0;
    for (const auto& op : draw.operations)
        if (op.kind == MillenniumDosResearchDrawKind::inline_text && op.value == 0xbad1) ++markers;
    assert(markers == 1);
    setup = {"test-research-draw-flagged", true, {}};
    put(0x2adf, 0x80);
    assert(memory.apply(setup).accepted);
    assert(!plan_millennium_dos_research_draw(game, bank, memory, cs, 0xbb18).accepted);
    setup = {"test-research-draw-nonempty", true, {}};
    put(0x12fa, 46); put(0x2851, 0x80); put(0x2853, 1); put(0x2855, 0);
    assert(memory.apply(setup).accepted);
    assert(!plan_millennium_dos_research_draw(game, bank, memory, cs, 0x7ee2).accepted);
    setup = {"test-research-draw-list", true, {}};
    put(0x2854, 0); put(0x2856, 0); put(0x130a, 0); put(0x130b, 0);
    assert(memory.apply(setup).accepted);
    draw = plan_millennium_dos_research_draw(game, bank, memory, cs, 0x7ee2);
    assert(draw.accepted);
    bool exceeded = false;
    for (const auto& op : draw.operations)
        if (op.kind == MillenniumDosResearchDrawKind::store_byte && op.offset == 0x7c65 && op.value == 1)
            exceeded = true;
    assert(exceeded);
    setup = {"test-research-diagram-short", true, {}};
    put(0x12fa, 17); put(0x2833, 99);
    assert(memory.apply(setup).accepted);
    assert(!prepare_millennium_dos_research_diagram(game, memory, cs, 0x7ea7).accepted);
    assert(!prepare_millennium_dos_research_diagram(game, memory, cs, 0x7ea6).accepted);
    setup = {"test-research-diagram-detached", true, {}};
    put(0x2833, 100); put(0x7ea7, 0);
    assert(memory.apply(setup).accepted);
    assert(!prepare_millennium_dos_research_diagram(game, memory, cs, 0x7ea7).accepted);

    // Admission resolves source ranges, including nested $1a streams.
    MillenniumDosResearchDrawPlan text_plan;
    text_plan.accepted = true;
    text_plan.operations.push_back({MillenniumDosResearchDrawKind::bank_text, 0x130, 0x165d});
    auto admission = admit_millennium_dos_research_text(game, bank, memory, cs, 0x5000, text_plan, {});
    assert(!admission.accepted && admission.ranges.size() == 1
        && admission.ranges[0].offset == 5727 && admission.ranges[0].size == 9);
    std::vector<AdmittedGameText> tokens;
    for (const auto& d : game_text_definitions()) {
        if (d.id != "millennium.dos.f4.analysis") continue;
        tokens.push_back({std::string(d.id), std::string(d.original_text), std::string(d.canonical_english),
            std::string(d.source_leaf), std::string(d.source_sha256), d.source_offset, d.source_size,
            std::string(d.source_language)});
    }
    assert(tokens.size() == 1);
    admission = admit_millennium_dos_research_text(game, bank, memory, cs, 0x5000, text_plan, tokens);
    assert(admission.accepted && admission.ranges[0].text);
    tokens[0].id = "forged";
    assert(!admit_millennium_dos_research_text(game, bank, memory, cs, 0x5000, text_plan, tokens).accepted);
    text_plan.operations[0] = {MillenniumDosResearchDrawKind::bank_text, 0x12f, 0x163a};
    admission = admit_millennium_dos_research_text(game, bank, memory, cs, 0x5000, text_plan, {});
    assert(!admission.accepted && admission.ranges.size() >= 2);
    setup = {"test-research-text-detached", true, {}};
    setup.effects.push_back({1, {NativeRuntimeAddressSpace::dos_segmented, 0x5000, 0x165d},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0});
    assert(memory.apply(setup).accepted);
    text_plan.operations[0] = {MillenniumDosResearchDrawKind::bank_text, 0x130, 0x165d};
    assert(!admit_millennium_dos_research_text(game, bank, memory, cs, 0x5000, text_plan, {}).accepted);
    MillenniumDosVirtualVgaEonCompatibilityService vga(1,
        MillenniumDosVirtualVgaEonStartupContract::eon_host_initial_text_mode_03);
    const auto revision = memory.revision();
    const auto rejected = execute_millennium_dos_research_draw(game, bank, driver, memory, vga,
        cs, 0x5000, 0x6000, 0x7ee2, 1, {});
    assert(!rejected.accepted && !rejected.memory && !rejected.vga && rejected.placements.empty());
    assert(memory.revision() == revision);

    constexpr std::uint16_t eg6 = 0x6000;
    constexpr std::uint64_t generation = 1;
    const auto provenance = MillenniumDosVideoDriverEonProvenance::eon_explicit_profile_preference;
    const auto kind = MillenniumDosVideoDriverKind::ega640;
    MillenniumDosVideoDriverEonCheckpoint video;
    video.provenance = provenance; video.driver_kind = kind; video.load_segment = 0x2300;
    video.admitted_byte_count = video_driver.size(); video.vector_segment = 0x2300;
    video.exact_leaf_hash_admitted = video.driver_bytes_loaded = video.eon_owned_vector_installed = true;
    video.video_mode_request.mode = 0x0e; video.video_mode_request.width = 640; video.video_mode_request.height = 200;
    MillenniumDosVideoFunctionZeroEonCompatibilityService pending(video_driver, provenance, kind, generation, 0x2300);
    MillenniumDosVirtualVgaEonCompatibilityService live_vga(generation,
        MillenniumDosVirtualVgaEonStartupContract::eon_host_initial_text_mode_03);
    assert(live_vga.execute_function_zero(video_driver, title, video, pending.checkpoint()).accepted);
    assert(live_vga.execute_ega_unaligned_bit_mask_write(video_driver, generation, 0x0adc, 0xff).accepted);
    assert(live_vga.execute_ega_panel_rectangle(video_driver, generation).accepted);

    NativeRuntimeMemory live;
    NativeRuntimeEffectBatch image{"test-research-executor-media", true, {}};
    const auto write = [&](NativeRuntimeLocation loc, std::uint8_t value) {
        image.effects.push_back({image.effects.size() + 1U, loc, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (unsigned i = 0; i < game.size(); ++i)
        write({NativeRuntimeAddressSpace::dos_segmented, cs, 0x100U + i}, game[i]);
    for (unsigned i = 0; i < bank.size(); ++i)
        write({NativeRuntimeAddressSpace::dos_segmented, 0x5000, i}, bank[i]);
    for (unsigned i = 0; i < driver.size(); ++i)
        write({NativeRuntimeAddressSpace::dos_segmented, eg6, i}, driver[i]);
    for (unsigned plane = 0; plane < 4; ++plane)
        for (unsigned i = 0; i < 16000; ++i)
            write({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane), i}, 0);
    assert(live.apply(image).accepted);
    image = {"test-research-executor-state", true, {}};
    const auto byte = [&](std::uint16_t seg, unsigned at, std::uint8_t value) {
        write({NativeRuntimeAddressSpace::dos_segmented, seg, at}, value);
    };
    const auto word = [&](std::uint16_t seg, unsigned at, std::uint16_t value) {
        byte(seg, at, static_cast<std::uint8_t>(value));
        byte(seg, at + 1U, static_cast<std::uint8_t>(value >> 8U));
    };
    word(0, 0x024c, 0); word(0, 0x024e, eg6);
    word(cs, 0x0116, 0x5000); byte(cs, 0xda05, 4); word(cs, 0xda20, 0x12cc);
    word(cs, 0x12fa, 17); byte(cs, 0x2833, 100);
    word(cs, 0xbad7, 17); word(cs, 0xbadb, 2); byte(cs, 0xbad9, 0);
    byte(cs, 0xbada, 0); byte(cs, 0x2adf, 0); byte(cs, 0x2ae5, 0); word(cs, 0xbacf, 0x0b10);
    word(cs, 0x5fac, 0x6200); byte(cs, 0x6208, 0); byte(cs, 0x6209, 2);
    word(eg6, 0x20, 0); word(eg6, 0x22, 0); word(eg6, 0x688, 0x668); word(eg6, 0x68a, 0x798);
    assert(live.apply(image).accepted);
    NativeRuntimeEffectBatch backdrop{"test-research-executor-backdrop", true, {}};
    for (const auto& [plane, value] : {std::pair{0U, 0x80U}, {2U, 0x40U}, {3U, 0x20U}})
        backdrop.effects.push_back({backdrop.effects.size() + 1U,
            {NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane), 88U * 80U + 32U},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    assert(live.apply(backdrop).accepted);
    const auto admitted = admit_all_game_text_from_source(Game::millennium, Platform::dos, "2200AD4.BIN", bank);
    const auto live_revision = live.revision();
    const auto prelude = prepare_millennium_dos_research_draw(game, bank, driver, live, live_vga,
        cs, 0x5000, eg6, 0x7e56, generation, admitted);
    assert(prelude.accepted && prelude.next_instruction == 0xbb18 && prelude.memory && prelude.vga);
    const auto rendered = execute_millennium_dos_research_draw(game, bank, driver, *prelude.memory, *prelude.vga,
        cs, 0x5000, eg6, prelude.next_instruction, generation, admitted);
    assert(rendered.accepted && rendered.memory && rendered.vga && !rendered.placements.empty());
    assert(live.revision() == live_revision && rendered.memory->display_revision() > live.display_revision());
    const auto view = millennium_dos_research_presentation(generation, rendered.placements);
    assert(view && !view->selected_text.empty());
    const auto& heading_view = view->selected_text.front();
    assert(heading_view.x == 256 && heading_view.y == 88 && heading_view.width == 144 && heading_view.height == 8
        && heading_view.visible_width == 144 && heading_view.complete && heading_view.transparent_background
        && heading_view.foreground_index == 12 && heading_view.background_pixels.size() == 144U * 8U);
    assert(heading_view.background_pixels[0] == 1 && heading_view.background_pixels[1] == 4 && heading_view.background_pixels[2] == 8);
    auto invalid = rendered.placements;
    invalid.front().background_pixels.pop_back();
    assert(!millennium_dos_research_presentation(generation, invalid));
    invalid = rendered.placements;
    invalid.front().text.id = "forged";
    assert(!millennium_dos_research_presentation(generation, invalid));
    auto post = *rendered.memory;
    NativeRuntimeEffectBatch sound_state{"test-research-post-sound-state", true, {}};
    const auto sound_byte = [&](unsigned at, std::uint8_t value) {
        sound_state.effects.push_back({sound_state.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    sound_byte(0x105c, 180); sound_byte(0x105d, 0); sound_byte(0x0121, 1); sound_byte(0x07d8, 0);
    assert(post.apply(sound_state).accepted);
    MillenniumDosPostGxSequenceCheckpoint after;
    after.generation = generation; after.game_segment = cs; after.map_navigation = true;
    after.map_analysis_panel = true; after.analysis_research = true; after.analysis_phase = 8;
    after.next_instruction = 0x7f5e;
    auto post_draw = prepare_millennium_dos_research_post_draw(game, after, post);
    assert(post_draw.accepted && post_draw.checkpoint.next_instruction == 0x5ac1
        && post_draw.checkpoint.next_target == 0x5b1f && post_draw.checkpoint.ax == 0x57);
    const auto index = prepare_millennium_dos_research_gx_index(game, post_draw.checkpoint, post);
    assert(index.accepted && index.checkpoint.index == 0x57 && index.checkpoint.scaled_offset == 0x20a);
    MillenniumDosPostGxEgaReturnCheckpoint returned;
    returned.generation = generation; returned.game_segment = cs;
    returned.next_instruction = 0x5b94;
    auto gx_return = finish_millennium_dos_research_gx(game, post_draw.checkpoint, returned, post);
    assert(gx_return.accepted && gx_return.checkpoint.next_instruction == 0x7f64);
    auto sound = prepare_millennium_dos_research_sound(game, gx_return.checkpoint, post);
    assert(sound.accepted && sound.checkpoint.next_instruction == 0x7f6a && sound.effects.effects.size() == 1);
    assert(post.apply(sound.effects).accepted);
    assert(post.read_dos_owned_byte(cs, 0xd0c7) == 10 && post.read_dos_owned_byte(cs, 0xd0c8) == 1);
    sound_state = {"test-research-post-sound-enabled", true, {}};
    sound_byte(0x0121, 0);
    assert(post.apply(sound_state).accepted);
    sound = prepare_millennium_dos_research_sound(game, gx_return.checkpoint, post);
    assert(sound.accepted && sound.checkpoint.next_instruction == 0x0129
        && sound.checkpoint.next_target == 0x91 && sound.checkpoint.ax == 0x13);
    sound_state = {"test-research-post-sound-gx-load", true, {}};
    sound_byte(0x105c, 1);
    assert(post.apply(sound_state).accepted);
    assert(!prepare_millennium_dos_research_post_draw(game, after, post).accepted);
}
