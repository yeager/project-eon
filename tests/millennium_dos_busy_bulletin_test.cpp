#include "engine/millennium_dos_f9_busy_bulletin.hpp"
#include "engine/millennium_dos_bulletin_record_plan.hpp"
#include "engine/millennium_dos_f5_bulletin_prefix.hpp"

#include <cassert>

// The caller supplies the original, in-place media. Only modeled runtime
// memory is populated; no original files are written.
void test_millennium_dos_busy_bulletin(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank) {
    using namespace eon;
    assert(game.size() == 54391);
    assert(to_hex(sha256(bank)) == "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d");
    constexpr std::uint16_t cs = 0x4000, bs = 0x6000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-busy-bulletin", true, {}};
    const auto put = [&](std::uint16_t segment, unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, segment, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0x73d2U, 0x3dU}, {0x4111U, 0x13U},
             {0x4193U, 0x17U}, {0xbe28U, 0x87U}, {0x0b9dU, 0x3aU},
             {0x0ae3U, 0x1aU}, {0x4bf7U, 0x70U}, {0xbeafU, 0x18U}, {0xd0c9U, 0x3bU}})
        for (unsigned i = 0; i < count; ++i) put(cs, start + i, game[start - 0x100U + i]);
    put(cs, 0xda05, 4); put(cs, 0xda41, 1); put(cs, 0xda42, 0x80); put(cs, 0xa19e, 1); put(cs, 0xa19f, 0);
    put(cs, 0x07f9, 0); put(cs, 0x07d9, 1);
    put(cs, 0x0116, 0); put(cs, 0x0117, 0x60);
    put(cs, 0x010a, 0); put(cs, 0x010b, 2); put(cs, 0x010c, 0); put(cs, 0x010d, 0x80);
    put(cs, 0xdad7, 1); put(cs, 0xda46, 2); put(cs, 0xda47, 0);
    put(cs, 0xda48, 0xd6); put(cs, 0xda49, 5);
    put(cs, 0xda4a, 0x50); put(cs, 0xda4b, 1);
    put(bs, 0x2a0, bank[0x2a0]); put(bs, 0x2a1, bank[0x2a1]);
    for (unsigned i = 0; i <= 7; ++i) put(bs, 0x5d6U + i, bank[0x5d6U + i]);
    for (unsigned i = 0; i <= 18; ++i) put(bs, 0x1c0fU + i, bank[0x1c0fU + i]);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint seq;
    seq.generation = 1; seq.game_segment = cs; seq.map_navigation = seq.map_function_nine = true;
    seq.next_instruction = 0x73d2;
    const auto begin = begin_millennium_dos_busy_bulletin(game, seq, memory);
    assert(begin.accepted && begin.checkpoint.next_instruction == 0x73f1
        && begin.checkpoint.next_target == 0xbe28 && begin.effects.effects.empty());
    const auto status = advance_millennium_dos_map_local_navigation(game, begin.checkpoint, memory, std::nullopt);
    assert(status.accepted && status.checkpoint.next_instruction == 0xbe2b && status.checkpoint.next_target == 0x52f9);
    auto panel_call = status.checkpoint;
    panel_call.next_target = 0xbeaf; // Test the post-status caller separately.
    const auto panel = advance_millennium_dos_f5_bulletin_panel(game, panel_call, memory);
    assert(panel.accepted && panel.checkpoint.next_instruction == 0xbe31
        && panel.checkpoint.next_target == 0x4d2c && panel.checkpoint.ax == 0x15);
    MillenniumDosF4EgaScreenSave saved;
    saved.accepted = saved.bulletin_panel = true;
    saved.next_instruction = 0x4d33;
    const auto rectangle = finish_millennium_dos_f5_rectangle(game, panel.checkpoint, memory, saved);
    assert(rectangle.accepted && rectangle.checkpoint.next_instruction == 0xbe39
        && rectangle.checkpoint.next_target == 0x0666 && rectangle.checkpoint.f5_saved_segment == 0x8000
        && rectangle.checkpoint.f5_saved_offset == 0x0200);
    auto detached = panel.checkpoint;
    detached.busy_bulletin_active = false;
    assert(!finish_millennium_dos_f5_rectangle(game, detached, memory, saved).accepted);
    seq.next_instruction = 0x73f4; seq.next_target = 0x0b9d;
    using P = MillenniumDosBusyBulletinWait;
    const auto held = advance_millennium_dos_busy_bulletin_wait(
        game, seq, memory, P::release_keypad, MillenniumDosMouseState{0, 0, 1});
    assert(held.accepted && held.wait == P::release_keypad);
    const auto released = advance_millennium_dos_busy_bulletin_wait(
        game, seq, memory, held.wait, MillenniumDosMouseState{0, 0, 2});
    assert(released.accepted && released.wait == P::press);
    const auto pressed = advance_millennium_dos_busy_bulletin_wait(
        game, seq, memory, released.wait, MillenniumDosMouseState{0, 0, 1});
    assert(pressed.accepted && pressed.wait == P::complete
        && pressed.checkpoint.next_instruction == 0x73fe && pressed.checkpoint.next_target == 0x0ae3);
    std::vector<AdmittedGameText> tokens;
    for (const auto& d : game_text_definitions())
        if (d.id == "millennium.dos.research-project.grazer" || d.id == "millennium.dos.f5.research-complete")
            tokens.push_back({std::string(d.id), std::string(d.original_text), std::string(d.canonical_english),
                std::string(d.source_leaf), std::string(d.source_sha256), d.source_offset,
                d.source_size, std::string(d.source_language)});
    const auto row = plan_millennium_dos_bulletin_record(game, seq, memory, tokens, 0);
    assert(row.accepted && !row.empty && row.name && row.suffix && row.name_offset == 0x5d6
        && row.suffix_offset == 0x1c0f && row.style == 0x150 && row.position == 0x0602 && row.colour == 14);
    assert(!plan_millennium_dos_bulletin_record(game, seq, memory, {}, 0).accepted);
}
