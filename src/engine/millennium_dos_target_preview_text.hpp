#pragma once

#include "engine/millennium_dos_research_screen.hpp"
#include "engine/millennium_dos_post_gx_table_call_eon.hpp"

namespace eon {

struct MillenniumDosTargetPreviewTextCall {
    std::uint16_t return_ip = 0, target = 0, argument = 0, inline_source = 0;
};

struct MillenniumDosTargetPreviewText {
    bool accepted = false;
    std::string error;
    MillenniumDosResearchSavedScreen saved;
    std::vector<MillenniumDosTargetPreviewTextCall> calls;
    std::uint16_t next_instruction = 0;
};

// Plan the calls in $b7bc through $b836. Each call still needs its own
// text/cursor service. Inline source is a code location, never display text.
[[nodiscard]] inline MillenniumDosTargetPreviewText plan_millennium_dos_target_preview_text(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory, MillenniumDosResearchSavedScreen saved) {
    MillenniumDosTargetPreviewText out;
    out.error = "Target preview text requires its owned caller, coordinates and saved panel";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.next_instruction != 0xb0bc || prior.next_target != 0xb7bc
        || saved.generation != prior.generation || !saved.segment || saved.offset > 0x4200
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) { return memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at)); };
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0xb7bcU, 0x7dU}, {0xb0a8U, 0x18U},
             {0x0666U, 0x1cU}, {0x04d36U, 0x10U}, {0x0700U, 0x15U}, {0x05c2U, 6U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    const auto index = word(0xada6), distance = word(0xada4);
    if (!index || !distance || word(0x010a) != saved.offset || word(0x010c) != saved.segment
        || word(0x0107) != 0xa000 || byte(0xda05) != 4) return out;
    const unsigned days = *distance / 24U, hours = *distance % 24U;
    const unsigned years = days / 365U, remaining_days = days % 365U;
    out.calls = {{0xb7c1, 0x0edb, 0, 0}, {0xb7c7, 0x4d36, 0x12, 0},
        {0xb7d4, 0x0666, 0x14b, 0}, {0xb7d4, 0x0666, 0x14c, 0}, {0xb7d4, 0x0666, 0x14d, 0},
        {0xb7dd, 0x0666, *index, 0}, {0xb7e3, 0x0666, 0x14e, 0}};
    if (years) {
        out.calls.push_back({0xb7ff, 0x0700, static_cast<std::uint16_t>(years), 0});
        out.calls.push_back({0xb802, 0x05c2, 0, 0xb802});
    }
    if (remaining_days) {
        out.calls.push_back({0xb817, 0x06f6, static_cast<std::uint16_t>(remaining_days), 0});
        out.calls.push_back({0xb81a, 0x05c2, 0, 0xb81a});
    }
    if (hours) {
        out.calls.push_back({0xb82b, 0x0700, static_cast<std::uint16_t>(hours), 0});
        out.calls.push_back({0xb82e, 0x05c2, 0, 0xb82e});
    }
    out.calls.push_back({0xb839, 0x0666, 0x14f, 0});
    out.saved = saved; out.next_instruction = 0xb839;
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon
