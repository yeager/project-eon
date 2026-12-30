#include <tuple>
#pragma once

#include "engine/deuteros_amiga_automatic_research_pending_shared_return_eon.hpp"
#include "engine/deuteros_amiga_automatic_research_training_caller_eon.hpp"
#include "engine/deuteros_amiga_automatic_named_research_eon.hpp"
#include "engine/deuteros_amiga_research_named_comparison_dispatch_eon.hpp"
#include <cassert>
#include <iostream>

namespace eon::test {
inline void check_deuteros_amiga_automatic_research_pending_shared_return(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    auto memory = original;
    NativeRuntimeEffectBatch setup{"automatic-research-fixture", true, {}};
    const auto put = [&setup](std::uint32_t at, Width width, std::uint32_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    put(0x22d34, Width::word, 5); put(0x19d24, Width::longword, 0x19dfc); put(0x19dfc, Width::word, 0);
    put(0x1f98e, Width::byte, 0); put(0x1f168, Width::longword, 0x50000);
    put(0x1f97c, Width::longword, 0x1c482); put(0x1f99c, Width::longword, 0x1f46e);
    put(0x1f9a0, Width::longword, 1); put(0x1c5da, Width::word, 0x0c33);
    for (unsigned x = 0; x < 8; ++x)
        for (unsigned row = 0; row < 8; ++row)
            for (unsigned plane = 0; plane < 4; ++plane)
                put(0x5186dU + x + row * 0x28U + plane * 0x1f40U, Width::byte, 0xff);
    assert(memory.apply(setup).accepted);
    DeuterosTurnPostQueueFlagsEon flags;
    flags.accepted = true; flags.stop_before_address = 0x23e28;
    const auto dispatch = advance_deuteros_turn_mode_dispatch(flags, memory);
    const auto entry = advance_deuteros_research_turn_mode_entry(dispatch, memory);
    DeuterosAmigaGraphicsEonCheckpoint display;
    display.generation = 1; display.display_base = 0x50000; display.display_byte_count = 0x7d00;
    {
        auto second_team = memory;
        using W = MemoryTransferElementWidth;
        NativeRuntimeEffectBatch fixture{"research-second-team", true, {}};
        const auto add = [&fixture](std::uint32_t at, W width, std::uint32_t value) {
            fixture.effects.push_back({fixture.effects.size()+1,
                {NativeRuntimeAddressSpace::linear,std::nullopt,at},width,
                NativeRuntimeByteOrder::big_endian,value});
        };
        add(0x19dfc,W::word,2); add(0x197ca,W::word,0xc103); add(0x197cc,W::byte,42);
        add(0x19dff,W::byte,0); add(0x19dfe,W::byte,0); add(0x19e01,W::byte,0);
        add(0x1c5da,W::word,0xc33); add(0x1f974,W::longword,0x5186d);
        add(0x1f970,W::longword,0x1f8ec); add(0x1f96c,W::longword,0x1f964);
        add(0x1f98c,W::byte,0); add(0x1f98e,W::byte,0); add(0x1fe54,W::byte,0);
        for (const auto offset : {0x186dU,0x19abU,0x1aedU})
            for (unsigned row=0; row<8; ++row)
                for (unsigned col=0; col<12; ++col)
                    for (unsigned plane=0; plane<4; ++plane)
                        add(0x50000U+offset+row*40U+col+plane*0x1f40U,W::byte,0);
        assert(second_team.apply(fixture).accepted);
        DeuterosAmigaResearchStatusZeroReturnEon zero;
        zero.accepted=zero.eon_applied=true; zero.generation=1; zero.selection_sequence=1;
        zero.stop_before_address=0x2530a; zero.descriptor=0x197ca; zero.cursor=0x5186d;
        auto wrong=zero;
        wrong.descriptor=0x197c2;
        const auto before=second_team.revision();
        assert(!advance_deuteros_research_named_team_status(wrong,display,second_team,"en",Translator{}).accepted
            && second_team.revision()==before);
        const auto named=advance_deuteros_research_named_team_status(zero,display,second_team,"en",Translator{});
        assert(named.accepted && named.team==2 && named.name_source==0x40ccc
            && named.localized[0].id=="deuteros.amiga.research.status-straker");
        auto detached=named;
        ++detached.comparison.selection_sequence;
        const auto revision=second_team.revision();
        assert(!advance_deuteros_named_research_comparison(detached,display,second_team,"en",Translator{}).accepted
            && second_team.revision()==revision);
        const auto dispatched=advance_deuteros_named_research_comparison(named,display,second_team,"en",Translator{});
        assert(dispatched.accepted && dispatched.stop_before_address==0x25372);
        auto changed_memory=second_team;
        assert(changed_memory.apply({"named-progress-change",true,{{1,
            {NativeRuntimeAddressSpace::linear,std::nullopt,0x19dfe},W::byte,
            NativeRuntimeByteOrder::big_endian,0}}}).accepted);
        assert(changed_memory.apply({"named-progress-old-cache",true,{{1,
            {NativeRuntimeAddressSpace::linear,std::nullopt,0x19e01},W::byte,
            NativeRuntimeByteOrder::big_endian,1}}}).accepted);
        assert(changed_memory.apply({"named-redraw-selection",true,{{1,
            {NativeRuntimeAddressSpace::linear,std::nullopt,0x19dff},W::byte,
            NativeRuntimeByteOrder::big_endian,0}}}).accepted);
        assert(changed_memory.apply({"named-redraw-cursor",true,{{1,
            {NativeRuntimeAddressSpace::linear,std::nullopt,0x1f974},W::longword,
            NativeRuntimeByteOrder::big_endian,0x5186d}}}).accepted);
        const auto changed=render_deuteros_research_named_team_status(
            1,2,0,0,display,changed_memory,"en",Translator{});
        if (!changed.accepted) std::cerr << changed.error << '\n';
        assert(changed.accepted && changed.comparison.path==DeuterosResearchAfterNonePath::restart_status);
        const auto changed_dispatch=advance_deuteros_named_research_comparison(
            changed,display,changed_memory,"en",Translator{});
        if (!changed_dispatch.accepted) std::cerr << changed_dispatch.error << '\n';
        assert(changed_dispatch.accepted && changed_dispatch.redraw && changed_dispatch.final_named
            && changed_dispatch.final_named->comparison.path==DeuterosResearchAfterNonePath::return_to_caller
            && changed_dispatch.stop_before_address==0x25372);
    }
    const auto position = advance_deuteros_research_turn_text_position(entry, display, memory);
    const auto color = advance_deuteros_research_turn_color(position, memory);
    const auto first = advance_deuteros_research_turn_first_glyph(entry, position, color, display, memory);
    assert(first.accepted);
    auto label = advance_deuteros_research_turn_glyph_continue(first, display, memory);
    for (unsigned i = 0; label.accepted && !label.terminated && i < 8; ++i)
        label = advance_deuteros_research_turn_glyph_continue(label, display, memory);
    assert(label.accepted && label.terminated);
    assert(memory.apply({"automatic-research-status", true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x19dfe}, Width::byte, NativeRuntimeByteOrder::big_endian, 1},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x19e01}, Width::byte, NativeRuntimeByteOrder::big_endian, 0}
    }}).accepted);
    const auto changed = advance_deuteros_research_turn_status_after_label(label, display, memory);
    assert(changed.accepted && changed.stop_before_address == 0x25298);
    NativeRuntimeEffectBatch bars{"automatic-research-bars", true, {}};
    const auto put_bar = [&bars](std::uint32_t at, std::uint32_t value) {
        bars.effects.push_back({bars.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, Width::byte,
            NativeRuntimeByteOrder::big_endian, value});
    };
    for (unsigned i = 0; i < 16; ++i) {
        const auto at = 0x19e54U + (i / 2U) * 0x28U + (i % 2U) * 0x280U;
        put_bar(at, i + 1U); put_bar(at + 2U, 0);
    }
    assert(memory.apply(bars).accepted);
    auto empty = memory;
    const auto none = advance_deuteros_research_turn_status_redraw(changed, empty);
    assert(none.accepted && none.bar == 16 && none.stop_before_address == 0x2529c);
    assert(empty.apply({"automatic-research-zero-selection", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x19dff}, Width::byte,
        NativeRuntimeByteOrder::big_endian, 0}}}).accepted);
    const auto completed = complete_deuteros_research_turn_status_redraw(none, display, empty, 1);
    assert(completed.accepted && completed.dispatch.stop_before_address == 0x252c6);
    auto marker = empty;
    assert(marker.apply({"automatic-research-marker-status", true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x19dfe}, Width::byte, NativeRuntimeByteOrder::big_endian, 2},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x19e01}, Width::byte, NativeRuntimeByteOrder::big_endian, 2}
    }}).accepted);
    const auto returned = advance_deuteros_amiga_automatic_research_zero_return(completed, display, empty);
    assert(returned.accepted && returned.stop_before_address == 0x23e40 && read(empty, 0x1f98c, 1) == 0);
    const auto pending = advance_deuteros_amiga_automatic_research_zero_return(completed, display, marker);
    assert(pending.accepted && pending.stop_before_address == 0x25374);
    DeuterosAmigaResearchTurnDeliveryEon delivery;
    delivery.accepted = true; delivery.generation = 1; delivery.pulse = 2; delivery.caller_event = 3;
    delivery.stop_before_address = 0x23cda;
    {
        DeuterosResearchTurnColorEon color;
        auto expired = delivery;
        expired.stop_before_address = 0x36498;
        const auto revision = empty.revision();
        assert(!advance_deuteros_amiga_automatic_named_research(
            entry, position, color, expired, display, empty).accepted);
        assert(empty.revision() == revision);
    }
    for (const auto& test : {std::tuple{0U,0U,1U,0x23f7eU}, std::tuple{0U,0U,0U,0x23fa0U},
                              std::tuple{0U,1U,1U,0x23fe0U}, std::tuple{1U,0U,1U,0x23fe0U}}) {
        auto branch = empty;
        const auto [busy, paused, input, stop] = test;
        assert(branch.apply({"shared-return-fixture", true, {
            {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20291}, Width::byte, NativeRuntimeByteOrder::big_endian, 0},
            {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x38cba}, Width::byte, NativeRuntimeByteOrder::big_endian, busy},
            {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1c396}, Width::byte, NativeRuntimeByteOrder::big_endian, paused},
            {4, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffd4}, Width::word, NativeRuntimeByteOrder::big_endian, input}
        }}).accepted);
        const auto shared = advance_deuteros_amiga_automatic_research_shared_return(returned, delivery, display, branch);
        assert(shared.accepted && shared.stop_before_address == stop);
        if (!busy) assert(read(branch, 0x202bc, 2) == 1);
    }
    auto blocked = empty;
    assert(blocked.apply({"shared-busy-service", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20291}, Width::byte,
        NativeRuntimeByteOrder::big_endian, 1}}}).accepted);
    const auto revision_before_block = blocked.revision();
    assert(!advance_deuteros_amiga_automatic_research_shared_return(returned, delivery, display, blocked).accepted
        && blocked.revision() == revision_before_block);
    auto expiry_memory = empty;
    NativeRuntimeEffectBatch expiry_setup{"automatic-shared-expiry-draw-fixture", true, {}};
    const auto put_expiry = [&expiry_setup](std::uint32_t at, Width width, std::uint32_t value) {
        expiry_setup.effects.push_back({expiry_setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    put_expiry(0x410d8, Width::longword, 0x50000); put_expiry(0x42086, Width::longword, 0x22748);
    put_expiry(0x20a28, Width::word, 0x35); put_expiry(0x20a2a, Width::word, 0x330);
    put_expiry(0x20291, Width::byte, 0); put_expiry(0x38cba, Width::byte, 0);
    put_expiry(0x1c396, Width::byte, 0); put_expiry(0x1ffd4, Width::word, 1);
    for (unsigned y = 0; y < 16; ++y)
        for (unsigned x = 0; x < 3; ++x)
            for (unsigned p = 0; p < 4; ++p)
                put_expiry(0x50783U + y * 0x28U + x + p * 0x1f40U, Width::byte, 0);
    assert(expiry_memory.apply(expiry_setup).accepted);
    DeuterosTurnExpiryGraphicsEon expiry_graphics;
    expiry_graphics.accepted = expiry_graphics.eon_applied = true;
    expiry_graphics.generation = 1; expiry_graphics.pulse = 2; expiry_graphics.caller_event = 3;
    expiry_graphics.stop_before_address = 0x41a68;
    expiry_graphics.draw_value = 0x35; expiry_graphics.draw_detail = 0x330;
    const auto draw = advance_deuteros_turn_expiry_draw(expiry_graphics, display, expiry_memory);
    assert(draw.accepted && draw.eon_copied && draw.stop_before_address == 0x23cd6);
    auto invalid_draw = draw; invalid_draw.copied_bytes = 0;
    const auto expiry_revision = expiry_memory.revision();
    assert(!advance_deuteros_amiga_automatic_research_shared_return(
        returned, invalid_draw, display, expiry_memory).accepted && expiry_memory.revision() == expiry_revision);
    for (unsigned numeric : {0U, 1U}) {
        auto pending_memory = expiry_memory;
        NativeRuntimeEffectBatch setup{"pending-shared-numeric", true, {}};
        const auto put = [&setup](std::uint32_t at, Width width, std::uint32_t value) {
            setup.effects.push_back({setup.effects.size() + 1U,
                {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
                NativeRuntimeByteOrder::big_endian, value});
        };
        put(0x20291, Width::byte, 1); put(0x137f6, Width::byte, numeric);
        put(0x1378e, Width::longword, 123456789); put(0x1f98e, Width::byte, 0);
        put(0x1f99c, Width::longword, 0x1f46e); put(0x1f9a0, Width::longword, 1);
        for (unsigned p = 0; p < 4; ++p)
            for (unsigned y = 0x1d00; y < 0x1f40; ++y)
                put(0x50000U + p * 0x1f40U + y, Width::byte, 0);
        assert(pending_memory.apply(setup).accepted);
        const auto pending_return = advance_deuteros_amiga_automatic_research_pending_shared_return(
            returned, draw, display, pending_memory);
        assert(pending_return.stop_before_address == 0x23f7e && read(pending_memory, 0x20291, 1) == 0);
    }
    auto invalid_pending = expiry_memory;
    const auto invalid_revision = invalid_pending.revision();
    assert(!advance_deuteros_amiga_automatic_research_pending_shared_return(
        returned, draw, display, invalid_pending).accepted && invalid_pending.revision() == invalid_revision);
    auto pending_delivery = delivery;
    auto fast = expiry_memory;
    assert(fast.apply({"pending-shared-delivery", true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20291}, Width::byte, NativeRuntimeByteOrder::big_endian, 1},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x137f6}, Width::byte, NativeRuntimeByteOrder::big_endian, 0}
    }}).accepted);
    const auto fast_revision = fast.revision();
    for (unsigned fault = 0; fault < 3; ++fault) {
        auto forged = pending_delivery;
        if (fault == 0) forged.accepted = false;
        if (fault == 1) forged.original_execution_observed = true;
        if (fault == 2) forged.stop_before_address = 0x23cd6;
        assert(!advance_deuteros_amiga_automatic_research_pending_shared_return(
            returned, forged, display, fast).accepted && fast.revision() == fast_revision);
    }
    for (unsigned fault = 0; fault < 5; ++fault) {
        auto forged = draw;
        if (fault == 0) forged.accepted = false;
        if (fault == 1) forged.eon_copied = false;
        if (fault == 2) forged.original_execution_observed = true;
        if (fault == 3) forged.stop_before_address = 0x23cda;
        if (fault == 4) forged.copied_bytes = 191;
        assert(!advance_deuteros_amiga_automatic_research_pending_shared_return(
            returned, forged, display, fast).accepted && fast.revision() == fast_revision);
    }
    // Model the already admitted first queue and its two genuine caller forms.
    DeuterosActiveTrainingQueueEon queue;
    queue.accepted = true; queue.generation = 1; queue.pulse = 2; queue.stop_before_address = 0x22f28;
    DeuterosAmigaTitleClockStatusEonResult clock;
    clock.accepted = clock.eon_applied = clock.period_wrapped = true;
    clock.generation = 1; clock.pulse = 2;
    DeuterosAmigaActionButtonEonCheckpoint button;
    button.eon_applied = true; button.generation = 1; button.host_event_count = 3;
    button.phase = DeuterosAmigaActionButtonPhase::waiting_release;
    button.stop_before_address = 0x23f96; button.input_word = 1;
    const auto caller = make_deuteros_research_training_caller(queue, clock, button);
    assert(caller.accepted);
    auto invalid_caller = caller; ++invalid_caller.queue.pulse;
    assert(!advance_deuteros_amiga_automatic_research_training_pending_shared_return(
        returned, invalid_caller, display, fast).accepted && fast.revision() == fast_revision);
    auto training_pending = fast;
    const auto training_shared = advance_deuteros_amiga_automatic_research_training_pending_shared_return(
        returned, caller, display, training_pending);
    assert(training_shared.accepted && training_shared.stop_before_address == 0x23f7e
        && read(training_pending, 0x20291, 1) == 0);
    DeuterosAmigaTimeButtonInitialCallEon initial;
    initial.accepted = initial.eon_applied = true; initial.generation = 1;
    initial.host_event_count = 2; initial.stop_before_address = 0x23ca8;
    const auto initial_caller = make_deuteros_research_training_caller(queue, initial);
    assert(initial_caller.accepted);
    auto initial_pending = fast;
    assert(advance_deuteros_amiga_automatic_research_training_pending_shared_return(
        returned, initial_caller, display, initial_pending).accepted);
    const auto fast_return = advance_deuteros_amiga_automatic_research_pending_shared_return(
        returned, pending_delivery, display, fast);
    assert(fast_return.accepted && fast_return.stop_before_address == 0x23f7e && read(fast, 0x20291, 1) == 0);
    auto unsupported = expiry_memory;
    assert(unsupported.apply({"pending-shared-unsupported-number", true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20291}, Width::byte, NativeRuntimeByteOrder::big_endian, 1},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x137f6}, Width::byte, NativeRuntimeByteOrder::big_endian, 1},
        {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1378e}, Width::longword, NativeRuntimeByteOrder::big_endian, 0}
    }}).accepted);
    const auto unsupported_revision = unsupported.revision();
    assert(!advance_deuteros_amiga_automatic_research_pending_shared_return(
        returned, draw, display, unsupported).accepted && unsupported.revision() == unsupported_revision);
    const auto expiry_return = advance_deuteros_amiga_automatic_research_shared_return(
        returned, draw, display, expiry_memory);
    assert(expiry_return.accepted && expiry_return.stop_before_address == 0x23f7e
        && read(expiry_memory, 0x202bc, 2) == 1);
    auto invalid = completed; invalid.execution_id = 0;
    const auto revision = empty.revision();
    assert(!advance_deuteros_amiga_automatic_research_zero_return(invalid, display, empty).accepted
        && empty.revision() == revision);
}
} // namespace eon::test
