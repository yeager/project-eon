#pragma once

#include "engine/millennium_dos_secondary_special_branch.hpp"
#include <array>

namespace eon {

// Special records share $9f17's translation and second-slot stores.
// Return at $9f67 so the caller can execute the special branch separately.
[[nodiscard]] inline MillenniumDosSecondarySelection select_millennium_dos_secondary_special(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    std::uint64_t generation, std::uint16_t cs, std::uint16_t target, std::uint16_t ip) {
    MillenniumDosSecondarySelection out;
    if (!generation || !cs || target != 0x4bf7 || ip != 0x9f1d || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return out;
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0x9f17U, 0xb6U}, {0x9cb8U, 0x17U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    const auto ordinal = word(0x9726), source = word(0x972c), count = word(0x972e);
    if (word(0xda20) != 0x12cc || word(0x972a) != 0x9a22 || !ordinal || !*ordinal
        || !count || *count > 23 || *ordinal > *count || !source
        || *source != 0x9a22U + (*ordinal - 1U) * 0x1cU) return out;
    const auto kind = byte(*source);
    if (!kind || *kind >= 23) return out;
    const auto translated = byte(0x9cb8U + *kind);
    if (!translated || *translated >= 23) return out;
    const unsigned record = 0x281cU + *translated * 0x1cU;
    const auto type = byte(record), progress = byte(record + 6U);
    const auto capacity = word(record + 0x1aU);
    if (!type || (*type != 0x12 && *type != 0x14) || !progress || *progress > 100
        || !capacity || byte(record + 7U) != 100) return out;
    const auto project = static_cast<std::uint16_t>(record - 0x281cU + 1U);
    out.effects = {"millennium-secondary-special-select-" + std::to_string(generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](unsigned at, MemoryTransferElementWidth width, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    using W = MemoryTransferElementWidth;
    put(0x1300, W::word, 0); put(0x1302, W::word, project);
    if (*progress == 100) put(record + 6U, W::byte, 0);
    put(0x1306, W::byte, *progress == 100 ? 0 : *progress);
    put(0x1308, W::word, *capacity);
    out.project = project; out.next_instruction = 0x9f67;
    out.accepted = true;
    return out;
}

} // namespace eon
