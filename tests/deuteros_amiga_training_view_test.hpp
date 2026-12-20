#pragma once

#include "engine/deuteros_amiga_training_blit_eon.hpp"
#include "deuteros_amiga_training_numbers_test.hpp"

#include <algorithm>
#include <cassert>

// Replay the verified direct view before the later blit overwrites part of
// it. Compare every unaffected byte against the actual live display.
inline void test_deuteros_amiga_training_view_replay(
    const eon::DeuterosAmigaTrainingViewEonResult& view,
    const eon::DeuterosAmigaTrainingPaletteEonResult& palette,
    const eon::DeuterosAmigaTrainingBlitEonResult& blit,
    const eon::DeuterosAmigaTrainingNumbersEonResult& numbers,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const eon::NativeRuntimeMemoryCheckpoint& checkpoint) {
    using namespace eon;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch seed{"test-deuteros-training-view-live-replay", true, {}};
    const auto live_byte = [&checkpoint](std::uint32_t address) {
        const NativeRuntimeLocation location{NativeRuntimeAddressSpace::linear, std::nullopt, address};
        const auto cell = std::lower_bound(checkpoint.initialized_bytes.begin(),
            checkpoint.initialized_bytes.end(), location,
            [](const auto& item, const auto& target) { return item.location < target; });
        assert(cell != checkpoint.initialized_bytes.end() && cell->location == location);
        return cell->value;
    };
    for (const auto& [address, size] : std::array<std::pair<std::uint32_t, std::uint32_t>, 9>{{
        {0x2422c, 10}, {0x41396, 14}, {0x41fd2, 4}, {0x41bb4, 0xbe}, {0x41c72, 0xd2},
        {0x2e51c, 0x42}, {0x468ea, 10356}, {0x12fec, 4}, {0x1f168, 4}}}) {
        for (std::uint32_t offset = 0; offset < size; ++offset)
            seed.effects.push_back({seed.effects.size() + 1U,
                {NativeRuntimeAddressSpace::linear, std::nullopt, address + offset},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian,
                live_byte(address + offset)});
    }
    assert(memory.apply(seed).accepted);
    const auto replay = advance_deuteros_amiga_training_view(palette, graphics, memory);
    if (!replay.accepted) throw std::runtime_error("Deuteros Training view replay: " + replay.error);
    assert(replay.destination == view.destination && replay.source == view.source
        && replay.selection_sequence == view.selection_sequence);
    std::vector<std::uint8_t> pixels;
    pixels.reserve(replay.output_bytes);
    std::uint32_t compared = 0, overwritten = 0;
    for (std::uint32_t plane = 0; plane < 4; ++plane)
        for (std::uint32_t row = 0; row < 168; ++row)
            for (std::uint32_t col = 0; col < 34; ++col) {
                const auto address = view.destination + plane * 0x1f40U + row * 0x28U + col;
                const auto byte = memory.read_linear_range(address, 1);
                assert(byte);
                pixels.push_back((*byte)[0]);
                const auto offset = address - graphics.display_base - plane * 0x1f40U;
                const auto x = offset % 0x28U, y = offset / 0x28U;
                if ((y >= 93 && y < 171 && x >= 16 && x < 38)
                    || deuteros_amiga_training_number_covers(address, graphics, numbers)) {
                    ++overwritten;
                    continue;
                }
                assert(live_byte(address) == (*byte)[0]);
                ++compared;
            }
    assert(compared + overwritten == replay.output_bytes && overwritten == 4U * (78U * 22U + 8U * 4U)
        && blit.destination == graphics.display_base + 0xe98U && blit.copied_bytes == 4U * 78U * 22U);
    assert(to_hex(sha256(pixels)) == "b61d2ecd59a809c2285e594c2b633dc169d0b3151acebbb954ac5bd01f2d3616");
}
