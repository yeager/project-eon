#pragma once

#include "data/amiga_adf.hpp"
#include "engine/deuteros_amiga_post_language_dispatch_eon.hpp"

#include <array>
#include <cassert>

// Detached fixture for the no-copy selector-1 branch. Code and data come
// from the original ADF; the display and pointers model Eon's owned graphics.
inline void test_deuteros_amiga_english_post_language_dispatch(const eon::AmigaAdf& disk) {
    using namespace eon;
    assert(to_hex(sha256(disk.bytes(0, AmigaAdf::standard_size)))
        == DeuterosAmigaTrackdiskEonCompatibilityService::disk_sha256);
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch seed{"test-deuteros-english-dispatch-source", true, {}};
    const auto byte = [&seed](std::uint32_t address, std::uint8_t value) {
        seed.effects.push_back({seed.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, value});
    };
    for (const auto& [address, size] : std::array<std::pair<std::uint32_t, std::uint32_t>, 13>{{
        {0x1c482, 0x2880}, {0x404f6, 8}, {0x1fb9a, 24}, {0x1fa00, 236},
        {0x1fb00, 58}, {0x1f9b8, 26}, {0x1f9d2, 26}, {0x1fe3c, 24},
        {0x1fc22, 122}, {0x1f46e, 8}, {0x1f8ec, 8}, {0x1f964, 8}, {0x1f98e, 1}}}) {
        const auto bytes = disk.bytes(address + 0x5b000U, size);
        assert(bytes.size() == size);
        for (std::uint32_t i = 0; i < size; ++i) byte(address + i, bytes[i]);
    }
    const auto longword = [&byte](std::uint32_t address, std::uint32_t value) {
        for (unsigned i = 0; i < 4; ++i)
            byte(address + i, static_cast<std::uint8_t>(value >> (24U - i * 8U)));
    };
    constexpr std::uint32_t display = 0x800000;
    longword(0x1f97c, 0x1c482);
    longword(0x1f168, display);
    for (std::uint32_t i = 0; i < 0x7d00; ++i) byte(display + i, 0);
    assert(memory.apply(seed).accepted);

    DeuterosAmigaTrackdiskEonCheckpoint load;
    load.generation = 1;
    load.title_load_media_staged_by_eon = true;
    load.title_load_selector_eon_read = true;
    load.title_load_selector_value = 1;
    DeuterosAmigaGraphicsEonCheckpoint graphics;
    graphics.generation = 1;
    graphics.display_base = display;
    graphics.display_byte_count = 0x7d00;
    const auto source = memory.read_linear_range(0x1c482, 0x2880);
    const auto before = memory.checksum();
    auto invalid = load;
    invalid.title_load_copy_staged_by_eon = true;
    assert(!advance_deuteros_amiga_post_language_dispatch(invalid, graphics, memory).accepted
        && memory.checksum() == before);
    auto damaged = memory;
    assert(damaged.apply({"test-deuteros-english-dispatch-damage", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1c484}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::big_endian, 0xff}}}).accepted);
    const auto damaged_before = damaged.checksum();
    assert(!advance_deuteros_amiga_post_language_dispatch(load, graphics, damaged).accepted
        && damaged.checksum() == damaged_before);
    const auto result = advance_deuteros_amiga_post_language_dispatch(load, graphics, memory);
    if (!result.accepted) throw std::runtime_error(result.error);
    assert(result.checkpoint.eon_completed && !result.checkpoint.original_execution_observed
        && result.checkpoint.dispatch_target == 0x1c7c3 && result.checkpoint.stop_before_address == 0x404fe);
    assert(memory.read_linear_range(0x1c482, 0x2880) == source);
}
