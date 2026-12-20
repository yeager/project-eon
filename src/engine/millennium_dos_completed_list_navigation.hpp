#pragma once

#include "engine/millennium_dos_completed_draw_live.hpp"
#include "engine/millennium_dos_f4_list_navigation.hpp"

namespace eon {

// $a0d6 is shared by the completed list. Its layout and record base differ
// from F4 and the primary Research list.
[[nodiscard]] inline MillenniumDosF4ListNavigation navigate_millennium_dos_completed_list(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory, std::uint16_t cs) {
    MillenniumDosF4ListNavigation out;
    out.error = "Completed navigation requires the owned $a0d6 layout";
    if (!cs || game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (unsigned i = 0; i < 0x6eU; ++i)
        if (byte(0xa0d6U + i) != game[0x9fd6U + i]) return out;
    constexpr std::array<std::uint16_t, 5> layout{6, 9, 16, 13, 13};
    for (unsigned i = 0; i < layout.size(); ++i)
        if (word(0x9758U + 2U * i) != layout[i]) return out;
    const auto count = word(0x972e), selected = word(0x9726), x = word(0x07da), y = word(0x07dc);
    if (byte(0xda1e) != 2 || byte(0xda13) != 0 || word(0x972a) != 0x9a22
        || !count || !*count || *count > 23 || !selected || *selected > *count || !x || !y) return out;
    out.selected = *selected;
    out.effects = {"millennium-completed-hover-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](unsigned at, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian, value});
    };
    const auto dy = static_cast<std::uint16_t>((*y >> 3U) - 9U);
    if (dy < 13) {
        const auto dx = static_cast<std::uint16_t>((*x >> 2U) - 6U);
        if (dx / 32U > 255U) return out;
        const auto index = static_cast<std::uint16_t>((dx / 32U) * 13U + dy);
        if (index >= *count) {
            out.selected = 0; out.draw_clear = true; put(0x9726, 0);
        } else if (index + 1U != *selected) {
            const auto record = static_cast<std::uint16_t>(0x9a22U + index * 0x1cU);
            const auto graphics = word(record + 2U);
            if (!graphics || *graphics > 0x7fff) return out;
            out.selected = static_cast<std::uint16_t>(index + 1U);
            out.draw_clear = true; out.draw_record = *graphics;
            put(0x9726, out.selected); put(0x972c, record);
        }
    }
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon
