#pragma once

#include "engine/deuteros_atari_state0_initial_palette.hpp"

namespace eon {

// Virtual bytes correspond to [$1502e,$151ae). The other source
// destinations are separate globals. No host memory is addressed.
struct DeuterosAtariVirtualPaletteMemory {
    std::uint64_t generation = 0;
    std::uint64_t sequence = 0;
    std::array<std::uint8_t, 0x180> objects{};
    std::uint8_t flag_14a8d = 0;
    std::uint8_t byte_14a8c = 0;
    std::uint32_t sprite_1740a = 0;
    std::array<std::uint16_t, 16> display_palette{};
};

struct DeuterosAtariPaletteTrap {
    std::uint64_t generation = 0;
    std::uint64_t sequence = 0;
    std::uint32_t palette_address = 0;
    std::uint32_t stop_before_address = 0;
};

// Commit exactly the writes made by $151ae through $15224.
// The XBIOS palette operation remains a separate service.
[[nodiscard]] inline std::optional<DeuterosAtariPaletteTrap>
advance_deuteros_atari_state0_palette_header(
    const DeuterosAtariState0InitialPayload& payload,
    DeuterosAtariVirtualPaletteMemory& memory) {
    const auto setup = project_deuteros_atari_state0_palette(payload);
    if (!setup || !memory.generation || memory.generation != setup->generation
        || memory.sequence == UINT64_MAX) return std::nullopt;
    auto next = memory;
    const auto put_word = [&](std::uint32_t address, std::uint16_t value) {
        const auto i = static_cast<std::size_t>(address - 0x1502e);
        next.objects[i] = static_cast<std::uint8_t>(value >> 8U);
        next.objects[i + 1] = static_cast<std::uint8_t>(value);
    };
    const auto put_long = [&](std::uint32_t address, std::uint32_t value) {
        put_word(address, static_cast<std::uint16_t>(value >> 16U));
        put_word(address + 2, static_cast<std::uint16_t>(value));
    };
    put_word(0x1502e, 0);
    put_word(0x15180, setup->object_count);
    for (std::size_t i = 0; i < setup->object_pointers.size(); ++i)
        put_long(0x15182 + static_cast<std::uint32_t>(i * 4), setup->object_pointers[i]);
    put_long(0x1519e, setup->palette_address);
    put_long(0x151a2, setup->optional_address);
    next.flag_14a8d = setup->optional_flag ? 1 : 0;
    next.sprite_1740a = setup->sprite_address;
    put_long(0x151a6, setup->next_address);
    put_long(0x151aa, setup->last_address);
    next.byte_14a8c = static_cast<std::uint8_t>(setup->last_word);
    ++next.sequence;
    memory = next;
    return DeuterosAtariPaletteTrap{next.generation, next.sequence,
        setup->palette_address, 0x15236};
}

// Model XBIOS 6 against the owned virtual display palette. A failed
// service leaves all virtual state unchanged.
[[nodiscard]] inline bool complete_deuteros_atari_state0_palette_xbios6(
    const DeuterosAtariState0InitialPayload& payload,
    const DeuterosAtariPaletteTrap& trap, const bool allow_virtual_xbios6,
    DeuterosAtariVirtualPaletteMemory& memory) {
    const auto setup = project_deuteros_atari_state0_palette(payload);
    if (!allow_virtual_xbios6 || !setup || !trap.generation
        || trap.generation != memory.generation || trap.generation != setup->generation
        || trap.sequence != memory.sequence || memory.sequence == UINT64_MAX
        || trap.palette_address != setup->palette_address || trap.stop_before_address != 0x15236)
        return false;
    memory.display_palette = setup->palette;
    ++memory.sequence;
    return true;
}

} // namespace eon
