#pragma once

#include "data/amiga_adf.hpp"
#include "engine/deuteros_amiga_compressed_title_text_eon.hpp"
#include "engine/deuteros_amiga_trackdisk_eon_compatibility_service.hpp"

#include <array>
#include <cassert>
#include <stdexcept>

// Detached English selector fixture. Original code, tables, font and packed
// text come from the admitted ADF. Only Eon's graphics pointers are supplied.
inline void test_deuteros_amiga_english_initializer_text(const eon::AmigaAdf& disk) {
    using namespace eon;
    assert(to_hex(sha256(disk.bytes(0, AmigaAdf::standard_size)))
        == DeuterosAmigaTrackdiskEonCompatibilityService::disk_sha256);
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch seed{"test-deuteros-english-initializer-source", true, {}};
    const auto byte = [&seed](std::uint32_t address, std::uint8_t value) {
        seed.effects.push_back({seed.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, value});
    };
    for (const auto& [address, size] : std::array<std::pair<std::uint32_t, std::uint32_t>, 17>{{
        {0x1c482, 0x2880}, {0x20e66, 26}, {0x1fb9a, 24}, {0x1fa00, 236},
        {0x1f9d2, 26}, {0x1f9b8, 26}, {0x1fb00, 58}, {0x1fe3c, 24},
        {0x1fc22, 122}, {0x1f46e, 768}, {0x1f8ec, 8}, {0x1f94c, 8},
        {0x1f964, 8}, {0x1fede, 16}, {0x1feee, 16}, {0x1ff08, 0xc0}, {0x1f98e, 1}}}) {
        const auto bytes = disk.bytes(address + 0x5b000U, size);
        assert(bytes.size() == size);
        for (std::uint32_t i = 0; i < size; ++i) byte(address + i, bytes[i]);
    }
    const auto integer = [&byte](std::uint32_t address, std::uint32_t value, unsigned size) {
        for (unsigned i = 0; i < size; ++i)
            byte(address + i, static_cast<std::uint8_t>(value >> ((size - i - 1U) * 8U)));
    };
    constexpr std::uint32_t display = 0x800000;
    integer(0x13006, 0, 2);
    integer(0x1f97c, 0x1c482, 4);
    integer(0x1f168, display, 4);
    integer(0x1f96c, 0x1f964, 4);
    integer(0x1f99c, 0x1f46e, 4);
    integer(0x1f9a0, 1, 4);
    for (std::uint32_t i = 0; i < 0x7d00; ++i) byte(display + i, 0);
    assert(memory.apply(seed).accepted);
    DeuterosAmigaGraphicsEonCheckpoint graphics;
    graphics.generation = 1;
    graphics.display_base = display;
    graphics.display_byte_count = 0x7d00;
    DeuterosAmigaPostDescriptorsEonCheckpoint descriptors;
    descriptors.generation = 1;
    descriptors.eon_initialized = true;
    auto damaged = memory;
    assert(damaged.apply({"test-deuteros-english-initializer-damage", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1c674}, MemoryTransferElementWidth::word,
        NativeRuntimeByteOrder::big_endian, 0x1234}}}).accepted);
    const auto damaged_before = damaged.checksum();
    assert(!advance_deuteros_amiga_post_initializer_command(descriptors, graphics, damaged).accepted
        && damaged.checksum() == damaged_before);
    const auto command = advance_deuteros_amiga_post_initializer_command(descriptors, graphics, memory);
    if (!command.accepted) throw std::runtime_error(command.error);
    assert(command.checkpoint.stream == 0x1d6b7);
    auto wrong = command.checkpoint;
    wrong.stream = 0x1d6b9;
    const auto before = memory.checksum();
    assert(!advance_deuteros_amiga_compressed_title_text(wrong, graphics, memory).accepted
        && memory.checksum() == before);
    const auto title = advance_deuteros_amiga_compressed_title_text(command.checkpoint, graphics, memory);
    if (!title.accepted) throw std::runtime_error(title.error);
    assert(title.checkpoint.source == 0x1ecb9 && title.checkpoint.original_text == "THE SUN"
        && title.checkpoint.text_key == "deuteros.amiga.title.the-sun"
        && title.checkpoint.cursor_after == command.checkpoint.position + 7);
}
