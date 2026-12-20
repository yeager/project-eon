#pragma once

#include "engine/millennium_dos_f9_cursor_position.hpp"

#include <cassert>

namespace eon::test {

// The code comes from the authenticated executable. Coordinates and the
// caller checkpoint are explicit test inputs, not original observations.
inline void check_millennium_dos_f9_cursor_position(std::span<const std::uint8_t> game) {
    NativeRuntimeMemory memory;
    constexpr std::uint16_t segment = 0x3000;
    NativeRuntimeEffectBatch seed{"test-f9-cursor-code", true, {}};
    const auto put = [&](std::uint16_t at, std::uint16_t value, MemoryTransferElementWidth width) {
        seed.effects.push_back({seed.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, segment, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [start, count] : {std::pair{0x73ccU, 0x43U}, {0x0ae3U, 0x1aU}})
        for (unsigned i = 0; i < count; ++i)
            put(static_cast<std::uint16_t>(start + i), game[start - 0x100U + i],
                MemoryTransferElementWidth::byte);
    put(0x07da, 0x1357, MemoryTransferElementWidth::word);
    assert(memory.apply(seed).accepted);
    MillenniumDosPostGxSequenceCheckpoint prior;
    prior.generation = 1; prior.game_segment = segment; prior.eon_owned = true;
    prior.map_navigation = true; prior.map_function_nine = true;
    prior.next_instruction = 0x73fe; prior.next_target = 0x0ae3;
    auto invalid = prior;
    invalid.map_function_ten = true;
    const auto checksum = memory.checksum();
    assert(!prepare_millennium_dos_busy_cursor_position(game, invalid, memory).accepted);
    assert(memory.checksum() == checksum);
    auto tenth = prior;
    tenth.map_function_nine = false; tenth.map_function_ten = true;
    assert(prepare_millennium_dos_busy_cursor_position(game, tenth, memory).accepted);
    const auto result = prepare_millennium_dos_busy_cursor_position(game, prior, memory);
    assert(result.accepted && result.cx == (0x1357 >> 1U) && result.dx == 0x22
        && result.ax == 4 && result.interrupt_address == 0x0afa && result.return_address == 0x0afc);
    assert(memory.checksum() == checksum && memory.apply(result.effects).accepted);
    const auto word = [&](std::uint16_t at) {
        const auto lo = memory.read_dos_owned_byte(segment, at);
        const auto hi = memory.read_dos_owned_byte(segment, static_cast<std::uint16_t>(at + 1U));
        assert(lo && hi);
        return static_cast<unsigned>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    assert(word(0x07de) == 0x1357 && word(0x07e0) == 0x22
        && word(0x07da) == (0x1357 >> 1U) && word(0x07dc) == 0x22);
}

} // namespace eon::test
