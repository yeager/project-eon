#pragma once

#include "engine/millennium_dos_save_loader_transaction.hpp"
#include "engine/millennium_dos_save_load_return.hpp"
#include "engine/millennium_dos_save_state_projection.hpp"
#include "engine/millennium_dos_file_panel_session_headers.hpp"
#include <cassert>

namespace eon::test {
inline void check_millennium_dos_save_loader_source_crosscheck(std::span<const std::uint8_t> game) {
    NativeRuntimeMemory initial;
    NativeRuntimeEffectBatch seed{"save-loader-source-fixture", true, {}};
    const auto put = [&](std::uint16_t segment, unsigned at, std::uint8_t value) {
        seed.effects.push_back({seed.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, segment, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (unsigned i = 0; i < game.size(); ++i) {
        const unsigned at = i + 0x100U;
        auto value = game[i];
        if (at >= 0x112 && at < 0x116) value = std::array<std::uint8_t, 4>{0x20, 0, 0, 0x50}[at - 0x112];
        if (at == 0x2fb0 || at == 0x2fb1) value = at == 0x2fb0 ? 0x56 : 0;
        put(0x3000, at, value);
    }
    for (unsigned at = 0xda00; at < 0xdb54; ++at) put(0x3000, at, at == 0xda00 ? 7 : 0);
    for (unsigned i = 0; i < 0xa50; ++i) put(0x5000, 0x20 + i, 0);
    assert(initial.apply(seed).accepted);
    constexpr std::array<std::string_view, 4> expected{
        "525d357ff3e0f0c806921326c38ddf1b37a8dd8774cc1930b9615b41be1a781f",
        "429f9a32e06cd1f326ac60fc4b545d4b846bb2720b3912c1d3e6257b6248788c",
        "4a849abad379e04f9b74e978005fcb7222fcf2e3ddca5353fec5e092ed5aa54b",
        "245cfa46a0d61703520379db444315893df3ebb09e29091776e3e214f0f326b9"};
    constexpr std::array<std::string_view, 4> indexed{
        "3b8f24c0cfa19ef552c8362bd7a455864fc80bd3c78bbc4fc2c82c179ee586cf",
        "9c750180a6e361bba45b507d091917bfa70535105b384313e1a118b8305d233b",
        "5c8dba4c675b9a202aeaeeab5bcf38c7500998957f7897de37882b43fe23d11e",
        "3206e51fdd6f5f9e5fb380be630a1fcfa15873bd60f0e07dc57898d1ab36a5d0"};
    for (unsigned n = 0; n < expected.size(); ++n) {
        constexpr std::array<std::uint8_t, 4> flags{0, 4, 0x40, 0x44};
        std::vector<std::uint8_t> bytes(0x2542);
        for (unsigned i = 0; i < bytes.size(); ++i) bytes[i] = static_cast<std::uint8_t>(i * 37U + 11U);
        bytes[0] = 0x56; bytes[1] = 0; bytes[0x43] = flags[n];
        const MillenniumDosSaveSession save(bytes);
        auto memory = initial;
        assert(restore_millennium_dos_save_transaction(save, memory, 0x3000, game, {0x5000, 0x20, 7, true}));
        std::vector<std::uint8_t> state;
        const auto append = [&](std::uint16_t segment, unsigned start, unsigned size) {
            for (unsigned i = 0; i < size; ++i) {
                const auto value = memory.read_dos_owned_byte(segment, static_cast<std::uint16_t>(start + i));
                assert(value); state.push_back(*value);
            }
        };
        append(0x3000, 0x100, static_cast<unsigned>(game.size()));
        append(0x3000, 0xda00, 0x154);
        append(0x5000, 0x20, 0xa50);
        assert(to_hex(sha256(state)) == expected[n]);
        assert(rebuild_millennium_dos_save_load_indexes(memory, 0x3000, game));
        state.clear();
        append(0x3000, 0x100, static_cast<unsigned>(game.size()));
        append(0x3000, 0xda00, 0x154);
        append(0x5000, 0x20, 0xa50);
        assert(to_hex(sha256(state)) == indexed[n]);
    }
}

inline void check_millennium_dos_save_loader_transaction(std::span<const std::uint8_t> game,
    const MillenniumDosSaveSession& save) {
    check_millennium_dos_save_loader_source_crosscheck(game);
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch seed{"save-loader-transaction-fixture", true, {}};
    const auto put = [&](std::uint16_t segment, unsigned at, std::uint8_t value) {
        seed.effects.push_back({seed.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, segment, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (unsigned i = 0; i < game.size(); ++i) {
        const unsigned at = i + 0x100U;
        std::uint8_t value = game[i];
        if (at == 0x112) value = 0x20;
        if (at == 0x113 || at == 0x114) value = 0;
        if (at == 0x115) value = 0x50;
        if (at == 0xc91c) value ^= 0xff; // Fail after the earlier stages.
        put(0x3000, at, value);
    }
    for (unsigned at = 0xda00; at < 0xdb54; ++at)
        put(0x3000, at, at == 0xda00 ? 7 : 0);
    for (unsigned i = 0; i < 0xa50; ++i) put(0x5000, 0x20U + i, 0);
    assert(memory.apply(seed).accepted);
    auto list_memory = memory;
    MillenniumDosFilePanelSessionHeaders headers{};
    headers[1] = std::array<std::uint8_t, 4>{12, 4, 0x34, 0x12};
    headers[3] = std::array<std::uint8_t, 4>{32, 4, 0, 0};
    const auto list_before = list_memory.checksum();
    assert(!stage_millennium_dos_session_headers(list_memory, 0x3000, headers));
    assert(list_memory.checksum() == list_before);
    headers[3].reset();
    assert(stage_millennium_dos_session_headers(list_memory, 0x3000, headers));
    for (unsigned i = 0; i < 4; ++i)
        assert(list_memory.read_dos_owned_byte(0x3000, static_cast<std::uint16_t>(0xc646 + i))
            == (*headers[1])[i]);
    auto sparse_seed = seed;
    std::erase_if(sparse_seed.effects, [](const auto& effect) {
        return effect.location.segment == 0x5000
            || (effect.location.segment == 0x3000 && effect.location.offset >= 0xdb48);
    });
    for (std::size_t i = 0; i < sparse_seed.effects.size(); ++i) {
        auto& effect = sparse_seed.effects[i];
        effect.order = i + 1;
        if (effect.location.segment == 0x3000 && effect.location.offset == 0xc91c)
            effect.value = game[0xc91cU - 0x100U];
        if (effect.location.segment == 0x3000 && effect.location.offset == 0x112)
            effect.value = 0x10;
    }
    NativeRuntimeMemory sparse;
    assert(sparse.apply(sparse_seed).accepted);
    const auto sparse_before = sparse.checksum();
    const MillenniumDosSaveLoadInputs no_allocation{0x5000, 0x10, 7, true};
    assert(!restore_millennium_dos_save_transaction(save, sparse, 0x3000, game, no_allocation));
    assert(sparse.checksum() == sparse_before);
    MillenniumDosStartupMemoryEonCheckpoint allocation;
    allocation.generation = allocation.title_arena_after.generation = 1;
    allocation.process_segment = 0x3000;
    allocation.resize_matched_eon_process_block = true;
    allocation.small_allocation = MillenniumDosParagraphAllocation{1, 2, 0x5000, 0x00a6};
    allocation.title_arena_after.allocations = {
        {1, 1, 0x3000, 0x1000}, *allocation.small_allocation};
    auto with_allocation = no_allocation;
    with_allocation.startup_allocation = &allocation;
    allocation.small_allocation->paragraph_count--;
    assert(!restore_millennium_dos_save_transaction(save, sparse, 0x3000, game, with_allocation));
    assert(sparse.checksum() == sparse_before);
    allocation.small_allocation->paragraph_count++;
    assert(restore_millennium_dos_save_transaction(save, sparse, 0x3000, game, with_allocation));
    for (unsigned i = 0; i < 0xa50; ++i)
        assert(sparse.read_dos_owned_byte(0x5000, static_cast<std::uint16_t>(0x10 + i))
            == save.serialized_bytes()[0x14c + i]);
    for (unsigned i = 0; i < 12; ++i)
        assert(sparse.read_dos_owned_byte(0x3000, static_cast<std::uint16_t>(0xdb48 + i))
            == save.serialized_bytes()[0x21ef + i]);
    const MillenniumDosSaveLoadInputs inputs{0x5000, 0x20, 7, true};
    const auto initial = memory.checksum();
    assert(!restore_millennium_dos_save_transaction(save, memory, 0x3000, game, inputs));
    assert(memory.checksum() == initial);
    NativeRuntimeEffectBatch repair{"save-loader-transaction-repair", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, 0x3000, 0xc91c},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, game[0xc91cU - 0x100U]}}};
    assert(memory.apply(repair).accepted);
    const auto ready = memory.checksum();
    auto invalid = inputs;
    invalid.far_segment = 0x3000;
    assert(!restore_millennium_dos_save_transaction(save, memory, 0x3000, game, invalid));
    invalid = inputs;
    invalid.returned_close_handle.reset();
    assert(!restore_millennium_dos_save_transaction(save, memory, 0x3000, game, invalid));
    invalid = inputs;
    invalid.direction_flag_clear = false;
    assert(!restore_millennium_dos_save_transaction(save, memory, 0x3000, game, invalid));
    assert(memory.checksum() == ready);

    NativeRuntimeMemory reference = memory;
    assert(restore_millennium_dos_save_projection(save, reference, 0x3000, game));
    assert(restore_millennium_dos_save_loader_c8ce(save, reference, 0x3000, game));
    assert(restore_millennium_dos_save_loader_c8f2(save, reference, 0x3000, game, true));
    assert(restore_millennium_dos_save_loader_post_close(reference, 0x3000, game, 7));
    assert(restore_millennium_dos_save_transaction(save, memory, 0x3000, game, inputs));
    const auto expected = capture_millennium_dos_save_projection(save, reference, 0x3000, game);
    const auto actual = capture_millennium_dos_save_projection(save, memory, 0x3000, game);
    assert(expected && actual && *expected == *actual);
    for (unsigned i = 0; i < 0x98; ++i)
        assert(memory.read_dos_owned_byte(0x3000, static_cast<std::uint16_t>(0xc56cU + i))
            == reference.read_dos_owned_byte(0x3000, static_cast<std::uint16_t>(0xc56cU + i)));
    unsigned source = 0x20ab;
    for (const auto& [base, count] : {std::pair{0x2aa6U, 38U}, {0x281cU, 7U},
            {0x29f8U, 2U}, {0x28e0U, 10U}, {0x2a30U, 4U}})
        for (unsigned row = 0; row < count; ++row, source += 2U)
            for (unsigned j = 0; j < 2; ++j)
                assert(memory.read_dos_owned_byte(0x3000, static_cast<std::uint16_t>(
                    base + row * 0x1cU + 6U + j)) == save.serialized_bytes()[source + j]);
}
} // namespace eon::test
