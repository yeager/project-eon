#include "engine/millennium_dos_base_occupied_sprite.hpp"
#include "engine/millennium_dos_post_gx_index_setup_eon.hpp"
#include "engine/millennium_dos_post_gx_record_load_eon.hpp"
#include "engine/millennium_dos_base_occupied_mask.hpp"
#include <cassert>

// Original GX and executable with an explicitly owned caller fixture.
// The display conversion at $47c6 is outside this test.
void test_millennium_dos_base_occupied_gx(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> gx) {
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000;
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
             {0x48f5U, 140U}, {0x053aU, 32U}, {0x0574U, 34U}, {0x0596U, 20U}})
        for (unsigned i = 0; i < count; ++i) put(cs, start + i, game[start - 0x100U + i]);
    for (const auto& [at, value] : {std::pair{0x55aeU, 1U}, {0x105cU, 180U}, {0x105dU, 0U},
             {0xda05U, 4U}, {0x4368U, 4U}, {0x434cU, 0U}, {0x434dU, 0U},
             {0x434eU, 0U}, {0x434fU, 0x90U}, {0x4350U, 0U}, {0x4351U, 0U},
             {0x4352U, 0xd0U}, {0x4353U, 0x87U},
             {0x1046U, 0U}, {0x1047U, 0U}, {0x1048U, 0U}, {0x1049U, 0x60U},
             {0x1058U, 0U}, {0x1059U, 0U}, {0x105aU, 0U}, {0x105bU, 0x70U},
             {0x010aU, 0U}, {0x010bU, 0U}, {0x010cU, 0U}, {0x010dU, 0x80U},
             {0x010eU, 0U}, {0x010fU, 0U}, {0x0110U, 0U}, {0x0111U, 0x90U}})
        put(cs, at, static_cast<std::uint8_t>(value));
    for (unsigned i = 0; i < 12; ++i) put(0x6000, 0x8cU * 12U + i, gx[0x4bd3cU + 0x8cU * 12U + i]);
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint sequence;
    sequence.generation = 1; sequence.game_segment = cs; sequence.map_navigation = true;
    sequence.cx = 0x8528; sequence.base_occupied_phase = 1;
    sequence.next_instruction = 0x5b05; sequence.next_target = 0x44a6;
    sequence.ax = 0x8c; sequence.si = 0x594c; sequence.helper_segment = cs;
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
        && rendered.checkpoint.width == 14 && rendered.checkpoint.height == 12);
    assert(memory.apply(rendered.effects).accepted);
    const auto conversion = prepare_millennium_dos_base_occupied_conversion(game, memory, sequence, rendered.checkpoint);
    assert(conversion.accepted && conversion.checkpoint.next_instruction == 0x5b6c
        && conversion.checkpoint.next_target == 0x47c6 && memory.apply(conversion.effects).accepted);
    assert(!prepare_millennium_dos_base_occupied_conversion(game, memory, invalid, rendered.checkpoint).accepted);
    const auto masked = convert_millennium_dos_base_occupied_mask(game, memory, conversion.checkpoint, rendered.checkpoint);
    assert(masked.accepted && masked.checkpoint.base_occupied_phase == 3 && masked.checkpoint.ax == 0x1b
        && masked.checkpoint.next_instruction == 0x5b82 && masked.checkpoint.next_target == 0x124
        && masked.checkpoint.si == 0x5950 && memory.apply(masked.effects).accepted);
    for (unsigned col = 0; col < 14; ++col) {
        for (unsigned group = 0; group < 3; ++group) {
            unsigned expected = 0;
            for (unsigned i = 0; i < 4; ++i) {
                const auto pixel = memory.read_dos_owned_byte(0x8000, col * 12 + group * 4 + i);
                assert(pixel);
                if (!*pixel) expected |= 3U << (6U - 2U * i);
            }
            assert(memory.read_dos_owned_byte(0x87d0, col * 3 + group) == expected);
        }
    }
    auto wrong = conversion.checkpoint; wrong.base_occupied_phase = 1;
    assert(!convert_millennium_dos_base_occupied_mask(game, memory, wrong, rendered.checkpoint).accepted);
}
