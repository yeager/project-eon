#include "engine/millennium_dos_bulletin_record_draw.hpp"

#include <cassert>

void test_millennium_dos_bulletin_record_draw(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> driver) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, bs = 0x6000, ds = 0x7000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-bulletin-record-draw", true, {}};
    const auto put = [&](std::uint16_t segment, unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, segment, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0xbe3cU, 0x73U}, {0x06c3U, 0x18U},
             {0x073cU, 0x42U}, {0x04efU, 0x4bU}, {0x0131U, 13U}, {0x05f7U, 27U}, {0x0666U, 28U}})
        for (unsigned i = 0; i < count; ++i) put(cs, start + i, game[start - 0x100U + i]);
    for (unsigned i = 0; i < driver.size(); ++i) put(ds, i, driver[i]);
    put(0, 0x024c, 0); put(0, 0x024d, 0); put(0, 0x024e, 0); put(0, 0x024f, 0x70);
    put(cs, 0xda05, 4); put(cs, 0xdad7, 1); put(cs, 0x05c8, 0);
    put(cs, 0x0116, 0); put(cs, 0x0117, 0x60);
    put(cs, 0xda46, 2); put(cs, 0xda47, 0);
    put(cs, 0xda4c, 0); put(cs, 0xda4d, 0);
    put(cs, 0xda48, 0xd6); put(cs, 0xda49, 5);
    put(cs, 0xda4a, 0x50); put(cs, 0xda4b, 1);
    put(bs, 0x2a0, bank[0x2a0]); put(bs, 0x2a1, bank[0x2a1]);
    put(bs, 0x2a2, bank[0x2a2]); put(bs, 0x2a3, bank[0x2a3]);
    put(bs, 0x2a6, bank[0x2a6]); put(bs, 0x2a7, bank[0x2a7]);
    for (unsigned i = 0; i <= 7; ++i) put(bs, 0x5d6U + i, bank[0x5d6U + i]);
    for (unsigned i = 0; i <= 18; ++i) put(bs, 0x1c0fU + i, bank[0x1c0fU + i]);
    for (unsigned i = 0; i <= 20; ++i) put(bs, 0x1c22U + i, bank[0x1c22U + i]);
    for (unsigned i = 0; i <= 19; ++i) put(bs, 0x1c4fU + i, bank[0x1c4fU + i]);
    assert(memory.apply(setup).accepted);
    std::vector<AdmittedGameText> tokens;
    for (const auto& d : game_text_definitions())
        if (d.id == "millennium.dos.research-project.grazer" || d.id == "millennium.dos.f5.research-complete"
            || d.id == "millennium.dos.f5.production-complete" || d.id == "millennium.dos.f5.colony-established")
            tokens.push_back({std::string(d.id), std::string(d.original_text), std::string(d.canonical_english),
                std::string(d.source_leaf), std::string(d.source_sha256), d.source_offset,
                d.source_size, std::string(d.source_language)});
    MillenniumDosPostGxSequenceCheckpoint seq;
    seq.generation = 1; seq.game_segment = cs; seq.map_navigation = true;
    MillenniumDosVirtualVgaEonCheckpoint vga;
    vga.generation = 1; vga.function_zero_complete = true; vga.current_mode = 0x0e;
    assert(!begin_millennium_dos_bulletin_record_draw(game, driver, seq, memory, vga, ds, {}, 0).step.accepted);
    const auto begin = begin_millennium_dos_bulletin_record_draw(game, driver, seq, memory, vga, ds, tokens, 0);
    assert(begin.step.accepted && begin.phase == MillenniumDosBulletinRecordPhase::name);
    assert(begin.step.checkpoint.helper_segment == bs && begin.step.checkpoint.helper_offset == 0x5d6);
    assert(memory.apply(begin.step.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0x011e) == 14);
    assert(memory.read_dos_owned_byte(ds, 0x20) == 4 && memory.read_dos_owned_byte(ds, 0x21) == 0x0f);
    auto invalid = begin.step.checkpoint;
    invalid.helper_segment = cs;
    assert(!advance_millennium_dos_bulletin_record_draw(game, driver, invalid, memory, vga, ds,
        tokens, 0, begin.phase).step.accepted);
    auto at_end = begin.step.checkpoint;
    const auto plan = plan_millennium_dos_bulletin_record(game, seq, memory, tokens, 0);
    assert(plan.name && plan.suffix);
    at_end.helper_offset = static_cast<std::uint16_t>(plan.name_offset + plan.name->source_size);
    NativeRuntimeEffectBatch cursor{"test-bulletin-name-end", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, ds, 0x0020}, MemoryTransferElementWidth::word,
        NativeRuntimeByteOrder::little_endian, static_cast<std::uint16_t>(0x0f04U + 2U * plan.name->source_size)}}};
    assert(memory.apply(cursor).accepted);
    const auto suffix = advance_millennium_dos_bulletin_record_draw(game, driver, at_end, memory,
        vga, ds, tokens, 0, MillenniumDosBulletinRecordPhase::name);
    assert(suffix.step.accepted && suffix.phase == MillenniumDosBulletinRecordPhase::suffix
        && suffix.step.checkpoint.ax == 0x150 && suffix.step.checkpoint.helper_offset == 0x1c0f);
    assert(memory.apply(suffix.step.effects).accepted);
    at_end = suffix.step.checkpoint;
    at_end.helper_offset = static_cast<std::uint16_t>(plan.suffix_offset + plan.suffix->source_size);
    cursor.id = "test-bulletin-suffix-end";
    cursor.effects[0].value = static_cast<std::uint16_t>(0x0f04U + 2U * (plan.name->source_size + plan.suffix->source_size));
    assert(memory.apply(cursor).accepted);
    const auto end = advance_millennium_dos_bulletin_record_draw(game, driver, at_end, memory,
        vga, ds, tokens, 0, MillenniumDosBulletinRecordPhase::suffix);
    assert(end.step.accepted && end.phase == MillenniumDosBulletinRecordPhase::complete
        && end.step.checkpoint.next_instruction == 0xbea0);
    cursor.id = "test-bulletin-production-style";
    cursor.effects[0].location = {NativeRuntimeAddressSpace::dos_segmented, cs, 0xda4a};
    cursor.effects[0].value = 0x151;
    assert(memory.apply(cursor).accepted);
    const auto production = plan_millennium_dos_bulletin_record(game, seq, memory, tokens, 0);
    assert(production.accepted && production.style == 0x151 && production.suffix_offset == 0x1c22
        && production.suffix->id == "millennium.dos.f5.production-complete");
    cursor.id = "test-bulletin-colony-style";
    cursor.effects[0].value = 0x153;
    assert(memory.apply(cursor).accepted);
    assert(!plan_millennium_dos_bulletin_record(game, seq, memory, tokens, 0).accepted);
    seq.map_function_five = true;
    const auto colony = plan_millennium_dos_bulletin_record(game, seq, memory, tokens, 0);
    assert(colony.accepted && colony.suffix_offset == 0x1c4f
        && colony.suffix->id == "millennium.dos.f5.colony-established");
    seq.map_function_five = false;
    const auto empty = begin_millennium_dos_bulletin_record_draw(game, driver, seq, memory, vga, ds, tokens, 1);
    assert(empty.step.accepted && empty.phase == MillenniumDosBulletinRecordPhase::complete
        && empty.step.checkpoint.next_instruction == 0xbea2);
    assert(memory.apply(empty.step.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0x011e) == 7);
    assert(memory.read_dos_owned_byte(ds, 0x20) == 0x84 && memory.read_dos_owned_byte(ds, 0x21) == 0x11);
}
