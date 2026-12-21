#include "engine/millennium_dos_base_occupied_sprite.hpp"
#include "engine/millennium_dos_post_gx_index_setup_eon.hpp"
#include "engine/millennium_dos_post_gx_record_load_eon.hpp"
#include "engine/millennium_dos_base_occupied_mask.hpp"
#include "engine/millennium_dos_base_occupied_aligned.hpp"
#include <cassert>

// Original GX and executable with an explicitly owned caller fixture.
// Both aligned and shifted $1b paths return to the slot loop.
void test_millennium_dos_base_occupied_aligned(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> gx, std::span<const std::uint8_t> driver) {
  for (const bool shifted : {false, true}) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
    const unsigned index_number = shifted ? 0x8cU : 0x8eU;
    const unsigned rows = shifted ? 14U : 9U, height = shifted ? 12U : 16U;
    const unsigned x = shifted ? 209U : 272U, y = shifted ? 46U : 106U;
    const unsigned groups = height / 4U, dest_groups = groups + (shifted ? 1U : 0U);
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"base-occupied-gx-source", true, {}};
    const auto put = [&](std::uint16_t seg, unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0x5a44U, 0x37U}, {0x5b04U, 0x0bU},
             {0x5b4eU, 0x47U}, {0x47c6U, 0x12fU}, {0x594aU, 6U},
             {0x5b1fU, 27U}, {0x44a6U, 0xe3U}, {0x4589U, 0x3eU}, {0x45ceU, 0x14cU},
             {0x48f5U, 140U}, {0x053aU, 32U}, {0x0574U, 34U}, {0x0596U, 20U},
             {0x0124U, 13U}, {0x859eU, 0x10U}, {0x5956U, 6U}, {0x5a3bU, 1U}})
        for (unsigned i = 0; i < count; ++i) put(cs, start + i, game[start - 0x100U + i]);
    for (const auto& [at, value] : {std::pair{0x55aeU, 1U}, {0x105cU, 180U}, {0x105dU, 0U},
             {0xda05U, 4U}, {0x4368U, 4U}, {0x434cU, 0U}, {0x434dU, 0U},
             {0x434eU, 0U}, {0x434fU, 0x90U}, {0x4350U, 0U}, {0x4351U, 0U},
             {0x4352U, 0xd0U}, {0x4353U, 0x87U}, {0x4354U, 0x48U}, {0x4355U, 0x43U},
             {0x4356U, 0U}, {0x4357U, 0x40U}, {0x4358U, 0U}, {0x435eU, 0U}, {0x435fU, 0U},
             {0x4360U, 0U}, {0x4361U, 0U}, {0x4109U, 0U}, {0x410aU, 0U}, {0x55acU, 0U}, {0x55adU, 0U},
             {0x0244U, 0U}, {0x0245U, 0U}, {0x0246U, 0U}, {0x0247U, 0x50U},
             {0x1046U, 0U}, {0x1047U, 0U}, {0x1048U, 0U}, {0x1049U, 0x60U},
             {0x1058U, 0U}, {0x1059U, 0U}, {0x105aU, 0U}, {0x105bU, 0x70U},
             {0x010aU, 0U}, {0x010bU, 0U}, {0x010cU, 0U}, {0x010dU, 0x80U},
             {0x010eU, 0U}, {0x010fU, 0U}, {0x0110U, 0U}, {0x0111U, 0x90U}})
        put(at >= 0x0244 && at <= 0x0247 ? 0 : cs, at, static_cast<std::uint8_t>(value));
    for (const auto& [start, count] : {std::pair{0U, 0x58U}, {0x0193U, 1U}, {0x027aU, 0x21U},
             {0x0678U, 0x1fU}, {0x0e9bU, 0x2feU}})
        for (unsigned i = 0; i < count; ++i) put(0x5000, start + i, driver[start + i]);
    for (unsigned i = 0; i < 12; ++i) put(0x6000, index_number * 12U + i, gx[0x4bd3cU + index_number * 12U + i]);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint sequence;
    sequence.generation = 1; sequence.game_segment = cs; sequence.map_navigation = true;
    sequence.cx = 0x8528; sequence.base_occupied_phase = 1;
    sequence.next_instruction = 0x5b05; sequence.next_target = 0x44a6;
    sequence.ax = index_number; sequence.si = shifted ? 0x594c : 0x5958; sequence.helper_segment = cs;
    const auto index = MillenniumDosPostGxIndexSetupEon::execute_sequence(game, sequence, memory);
    assert(index.accepted && index.checkpoint.base_direct && index.checkpoint.next_call == 0x5b05);
    auto invalid = sequence; invalid.base_occupied_phase = 0;
    assert(!MillenniumDosPostGxIndexSetupEon::execute_sequence(game, invalid, memory).accepted);
    MillenniumDosPostGxDirectoryEonCheckpoint directory;
    directory.generation = 1; directory.game_segment = cs; directory.buffer_segment = 0x6000;
    directory.entry_count = 180; directory.directory_offset = 0x4bd3c; directory.directory_bytes = 2160;
    const auto loaded = MillenniumDosPostGxRecordLoadEon::execute(game, gx, index.checkpoint, directory,
        0x7000, 0x1000, memory);
    assert(loaded.accepted && loaded.checkpoint.base_direct && memory.apply(loaded.effects).accepted);
    const auto rendered = MillenniumDosPostGxRecordRenderEon::execute(game, gx, loaded.checkpoint,
        0x8000, 0x1000, 0x9000, 0x0fa1, memory);
    assert(rendered.accepted && rendered.checkpoint.base_direct && rendered.checkpoint.next_address == 0x5b08
        && rendered.checkpoint.width == rows && rendered.checkpoint.height == height);
    assert(memory.apply(rendered.effects).accepted);
    const auto conversion = prepare_millennium_dos_base_occupied_conversion(game, memory, sequence, rendered.checkpoint);
    assert(conversion.accepted && conversion.checkpoint.next_instruction == 0x5b6c
        && conversion.checkpoint.next_target == 0x47c6 && memory.apply(conversion.effects).accepted);
    assert(!prepare_millennium_dos_base_occupied_conversion(game, memory, invalid, rendered.checkpoint).accepted);
    const auto masked = convert_millennium_dos_base_occupied_mask(game, memory, conversion.checkpoint, rendered.checkpoint);
    assert(masked.accepted && masked.checkpoint.base_occupied_phase == 3 && masked.checkpoint.ax == 0x1b
        && masked.checkpoint.next_instruction == 0x5b82 && masked.checkpoint.next_target == 0x124
        && masked.checkpoint.si == sequence.si + 4U && memory.apply(masked.effects).accepted);
    for (unsigned col = 0; col < rows; ++col) {
        for (unsigned group = 0; group < groups; ++group) {
            unsigned expected = 0;
            for (unsigned i = 0; i < 4; ++i) {
                const auto pixel = memory.read_dos_owned_byte(0x8000, col * height + group * 4 + i);
                assert(pixel);
                if (!*pixel) expected |= 3U << (6U - 2U * i);
            }
            assert(memory.read_dos_owned_byte(0x87d0, col * groups + group) == expected);
        }
    }
    auto wrong = conversion.checkpoint; wrong.base_occupied_phase = 1;
    assert(!convert_millennium_dos_base_occupied_mask(game, memory, wrong, rendered.checkpoint).accepted);
    NativeRuntimeEffectBatch screen{"aligned-screen-preimage", true, {}};
    for (unsigned p = 0; p < 4; ++p) for (unsigned row = 0; row < rows; ++row) for (unsigned col = 0; col < dest_groups; ++col)
        screen.effects.push_back({screen.effects.size() + 1U, {NativeRuntimeAddressSpace::ega_planar,
            static_cast<std::uint16_t>(p), (y + row) * 80U + x / 4U + col},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0x55});
    assert(memory.apply(screen).accepted);
    MillenniumDosVirtualVgaEonCheckpoint vga;
    vga.generation = 1; vga.function_zero_complete = true; vga.current_mode = 0x0e;
    vga.ega_mode_graphics_controller_known_mask = 0x122;
    vga.ega_mode_graphics_controller_registers[8] = 0xff;
    const auto drawn = draw_millennium_dos_base_occupied_aligned(game, driver, memory, vga, 0x5000,
        masked.checkpoint, rendered.checkpoint);
    assert(drawn.sequence.accepted && drawn.sequence.checkpoint.next_instruction == 0x85a5
        && drawn.sequence.checkpoint.dx == (shifted ? 0xa9 : 0xab)
        && drawn.sequence.checkpoint.remaining == (shifted ? 8 : 6)
        && drawn.ports.size() == (shifted ? 11 : 46) && memory.apply(drawn.sequence.effects).accepted);
    for (unsigned p = 0; p < 4; ++p) for (unsigned row = 0; row < rows; ++row) for (unsigned col = 0; col < dest_groups; ++col) {
        unsigned mask = 0xff, pixel = 0;
        for (unsigned pair = 0; pair < 4; ++pair) {
            const int src = static_cast<int>(col * 4U + pair) - static_cast<int>(x & 3U);
            if (src < 0 || static_cast<unsigned>(src) >= height) continue;
            const auto m = memory.read_dos_owned_byte(0x87d0, row * groups + static_cast<unsigned>(src) / 4U);
            const auto b = memory.read_dos_owned_byte(0x9000, p * rows * groups + row * groups + static_cast<unsigned>(src) / 4U);
            assert(m && b);
            const unsigned from = 6U - 2U * (static_cast<unsigned>(src) & 3U), to = 6U - 2U * pair;
            mask = (mask & ~(3U << to)) | (((*m >> from) & 3U) << to);
            pixel |= ((*b >> from) & 3U) << to;
        }
        assert(memory.read_byte({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(p),
            (y + row) * 80U + x / 4U + col}) == static_cast<std::uint8_t>((0x55U & mask) | pixel));
    }
    wrong = masked.checkpoint; wrong.ax = 6;
    assert(!draw_millennium_dos_base_occupied_aligned(game, driver, memory, vga, 0x5000,
        wrong, rendered.checkpoint).sequence.accepted);
  }
}
