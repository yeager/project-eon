#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "data/sha256.hpp"

namespace eon {

// The completion display at $7fb0 installs two hit records at $312f.
// The first selects $9d19. The normal global hit list takes precedence.
// This only models the hit and callback dispatch. Cursor hiding, screen
// restoration and building the completed list remain separate operations.
struct MillenniumDosSecondaryInput {
    bool accepted = false;
    NativeRuntimeEffectBatch effects;
    std::uint16_t callback = 0;
};

[[nodiscard]] inline MillenniumDosSecondaryInput sample_millennium_dos_secondary_input(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    std::uint16_t cs, std::uint16_t instruction) {
    MillenniumDosSecondaryInput out;
    if (!cs || instruction != 0x7646 || game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(cs, at); };
    const auto word = [&](std::uint16_t at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(static_cast<std::uint16_t>(at + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0x7646U, 0x86U}, {0x75c8U, 0x2bU},
             {0x2fbfU, 0x50U}, {0x312fU, 0x10U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return out;
    const auto x = word(0x07da), y = word(0x07dc);
    if (byte(0x75a8) != 2 || word(0x75a6) != 0x312f || !x || !y || *x > 0x3fc || *y > 255)
        return out;
    const auto hit = [&](unsigned at) {
        const auto l = byte(static_cast<std::uint16_t>(at)), r = byte(static_cast<std::uint16_t>(at + 1U));
        const auto t = byte(static_cast<std::uint16_t>(at + 2U)), b = byte(static_cast<std::uint16_t>(at + 3U));
        return l && r && t && b && (*x >> 2U) >= *l && (*x >> 2U) < *r && *y >= *t && *y < *b;
    };
    for (unsigned i = 0; i < 10; ++i) if (hit(0x2fbfU + 8U * i)) return out;
    if (!hit(0x312f) || byte(0x3133) != 0x40 || byte(0x3134) != 0 || word(0x3135) != 0x9d19)
        return out;
    if (byte(0x75a9) == 0x40) {
        if (word(0x75aa) != 0x9d19 || byte(0xda13) != 0) return out;
    } else {
        if (!byte(0x75a9)) return out;
        out.effects = {"millennium-secondary-hit-" + std::to_string(memory.revision()), true, {}};
        const auto put = [&](std::uint16_t at, MemoryTransferElementWidth width, std::uint16_t value) {
            out.effects.effects.push_back({out.effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, cs, at}, width,
                NativeRuntimeByteOrder::little_endian, value});
        };
        put(0x75a9, MemoryTransferElementWidth::byte, 0x40);
        put(0xda13, MemoryTransferElementWidth::byte, 0);
        put(0x75aa, MemoryTransferElementWidth::word, 0x9d19);
    }
    out.callback = 0x9d19;
    out.accepted = true;
    return out;
}

// Call only after the hover's graphics operations have returned. $7610
// dispatches the saved callback on the low mouse-button bit.
[[nodiscard]] inline bool dispatch_millennium_dos_secondary_input(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    std::uint16_t cs, std::uint16_t instruction, std::optional<MillenniumDosMouseState> mouse) {
    if (!cs || instruction != 0x7610 || !mouse || mouse->buttons != 1
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return false;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(cs, at); };
    for (const auto& [start, count] : {std::pair{0x7610U, 0x0aU}, {0x76cfU, 0x20U}, {0x09faU, 0x51U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return false;
    return byte(0x75a8) == 2 && byte(0x75a6) == 0x2f && byte(0x75a7) == 0x31
        && byte(0x75a9) == 0x40 && byte(0x75aa) == 0x19 && byte(0x75ab) == 0x9d
        && byte(0xda13) == 0 && byte(0xda1e) == 0;
}

} // namespace eon
