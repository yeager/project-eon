#pragma once

#include "engine/deuteros_amiga_production_status_render_eon.hpp"
#include "deuteros_amiga_production_status_return_test.hpp"
#include <cassert>

inline void test_deuteros_amiga_production_status_prefix(
    const eon::DeuterosAmigaProductionThirdViewEon& previous,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const eon::NativeRuntimeMemoryCheckpoint& live) {
    using namespace eon;
    using Boundary = DeuterosAmigaProductionStatusBoundaryEon;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch seed{"test-production-status-live-cells", true, {}};
    const auto contains = [](std::uint64_t address, std::uint32_t start, std::uint32_t size) {
        return address >= start && address - start < size;
    };
    std::uint32_t pointer_word = 0;
    for (const auto& cell : live.initialized_bytes) {
        if (cell.location.address_space != NativeRuntimeAddressSpace::linear) continue;
        if (cell.location.offset == 0x19dc6) pointer_word |= static_cast<std::uint32_t>(cell.value) << 8U;
        if (cell.location.offset == 0x19dc7) pointer_word |= cell.value;
    }
    const auto capacity_address = deuteros_production_capacity_address(pointer_word);
    static_assert(deuteros_production_capacity_address(0) == 0x197ba);
    static_assert(deuteros_production_capacity_address(1) == 0x197c2);
    static_assert(deuteros_production_capacity_address(0x1001) == 0x117c2);
    for (const auto& cell : live.initialized_bytes) {
        if (cell.location.address_space != NativeRuntimeAddressSpace::linear) continue;
        const auto address = cell.location.offset;
        if (contains(address, 0x24ca2, 0x38) || contains(address, 0x24b60, 0x7c)
            || contains(address, 0x24bd4, 0x08) || contains(address, 0x24bdc, 0x64) || contains(address, 0x24b20, 0x40)
            || contains(address, 0x24cda, 0x32) || contains(address, 0x1fb9a, 0x18)
            || contains(address, 0x24e61, 1) || contains(address, 0x1f168, 4)
            || contains(address, 0x19d1e, 5) || contains(address, 0x19dc6, 4)
            || contains(address, 0x1c482, 0x2000) || contains(address, 0x1f97c, 4)
            || contains(address, 0x1fa00, 0xbc) || contains(address, 0x1f9d2, 0x1a)
            || contains(address, capacity_address, 1) || contains(address, 0x19e12, 0x542)
            || contains(address, 0x1f9b8, 0x1a) || contains(address, 0x20a8c, 0x1a)
            || contains(address, 0x1faee, 0x12) || contains(address, 0x1fb00, 0x3a)
            || contains(address, 0x1f9f6, 0x0a) || contains(address, 0x1fa06, 0x22)
            || contains(address, 0x1fabc, 0x0e) || contains(address, 0x1fbe6, 8) || contains(address, 0x1fc9c, 0x6e)
            || contains(address, 0x1f646, 8) || contains(address, 0x1f46e, 0x2f8)
            || contains(address, 0x1fc22, 0xe8) || contains(address, 0x1f9a0, 4)
            || contains(address, 0x24d06, 0x1c) || contains(address, 0x24d80, 0x1e)
            || contains(address, 0x24d9e, 0x5c) || contains(address, 0x1f9ae, 0x3e)
            || contains(address, 0x1faee, 0x12) || contains(address, 0x1fb00, 0x3a)
            || contains(address, 0x410d8, 4)
            || contains(address, 0x41966, 0x88) || contains(address, 0x41bb4, 0x29e)
            || contains(address, 0x415e2, 14) || contains(address, 0x420de, 4)
            || contains(address, 0x41652, 14) || contains(address, 0x42172, 4)
            || contains(address, 0x6c762, 743) || contains(address, 0x6fe0e, 1074)
            || contains(address, 0x1f8ec, 16U * 8U)
            || contains(address, 0x1f98e, 1) || contains(address, 0x1f99c, 4)
            || contains(address, graphics.display_base, graphics.display_byte_count)) {
            seed.effects.push_back({seed.effects.size() + 1U, cell.location,
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, cell.value});
        }
    }
    if (!memory.apply(seed).accepted) throw std::runtime_error("Production status fixture seed failed");
    const auto checksum = memory.checksum();
    const auto status = advance_deuteros_amiga_production_status_prefix(previous, graphics, memory);
    if (!status.accepted) throw std::runtime_error("Production status fixture: " + status.error);
    assert(status.eon_resolved && !status.original_execution_observed
        && status.generation == previous.generation && status.selection_sequence == previous.selection_sequence
        && status.host_event_count == previous.host_event_count && memory.checksum() == checksum);
    if (status.boundary == Boundary::first_color) {
        assert(status.stop_before_address == 0x24bc6 && status.record_index >= 1 && status.record_index <= 32
            && status.record == 0x19e54U + (status.record_index - 1U) * 0x28U
            && status.coordinate == 0x2305 && (status.color_command == 10 || status.color_command == 12
                || status.color_command == 13 || status.color_command == 14));
    } else if (status.boundary == Boundary::pending_panel) {
        assert(status.stop_before_address == 0x24caa);
    } else if (status.boundary == Boundary::high_palette) {
        assert(status.stop_before_address == 0x24be2);
    } else {
        assert(status.boundary == Boundary::numeric_caller && status.stop_before_address == 0x24cda);
    }
    auto invalid_previous = previous;
    invalid_previous.stop_before_address = 0;
    assert(!advance_deuteros_amiga_production_status_prefix(invalid_previous, graphics, memory).accepted
        && memory.checksum() == checksum);
    auto damaged = memory;
    const auto code = damaged.read_linear_range(0x24b78, 1);
    if (!code) throw std::runtime_error("Production status code is unowned");
    assert(damaged.apply({"test-production-status-damaged-code", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x24b78}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::big_endian, static_cast<std::uint32_t>((*code)[0] ^ 0xffU)}}}).accepted);
    const auto damaged_checksum = damaged.checksum();
    assert(!advance_deuteros_amiga_production_status_prefix(previous, graphics, damaged).accepted
        && damaged.checksum() == damaged_checksum);
    if (status.boundary == Boundary::first_color) {
        auto drawn = memory;
        const auto cursor = (graphics.display_base & 0xffff0000U)
            | ((graphics.display_base + (status.coordinate & 0xffU) * 0xa0U
                + (status.coordinate >> 8U)) & 0xffffU);
        const auto font = memory.read_linear_range(0x1f646, 8);
        const auto masks = memory.read_linear_range(0x1f8ecU + status.color_command * 8U, 8);
        if (!font || !masks) throw std::runtime_error("Production status glyph fixture is unowned");
        const auto render = advance_deuteros_amiga_production_status_render(previous, status, graphics, drawn);
        if (!render.accepted) throw std::runtime_error("Production status render fixture: " + render.error);
        assert(render.eon_rendered && !render.original_execution_observed && render.cursor == cursor
            && render.cursor_after == cursor + 1U && render.stop_before_address == 0x24bd4);
        for (std::uint32_t row = 0; row < 8; ++row)
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto address = cursor + row * 0x28U + plane * 0x1f40U;
                const auto before = memory.read_linear_range(address, 1);
                const auto after = drawn.read_linear_range(address, 1);
                if (!before || !after) throw std::runtime_error("Production status glyph destination is unowned");
                const auto bits = (*font)[row];
                const auto expected = ((*before)[0] & static_cast<std::uint8_t>(~bits))
                    | ((*masks)[plane * 2U + 1U] & bits);
                assert((*after)[0] == expected);
            }
        auto invalid = status;
        invalid.color_command = 0;
        const auto drawn_checksum = drawn.checksum();
        assert(!advance_deuteros_amiga_production_status_render(previous, invalid, graphics, drawn).accepted
            && drawn.checksum() == drawn_checksum);
        test_deuteros_amiga_production_status_return(previous, status, render, graphics, drawn);
    }
}
