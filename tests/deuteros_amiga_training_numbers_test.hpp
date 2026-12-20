#pragma once

#include "engine/deuteros_amiga_training_numbers_eon.hpp"

#include <algorithm>
#include <cassert>

inline bool deuteros_amiga_training_number_covers(std::uint32_t address,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const eon::DeuterosAmigaTrainingNumbersEonResult& numbers) {
    if (address < graphics.display_base || address - graphics.display_base >= 0x7d00U) return false;
    const auto offset = (address - graphics.display_base) % 0x1f40U;
    for (std::size_t field = 0; field < numbers.positions.size(); ++field) {
        const auto position = numbers.positions[field];
        const auto origin = (position - graphics.display_base) % 0x1f40U;
        if (offset >= origin && (offset - origin) / 0x28U < 8U
            && (offset - origin) % 0x28U < (field == 0 ? 4U : 3U)) return true;
    }
    return false;
}

inline void test_deuteros_amiga_training_numbers_live(
    const eon::DeuterosAmigaTrainingNumbersEonResult& result,
    const eon::DeuterosAmigaTrainingControlTextEonResult& control,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const eon::NativeRuntimeMemoryCheckpoint& memory) {
    using namespace eon;
    assert(result.accepted && result.eon_rendered && !result.original_execution_observed
        && result.generation == control.generation && result.selection_sequence == control.selection_sequence
        && (result.values == std::array<std::uint32_t, 4>{6000, 0, 0, 0})
        && (result.positions == std::array<std::uint32_t, 4>{graphics.display_base + 0x1047U,
            graphics.display_base + 0xf11U, graphics.display_base + 0xf19U, graphics.display_base + 0xf21U})
        && result.cursor_after == graphics.display_base + 0xf24U && result.stop_before_address == 0x242ca);
    std::vector<std::uint8_t> pixels;
    for (std::size_t field = 0; field < result.positions.size(); ++field) {
        const auto position = result.positions[field];
        for (std::uint32_t plane = 0; plane < 4; ++plane)
            for (std::uint32_t row = 0; row < 8; ++row)
                for (std::uint32_t col = 0; col < (field == 0 ? 4U : 3U); ++col) {
                    const NativeRuntimeLocation location{NativeRuntimeAddressSpace::linear, std::nullopt,
                        position + plane * 0x1f40U + row * 0x28U + col};
                    const auto cell = std::lower_bound(memory.initialized_bytes.begin(),
                        memory.initialized_bytes.end(), location,
                        [](const auto& item, const auto& target) { return item.location < target; });
                    assert(cell != memory.initialized_bytes.end() && cell->location == location);
                    pixels.push_back(cell->value);
                }
    }
    assert(to_hex(sha256(pixels)) == "7e3508d8d791539c6243bab0a3a34d465c4eb747cc6dfadd0b796d9376ddc5f7");
}
