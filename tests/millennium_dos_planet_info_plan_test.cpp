#include "engine/millennium_dos_planet_info_return.hpp"

#include <cassert>

void test_millennium_dos_planet_info_plan(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> gx) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, data = 0x8000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-planet-plan-source", true, {}};
    const auto put = [&](std::uint16_t segment, unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, segment, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0x76e8U, 2U}, {0x843cU, 0xc7U},
             {0x5b1fU, 0x76U}, {0x7c12U, 6U}, {0x068aU, 0x1cU}, {0x05f1U, 0x20U}, {0x0bd7U, 8U},
             {0x55f8U, 6U}})
        for (unsigned i = 0; i < count; ++i) put(cs, start + i, game[start - 0x100U + i]);
    for (unsigned i = 0; i < bank.size(); ++i) put(data, i, bank[i]);
    put(cs, 0x0116, 0); put(cs, 0x0117, 0x80);
    put(cs, 0xda05, 4); put(cs, 0xda20, 0xcc); put(cs, 0xda21, 0x12);
    put(cs, 0x12e5, 0); put(cs, 0x12d4, 1); put(cs, 0x12d5, 0);
    put(cs, 0x75a8, 1); put(cs, 0x75a6, 0x6f); put(cs, 0x75a7, 0x30);
    put(cs, 0x105c, 180); put(cs, 0x105d, 0);
    put(cs, 0x12cc, 2); put(cs, 0x12cd, 0); put(cs, 0x12ce, 0); put(cs, 0x12cf, 0);
    put(cs, 0x12d2, 0);
    put(cs, 0x07d8, 0); put(cs, 0xda1f, 0); put(cs, 0x75aa, 0x3c); put(cs, 0x75ab, 0x84);
    put(cs, 0x55ae, 0); put(cs, 0x55af, 0);
    put(cs, 0x4109, 3); put(cs, 0x410a, 0); put(cs, 0x55ac, 3); put(cs, 0x55ad, 0);
    put(cs, 0x4362, 167); put(cs, 0x4363, 0); put(cs, 0x4364, 0x40); put(cs, 0x4365, 1);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint sequence;
    sequence.generation = 1; sequence.game_segment = cs; sequence.eon_owned = true;
    sequence.next_instruction = 0x76e8;
    sequence.next_target = sequence.cx = 0x843c;
    const auto prefix = plan_millennium_dos_planet_info_gx(game, gx, memory, sequence);
    assert(prefix.accepted && prefix.requests.size() == 1 && prefix.requests[0].index == 0x0c
        && prefix.requests[0].call == 0x843f && prefix.boundary == 0x8471);
    const auto index = begin_millennium_dos_planet_gx(game, gx, memory, sequence);
    assert(index.accepted && index.checkpoint.index == 0x0c && index.checkpoint.scaled_offset == 0x48
        && index.checkpoint.next_call == 0x5b37);
    auto marked = sequence;
    marked.planet_text_phase = 7; marked.planet_label = 3; marked.planet_glyph = 9;
    marked.planet_drawn.fill(1); marked.planet_background[2] = {4, 5};
    reset_millennium_dos_planet_presentation(marked);
    assert(!marked.planet_text_phase && !marked.planet_label && !marked.planet_glyph);
    for (const auto drawn : marked.planet_drawn) assert(!drawn);
    for (const auto& background : marked.planet_background) assert(background.empty());
    marked.map_navigation = marked.map_planet_panel = true;
    marked.next_instruction = 0x843f; marked.next_target = 0x5b1f; marked.ax = 0x0c;
    assert(begin_millennium_dos_planet_gx(game, gx, memory, marked).accepted);
    marked.ax = 0x0b;
    assert(!begin_millennium_dos_planet_gx(game, gx, memory, marked).accepted);
    MillenniumDosPostGxRecordRenderCheckpoint render;
    render.generation = 1; render.game_segment = cs; render.index = 0x0c;
    render.width = 167; render.height = 320; render.plane_stride = 13360;
    const auto descriptor = resume_millennium_dos_planet_gx_descriptor(game, memory, index.checkpoint, render);
    assert(descriptor.accepted && descriptor.next_instruction == 0x5b4e);
    assert(memory.apply(descriptor.effects).accepted && memory.read_dos_owned_byte(cs, 0x4109) == 1);
    render.index = 0x0b;
    assert(!resume_millennium_dos_planet_gx_descriptor(game, memory, index.checkpoint, render).accepted);
    MillenniumDosPostGxEgaReturnCheckpoint ega;
    ega.generation = 1; ega.game_segment = cs; ega.ax = 1; ega.previous_value = 3;
    ega.value_changed = true; ega.next_instruction = 0xd52c;
    MillenniumDosPostGxFinalVideoReturnCheckpoint video;
    video.generation = 1; video.game_segment = cs; video.driver_segment = 0x7000;
    video.returned_ax = 0x34; video.next_address = 0xd52b;
    assert(!return_millennium_dos_planet_gx(game, marked, ega, memory, &video).accepted);
    marked.ax = 0x0c;
    assert(!return_millennium_dos_planet_gx(game, marked, ega, memory).accepted);
    const auto returned = return_millennium_dos_planet_gx(game, marked, ega, memory, &video);
    assert(returned.accepted && returned.checkpoint.next_instruction == 0x8471
        && returned.checkpoint.next_target == 0x0bd7 && memory.apply(returned.effects).accepted);
    const auto hidden = advance_millennium_dos_planet_cursor_return(game, returned.checkpoint, memory);
    assert(hidden.accepted && hidden.checkpoint.next_instruction == 0x8474 && !hidden.checkpoint.next_target);
    const auto text = begin_millennium_dos_planet_text(game, hidden.checkpoint, memory);
    assert(text.accepted && text.checkpoint.next_instruction == 0x8477
        && text.checkpoint.next_target == 0x068a && text.checkpoint.ax == 0xd0);
    ega.previous_value = 1; ega.value_changed = false; ega.next_instruction = 0x5b94;
    assert(return_millennium_dos_planet_gx(game, marked, ega, memory).accepted);
    setup = {"test-planet-plan-visible-cursor", true, {}};
    put(cs, 0x07d8, 1);
    assert(memory.apply(setup).accepted);
    assert(!advance_millennium_dos_planet_cursor_return(game, returned.checkpoint, memory).accepted);
    const auto numbers = plan_millennium_dos_planet_info_numbers(game, bank, memory, cs, data, 0x8477, 0x068a, 0xd0);
    assert(numbers.accepted && numbers.calls.size() == 10 && numbers.boundary == 0x84f6);
    using K = MillenniumDosPlanetInfoCallKind;
    assert(numbers.calls[0].kind == K::position && numbers.calls[0].argument == 0x140c);
    assert(numbers.calls[1].kind == K::digit && numbers.calls[1].argument == 1);
    assert(numbers.calls[3].kind == K::indexed_text && numbers.calls[3].argument == 0xe0);
    assert(numbers.calls[5].argument == 0x70 && numbers.calls[7].argument == 200
        && numbers.calls[9].argument == 1);
    setup = {"test-planet-plan-optional", true, {}};
    put(cs, 0x12d2, 1);
    assert(memory.apply(setup).accepted);
    const auto optional = plan_millennium_dos_planet_info_numbers(game, bank, memory, cs, data, 0x8477, 0x068a, 0xd0);
    assert(optional.accepted && optional.calls.size() == 11 && optional.calls.back().instruction == 0x84f3
        && optional.calls.back().argument == 0x15d);
    setup = {"test-planet-plan-extra-gx", true, {}};
    put(cs, 0x12d4, 2); put(cs, 0x07d8, 0);
    assert(memory.apply(setup).accepted);
    const auto extra = plan_millennium_dos_planet_info_gx(game, gx, memory, sequence);
    assert(extra.accepted && extra.requests.size() == 2 && extra.requests[1].index == 0x21
        && extra.requests[1].call == 0x845c);
    // The text helper deliberately rejects this still-unrendered multi-sprite branch.
    assert(!plan_millennium_dos_planet_info_numbers(game, bank, memory, cs, data, 0x8477, 0x068a, 0xd0).accepted);
    setup = {"test-planet-plan-overflow", true, {}};
    put(cs, 0x12d4, 149);
    assert(memory.apply(setup).accepted);
    assert(!plan_millennium_dos_planet_info_gx(game, gx, memory, sequence).accepted);
    sequence.next_target = 0x834e;
    assert(!plan_millennium_dos_planet_info_gx(game, gx, memory, sequence).accepted);
}
