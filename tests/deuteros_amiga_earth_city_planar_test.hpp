#pragma once

#include "engine/deuteros_amiga_earth_city_planar_eon.hpp"
#include "data/amiga_adf.hpp"
#include "data/sha256.hpp"
#include "engine/deuteros_amiga_earth_city_post_planar_eon.hpp"
#include "engine/deuteros_amiga_earth_city_text_eon.hpp"
#include "engine/deuteros_amiga_post_title_numeric_eon.hpp"
#include "engine/deuteros_amiga_earth_city_copy_return_eon.hpp"
#include "engine/deuteros_amiga_earth_city_after_descriptor_eon.hpp"
#include "engine/deuteros_amiga_earth_city_after_update_eon.hpp"
#include "deuteros_amiga_earth_city_input_gate_test.hpp"
#include "deuteros_amiga_earth_city_changed_display_test.hpp"
#include "deuteros_amiga_earth_city_dispatch_test.hpp"
#include "deuteros_amiga_earth_city_selector_resume_test.hpp"
#include "deuteros_amiga_earth_city_released_selector_test.hpp"
#include "deuteros_amiga_news_bulletins_test.hpp"
#include "deuteros_amiga_news_bulletins_draw_test.hpp"
#include "deuteros_amiga_news_bulletins_panel_test.hpp"
#include "deuteros_amiga_news_bulletins_palette_test.hpp"
#include "deuteros_amiga_news_bulletins_selector_test.hpp"
#include "deuteros_amiga_news_bulletins_descriptor_test.hpp"
#include "deuteros_amiga_news_bulletins_copy_loop_test.hpp"
#include "deuteros_amiga_news_bulletins_return_test.hpp"
#include "deuteros_amiga_news_mode_return_test.hpp"
#include "engine/deuteros_amiga_earth_city_callback_selector_eon.hpp"
#include "engine/deuteros_amiga_earth_city_callback_return_eon.hpp"

#include <cassert>

