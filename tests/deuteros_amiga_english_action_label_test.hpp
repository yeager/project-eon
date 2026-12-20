#pragma once

#include "data/amiga_adf.hpp"
#include "engine/deuteros_amiga_callback_action_input_return_eon.hpp"
#include "engine/deuteros_amiga_trackdisk_eon_compatibility_service.hpp"

#include <array>
#include <cassert>
#include <stdexcept>

inline void test_deuteros_amiga_english_action_labels(const eon::AmigaAdf& disk) {
    using namespace eon;
    assert(to_hex(sha256(disk.bytes(0, AmigaAdf::standard_size)))
        == DeuterosAmigaTrackdiskEonCompatibilityService::disk_sha256);
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch seed{"test-deuteros-english-action-label-source", true, {}};
    const auto byte = [&seed](std::uint32_t address, std::uint8_t value) {
        seed.effects.push_back({seed.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, value});
    };
    for (const auto& [address, size] : std::array<std::pair<std::uint32_t, std::uint32_t>, 6>{{
        {0x1c482, 0x2880}, {0x1f9b8, 0x352}, {0x1f46e, 0x2f8},
        {0x20af4, 0x2c}, {0x1f8ec, 8}, {0x1f964, 8}}}) {
        const auto bytes = disk.bytes(address + 0x5b000U, size);
        assert(bytes.size() == size);
        for (std::uint32_t i = 0; i < size; ++i) byte(address + i, bytes[i]);
    }
    const auto longword = [&byte](std::uint32_t address, std::uint32_t value) {
        for (unsigned i = 0; i < 4; ++i)
            byte(address + i, static_cast<std::uint8_t>(value >> (24U - 8U * i)));
    };
    constexpr std::uint32_t display_base = 0x800000, cursor = display_base + 0x100;
    longword(0x1be88, 0x80000000);
    longword(0x1f974, cursor);
    longword(0x1f99c, 0x1f46e);
    longword(0x1f9a0, 1);
    longword(0x1f96c, 0x1f964);
    longword(0x1f970, 0x1f8ec);
    byte(0x1f98c, 0);
    byte(0x1f98e, 0);
    for (std::uint32_t x = 0; x < 8; ++x)
        for (std::uint32_t y = 0; y < 8; ++y)
            for (std::uint32_t plane = 0; plane < 4; ++plane)
                byte(cursor + x + y * 0x28U + plane * 0x1f40U, 0);
    const auto seeded = memory.apply(seed);
    if (!seeded.accepted) throw std::runtime_error(seeded.error);
    DeuterosAmigaGraphicsEonCheckpoint graphics;
    graphics.generation = 1;
    graphics.display_base = display_base;
    constexpr std::array<std::uint32_t, 3> sizes{7, 4, 6};
    constexpr std::array<std::uint32_t, 3> streams{0x1d652, 0x1d65a, 0x1d65f};
    for (std::uint32_t i = 0; i < 3; ++i) {
        auto branch = memory;
        assert(branch.apply({"test-deuteros-english-action-label-index", true, {{1,
            {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1be8c},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, 0xf0U + i}}}).accepted);
        DeuterosAmigaActionPackedTextEonCheckpoint previous;
        previous.generation = 1;
        previous.host_event_count = 1;
        previous.continuation_cursor = cursor;
        previous.stop_before_address = 0x1fb9a;
        previous.next_index = 0xf0U + i;
        previous.eon_rendered = true;
        auto damaged = branch;
        assert(damaged.apply({"test-deuteros-english-action-label-damage", true, {{1,
            {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1c482U + (0xf0U + i) * 2U},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 0}}}).accepted);
        const auto before = damaged.checksum();
        assert(!advance_deuteros_amiga_action_label(previous, graphics, damaged).accepted
            && damaged.checksum() == before);
        const auto label = advance_deuteros_amiga_action_label(previous, graphics, branch);
        if (!label.accepted) throw std::runtime_error("Deuteros English action label: " + label.error);
        assert(label.checkpoint.stream_address == streams[i]
            && label.checkpoint.glyph_count == sizes[i]
            && label.checkpoint.cursor_after == cursor + sizes[i]);
        if (i != 0) continue;
        // A held button cannot resume the selector until a later host event.
        NativeRuntimeEffectBatch gate{"test-deuteros-english-action-input-source", true, {}};
        const auto gate_byte = [&gate](std::uint32_t address, std::uint8_t value) {
            gate.effects.push_back({gate.effects.size() + 1U,
                {NativeRuntimeAddressSpace::linear, std::nullopt, address},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, value});
        };
        for (const auto& [address, size] : std::array<std::pair<std::uint32_t, std::uint32_t>, 3>{{
            {0x1f3e0, 0x18}, {0x22390, 0x2a}, {0x2022a, 0x1c}}}) {
            const auto bytes = disk.bytes(address + 0x5b000U, size);
            assert(bytes.size() == size);
            for (std::uint32_t j = 0; j < size; ++j) gate_byte(address + j, bytes[j]);
        }
        gate_byte(0x1ee16, 0);
        gate_byte(0x1ffd8, 1);
        gate_byte(0x222be, 0);
        gate_byte(0x1ffd4, 0);
        gate_byte(0x1ffd5, 1);
        const auto gate_seeded = branch.apply(gate);
        if (!gate_seeded.accepted) throw std::runtime_error(gate_seeded.error);
        const auto waiting = advance_deuteros_amiga_action_input_return(
            label.checkpoint, std::nullopt, 1, branch);
        assert(waiting.accepted && waiting.checkpoint.waiting_for_release
            && !waiting.checkpoint.selector_resumed);
        assert(branch.apply({"test-deuteros-english-action-release", true, {{1,
            {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffd4},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 0}}}).accepted);
        const auto resumed = advance_deuteros_amiga_action_input_return(
            label.checkpoint, waiting.checkpoint, 2, branch);
        assert(resumed.accepted && resumed.checkpoint.selector_resumed
            && resumed.checkpoint.stop_before_address == 0x223f0);
    }
}
