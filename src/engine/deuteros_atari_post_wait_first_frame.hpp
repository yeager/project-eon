#pragma once
#include "engine/deuteros_atari_state0_initial_palette.hpp"

namespace eon {
struct AtariPostWaitFirstFrame {
    std::uint16_t counter;
    std::uint32_t screen_address;
    std::uint32_t stop_before_address;
};

// $1524e and the first $1528c after $151ae for the source selection 1.
// Palette, sound setup and VBL installation must already be owned.
inline std::optional<AtariPostWaitFirstFrame> project_atari_post_wait_first_frame(
    const DeuterosAtariState0InitialPayload& payload, bool services_completed,
    std::uint16_t counter_before, std::uint32_t screen_25f0,
    std::uint32_t screen_25f4, std::uint32_t owned_screen,
    std::span<std::uint8_t> slots, std::span<std::uint8_t> screen) {
    const auto setup = project_deuteros_atari_state0_palette(payload);
    if (!services_completed || !setup || payload.logical_offset != 0x3de00
        || setup->object_count != 6 || slots.size() != 6 * 0x18 || screen.size() != 32000)
        return std::nullopt;
    const auto counter = static_cast<std::uint16_t>(counter_before + 1U);
    const auto selected = counter & 1U ? screen_25f0 : screen_25f4;
    if (selected != owned_screen || selected < 0x8000 || selected > 0x80000U - 32000
        || (selected & 0xffU)) return std::nullopt;
    std::array<std::uint8_t, 6 * 0x18> next{};
    std::copy(slots.begin(), slots.end(), next.begin());
    const auto bytes = std::span(payload.payload_read);
    const auto word = [&](std::size_t p) -> unsigned { return (bytes[p] << 8U) | bytes[p + 1]; };
    for (std::size_t n = 0; n < 6; ++n) {
        const auto address = setup->object_pointers[n];
        if (address < 0x273a2U || address - 0x273a2U > payload.requested_bytes - 10)
            return std::nullopt;
        const auto p = static_cast<std::size_t>(address - 0x273a2U);
        if (word(p) != 0xff || word(p + 6) != 3 || word(p + 8) != 1) return std::nullopt;
        const auto slot = n * 0x18;
        std::copy_n(bytes.begin() + static_cast<std::ptrdiff_t>(p), 10,
                    next.begin() + static_cast<std::ptrdiff_t>(slot));
        const auto script = address + 10;
        for (unsigned i = 0; i < 4; ++i)
            next[slot + 0x10 + i] = static_cast<std::uint8_t>(script >> (24U - i * 8U));
        // $152be decrements the type-3 wait.
        next[slot + 8] = next[slot + 9] = 0;
    }
    std::copy(next.begin(), next.end(), slots.begin());
    std::fill(screen.begin(), screen.end(), 0);
    return AtariPostWaitFirstFrame{counter, selected, 0x155c4};
}
}
