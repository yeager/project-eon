#pragma once

#include "engine/millennium_amiga_display_select_prefix.hpp"
#include "engine/millennium_amiga_display_init_prefix.hpp"
#include "engine/millennium_amiga_display_pointer_prefix.hpp"
#include "engine/millennium_amiga_display_mode_prefix.hpp"
#include "engine/millennium_amiga_display_row_prefix.hpp"

namespace eon {

struct MillenniumAmigaDisplayInitialization {
    std::array<MillenniumAmigaDisplayInitWrite, 7> initial_writes{};
    std::array<std::uint32_t, 4> bitplane_pointers{};
    std::uint16_t mode = 0, pointer_word = 0;
    std::uint8_t width = 0, setting = 0;
    std::uint32_t next_instruction = 0;
};

// Local display initialization after the table call returns. The caller
// supplies the owned setting byte and must apply these stores to owned memory.
[[nodiscard]] inline std::optional<MillenniumAmigaDisplayInitialization>
millennium_amiga_display_initialization(std::span<const std::uint8_t> stage,
    std::uint32_t entry, std::uint32_t a3, std::uint16_t d0, std::uint8_t setting) {
    if (entry != 0x49458 || a3 != 0x49408 || d0 || stage.size() != 0x24200)
        return std::nullopt;
    const auto byte = [&](std::uint32_t at) { return stage[at - 0x41000]; };
    const auto word = [&](std::uint32_t at) {
        return static_cast<std::uint16_t>((std::uint16_t(byte(at)) << 8U) | byte(at+1));
    };
    const auto select = millennium_amiga_display_select_prefix(stage, entry, a3, d0,
        byte(0x49b72), byte(0x49b73), setting);
    if (!select) return std::nullopt;
    const auto init = millennium_amiga_display_init_prefix(stage, select->next_instruction, 0x49994);
    if (!init) return std::nullopt;
    const auto pointer = millennium_amiga_display_pointer_prefix(stage, init->next_instruction,
        0x49994, d0, word(0x49b74));
    if (!pointer) return std::nullopt;
    const auto mode = millennium_amiga_display_mode_prefix(stage, pointer->next_instruction, 0x49994);
    if (!mode) return std::nullopt;
    MillenniumAmigaDisplayInitialization result;
    result.initial_writes = init->writes;
    result.mode = mode->mode;
    result.width = select->width;
    result.setting = setting;
    result.pointer_word = pointer->pointer_word;
    for (unsigned i = 0; i < 4; ++i) {
        const auto indexed = word(0x49b74U + i * 2U);
        const auto offset = word(a3 + indexed);
        if (offset & 0x8000U) return std::nullopt;
        result.bitplane_pointers[i] = a3 + offset;
    }
    // The following stores configure the four planes and return at $494da.
    result.next_instruction = 0x494da;
    return result;
}

} // namespace eon
