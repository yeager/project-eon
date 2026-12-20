#pragma once

#include "data/amiga_adf.hpp"
#include "engine/deuteros_amiga_title_initializer_eon_compatibility_service.hpp"
#include "data/sha256.hpp"

#include <array>
#include <cassert>

// Detached Eon transfer test. The original workspace remains in place for
// selector 1. Only the checked word and stream enter the private branch.
inline void test_deuteros_amiga_english_initializer_dispatch(const eon::AmigaAdf& disk) {
    using namespace eon;
    assert(to_hex(sha256(disk.bytes(0, AmigaAdf::standard_size)))
        == DeuterosAmigaTrackdiskEonCompatibilityService::disk_sha256);
    NativeRuntimeMemory active;
    NativeRuntimeEffectBatch seed{"test-deuteros-english-dispatch-source", true, {}};
    const auto byte = [&seed](std::uint32_t address, std::uint8_t value) {
        seed.effects.push_back({seed.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, value});
    };
    for (const auto& [address, size] : std::array<std::pair<std::uint32_t, std::uint32_t>, 6>{{
        {0x1c482, 0x2880}, {0x1ff08, 48}, {0x1ff38, 40}, {0x1fede, 16},
        {0x1f60e, 8}, {0x1fbe6, 0x3c}}}) {
        const auto bytes = disk.bytes(address + 0x5b000U, size);
        assert(bytes.size() == size);
        for (std::uint32_t i = 0; i < size; ++i) byte(address + i, bytes[i]);
    }
    const auto longword = [&byte](std::uint32_t address, std::uint32_t value) {
        for (unsigned i = 0; i < 4; ++i)
            byte(address + i, static_cast<std::uint8_t>(value >> (24U - 8U * i)));
    };
    constexpr std::uint32_t display = 0x800000;
    longword(0x1f168, display);
    longword(0x1f974, display + 0xbf);
    longword(0x1f970, 0x1f8ec);
    longword(0x1f96c, 0x1f94c);
    byte(0x1f98c, 0);
    byte(0x1f98e, 0);
    assert(active.apply(seed).accepted);
    auto branch = active;
    DeuterosAmigaTitleInitializerEonCheckpoint candidate;
    candidate.generation = 1;
    candidate.eon_interpreter_return_completed = true;
    candidate.stop_before_address = 0x20e7a;
    candidate.next_initializer_index = 0xa0;
    candidate.unresolved_call_target = 0x1ff08;
    candidate.second_position = display + 0xbf;
    const auto original = active.checksum();
    const auto outside = branch.read_linear_range(0x1ecb8, 1);
    auto damaged = active;
    assert(damaged.apply({"test-deuteros-english-dispatch-damage", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1e9c2},
        MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 0x0436}}}).accepted);
    const auto branch_before = branch.checksum();
    auto rejected = candidate;
    assert(!DeuterosAmigaTitleInitializerEonCompatibilityService::advance_initializer_dispatch(
        rejected, damaged, branch) && branch.checksum() == branch_before);
    assert(DeuterosAmigaTitleInitializerEonCompatibilityService::advance_initializer_dispatch(
        candidate, active, branch));
    assert(candidate.eon_initializer_dispatch_completed && candidate.initializer_dispatch_target == 0x1ecb9
        && candidate.pending_glyph_source == 0x1ecb9 && candidate.pending_glyph_code == 'T'
        && candidate.pending_glyph_destination == display + 0xbf);
    assert(branch.read_linear_range(0x1e9c2, 2) == active.read_linear_range(0x1e9c2, 2)
        && branch.read_linear_range(0x1ecb9, 16) == active.read_linear_range(0x1ecb9, 16)
        && branch.read_linear_range(0x1ecb8, 1) == outside && active.checksum() == original);
}
