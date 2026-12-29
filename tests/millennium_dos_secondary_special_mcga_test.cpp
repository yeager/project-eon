#include "engine/millennium_dos_secondary_special_mcga.hpp"

#include <cassert>
#include <map>

void test_millennium_dos_secondary_special_mcga(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> text, std::span<const std::uint8_t> video,
    std::span<const std::uint8_t> sound) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, ts = 0x6000, vs = 0x8000, saved = 0x9000;
    std::map<std::pair<std::uint16_t, unsigned>, std::uint8_t> bytes;
    const auto put = [&](std::uint16_t seg, unsigned at, std::uint8_t v) { bytes[{seg, at}] = v; };
    const auto word = [&](std::uint16_t seg, unsigned at, std::uint16_t v) {
        put(seg, at, static_cast<std::uint8_t>(v)); put(seg, at + 1U, static_cast<std::uint8_t>(v >> 8U));
    };
    for (const auto& [start, count] : {std::pair{0x830fU, 0x0dU}, {0x4a2aU, 12U},
             {0x4cd1U, 0x38U}, {0x4d28U, 0x44U}, {0x4e17U, 0x38U}, {0x06cfU, 0x0cU}, {0x04d8U, 0x17U},
             {0x0498U, 0x20U}, {0x0124U, 13U}, {0x8335U, 7U}, {0x832cU, 0x0fU},
             {0xd104U, 0x24U}, {0xd0c9U, 0x3bU}, {0xcfc7U, 0x16U}, {0xcf8fU, 0x10U}, {0x4bf7U, 0x70U},
             {0x0bd7U, 8U}, {0x4b70U, 0x1eU}, {0x4bbeU, 0x1fU}, {0x073cU, 0x42U}, {0x06dcU, 0x60U}})
        for (unsigned i = 0; i < count; ++i) put(cs, start + i, game[start - 0x100U + i]);
    for (unsigned i = 0; i < text.size(); ++i) put(ts, i, text[i]);
    for (unsigned i = 0; i < video.size(); ++i) put(vs, i, video[i]);
    constexpr std::uint16_t ss = 0x7000;
    for (unsigned i = 0; i < sound.size(); ++i) put(ss, i, sound[i]);
    put(ss, 0xcd, 0); put(vs, 0x1e5, 0);
    word(0, 0x0254, 0); word(0, 0x0256, ss);
    put(cs, 0x0121, 0); put(cs, 0x0122, 4); word(cs, 0xd0c7, 0x0106);
    word(0, 0x024c, 0); word(0, 0x024e, ts); word(0, 0x0244, 0); word(0, 0x0246, vs);
    word(cs, 0x0107, 0xa000); word(cs, 0x010a, 0); word(cs, 0x010c, saved);
    word(cs, 0x4d28, 7); word(cs, 0x4d2a, 15); put(cs, 0xda05, 1); put(cs, 0x07d8, 0);
    put(cs, 0x06db, 0);
    word(vs, 0xa0, 0); word(vs, 0xa2, 0xa000); word(vs, 0xa4, 0); word(vs, 0xa6, 0);
    word(vs, 0xa8, 199); word(vs, 0xaa, 319);
    for (unsigned i = 0; i < 0xbe00U; ++i) put(0xa000, 0x2d00U + i, static_cast<std::uint8_t>(i));
    NativeRuntimeEffectBatch setup{"secondary-special-mcga-fixture", true, {}};
    for (const auto& [location, value] : bytes)
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, location.first, location.second},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    NativeRuntimeMemory memory;
    assert(memory.apply(setup).accepted);
    MillenniumDosVirtualVgaEonCheckpoint vga;
    vga.generation = 1; vga.function_zero_complete = true; vga.current_mode = 0x13;
    MillenniumDosSecondarySpecialDialog dialog;
    dialog.accepted = true; dialog.screen_argument = 0x0e; dialog.screen_target = 0x4d2c;
    const auto save = save_millennium_dos_mcga_secondary_special_screen(game, memory, vga, 1, cs, dialog);
    assert(save.accepted && save.next_instruction == 0x4d33 && memory.apply(save.effects).accepted);
    assert(memory.read_dos_owned_byte(saved, 123) == 123);
    MillenniumDosPostGxSequenceCheckpoint sequence;
    sequence.generation = 1; sequence.game_segment = cs; sequence.eon_owned = true;
    sequence.map_navigation = true; sequence.secondary_special_active = true;
    sequence.next_instruction = 0x4d33; sequence.ax = 0x0e;
    const auto draw = draw_millennium_dos_mcga_secondary_special_rectangle(game, memory, vga, sequence, text, ts, video, vs);
    if (!draw.accepted) throw std::runtime_error(draw.error);
    assert(!draw.requires_vga_port_commit && draw.next_instruction == 0x8318);
    assert(memory.apply(draw.effects).accepted);
    assert(memory.read_dos_owned_byte(0xa000, 90U * 320U + 76U)
        == memory.read_dos_owned_byte(cs, 0x4cd9));
    assert(memory.read_dos_owned_byte(0xa000, 89U * 320U + 76U)
        == static_cast<std::uint8_t>(89U * 320U + 76U - 0x2d00U));
    const auto restore = restore_millennium_dos_mcga_secondary_special_screen(
        game, memory, vga, 1, cs, 0x8335, {saved, 0}, 1);
    assert(restore.accepted && restore.next_instruction == 0x8338 && memory.apply(restore.effects).accepted);
    assert(memory.read_dos_owned_byte(0xa000, 0x2d00U + 123U) == 123);
    MillenniumDosSecondarySpecialBranch sound_call;
    sound_call.accepted = true; sound_call.target = 0xd104; sound_call.ax = 0x0e;
    sound_call.next_instruction = 0x8332;
    assert(service_millennium_dos_secondary_special_sound(game, memory, 1, cs, sound_call,
        video, vs, sound, ss, vga));
    assert(!restore_millennium_dos_mcga_secondary_special_screen(
        game, memory, vga, 1, cs, 0x8335, {saved, 0}, 2).accepted);
    vga.current_mode = 0x0e;
    assert(!save_millennium_dos_mcga_secondary_special_screen(game, memory, vga, 1, cs, dialog).accepted);
}
