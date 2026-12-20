#pragma once

#include "engine/millennium_dos_research_completion.hpp"

namespace eon {

// $8846 processes the second event independently of the first. This covers
// $887a..$88c4 before completion. A carry at progress 99 needs the separate
// $88a5 dispatch and must not be consumed here.
[[nodiscard]] inline MillenniumDosResearchCompletion advance_millennium_dos_research_secondary_clock(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    std::uint64_t generation, std::uint16_t cs) {
    MillenniumDosResearchCompletion out;
    out.error = "Research secondary clock requires the owned active event and unit step";
    if (!generation || !cs || game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at));
    };
    for (const auto& [start, count] : {std::pair{0x8846U, 0x7fU}, {0x86b6U, 0x11U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    const auto active = byte(0x1300), mode = byte(0x1301);
    const auto base_lo = byte(0x12dc), base_hi = byte(0x12dd);
    const auto lo = byte(0x1302), hi = byte(0x1303);
    if (!active || !mode || (*active && *mode < 3) || !base_lo || !base_hi
        || (static_cast<unsigned>(*base_lo) | (static_cast<unsigned>(*base_hi) << 8U)) < 7U
        || !lo || !hi || *hi > 1 || (*hi == 1 && *lo)
        || (!*lo && !*hi) || byte(0x86b4) != 1 || byte(0x86b5) != 0
        || byte(0xda22) != 0xcc || byte(0xda23) != 0x12) return out;
    const auto project = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    const unsigned record = 0x281bU + project;
    const auto progress = byte(record + 6U), rate = byte(record + 0x18U), fraction = byte(record + 0x19U);
    if (!progress || *progress > 100 || !rate || !fraction) return out;
    const unsigned sum = static_cast<unsigned>(*rate) + *fraction;
    if (sum > 255U && *progress == 99) return out;
    out.effects = {"millennium-research-secondary-clock-" + std::to_string(generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    put(record + 0x19U, static_cast<std::uint8_t>(sum));
    if (sum > 255U && *progress < 100) {
        const auto next = static_cast<std::uint8_t>(*progress + 1U);
        put(record + 6U, next);
        put(0x1306, next);
    }
    out.generation = generation; out.segment = cs; out.project = project;
    out.next_instruction = 0x86e2; out.accepted = true; out.error.clear(); return out;
}

// $890b calls $8636 after the second event's successful output and sound
// queue. MUL supplies DX:AX, so $12de comes from the product's middle bits.
[[nodiscard]] inline MillenniumDosResearchCompletion finish_millennium_dos_research_secondary_dispatch(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosResearchCompletion& request, const MillenniumDosResearchSoundReturn& sound) {
    MillenniumDosResearchCompletion out;
    out.error = "Research secondary dispatch requires the owned output, sound return and thresholds";
    if (!request.accepted || !request.generation || !request.segment || !request.project
        || request.next_instruction != 0x890b || request.next_target != 0xbcf4
        || !sound.eon_owned || sound.original_execution_observed || sound.generation != request.generation
        || sound.segment != request.segment || sound.project != request.project || sound.return_instruction != 0x890b
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(request.segment, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0x890bU, 4U}, {0x8636U, 0x7eU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    if (word(0xda22) != 0x12cc || word(0x1302) != request.project || byte(0x1306) != 100) return out;
    const auto fraction = byte(0x12e5), flag = byte(0x12f7);
    const auto factor = word(0x12e2);
    const auto progress = byte(0x1306), mode = byte(0x1300), mode_flag = byte(0x1301);
    if (!fraction || !factor || !flag || !progress || !mode || !mode_flag) return out;
    const auto lookup = word(0x7bfcU + 2U * *fraction);
    if (!lookup) return out;
    const std::uint32_t product = static_cast<std::uint32_t>(*lookup) * (*fraction ? *factor : 0x100U);
    const auto value = static_cast<std::uint16_t>(product >> 8U);
    const auto reduced = static_cast<std::uint16_t>(value - 7U);
    std::uint16_t adjustment = 0;
    bool clear_flag = false;
    if (*flag) {
        const auto threshold = word(0x12f4);
        if (!threshold) return out;
        if (reduced < *threshold) clear_flag = true;
        else adjustment = *threshold;
    }
    // At progress 100, $868a skips the second threshold and mode write.
    out.effects = {"millennium-research-secondary-dispatch-" + std::to_string(request.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](unsigned at, MemoryTransferElementWidth width, std::uint16_t data) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, request.segment, at}, width,
            NativeRuntimeByteOrder::little_endian, data});
    };
    put(0x12de, MemoryTransferElementWidth::word, value);
    if (clear_flag) put(0x12f7, MemoryTransferElementWidth::byte, 0);
    put(0x12e0, MemoryTransferElementWidth::word, static_cast<std::uint16_t>(adjustment + 7U));
    out.generation = request.generation; out.segment = request.segment; out.project = request.project;
    out.next_instruction = 0x86e2; out.accepted = true; out.error.clear(); return out;
}

} // namespace eon
