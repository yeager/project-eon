#pragma once

#include "engine/deuteros_amiga_callback_action_input_return_eon.hpp"

#include <cassert>
#include <span>

// Detached fixtures use the admitted original bytes and explicitly model the
// Eon state at the caller. They do not represent an observed machine run.
inline void test_deuteros_amiga_action_labels(std::span<const std::uint8_t> disk) {
    using namespace eon;
    assert(disk.size() >= 0x78000);
    constexpr std::array<std::uint32_t, 3> sizes{8, 4, 7};
    constexpr std::array<std::uint32_t, 3> streams{0x1d796, 0x1d79f, 0x1d7a4};
    constexpr std::array<std::uint32_t, 3> buffers{0x2a854, 0x2a85d, 0x2a862};
    constexpr std::array<std::string_view, 3> keys{
        "deuteros.amiga.action.space", "deuteros.amiga.action.city", "deuteros.amiga.action.colony"};
    for (std::uint32_t index = 0; index < 3; ++index) {
        NativeRuntimeMemory memory;
        NativeRuntimeEffectBatch seed{"test-deuteros-action-label-seed-" + std::to_string(index), true, {}};
        const auto add = [&](std::uint32_t address, std::uint8_t byte) {
            seed.effects.push_back({seed.effects.size() + 1U,
                {NativeRuntimeAddressSpace::linear, std::nullopt, address},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, byte});
        };
        const auto title = [&](std::uint32_t address, std::uint32_t count) {
            const auto offset = 0x6e000U + address - 0x13000U;
            assert(offset + count <= disk.size());
            for (std::uint32_t i = 0; i < count; ++i) add(address + i, disk[offset + i]);
        };
        const auto selected = [&](std::uint32_t address, std::uint32_t count) {
            const auto offset = 0x15c80U + address - 0x1c482U;
            assert(offset + count <= disk.size());
            for (std::uint32_t i = 0; i < count; ++i) add(address + i, disk[offset + i]);
        };
        title(0x1fb9a, 24); title(0x1fa00, 0x40); title(0x1fabc, 0x10);
        title(0x1fc22, 0xe8); title(0x1f46e, 0x2f8); title(0x20af4, 0x2c);
        title(0x1f3e0, 0x18); title(0x22390, 0x2a);
        title(0x2022a, 0xe); title(0x20238, 0xe);
        selected(0x1c482U + (0xf0U + index) * 2U, 2);
        selected(streams[index], sizes[index] + 1U);
        const auto source_offset = 0x15c80U + streams[index] - 0x1c482U;
        for (std::uint32_t i = 0; i <= sizes[index]; ++i) add(buffers[index] + i, disk[source_offset + i]);
        constexpr std::uint32_t base = 0xff0100, cursor = base + 0xa0;
        for (std::uint32_t i = 0; i < 0x7d00; ++i) add(base + i, 0);
        const auto number = [&](std::uint32_t address, std::uint32_t value, unsigned size) {
            for (unsigned i = 0; i < size; ++i)
                add(address + i, static_cast<std::uint8_t>(value >> (8U * (size - i - 1U))));
        };
        number(0x1c5da, 0x0d22, 2);
        number(0x1be88, 0x80000000, 4); number(0x1be8c, 0xf0 + index, 4);
        number(0x1f974, cursor, 4); number(0x1f99c, 0x1f46e, 4); number(0x1f9a0, 1, 4);
        number(0x1f96c, 0x1f964, 4); number(0x1f970, 0x1f8ec, 4);
        number(0x1f98c, 0, 1); number(0x1f98e, 0, 1);
        number(0x1ee16, 0, 1); number(0x1ffd8, 1, 1); number(0x222be, 0, 1);
        number(0x1ffd4, 1, 2);
        for (std::uint32_t i = 0; i < 8; ++i) {
            add(0x1f8ec + i, 0); add(0x1f964 + i, 0xff);
        }
        assert(memory.apply(seed).accepted);
        DeuterosAmigaActionPackedTextEonCheckpoint previous;
        previous.generation = 1; previous.host_event_count = 1; previous.eon_rendered = true;
        previous.stop_before_address = 0x1fb9a; previous.next_index = 0xf0 + index;
        previous.continuation_cursor = cursor;
        DeuterosAmigaGraphicsEonCheckpoint graphics;
        graphics.generation = 1; graphics.display_base = base; graphics.display_byte_count = 0x7d00;
        auto corrupted = memory;
        assert(corrupted.apply({"test-deuteros-action-label-corruption", true, {{1,
            {NativeRuntimeAddressSpace::linear, std::nullopt, buffers[index]},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0xff}}}).accepted);
        const auto before = corrupted.checksum();
        assert(!advance_deuteros_amiga_action_label(previous, graphics, corrupted).accepted);
        assert(corrupted.checksum() == before);
        const auto result = advance_deuteros_amiga_action_label(previous, graphics, memory);
        assert(result.accepted && result.checkpoint.eon_rendered
            && !result.checkpoint.original_execution_observed
            && result.checkpoint.stream_address == streams[index]
            && result.checkpoint.source_size == sizes[index]
            && result.checkpoint.text_key == keys[index]
            && result.checkpoint.cursor_after == cursor + sizes[index]
            && result.checkpoint.stop_before_address == 0x1f3e0);
        auto detached = result.checkpoint;
        detached.original_execution_observed = true;
        assert(!advance_deuteros_amiga_action_input_return(detached, std::nullopt, 1, memory).accepted);
        const auto waiting = advance_deuteros_amiga_action_input_return(result.checkpoint, std::nullopt, 1, memory);
        assert(waiting.accepted && waiting.checkpoint.waiting_for_release
            && waiting.checkpoint.stop_before_address == 0x1f3ea);
        assert(!advance_deuteros_amiga_action_input_return(result.checkpoint, waiting.checkpoint, 1, memory).accepted);
        assert(memory.apply({"test-deuteros-action-label-release", true, {{1,
            {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffd4},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 0}}}).accepted);
        // Fork before applying the release receipt. Each alternative
        // consumes the same event once in its own memory history.
        auto bit_two = memory;
        const auto released = advance_deuteros_amiga_action_input_return(
            result.checkpoint, waiting.checkpoint, 2, memory);
        assert(released.accepted && released.checkpoint.selector_resumed
            && !released.checkpoint.original_execution_observed
            && released.checkpoint.stop_before_address == 0x223f0);
        // Bit 2 survives the button wait but is shifted out after the carry
        // tested by $223ba. It must not select the $223bc branch.
        assert(bit_two.apply({"test-deuteros-action-label-input-bit-two", true, {{1,
            {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffd4},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 4}}}).accepted);
        const auto shifted = advance_deuteros_amiga_action_input_return(
            result.checkpoint, waiting.checkpoint, 2, bit_two);
        assert(shifted.accepted && shifted.checkpoint.selector_resumed
            && shifted.checkpoint.stop_before_address == 0x223f0);
    }
}