inline void test_deuteros_amiga_earth_city_planar(
    const eon::DeuterosAmigaTitleInitializerEonCheckpoint& initializer,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const eon::NativeRuntimeMemory& branch,
    std::span<const std::uint8_t> stage,
    const eon::DeuterosAmigaTitleActionDispatchProfile& profile,
    const eon::DeuterosAmigaTitleCallbackRegistrationProfile& registration,
    const eon::DeuterosAmigaNewsReportCopyEonEvidence& copy,
    std::uint32_t stage_destination,
    const eon::DeuterosAmigaTitleHitSelectionEonCompatibilityService& prior_hit,
    const eon::AmigaAdf& original_disk) {
    using namespace eon;
    auto memory = branch;
    const auto text = advance_deuteros_amiga_earth_city_text(initializer, graphics, memory);
    if (!text.accepted) throw std::runtime_error("Deuteros Earth City text fixture: " + text.error);
    const auto before = memory.checksum();
    auto invalid = text.checkpoint;
    invalid.original_execution_observed = true;
    assert(!advance_deuteros_amiga_earth_city_planar(invalid, graphics, memory).accepted);
    assert(memory.checksum() == before);
    auto wrong_graphics = graphics;
    ++wrong_graphics.generation;
    assert(!advance_deuteros_amiga_earth_city_planar(text.checkpoint, wrong_graphics, memory).accepted);
    assert(memory.checksum() == before);
    // The branch flag is controlled only on a private copy of real media.
    auto nonzero = memory;
    NativeRuntimeEffectBatch flag{"test-earth-city-nonzero-callback", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x137f6},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 1}}};
    assert(nonzero.apply(flag).accepted);
    auto integrated_nonzero = nonzero;
    const auto service_before = integrated_nonzero.read_linear_range(0x20291, 1);
    const auto alternate = advance_deuteros_amiga_earth_city_planar(text.checkpoint, graphics, integrated_nonzero);
    if (!alternate.accepted) throw std::runtime_error("Deuteros Earth City nonzero planar fixture: " + alternate.error);
    assert(alternate.numeric && alternate.numeric->eon_returned
        && alternate.caller.eon_completed && alternate.loop.eon_completed
        && integrated_nonzero.read_linear_range(0x137f6, 1) == std::optional{std::vector<std::uint8_t>{1}}
        && integrated_nonzero.read_linear_range(0x20291, 1) == service_before);
    // The branch flag is controlled only in this rejection/branch fixture.
    // Code, table, glyphs and display remain the genuine staged media.
    auto corrupt = nonzero;
    NativeRuntimeEffectBatch damage{"test-earth-city-numeric-code-damage", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x22bd8},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0}}};
    assert(corrupt.apply(damage).accepted);
    const auto corrupt_before = corrupt.checksum();
    const auto rejected_numeric = advance_deuteros_amiga_post_title_numeric(
        text.checkpoint, graphics, corrupt, DeuterosAmigaInvocation::earth_city);
    assert(!rejected_numeric.accepted && corrupt.checksum() == corrupt_before);
    const auto numeric = advance_deuteros_amiga_post_title_numeric(
        text.checkpoint, graphics, nonzero, DeuterosAmigaInvocation::earth_city);
    if (!numeric.accepted) throw std::runtime_error("Deuteros Earth City numeric fixture: " + numeric.error);
    assert(numeric.checkpoint.eon_returned && !numeric.checkpoint.original_execution_observed
        && numeric.checkpoint.return_address == 0x20e9c && numeric.checkpoint.rts_address == 0x22c5c
        && numeric.checkpoint.selected_value == 0x127a3980
        && numeric.checkpoint.first_digits == (std::array<std::uint8_t, 3>{'0', '0', '0'})
        && numeric.checkpoint.second_digits == (std::array<std::uint8_t, 2>{'0', '0'})
        && numeric.checkpoint.third_digits == (std::array<std::uint8_t, 4>{'3', '1', '0', '0'}));
    const auto selected = nonzero.read_linear_range(0x1378e, 4);
    const auto foreground = nonzero.read_linear_range(0x1f96c, 4);
    assert(selected && foreground && (*foreground == std::vector<std::uint8_t>{0, 1, 0xf9, 0x64}));
    // The nested title initializes $202bc to seven. Check both the
    // carry/zero skip and the noncarry/zero store on private media copies.
    for (const std::uint32_t count : {7U, 3U}) {
        auto counted = memory;
        NativeRuntimeEffectBatch counter{"test-earth-city-planar-counter-" + std::to_string(count), true, {{1,
            {NativeRuntimeAddressSpace::linear, std::nullopt, 0x202bc},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, count}}};
        assert(counted.apply(counter).accepted);
        const auto counted_planar = advance_deuteros_amiga_earth_city_planar(text.checkpoint, graphics, counted);
        if (!counted_planar.accepted) throw std::runtime_error("Deuteros Earth City counter fixture: " + counted_planar.error);
        if (count == 7) {
            assert((counted_planar.loop.skipped_calls == 1 && counted_planar.loop.helper_calls == 6
                && counted.read_linear_range(0x202bc, 2) == std::optional{std::vector<std::uint8_t>{0, 7}}));
        } else {
            assert((counted_planar.loop.skipped_calls == 0 && counted_planar.loop.helper_calls == 7
                && counted.read_linear_range(0x202bc, 2) == std::optional{std::vector<std::uint8_t>{0, 0}}));
        }
        const auto counted_post = advance_deuteros_amiga_earth_city_post_planar(counted_planar.loop, graphics, counted);
        if (!counted_post.accepted) throw std::runtime_error("Deuteros Earth City counter selector: " + counted_post.error);
    }
    const auto result = advance_deuteros_amiga_earth_city_planar(text.checkpoint, graphics, memory);
    if (!result.accepted) throw std::runtime_error("Deuteros Earth City planar fixture: " + result.error);
    assert(result.caller.stop_before_address == 0x20be4 && result.caller.call_target == 0x41a68
        && result.first.copied_bytes == 192 && result.loop.helper_calls == 7
        && result.loop.copied_bytes == 1344 && result.loop.stop_before_address == 0x20bf4
        && !result.loop.original_execution_observed);
    const auto completed = memory.checksum();
    assert(!advance_deuteros_amiga_earth_city_planar(text.checkpoint, graphics, memory).accepted);
    assert(memory.checksum() == completed);
    auto invalid_loop = result.loop;
    --invalid_loop.helper_calls;
    assert(!advance_deuteros_amiga_earth_city_post_planar(invalid_loop, graphics, memory).accepted);
    assert(memory.checksum() == completed);
    const auto post = advance_deuteros_amiga_earth_city_post_planar(result.loop, graphics, memory);
    if (!post.accepted) throw std::runtime_error("Deuteros Earth City post-planar fixture: " + post.error);
    assert(post.selector.descriptor == 0xb0 && post.descriptor.output_bytes == 384
        && post.first_copy.copied_bytes == 192 && post.copy_loop.helper_calls == 9
        && post.copy_descriptor.stop_before_address == 0x20c80
        && !post.copy_descriptor.original_execution_observed);
    const auto after_post = memory.checksum();
    auto invalid_entry = initializer;
    ++invalid_entry.selected_selector_index;
    const auto rejected_return = advance_deuteros_amiga_earth_city_after_copy(
        invalid_entry, post.copy_descriptor, graphics, memory);
    assert(!rejected_return.accepted && memory.checksum() == after_post);
    // $41170 overwrites these three colors before LoadRGB4. A prior
    // screen may have changed them since the original image was loaded.
    {
        auto palette_memory = memory;
        const auto returned = advance_deuteros_amiga_earth_city_copy_return(
            initializer, post.copy_descriptor, palette_memory);
        assert(returned.accepted);
        DeuterosAmigaNestedInitializerPassEonCheckpoint caller;
        caller.generation = returned.checkpoint.generation;
        caller.return_address = returned.checkpoint.return_address;
        caller.eon_completed = true;
        auto changed = palette_memory;
        assert(changed.apply({"test-earth-city-live-palette", true, {{1,
            {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ed2e},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, 0x01230234},
            {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ed32},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 0x0456}}}).accepted);
        const auto loaded = advance_deuteros_amiga_nested_palette(caller, graphics, changed, "-earth-city");
        const auto reference = advance_deuteros_amiga_nested_palette(caller, graphics, palette_memory, "-earth-city");
        assert(loaded.accepted && reference.accepted && loaded.checkpoint.rgb4 == reference.checkpoint.rgb4);
        assert(changed.read_linear_range(0x1ed24, 16) == palette_memory.read_linear_range(0x1ed24, 16));
        for (const std::uint32_t address : {0x1ed24U, 0x1ed34U}) {
            auto damaged = palette_memory;
            const auto original = damaged.read_linear_range(address, 1);
            assert(original);
            assert(damaged.apply({"test-earth-city-palette-damage", true, {{1,
                {NativeRuntimeAddressSpace::linear, std::nullopt, address},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian,
                static_cast<std::uint32_t>((*original)[0] ^ 1U)}}}).accepted);
            const auto checksum = damaged.checksum();
            assert(!advance_deuteros_amiga_nested_palette(caller, graphics, damaged, "-earth-city").accepted);
            assert(damaged.checksum() == checksum);
        }
    }
    auto damaged_return = memory;
    assert(damaged_return.apply({"test-earth-city-copy-return-damage", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20c80},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0}}}).accepted);
    const auto damaged_checksum = damaged_return.checksum();
    assert(!advance_deuteros_amiga_earth_city_after_copy(
        initializer, post.copy_descriptor, graphics, damaged_return).accepted
        && damaged_return.checksum() == damaged_checksum);
    const auto after_copy = advance_deuteros_amiga_earth_city_after_copy(
        initializer, post.copy_descriptor, graphics, memory);
    if (!after_copy.accepted) throw std::runtime_error("Deuteros Earth City after-copy fixture: " + after_copy.error);
    assert(after_copy.returned.eon_returned && after_copy.returned.return_address == 0x20d04
        && after_copy.returned.outer_return_address == 0x22390
        && after_copy.returned.pointer_value == 0x19dc6 && after_copy.returned.tested_address == 0x19eb4
        && after_copy.palette.eon_load_rgb4 && after_copy.descriptor.eon_decoded
        && after_copy.descriptor.source == 0x572f0 && after_copy.descriptor.return_address == 0x20d18
        && !after_copy.descriptor.original_execution_observed);
    const auto after_descriptor_before = memory.checksum();
    // The title hover/dispatch path sets individual bits before this call.
    // The source's four OR operations complete the low nibble.
    auto partial_mask = memory;
    assert(partial_mask.apply({"test-earth-city-partial-mask", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x3f7be},
        MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 0x0c}}}).accepted);
    const auto partial = advance_deuteros_amiga_earth_city_after_descriptor(after_copy, partial_mask);
    assert((partial.accepted && partial_mask.read_linear_range(0x3f7be, 2)
        == std::optional{std::vector<std::uint8_t>{0, 15}}));
    auto unsupported_mask = memory;
    assert(unsupported_mask.apply({"test-earth-city-unsupported-mask", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x3f7be},
        MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 0x10}}}).accepted);
    const auto unsupported_before = unsupported_mask.checksum();
    assert(!advance_deuteros_amiga_earth_city_after_descriptor(after_copy, unsupported_mask).accepted
        && unsupported_mask.checksum() == unsupported_before);
    auto invalid_descriptor = after_copy;
    invalid_descriptor.descriptor.original_execution_observed = true;
    // An observed checkpoint cannot be admitted as an Eon-owned continuation.
    // Check this separately from corruption of the caller code.
    assert(!advance_deuteros_amiga_earth_city_after_descriptor(invalid_descriptor, memory).accepted);
    assert(memory.checksum() == after_descriptor_before);
    auto damaged_descriptor = memory;
    assert(damaged_descriptor.apply({"test-earth-city-nested-return-damage", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20d18},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0}}}).accepted);
    const auto damaged_descriptor_before = damaged_descriptor.checksum();
    assert(!advance_deuteros_amiga_earth_city_after_descriptor(after_copy, damaged_descriptor).accepted);
    assert(damaged_descriptor.checksum() == damaged_descriptor_before);
    const auto continued = advance_deuteros_amiga_earth_city_after_descriptor(after_copy, memory);
    if (!continued.accepted) throw std::runtime_error("Deuteros Earth City descriptor continuation: " + continued.error);
    assert(continued.returned.eon_completed && continued.records.eon_completed
        && continued.update.eon_completed && continued.update.stop_before_address == 0x20d4e
        && !continued.update.original_execution_observed);
    assert((memory.read_linear_range(0x222aa, 4) == std::optional{std::vector<std::uint8_t>{0, 2, 0x0d, 0x62}}
        && memory.read_linear_range(0x1be86, 1) == std::optional{std::vector<std::uint8_t>{1}}
        && memory.read_linear_range(0x3f77e, 2) == std::optional{std::vector<std::uint8_t>{0, 3}}
        && memory.read_linear_range(0x3f752, 1) == std::optional{std::vector<std::uint8_t>{0}}
        && memory.read_linear_range(0x3f7be, 2) == std::optional{std::vector<std::uint8_t>{0, 15}}
        && memory.read_linear_range(0x3f7c2, 14) == memory.read_linear_range(0x3faee, 14)
        && memory.read_linear_range(0x3f7d0, 14) == memory.read_linear_range(0x3fafc, 14)));
    const auto before_planar_return = memory.checksum();
    const auto display_before_planar_return = memory.read_linear_range(graphics.display_base, 0x7d00);
    const auto prior_word = memory.read_linear_range(0x202bc, 2);
    assert((prior_word && (*prior_word)[0] == 0 && ((*prior_word)[1] == 0 || (*prior_word)[1] == 7)));
    // Both source-supported $20cba branches are tested on private copies.
    for (const std::uint32_t value : {0U, 7U}) {
        auto branch = memory;
        assert(branch.apply({"test-earth-city-prior-word-" + std::to_string(value), true, {{1,
            {NativeRuntimeAddressSpace::linear, std::nullopt, 0x202bc},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
        const auto display_before = branch.read_linear_range(graphics.display_base, 0x7d00);
        const auto outcome = advance_deuteros_amiga_earth_city_after_update(continued, graphics, branch);
        if (!outcome.accepted) throw std::runtime_error("Deuteros Earth City prior word: " + outcome.error);
        assert(outcome.planar.prior_word == value && outcome.planar.next_word == 7
            && outcome.planar.copied_bytes == (value ? 192U : 0U));
        if (!value) assert(branch.read_linear_range(graphics.display_base, 0x7d00) == display_before);
        else for (std::uint32_t row = 0; row < 16; ++row)
            for (std::uint32_t column = 0; column < 3; ++column)
                for (std::uint32_t plane = 0; plane < 4; ++plane)
                    assert(branch.read_linear_range(outcome.planar.destination + row * 0x28U
                        + column + plane * 0x1f40U, 1)
                        == branch.read_linear_range(outcome.planar.source + row * 0x70U
                            + column * 4U + plane, 1));
        const auto applied_checksum = branch.checksum();
        assert(!advance_deuteros_amiga_earth_city_after_update(continued, graphics, branch).accepted
            && branch.checksum() == applied_checksum);
    }
    auto unsupported_word = memory;
    assert(unsupported_word.apply({"test-earth-city-unsupported-prior-word", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x202bc},
        MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 8}}}).accepted);
    const auto unsupported_word_checksum = unsupported_word.checksum();
    assert(!advance_deuteros_amiga_earth_city_after_update(continued, graphics, unsupported_word).accepted
        && unsupported_word.checksum() == unsupported_word_checksum);
    auto invalid_update = continued;
    invalid_update.update.original_execution_observed = true;
    assert(!advance_deuteros_amiga_earth_city_after_update(invalid_update, graphics, memory).accepted);
    assert(memory.checksum() == before_planar_return);
    auto damaged_update = memory;
    assert(damaged_update.apply({"test-earth-city-planar-return-damage", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20d4e},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0}}}).accepted);
    const auto damaged_update_before = damaged_update.checksum();
    assert(!advance_deuteros_amiga_earth_city_after_update(continued, graphics, damaged_update).accepted
        && damaged_update.checksum() == damaged_update_before);
    const auto planar_return = advance_deuteros_amiga_earth_city_after_update(continued, graphics, memory);
    if (!planar_return.accepted) throw std::runtime_error("Deuteros Earth City planar return: " + planar_return.error);
    assert(planar_return.eon_completed && planar_return.stop_before_address == 0x20d62
        && !planar_return.original_execution_observed && planar_return.planar.eon_applied
        && planar_return.planar.prior_word == (*prior_word)[1] && planar_return.planar.next_word == 7
        && planar_return.planar.stop_before_address == 0x20d54
        && planar_return.planar.copied_bytes == ((*prior_word)[1] ? 192U : 0U));
    assert((memory.read_linear_range(0x202bc, 2) == std::optional{std::vector<std::uint8_t>{0, 7}}
        && memory.read_linear_range(0x22d34, 2) == std::optional{std::vector<std::uint8_t>{0, 0}}
        && memory.read_linear_range(0x222b2, 4) == std::optional{std::vector<std::uint8_t>{0, 0, 0, 0}}));
    if (!(*prior_word)[1]) assert(display_before_planar_return
        && memory.read_linear_range(graphics.display_base, 0x7d00) == display_before_planar_return);
    const auto callback_before = memory.checksum();
    auto detached = planar_return;
    detached.original_execution_observed = true;
    assert(!advance_deuteros_amiga_earth_city_callback_selector(detached, memory).accepted);
    assert(memory.checksum() == callback_before);
    auto bad_pointer = memory;
    assert(bad_pointer.apply({"test-earth-city-callback-pointer-damage", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x13020},
        MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 0}}}).accepted);
    const auto bad_pointer_before = bad_pointer.checksum();
    assert(!advance_deuteros_amiga_earth_city_callback_selector(planar_return, bad_pointer).accepted
        && bad_pointer.checksum() == bad_pointer_before);
    const auto callback = advance_deuteros_amiga_earth_city_callback_selector(planar_return, memory);
    if (!callback.accepted) throw std::runtime_error("Deuteros Earth City callback selector: " + callback.error);
    assert(callback.callback.eon_completed && callback.selector.eon_selected
        && callback.selector.selector.descriptor == 0xb0
        && callback.selector.selector.word_address == 0x13020
        && callback.selector.selector.stop_before_address == 0x20c26
        && !callback.selector.original_execution_observed);
    assert((memory.read_linear_range(0x19d1e, 4) == std::optional{std::vector<std::uint8_t>{0, 1, 0x9d, 0xc6}}
        && memory.read_linear_range(0x222ae, 4) == std::optional{std::vector<std::uint8_t>{0, 2, 0x15, 0x1a}}
        && memory.read_linear_range(0x417a2, 2) == std::optional{std::vector<std::uint8_t>{0, 0xb0}}));
    const auto return_before = memory.checksum();
    auto invalid_callback = callback;
    invalid_callback.selector.original_execution_observed = true;
    assert(!advance_deuteros_amiga_earth_city_callback_return(invalid_callback, graphics, memory).accepted);
    assert(memory.checksum() == return_before);
    auto damaged_callback = memory;
    const auto callback_code = damaged_callback.read_linear_range(0x20cfe, 1);
    assert(callback_code);
    assert(damaged_callback.apply({"test-earth-city-callback-return-damage", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20cfe},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian,
        static_cast<std::uint32_t>((*callback_code)[0] ^ 0xffU)}}}).accepted);
    const auto damaged_callback_before = damaged_callback.checksum();
    assert(!advance_deuteros_amiga_earth_city_callback_return(callback, graphics, damaged_callback).accepted
        && damaged_callback.checksum() == damaged_callback_before);
    const auto returned = advance_deuteros_amiga_earth_city_callback_return(callback, graphics, memory);
    if (!returned.accepted) throw std::runtime_error("Deuteros Earth City callback return: " + returned.error);
    assert(returned.copy.eon_completed && returned.copy.returned.return_address == 0x20e02
        && returned.cursor.eon_positioned && returned.numeric.eon_prepared
        && returned.first.eon_rendered && returned.separator.eon_rendered
        && returned.second_render.eon_rendered && returned.third.eon_rendered
        && returned.returned.eon_returned && returned.returned.return_address == 0x22390
        && returned.next_address == (returned.input_gate ? 0x223aaU : 0x22398U)
        && !returned.returned.original_execution_observed);
    test_deuteros_amiga_earth_city_input_gate(returned, memory);
    test_deuteros_amiga_earth_city_changed_display(returned, memory);
    test_deuteros_amiga_earth_city_dispatch(returned, memory);
    // Exercise selector continuation against the staged original hit map.
    // The test controls a released input on a private copy only.
    {
        auto selector_memory = memory;
        auto selector_entry = returned;
        selector_entry.input_gate = 1;
        const auto location = [](std::uint32_t address) {
            return NativeRuntimeLocation{NativeRuntimeAddressSpace::linear, std::nullopt, address};
        };
        assert(selector_memory.apply({"test-earth-city-selector-fixture", true, {
            {1, location(0x222be), MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 1},
            {2, location(0x1ffd4), MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 0},
            {3, location(0x1ffc8), MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 32},
            {4, location(0x1ffce), MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 72}
        }}).accepted);
        const auto gate = advance_deuteros_amiga_earth_city_input_gate(selector_entry, selector_memory);
        assert(gate.accepted && gate.boundary == DeuterosAmigaEarthCityInputBoundary::selector);
        auto hit = prior_hit;
        const auto first = hit.advance(hit.last_sequence() + 1U, 0x223f0, profile, stage,
            stage_destination, selector_memory);
        if (!first.accepted) throw std::runtime_error("Deuteros Earth City selector fixture: " + first.error);
        if (!first.outcome || first.outcome->selector_index != 7)
            throw std::runtime_error("Deuteros Earth City selector fixture index="
                + (first.outcome ? std::to_string(first.outcome->selector_index) : "missing"));
        const auto unchanged = hit.advance(hit.last_sequence() + 1U, 0x223f0, profile, stage,
            stage_destination, selector_memory);
        assert(unchanged.accepted && unchanged.outcome && !unchanged.outcome->selector_changed);
        test_deuteros_amiga_earth_city_selector_resume(gate, *unchanged.outcome, graphics, selector_memory);
        // A registered input.device supplies the release. Preserve the
        // existing selector sequence and keep all events on this private copy.
        DeuterosAmigaInputDeviceEonCompatibilityService device(gate.generation, registration);
        assert(device.open_device({0x1efb0, -0x1bc, 0x1edfc, 0x1eefa, 0, 0, 0x1efb4}).accepted);
        assert(device.add_handler({0x1f04e, -0x1ce, 0x1eefa, 9, 0x1ef48,
            0x1f056, 0x1ef40, 127, 0x1f052}).accepted);
        const auto table_offset = registration.callback_source_table_address - stage_destination;
        const auto table = stage.subspan(table_offset, registration.callback_source_table_byte_count);
        const DeuterosAmigaInputDeviceEonHostEvent release{
            DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_up, 0, 1, 0, 32, 72, false};
        const auto input = device.submit_host_event(release, table, selector_memory);
        if (!input.accepted) throw std::runtime_error("Deuteros Earth City fixture release: " + input.error);
        test_deuteros_amiga_earth_city_released_selector(gate, input, hit, profile,
            stage, stage_destination, selector_memory);
    }
    // Exercise the alternate News branch from the same owned post-action
    // state. All effects remain on a private copy of the real-media fixture.
    {
        auto news_memory = memory;
        // The selected stream is copied from the verified language workspace.
        // The unselected title-stage bytes at this address are different.
        const auto workspace = original_disk.bytes(0x15c80, 0x2880);
        assert(to_hex(sha256(workspace)) == "b6885b91b1d9b55a7ad3484afc1ab655b9efe49a74a72d55f2edb86be9065626");
        const auto selected_stream = workspace.subspan(0x1d1a4 - 0x1c482, 14);
        assert(to_hex(sha256(selected_stream)) == "0759c155d502195c74bef8b0ab33f630d38fbcd5b94fb9e5e6a63e36068d007f");
        const auto old_stream = news_memory.read_linear_range(0x1d1a4, 14);
        assert(old_stream && (to_hex(sha256(*old_stream)) == "7dca3d88e52ea1d2f1522d7565510fa15013c88a6ebe2e02d233ef37b1f563d2"
            || to_hex(sha256(*old_stream)) == "0759c155d502195c74bef8b0ab33f630d38fbcd5b94fb9e5e6a63e36068d007f"));
        NativeRuntimeEffectBatch selected_transfer{"test-news-selected-stream", true, {}};
        for (std::size_t i = 0; i < selected_stream.size(); ++i)
            selected_transfer.effects.push_back({i + 1U,
                {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1d1a4U + static_cast<std::uint32_t>(i)},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, selected_stream[i]});
        assert(news_memory.apply(selected_transfer).accepted);
        // This fixture starts with the raw title stage. Materialize the two
        // bounded views of the selected workspace that the real title load
        // owns before the packed-text decoder reads them.
        const auto packed_source = workspace.subspan(0x1e9da - 0x1c482, 4);
        assert(to_hex(sha256(packed_source)) == "77e283c1c169fccaa266bb776f02f20f277782330ed2ed01d290b521c071b7be");
        const auto prior_packed = news_memory.read_linear_range(0x1e9da, 4);
        assert(prior_packed && (to_hex(sha256(*prior_packed)) == "bd4971c53e6d56e2f85e7147bb6d02360c0b018d6862a6e46c2c787ba273c0d5"
            || to_hex(sha256(*prior_packed)) == "77e283c1c169fccaa266bb776f02f20f277782330ed2ed01d290b521c071b7be"));
        const auto prior_buffer = news_memory.read_linear_range(0x2ba98, 4);
        assert(!prior_buffer || to_hex(sha256(*prior_buffer)) == "df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119"
            || to_hex(sha256(*prior_buffer)) == "77e283c1c169fccaa266bb776f02f20f277782330ed2ed01d290b521c071b7be");
        NativeRuntimeEffectBatch packed_workspace{"test-news-selected-packed-workspace", true, {}};
        for (const auto address : {0x1e9daU, 0x2ba98U})
            for (std::size_t i = 0; i < packed_source.size(); ++i)
                packed_workspace.effects.push_back({packed_workspace.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::linear, std::nullopt, address + static_cast<std::uint32_t>(i)},
                    MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, packed_source[i]});
        assert(news_memory.apply(packed_workspace).accepted);
        // The title language copy also owns the label table and text.
        // Its old source view is subsequently cleared by $396bc.
        NativeRuntimeEffectBatch label_workspace{"test-news-selected-label-workspace", true, {}};
        const auto stage_selected = [&](std::uint32_t destination, std::size_t offset, std::size_t size,
                                        std::string_view raw_hash, std::string_view selected_hash) {
            const auto selected = workspace.subspan(offset - 0x1c482U, size);
            assert(to_hex(sha256(selected)) == selected_hash);
            const auto old = news_memory.read_linear_range(destination, size);
            assert(old && (to_hex(sha256(*old)) == raw_hash || to_hex(sha256(*old)) == selected_hash));
            for (std::size_t i = 0; i < size; ++i)
                label_workspace.effects.push_back({label_workspace.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::linear, std::nullopt, destination + static_cast<std::uint32_t>(i)},
                    MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, selected[i]});
        };
        stage_selected(0x1c662, 0x1c662, 6,
            "ea87030e0462e40ca6a4620da84b4cf3e0297aa7814e8b33c02f64019d684c11",
            "2d4f0cda0b378b8725df322b21615ce7d76e99452ad56b2e2063c3bc8631f4de");
        stage_selected(0x1d796, 0x1d796, 22,
            "00e1715145875ec5140c85cca5e0cd05f798fd661965912061a4b1edbc51712a",
            "c54c49baf39d5c3c354835dfab673cbda7c2217c2c0322b82a8703f785ab01b0");
        stage_selected(0x2a854, 0x1d796, 22,
            "6a4875ddaceaa91fb3369f0f6d962f77442daf1b1d97733457d12bcabdf79441",
            "c54c49baf39d5c3c354835dfab673cbda7c2217c2c0322b82a8703f785ab01b0");
        assert(news_memory.apply(label_workspace).accepted);
        auto entry = returned;
        entry.input_gate = 1;
        const auto location = [](std::uint32_t address) {
            return NativeRuntimeLocation{NativeRuntimeAddressSpace::linear, std::nullopt, address};
        };
        assert(news_memory.apply({"test-news-selector-fixture", true, {
            {1, location(0x222be), MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 1},
            {2, location(0x1ffd4), MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 0},
            {3, location(0x1ffc8), MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 64},
            {4, location(0x1ffce), MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 56}
        }}).accepted);
        const auto gate = advance_deuteros_amiga_earth_city_input_gate(entry, news_memory);
        assert(gate.accepted && gate.boundary == DeuterosAmigaEarthCityInputBoundary::selector);
        auto hit = prior_hit;
        const auto selection = hit.advance(hit.last_sequence() + 1U, 0x223f0, profile, stage,
            stage_destination, news_memory);
        if (!selection.accepted || !selection.outcome)
            throw std::runtime_error("Deuteros News fixture selector: " + selection.error);
        assert(selection.outcome->selector_identity == 31 && selection.outcome->selector_index == 6);
        const auto highlight = advance_deuteros_amiga_earth_city_hover_highlight(
            gate, *selection.outcome, graphics, news_memory);
        if (!highlight.accepted) throw std::runtime_error("Deuteros News fixture highlight: " + highlight.error);
        test_deuteros_amiga_news_bulletins_hover(highlight.checkpoint, *selection.outcome, graphics, news_memory);
        const auto text = advance_deuteros_amiga_news_bulletins_hover(
            highlight.checkpoint, *selection.outcome, graphics, news_memory);
        if (!text.accepted) throw std::runtime_error("Deuteros News fixture text: " + text.error);
        const auto dispatch = hit.advance_pre_dispatch(selection.outcome->sequence, *selection.outcome,
            profile, stage, stage_destination, news_memory);
        if (!dispatch.accepted || !dispatch.outcome)
            throw std::runtime_error("Deuteros News fixture dispatch: " + dispatch.error);
        test_deuteros_amiga_news_bulletins_action(*selection.outcome, *dispatch.outcome, news_memory);
        const auto action = advance_deuteros_amiga_news_bulletins_action(
            *selection.outcome, *dispatch.outcome, news_memory);
        if (!action.accepted) throw std::runtime_error("Deuteros News fixture action: " + action.error);
        test_deuteros_amiga_news_bulletins_draw(action, graphics, news_memory);
        const auto draw = advance_deuteros_amiga_news_bulletins_draw(action, graphics, news_memory);
        if (!draw.accepted) throw std::runtime_error("Deuteros News fixture draw: " + draw.error);
        test_deuteros_amiga_news_bulletins_panel(draw, graphics, news_memory);
        const auto panel = advance_deuteros_amiga_news_bulletins_panel(draw, graphics, news_memory);
        if (!panel.accepted) throw std::runtime_error("Deuteros News fixture panel: " + panel.error);
        test_deuteros_amiga_news_bulletins_palette(panel, graphics, news_memory);
        const auto palette = advance_deuteros_amiga_news_bulletins_palette(panel, graphics, news_memory);
        if (!palette.accepted) throw std::runtime_error("Deuteros News fixture palette: " + palette.error);
        test_deuteros_amiga_news_bulletins_selector(palette, graphics, news_memory);
        const auto selector = advance_deuteros_amiga_news_bulletins_selector(palette, graphics, news_memory);
        if (!selector.accepted) throw std::runtime_error("Deuteros News fixture selector: " + selector.error);
        test_deuteros_amiga_news_bulletins_descriptor(selector, graphics, news_memory);
        const auto descriptor = decode_deuteros_amiga_news_bulletins_descriptor(selector, graphics, news_memory);
        if (!descriptor.accepted) throw std::runtime_error("Deuteros News fixture descriptor: " + descriptor.error);
        test_deuteros_amiga_news_bulletins_copy_loop(selector, descriptor.checkpoint, graphics, news_memory);
        const auto copies = advance_deuteros_amiga_news_bulletins_copy_loop(
            selector, descriptor.checkpoint, graphics, news_memory);
        if (!copies.accepted) throw std::runtime_error("Deuteros News fixture copy: " + copies.error);
        test_deuteros_amiga_news_bulletins_return(selector, copies.checkpoint, graphics, news_memory, copy);
    }
    test_deuteros_amiga_news_mode_return(graphics, memory);
}
