#pragma once

#include "engine/deuteros_amiga_production_status_graphics_eon.hpp"
#include <cassert>

inline void test_deuteros_amiga_production_status_graphics_live(
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const eon::NativeRuntimeMemoryCheckpoint& live) {
    using namespace eon;
    std::array<int, 1104> scratch, display;
    std::array<int, 743> source;
    scratch.fill(-1); display.fill(-1); source.fill(-1);
    for (const auto& cell : live.initialized_bytes) {
        if (cell.location.address_space != NativeRuntimeAddressSpace::linear) continue;
        const auto address = cell.location.offset;
        if (address >= 0x6c762 && address - 0x6c762 < source.size())
            source[address - 0x6c762] = cell.value;
        const auto locate = [address](std::uint64_t base, std::uint32_t plane_stride, std::uint32_t row_stride)
            -> std::optional<std::size_t> {
            if (address < base) return std::nullopt;
            const auto offset = address - base;
            const auto plane = offset / plane_stride, remainder = offset % plane_stride;
            const auto row = remainder / row_stride, column = remainder % row_stride;
            if (plane >= 4 || row >= 46 || column >= 6) return std::nullopt;
            return static_cast<std::size_t>((plane * 46 + row) * 6 + column);
        };
        if (const auto index = locate(0x256c0, 0x1a40, 0x38)) scratch[*index] = cell.value;
        if (const auto index = locate(graphics.display_base + 0x881U, 0x1f40, 0x28)) display[*index] = cell.value;
    }
    std::vector<std::uint8_t> source_bytes, pixels;
    for (const auto value : source) {
        if (value < 0) throw std::runtime_error("Production status graphics live source is unowned");
        source_bytes.push_back(static_cast<std::uint8_t>(value));
    }
    assert(to_hex(sha256(source_bytes)) == "7196d081d404ecc75c09aaf1637325f62f4f8ecdfd9d7bb10f28870c6b8ba315");
    for (std::size_t i = 0; i < scratch.size(); ++i) {
        assert(scratch[i] >= 0 && scratch[i] == display[i]);
        pixels.push_back(static_cast<std::uint8_t>(scratch[i]));
    }
    assert(to_hex(sha256(pixels)) == "2ca0365fd1410fcbec3543424786dd93e91eed56332bb47247f24ddd0094f7f6");
}

// Call after the accepted zero-status text projection, with its live memory.
inline void test_deuteros_amiga_production_status_graphics(
    const eon::DeuterosAmigaProductionStatusKnownTextEon& text,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const eon::NativeRuntimeMemory& live) {
    using namespace eon;
    using namespace deuteros_action_button_detail;
    auto memory = live;
    const auto checksum = memory.checksum();
    auto invalid = text;
    invalid.d0 = 1;
    assert(!advance_deuteros_amiga_production_status_graphics(invalid, graphics, memory).accepted
        && memory.checksum() == checksum);
    auto damaged = memory;
    const auto byte = read(damaged, 0x6c762, 1);
    if (!byte) throw std::runtime_error("Production status graphics source is unowned");
    const auto changed = damaged.apply({"test-production-status-graphics-corrupt", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x6c762}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::big_endian, *byte ^ 1U}}});
    if (!changed.accepted) throw std::runtime_error(changed.error);
    const auto damaged_checksum = damaged.checksum();
    assert(!advance_deuteros_amiga_production_status_graphics(text, graphics, damaged).accepted
        && damaged.checksum() == damaged_checksum);
    const auto result = advance_deuteros_amiga_production_status_graphics(text, graphics, memory);
    if (!result.accepted) throw std::runtime_error("Production status graphics fixture: " + result.error);
    assert(result.eon_rendered && !result.original_execution_observed && result.source == 0x6c762
        && result.source_end == 0x6ca49 && result.scratch == 0x256c0
        && result.destination == graphics.display_base + 0x881 && result.copied_bytes == 1104
        && result.stop_before_address == 0x24d0c
        && (result.packet_families == std::array<std::uint32_t, 4>{54, 54, 0, 1}));
    std::vector<std::uint8_t> decoded;
    for (std::uint32_t plane = 0; plane < 4; ++plane)
        for (std::uint32_t row = 0; row < 46; ++row) {
            const auto scratch = memory.read_linear_range(0x256c0 + plane * 0x1a40 + row * 0x38, 6);
            const auto display = memory.read_linear_range(result.destination + plane * 0x1f40 + row * 0x28, 6);
            assert(scratch && display && *scratch == *display);
            decoded.insert(decoded.end(), scratch->begin(), scratch->end());
        }
    assert(to_hex(sha256(decoded)) == "2ca0365fd1410fcbec3543424786dd93e91eed56332bb47247f24ddd0094f7f6");
    assert(live.checksum() == checksum);
    const auto after = memory.checksum();
    assert(!advance_deuteros_amiga_production_status_graphics(text, graphics, memory).accepted
        && memory.checksum() == after);
}
