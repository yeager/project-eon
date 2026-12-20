#pragma once

#include "data/amiga_adf.hpp"
#include "data/sha256.hpp"
#include "engine/deuteros_amiga_title_initializer_eon_compatibility_service.hpp"
#include "engine/deuteros_amiga_trackdisk_eon_compatibility_service.hpp"
#include "engine/deuteros_amiga_callback_action_return_eon.hpp"
#include "deuteros_amiga_english_action_label_test.hpp"

#include <array>
#include <cassert>
#include <stdexcept>

inline void test_deuteros_amiga_english_first_command(const eon::AmigaAdf& disk) {
    using namespace eon;
    test_deuteros_amiga_english_action_labels(disk);
    assert(to_hex(sha256(disk.bytes(0, AmigaAdf::standard_size)))
        == DeuterosAmigaTrackdiskEonCompatibilityService::disk_sha256);
    NativeRuntimeMemory active;
    NativeRuntimeEffectBatch seed{"test-deuteros-english-first-command-source", true, {}};
    const auto byte = [&seed](std::uint32_t address, std::uint8_t value) {
        seed.effects.push_back({seed.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, value});
    };
    for (const auto& [address, size] : std::array<std::pair<std::uint32_t, std::uint32_t>, 6>{{
        {0x1c482, 0x2880}, {0x1f9b8, 0x352}, {0x1fe3c, 24},
        {0x20cfe, 6}, {0x20e18, 0x6c}, {0x1f46e, 8}}}) {
        const auto bytes = disk.bytes(address + 0x5b000U, size);
        assert(bytes.size() == size);
        for (std::uint32_t i = 0; i < size; ++i) byte(address + i, bytes[i]);
    }
    // The title initializer supplies the live table base.
    const auto longword = [&byte](std::uint32_t address, std::uint32_t value) {
        for (unsigned i = 0; i < 4; ++i)
            byte(address + i, static_cast<std::uint8_t>(value >> (24U - 8U * i)));
    };
    constexpr std::uint32_t display_base = 0x800000;
    longword(0x1f97c, 0x1c482);
    longword(0x1f168, display_base);
    longword(0x1f96c, 0x1f8ec);
    longword(0x1f99c, 0x1f46e);
    longword(0x1f9a0, 1);
    byte(0x1f98c, 0);
    byte(0x1f98e, 0);
    byte(0x13006, 0);
    byte(0x13007, 0);
    const auto masks = disk.bytes(0x1f8ecU + 0x5b000U, 8);
    assert(masks.size() == 8);
    for (std::uint32_t i = 0; i < 8; ++i) byte(0x1f8ecU + i, masks[i]);
    // The Eon display allocation is cleared before this command runs.
    for (std::uint32_t column = 0; column < 8; ++column)
        for (std::uint32_t row = 0; row < 8; ++row)
            for (std::uint32_t plane = 0; plane < 4; ++plane)
                byte(display_base + 0xbfU + column + row * 0x28U + plane * 0x1f40U, 0);
    const auto seeded = active.apply(seed);
    if (!seeded.accepted) throw std::runtime_error("Deuteros English command seed: " + seeded.error);
    auto branch = active;
    auto candidate = DeuterosAmigaTitleInitializerEonCheckpoint{};
    candidate.generation = 1;
    candidate.title_action_candidate = true;
    candidate.selected_selector_index = 7;
    candidate.selected_selector_identity = 4;
    candidate.selected_action_target = 0x20cfe;
    DeuterosAmigaTrackdiskEonCheckpoint load;
    load.generation = 1;
    load.disk_sha256 = std::string(DeuterosAmigaTrackdiskEonCompatibilityService::disk_sha256);
    load.title_load_media_staged_by_eon = true;
    load.title_load_media_sha256 =
        "9e8a1946d3c5e9ebb42c66f409669d55fd15cbb2f2c2ed17fd2cff59b89c47d0";
    load.title_load_selector_eon_read = true;
    load.title_load_selector_value = 1;
    const auto before = active.checksum();
    const auto branch_before = branch.checksum();
    auto invalid_load = load;
    invalid_load.title_load_copy_staged_by_eon = true;
    auto rejected = candidate;
    bool failed = false;
    try {
        DeuterosAmigaTitleInitializerEonCompatibilityService::advance_first_command_candidate(
            rejected, invalid_load, active, branch);
    } catch (const std::runtime_error&) { failed = true; }
    assert(failed && branch.checksum() == branch_before);
    auto damaged = active;
    assert(damaged.apply({"test-deuteros-english-first-command-damage", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1c674},
        MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 0x1234}}}).accepted);
    rejected = candidate;
    failed = false;
    try {
        DeuterosAmigaTitleInitializerEonCompatibilityService::advance_first_command_candidate(
            rejected, load, damaged, branch);
    } catch (const std::runtime_error&) { failed = true; }
    assert(failed && branch.checksum() == branch_before);
    assert(branch.apply({"test-deuteros-english-first-command-private", true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1d6b7},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1c674},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 0},
        {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1c5da},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 0}}}).accepted);
    const auto neighbor = branch.read_linear_range(0x1d6b6, 1);
    DeuterosAmigaTitleInitializerEonCompatibilityService::advance_first_command_candidate(
        candidate, load, active, branch);
    assert(candidate.eon_command_candidate && candidate.command_stream_address == 0x1d6b7
        && !candidate.original_command_bytes_observed);
    for (const auto& [address, size] : std::array<std::pair<std::uint32_t, std::uint32_t>, 3>{{
        {0x1d6b7, 14}, {0x1c674, 2}, {0x1c5da, 2}}})
        assert(branch.read_linear_range(address, size) == active.read_linear_range(address, size));
    assert(branch.read_linear_range(0x1d6b6, 1) == neighbor && active.checksum() == before);

    DeuterosAmigaGraphicsEonCheckpoint graphics;
    graphics.generation = candidate.generation;
    graphics.display_base = display_base;
    using Service = DeuterosAmigaTitleInitializerEonCompatibilityService;
    auto invalid = candidate;
    ++invalid.command_stream_address;
    const auto before_steps = branch.checksum();
    assert(!Service::advance_first_mask_selection(invalid, branch));
    assert(branch.checksum() == before_steps);
    assert(Service::advance_first_mask_selection(candidate, branch)
        && candidate.next_command_address == 0x1d6b9);
    assert(Service::advance_first_position(candidate, graphics, branch)
        && candidate.next_command_address == 0x1d6bc);
    assert(Service::advance_first_repeat(candidate, graphics, branch)
        && candidate.next_command_address == 0x1d6bf);
    assert(Service::advance_second_position(candidate, graphics, branch)
        && candidate.next_command_address == 0x1d6c2);
    assert(Service::advance_second_mask_selection(candidate, branch)
        && candidate.next_command_address == 0x1d6c4);
    assert(Service::advance_interpreter_return(candidate, branch)
        && candidate.eon_interpreter_return_completed && candidate.stop_before_address == 0x20e7a);
    assert(active.checksum() == before);

    // The English outer entry is resident at $1d0b5, with the same
    // 14-byte body as the German selected copy. No copy is fabricated.
    auto action_memory = active;
    NativeRuntimeEffectBatch action_seed{"test-deuteros-english-action-return", true, {}};
    const auto action_byte = [&action_seed](std::uint32_t address, std::uint8_t value) {
        action_seed.effects.push_back({action_seed.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, value});
    };
    for (const auto& [address, size] : std::array<std::pair<std::uint32_t, std::uint32_t>, 2>{{
        {0x22390, 0x20}, {0x20aa6, 0x16}}}) {
        const auto bytes = disk.bytes(address + 0x5b000U, size);
        assert(bytes.size() == size);
        for (std::uint32_t i = 0; i < size; ++i) action_byte(address + i, bytes[i]);
    }
    action_byte(0x1be86, 0);
    action_byte(0x222be, 0);
    const auto entry = active.read_linear_range(0x1d0b5, 3);
    assert(entry && (*entry)[0] == 0x16);
    const auto cursor = display_base + (*entry)[2] * 0xa0U + (*entry)[1];
    for (std::uint32_t x = 0; x < 18; ++x)
        for (std::uint32_t y = 0; y < 8; ++y)
            for (std::uint32_t plane = 0; plane < 4; ++plane)
                action_byte(cursor + x + y * 0x28U + plane * 0x1f40U, 0);
    const auto action_seeded = action_memory.apply(action_seed);
    if (!action_seeded.accepted) throw std::runtime_error(action_seeded.error);
    DeuterosAmigaActionResumeEonCheckpoint resumed;
    resumed.generation = 1;
    resumed.host_event_count = 1;
    resumed.stop_before_address = 0x22390;
    resumed.eon_applied = true;
    auto damaged_action = action_memory;
    assert(damaged_action.apply({"test-deuteros-english-action-damage", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1d0b5},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0}}}).accepted);
    const auto damaged_before = damaged_action.checksum();
    assert(!advance_deuteros_amiga_action_return(resumed, graphics, damaged_action).accepted
        && damaged_action.checksum() == damaged_before);
    const auto returned = advance_deuteros_amiga_action_return(resumed, graphics, action_memory);
    if (!returned.accepted) throw std::runtime_error("Deuteros English action return: " + returned.error);
    assert(returned.checkpoint.stream_address == 0x1d0b5
        && returned.checkpoint.cursor == cursor && !returned.checkpoint.original_execution_observed);
}
