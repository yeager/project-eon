#include "engine/millennium_dos_command_list_hit.hpp"
#include "engine/millennium_dos_command_icon_continuation.hpp"
#include "engine/millennium_dos_command_icon_conversion.hpp"
#include "data/zip_archive.hpp"

#include <cassert>
#include <filesystem>

int main(int argc, char** argv) {
    if (argc != 2 || !std::filesystem::exists(argv[1])) return 77;
    const auto game = eon::extract_verified_asset_by_sha256(argv[1],
        "e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123",
        "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57");
    assert(game);
    const auto gx = eon::extract_verified_asset_by_sha256(argv[1],
        "e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123",
        "4adf9991226deab4749ac07ad637851994f57d11f6dc45f3f5ce862b5bc34c2f");
    assert(gx);
    const auto gx_word = [&](std::size_t at) {
        return static_cast<unsigned>((*gx)[at] | (static_cast<unsigned>((*gx)[at + 1U]) << 8U));
    };
    for (const auto& [index, width, height] : {std::tuple{0x65U, 97U, 288U}, {0x71U, 167U, 320U}}) {
        const auto entry = 0x4bd3cU + index * 12U;
        const auto offset = gx_word(entry) | (gx_word(entry + 2U) << 16U);
        assert(offset + 28U <= gx->size() && (*gx)[offset + 4U] == 2);
        assert(gx_word(offset + 0x16U) == width && gx_word(offset + 0x18U) == height);
    }
    using namespace eon;
    constexpr std::uint16_t cs = 0x4000, pool = 0x6000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"command-list-hit-fixture", true, {}};
    const auto byte = [&](std::uint16_t seg, unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    const auto word = [&](std::uint16_t seg, unsigned at, std::uint16_t value) {
        byte(seg, at, static_cast<std::uint8_t>(value));
        byte(seg, at + 1U, static_cast<std::uint8_t>(value >> 8U));
    };
    for (const auto& [start, count] : {std::pair{0x5cb5U, 0x67U}, {0x75c8U, 0x2bU},
             {0x7610U, 0xd9U}, {0x09faU, 0x12U}, {0xaf50U, 0x18U}, {0x0bd7U, 8U},
             {0xae3aU, 0x4dU}, {0xaf71U, 0x15U}, {0x5b0fU, 0x10U}, {0x5b3aU, 0x4bU}, {0x5b94U, 1U},
             {0x55b0U + 0x5aU * 6U, 6U}})
        for (unsigned i = 0; i < count; ++i) byte(cs, start + i, (*game)[start - 0x100U + i]);
    word(cs, 0x0112, 4); word(cs, 0x0114, pool); byte(cs, 0x55ae, 0);
    word(cs, 0x010a, 0); word(cs, 0x010c, 0x7000);
    word(cs, 0x010e, 0); word(cs, 0x0110, 0x8000);
    word(cs, 0x4362, 97); word(cs, 0x4364, 288);
    byte(cs, 0xdb1c, 2); byte(cs, 0x75ae, 2); word(cs, 0x75ac, 0x31c7);
    byte(cs, 0x75a9, 0x47); byte(cs, 0xda13, 1); word(cs, 0x75aa, 0xaf50);
    byte(cs, 0x07d8, 0); byte(cs, 0xda3a, 0);
    for (unsigned i = 0; i < 2; ++i) {
        const unsigned row = 0x31c7U + 8U * i, object = 4U + 0x50U * i;
        for (unsigned j = 0; j < 4; ++j) byte(cs, row + j, (*game)[row - 0x100U + j]);
        byte(cs, row + 4U, i ? 0x47 : 0x43); byte(cs, row + 5U, static_cast<std::uint8_t>(i));
        word(cs, row + 6U, 0xaf50); word(cs, 0x8ce9U + 2U * i, static_cast<std::uint16_t>(object));
        byte(pool, object, i ? 6 : 2); byte(pool, object + 0x0eU, 8);
        byte(pool, object + 0x1aU, i ? 6 : 1);
    }
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = cs; prior.eon_owned = true;
    prior.map_navigation = true; prior.next_instruction = 0x76e8; prior.next_target = 0xaf50; prior.cx = 0xaf50;
    const auto select = [&] { return finish_millennium_dos_command_list_selection(*game, memory, prior); };
    const auto hit = select();
    assert(hit.accepted && hit.checkpoint.ax == 0x54 && hit.checkpoint.next_instruction == 0xaf6e);
    assert(hit.checkpoint.next_target == 0x4e80 && hit.checkpoint.map_navigation);
    prior.map_navigation = false; assert(!select().accepted);
    prior.map_navigation = true; prior.map_hover_phase = 1; assert(!select().accepted);
    prior.map_hover_phase = 0;
    auto damaged = *game; damaged[0] ^= 1U;
    assert(!finish_millennium_dos_command_list_selection(damaged, memory, prior).accepted);
    NativeRuntimeEffectBatch corrupt{"corrupt-selection", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0x8ceb}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::little_endian, 4}}};
    assert(memory.apply(corrupt).accepted); assert(!select().accepted);
    corrupt.id = "restore-selection";
    corrupt.effects[0].value = 0x54; assert(memory.apply(corrupt).accepted);
    assert(memory.apply(hit.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0xda2a) == 0x54);
    assert(memory.read_dos_owned_byte(cs, 0xda3a) == 1);
    auto icon = hit.checkpoint;
    icon.next_instruction = 0xae40; icon.next_target = 0x5b1f; icon.ax = 0x71;
    MillenniumDosPostGxEgaReturnCheckpoint returned;
    returned.generation = 1; returned.game_segment = cs;
    returned.ax = returned.previous_value = 3; returned.next_instruction = 0x5b94;
    const auto category = begin_millennium_dos_command_icon_continuation(*game, icon, returned, memory);
    assert(category.accepted && category.object == 0x54 && category.selector == 0);
    assert(category.checkpoint.next_instruction == 0xae75 && category.checkpoint.ax == 0x65);
    auto changed = returned; changed.value_changed = true;
    assert(!finish_millennium_dos_command_icon_category_base(*game, category, changed, memory).accepted);
    const auto base = finish_millennium_dos_command_icon_category_base(*game, category, returned, memory);
    assert(base.accepted && base.checkpoint.next_instruction == 0xae84 && base.checkpoint.next_target == 0x5b0f);
    assert(base.checkpoint.ax == 0x5a);
    const auto conversion = begin_millennium_dos_command_icon_conversion(*game, base, memory);
    assert(conversion.accepted && conversion.checkpoint.command_icon_phase == 3);
    assert(memory.apply(conversion.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0x55ae) == 1);
    assert(!begin_millennium_dos_command_icon_conversion(*game, base, memory).accepted);
    MillenniumDosPostGxRecordRenderCheckpoint render;
    render.generation = 1; render.game_segment = cs; render.index = 0x5a;
    render.decoded_segment = 0x7000; render.planar_segment = 0x8000;
    render.width = 97; render.height = 288;
    auto invalid_render = render; ++invalid_render.index;
    assert(!prepare_millennium_dos_command_icon_conversion(*game, conversion, invalid_render, memory).accepted);
    const auto prepared = prepare_millennium_dos_command_icon_conversion(*game, conversion, render, memory);
    assert(prepared.accepted && prepared.checkpoint.next_target == 0x47c6);
    assert(memory.apply(prepared.effects).accepted);
    assert(memory.read_dos_owned_byte(cs, 0x4109) == 1);
    assert(memory.read_dos_owned_byte(cs, 0x4348) == 97);
    NativeRuntimeEffectBatch change_category{"change-category", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, pool, 0x62}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::little_endian, 0x20}}};
    assert(memory.apply(change_category).accepted);
    assert(!finish_millennium_dos_command_icon_category_base(*game, category, returned, memory).accepted);
    const auto high = begin_millennium_dos_command_icon_continuation(*game, icon, returned, memory);
    assert(high.accepted && high.selector == 0x18);
    const auto clamped = finish_millennium_dos_command_icon_category_base(*game, high, returned, memory);
    assert(clamped.accepted && clamped.checkpoint.ax == 0x63);
}
