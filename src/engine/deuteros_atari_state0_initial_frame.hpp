#pragma once

#include "engine/deuteros_atari_state0_palette_service.hpp"

namespace eon {

struct DeuterosAtariVirtualVbl {
    std::uint64_t generation = 0;
    std::uint64_t sequence = 0;
    std::uint32_t queue_address = 0;
    std::uint32_t slot_4 = 0;
    std::uint32_t saved_clock_14a28 = 0;
};

struct DeuterosAtariVblReceipt {
    std::uint64_t generation = 0;
    std::uint64_t sequence = 0;
};

// $14afe uses Supexec to run $14ad8. The caller owns the virtual
// VBL queue and clock. No host interrupt is installed.
[[nodiscard]] inline std::optional<DeuterosAtariVblReceipt>
advance_deuteros_atari_state0_vbl(
    const std::span<const std::uint8_t> loaded,
    const DeuterosAtariState0InitialPayload& payload,
    const DeuterosAtariPaletteTrap& trap, const bool allow_virtual_supexec,
    const std::uint32_t clock_4ba, DeuterosAtariVirtualPaletteMemory& palette,
    DeuterosAtariVirtualVbl& vbl) {
    const auto setup = project_deuteros_atari_state0_palette(payload);
    if (!allow_virtual_supexec || !setup || setup->optional_address
        || !trap.generation || trap.generation != payload.generation
        || trap.generation != palette.generation || trap.sequence == UINT64_MAX
        || palette.sequence != trap.sequence + 1 || palette.sequence == UINT64_MAX
        || trap.stop_before_address != 0x15236 || trap.palette_address != setup->palette_address
        || vbl.generation != trap.generation || !vbl.queue_address
        || vbl.sequence == UINT64_MAX || loaded.size() != 0x4800
        || to_hex(sha256(loaded)) != "59c2ccb158f6382273ba903377eaf1ab130c91ea1fb135fb1e194270d14fb3b2"
        || to_hex(sha256(loaded.subspan(0x18d8, 0x1a))) !=
            "9db06b81f308d24ee36c3d8a1700276e366cc61ab03fdff657a0bf1041a3748d"
        || to_hex(sha256(loaded.subspan(0x18fe, 0x10))) !=
            "8eb6c8378a0ea1b761788e993dbdd1b960f7f08ea7b2df82276e175d2a1700ca")
        return std::nullopt;
    vbl.saved_clock_14a28 = clock_4ba;
    vbl.slot_4 = 0x14a8e;
    ++vbl.sequence;
    ++palette.sequence;
    return DeuterosAtariVblReceipt{vbl.generation, vbl.sequence};
}

struct DeuterosAtariFirstFrame {
    std::uint64_t generation = 0;
    std::uint16_t active_count = 0;
    std::uint16_t frame_counter = 0;
    std::uint32_t screen_address = 0;
    std::uint32_t stop_before_address = 0;
};

// $1524e copies object headers to $15030, and the first $1528c
// pass decrements each type-3 wait. $1556a clears the selected
// screen; $15344 skips objects whose first word is $ff. Stop before
// Setscreen rather than assuming a display service has completed.
[[nodiscard]] inline std::optional<DeuterosAtariFirstFrame>
advance_deuteros_atari_state0_first_frame(
    const std::span<const std::uint8_t> loaded,
    const DeuterosAtariState0InitialPayload& payload,
    const DeuterosAtariVblReceipt& receipt, DeuterosAtariVirtualVbl& vbl,
    DeuterosAtariVirtualPaletteMemory& palette,
    const std::uint16_t counter_before, const std::uint32_t screen_25f0,
    const std::uint32_t screen_25f4, const std::uint32_t owned_screen_address,
    const std::span<std::uint8_t> slots, const std::span<std::uint8_t> screen) {
    const auto setup = project_deuteros_atari_state0_palette(payload);
    if (!setup || !receipt.generation || receipt.generation != payload.generation
        || receipt.generation != vbl.generation || receipt.generation != palette.generation
        || !receipt.sequence || receipt.sequence != vbl.sequence || vbl.sequence == UINT64_MAX
        || palette.sequence == UINT64_MAX || vbl.slot_4 != 0x14a8e
        || setup->object_count != 4 || counter_before != 0 || slots.size() != 4 * 0x18
        || screen.size() != 32000 || loaded.size() != 0x4800
        || to_hex(sha256(loaded)) != "59c2ccb158f6382273ba903377eaf1ab130c91ea1fb135fb1e194270d14fb3b2"
        || to_hex(sha256(loaded.subspan(0x204e, 0x3e))) !=
            "ee69b08d54faa9c510c3bcaf08be3c1b8f390ead9fb87cfa2747c5ca4e318896"
        || to_hex(sha256(loaded.subspan(0x236a, 0x68))) !=
            "1b4862b45853259f6593f67552293c10782307c2abca4b7dbd646d0ea2424083")
        return std::nullopt;
    constexpr std::uint16_t counter = 1;
    const auto selected_screen = (counter & 1U) ? screen_25f0 : screen_25f4;
    if (selected_screen != owned_screen_address || selected_screen < 0x8000
        || selected_screen > 0x80000U - 32000 || (selected_screen & 0xffU))
        return std::nullopt;
    std::array<std::uint8_t, 4 * 0x18> next{};
    std::copy(slots.begin(), slots.end(), next.begin());
    const auto bytes = std::span(payload.payload_read);
    for (std::size_t n = 0; n < 4; ++n) {
        const auto address = setup->object_pointers[n];
        if (address < 0x273a2U || address - 0x273a2U > payload.requested_bytes - 10)
            return std::nullopt;
        const auto at = static_cast<std::size_t>(address - 0x273a2U);
        const auto word = [&](std::size_t i) {
            return static_cast<unsigned>((bytes[i] << 8U) | bytes[i + 1]);
        };
        if (word(at) != 0xff || word(at + 6) != 3 || word(at + 8) != 1)
            return std::nullopt;
        const auto slot = n * 0x18;
        std::copy_n(bytes.begin() + static_cast<std::ptrdiff_t>(at), 10,
            next.begin() + static_cast<std::ptrdiff_t>(slot));
        const auto script = address + 10;
        for (unsigned i = 0; i < 4; ++i)
            next[slot + 0x10 + i] = static_cast<std::uint8_t>(script >> (24U - i * 8U));
        next[slot + 8] = 0;
        next[slot + 9] = 0;
    }
    std::copy(next.begin(), next.end(), slots.begin());
    std::fill(screen.begin(), screen.end(), 0);
    ++vbl.sequence;
    ++palette.sequence;
    return DeuterosAtariFirstFrame{payload.generation, 4, counter, selected_screen, 0x155c4};
}

} // namespace eon
