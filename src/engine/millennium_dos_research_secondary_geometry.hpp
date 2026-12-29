#pragma once

#include "engine/millennium_dos_research_secondary_rectangle.hpp"

namespace eon {

struct MillenniumDosSecondaryMouseLimit {
    std::uint16_t function = 0, minimum = 0, maximum = 0;
};

struct MillenniumDosSecondaryGeometry {
    bool accepted = false;
    std::string error;
    NativeRuntimeEffectBatch effects;
    // The caller must service these INT $33 requests in order before resuming.
    std::array<MillenniumDosSecondaryMouseLimit, 2> mouse_requests{};
    std::uint16_t return_instruction = 0, resume_target = 0;
};

// $4e4f sets mouse bounds, then returns to $4d5f. For row six, $4d61
// continues through $4d6b to $4e17 when $da05 is four. Drawing is separate.
[[nodiscard]] inline MillenniumDosSecondaryGeometry finish_millennium_dos_secondary_geometry(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    std::uint64_t generation, std::uint16_t cs, const MillenniumDosSecondaryRectangleCall& caller) {
    MillenniumDosSecondaryGeometry out;
    out.error = "Secondary geometry requires the owned row-six rectangle and mouse service";
    if (!generation || !cs || !caller.accepted || caller.si != 0x49ca || caller.ax != 1
        || caller.target != 0x4e4f || caller.return_instruction != 0x4d5f || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0x4d53U, 0x23U}, {0x4e4fU, 0x27U},
             {0x0b1bU, 0x20U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    constexpr std::array<std::uint16_t, 6> row{52, 32, 120, 256, 0, 1};
    for (unsigned i = 0; i < row.size(); ++i)
        if (word(0x49caU + 2U*i) != row[i]) return out;
    // $4e4f sets the same bounds before the $4d6b video-mode branch.
    if (byte(0xda13) != 6 || (byte(0xda05) != 4 && byte(0xda05) != 1)
        || byte(0x07d8) != 0 || byte(0x07d9) != 1)
        return out;
    out.mouse_requests = {{{8, 52, 166}, {7, 64, 568}}};
    out.effects = {"millennium-secondary-geometry-" + std::to_string(generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](unsigned at, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian, value});
    };
    put(0x07e6, 52); put(0x07e8, 166);
    put(0x07e2, 64); put(0x07e4, 568);
    out.return_instruction = 0x4d5f; out.resume_target = 0x4e17;
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon
