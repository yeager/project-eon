#include "engine/millennium_dos_f5_inner_stream.hpp"

#include <cassert>

void test_millennium_dos_f5_inner_text(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> text,
    std::span<const std::uint8_t> video) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, bs = 0x5000, ts = 0x6000, vs = 0x7000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-f5-inner-text", true, {}};
    const auto put = [&](std::uint16_t seg, unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0xbecdU, 0x2dU}, {0x0682U, 0x24U},
             {0x05e1U, 0x16U}, {0x0741U, 0x3dU}, {0x077eU, 0x3fU}, {0x0131U, 13U},
             {0xd0c9U, 0x3bU}, {0x0124U, 13U}, {0x073cU, 5U}, {0x04efU, 0x2aU},
             {0xbefaU, 0x14U}, {0xbce0U, 0x14U}, {0x05f7U, 0x5cU}, {0x06c3U, 0x18U}, {0xbf13U, 9U}})
        for (unsigned i = 0; i < count; ++i) put(cs, start + i, game[start - 0x100U + i]);
    for (unsigned i = 0; i < bank.size(); ++i) put(bs, i, bank[i]);
    for (unsigned i = 0; i < text.size(); ++i) put(ts, i, text[i]);
    for (unsigned i = 0; i < video.size(); ++i) put(vs, i, video[i]);
    put(cs, 0x0116, 0); put(cs, 0x0117, 0x50); put(cs, 0xda05, 4); put(cs, 0x0121, 1);
    // Controlled dynamic pointer to an admitted source range. This does not
    // assert that the live bulletin chooses this range.
    put(cs, 0xda3d, 0x0f); put(cs, 0xda3e, 0x1c);
    put(cs, 0xda3f, 0); put(cs, 0xda40, 0); put(cs, 0xda42, 0x81);
    put(0, 0x024c, 0); put(0, 0x024d, 0); put(0, 0x024e, 0); put(0, 0x024f, 0x60);
    put(0, 0x0244, 0); put(0, 0x0245, 0); put(0, 0x0246, 0); put(0, 0x0247, 0x70);
    assert(memory.apply(setup).accepted);
    std::vector<AdmittedGameText> admitted;
    for (const auto& d : game_text_definitions()) {
        if (d.id == "millennium.dos.f5.special-bulletin" || d.id == "millennium.dos.f5.research-complete"
            || d.id == "millennium.dos.f5.colony-commander-reports" || d.id == "millennium.dos.f5.space-continue") {
            assert(verify_game_text_source(d, bank));
            admitted.push_back({std::string(d.id), std::string(d.original_text), std::string(d.canonical_english),
                std::string(d.source_leaf), std::string(d.source_sha256), d.source_offset, d.source_size, "en"});
        }
    }
    assert(admitted.size() == 4);
    MillenniumDosPostGxSequenceCheckpoint seq;
    seq.generation = 1; seq.game_segment = cs; seq.map_navigation = seq.map_function_five = true;
    seq.next_instruction = 0xbecd; seq.next_target = 0x0682;
    const auto line = plan_millennium_dos_f5_inner_text(game, bank, seq, memory, admitted, true);
    assert(line.accepted && line.offset == 0x1dc9 && line.position == 0x0502);
    const auto prep = prepare_millennium_dos_f5_inner_line(game, bank, text, seq, memory, admitted, ts, true);
    assert(prep.accepted && memory.apply(prep.effects).accepted);
    MillenniumDosVirtualVgaEonCheckpoint vga;
    vga.generation = 1; vga.function_zero_complete = true; vga.current_mode = 0x0e;
    vga.ega_mode_graphics_controller_known_mask = 0x13a;
    vga.ega_mode_graphics_controller_registers[8] = 0xff;
    const auto glyph = draw_millennium_dos_f5_inner_glyph(game, bank, text, video, seq, memory, vga, line, ts, vs, 0);
    assert(glyph.accepted && glyph.next_glyph == 1 && !glyph.ports.empty());
    assert(memory.apply(glyph.effects).accepted);
    assert(!memory.read_dos_owned_byte(cs, 0xd0c7));
    assert(memory.read_dos_owned_byte(ts, 0x20) == 0x86);
    assert(memory.read_dos_owned_byte(ts, 0x21) == 0x0c);
    assert(!draw_millennium_dos_f5_inner_glyph(game, bank, text, video, seq, memory, vga, line, ts, vs, 0).accepted);
    for (unsigned i = 1; i < line.text.source_size; ++i) {
        const auto g = draw_millennium_dos_f5_inner_glyph(game, bank, text, video, seq, memory, vga, line, ts, vs, i);
        assert(g.accepted && memory.apply(g.effects).accepted);
    }
    assert(!finish_millennium_dos_f5_inner_line(game, bank, text, seq, memory, admitted, line, ts, 16).accepted);
    const auto heading_return = finish_millennium_dos_f5_inner_line(game, bank, text, seq, memory, admitted, line, ts, 17);
    assert(heading_return.accepted && heading_return.next_instruction == 0xbed3);
    assert(memory.apply(heading_return.effects).accepted);
    seq.next_instruction = heading_return.next_instruction; seq.next_target = 0;
    const auto position = position_millennium_dos_f5_inner_dynamic(game, seq, memory, text, ts);
    assert(position.step.accepted && position.step.checkpoint.next_instruction == 0xbee7);
    assert(memory.apply(position.step.effects).accepted);
    seq = position.step.checkpoint;
    const auto dynamic = plan_millennium_dos_f5_inner_text(game, bank, seq, memory, admitted, false);
    assert(dynamic.accepted && dynamic.offset == 7183 && dynamic.position == 0x0602);
    const auto dynamic_prep = prepare_millennium_dos_f5_inner_line(game, bank, text, seq, memory, admitted, ts, false);
    assert(dynamic_prep.accepted && memory.apply(dynamic_prep.effects).accepted);
    for (unsigned i = 0; i < dynamic.text.source_size; ++i) {
        const auto g = draw_millennium_dos_f5_inner_glyph(game, bank, text, video, seq, memory, vga, dynamic, ts, vs, i);
        assert(g.accepted && memory.apply(g.effects).accepted);
    }
    const auto dynamic_return = finish_millennium_dos_f5_inner_line(game, bank, text, seq, memory, admitted,
        dynamic, ts, static_cast<unsigned>(dynamic.text.source_size));
    assert(dynamic_return.accepted && dynamic_return.next_instruction == 0xbeea);
    assert(memory.apply(dynamic_return.effects).accepted);
    seq.next_instruction = dynamic_return.next_instruction; seq.next_target = 0;
    const auto lookup = resolve_millennium_dos_f5_inner_next_stream(game, bank, seq, memory, 1);
    assert(lookup.step.accepted && lookup.stream_index == 0x161 && lookup.stream_offset == 0x1ddd);
    assert(!resolve_millennium_dos_f5_inner_next_stream(game, bank, seq, memory, 0x81).step.accepted);
    seq.next_instruction = 0xbee7; seq.next_target = 0x0682;
    assert(!plan_millennium_dos_f5_inner_text(game, bank, seq, memory, admitted, false).accepted);

    // Controlled selector zero exercises the original title controls and
    // consecutive NUL-separated rows without inventing a live selection.
    NativeRuntimeEffectBatch selector{"test-f5-selector-zero", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0xda42},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0x80}}};
    assert(memory.apply(selector).accepted);
    seq.next_instruction = 0xbeea; seq.next_target = 0;
    const auto zero = resolve_millennium_dos_f5_inner_next_stream(game, bank, seq, memory, 0);
    assert(zero.step.accepted && zero.stream_index == 0x160);
    auto stream = begin_millennium_dos_f5_inner_stream(game, bank, zero.step.checkpoint, memory, zero.stream_index);
    assert(stream.step.accepted && !stream.complete && memory.apply(stream.step.effects).accepted);
    seq = stream.step.checkpoint;
    bool ended = false;
    for (unsigned i = 0; i < 32 && !ended; ++i) {
        const auto step = step_millennium_dos_f5_inner_stream(game, bank, text, video, seq, memory, vga,
            ts, vs, zero.stream_index, admitted);
        assert(step.step.accepted && memory.apply(step.step.effects).accepted);
        seq = step.step.checkpoint; ended = step.complete;
    }
    assert(ended && seq.next_instruction == 0xbf03 && seq.si == 0x1ddd);
    const auto row = advance_millennium_dos_f5_inner_row(game, seq, memory, text, ts);
    assert(row.step.accepted && row.step.checkpoint.dx == 0x0702 && memory.apply(row.step.effects).accepted);
    stream = begin_millennium_dos_f5_inner_stream(game, bank, row.step.checkpoint, memory, zero.stream_index);
    assert(stream.step.accepted && memory.apply(stream.step.effects).accepted);
    const auto first_row = step_millennium_dos_f5_inner_stream(game, bank, text, video, stream.step.checkpoint,
        memory, vga, ts, vs, zero.stream_index, admitted);
    assert(first_row.step.accepted && first_row.text && first_row.text->id == "millennium.dos.f5.colony-commander-reports");
    assert(!step_millennium_dos_f5_inner_stream(game, bank, text, video, stream.step.checkpoint, memory, vga,
        ts, vs, zero.stream_index, {}).step.accepted);
    seq.next_instruction = 0xbf16; seq.next_target = 0x0682; seq.ax = 0x015e;
    const auto prompt = begin_millennium_dos_f5_inner_prompt(game, bank, seq, memory);
    assert(prompt.step.accepted && memory.apply(prompt.step.effects).accepted);
    const auto colour = step_millennium_dos_f5_inner_stream(game, bank, text, video, prompt.step.checkpoint,
        memory, vga, ts, vs, 0x15e, admitted);
    assert(colour.step.accepted && memory.apply(colour.step.effects).accepted);
    const auto prompt_glyph = step_millennium_dos_f5_inner_stream(game, bank, text, video, colour.step.checkpoint,
        memory, vga, ts, vs, 0x15e, admitted);
    assert(prompt_glyph.step.accepted && prompt_glyph.text && prompt_glyph.text->id == "millennium.dos.f5.space-continue");
}
