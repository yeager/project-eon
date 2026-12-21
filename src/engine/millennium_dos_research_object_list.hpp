#pragma once

#include "engine/millennium_dos_research_secondary_list.hpp"

namespace eon {

// $b060 calls $9dd5 with DA13=$05. This uses the 39-record
// project table and the mode-five layout, before the first template.
[[nodiscard]] inline MillenniumDosSecondaryListStep begin_millennium_dos_research_object_list(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory) {
    MillenniumDosSecondaryListStep out;
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.next_instruction != 0xb060 || prior.next_target != 0x9dd5
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto cs = prior.game_segment;
    const auto byte = [&](unsigned at) { return memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at)); };
    const auto word = [&](std::uint16_t at) { return detail::millennium_f4_draw_word(memory, cs, at); };
    for (const auto& [start, count] : {std::pair{0xb060U, 0x0bU}, {0x9dd5U, 0xd2U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    if (byte(0xda13) != 5 || byte(0x07d8) != 0 || word(0x2810) != 0x2aa6 || word(0x2812) != 39)
        return out;
    constexpr std::array<std::uint16_t, 6> layout{8, 8, 10, 13, 13, 0x0705};
    for (unsigned i = 0; i < layout.size(); ++i)
        if (word(static_cast<std::uint16_t>(0x979eU + 2U * i)) != layout[i]) return out;
    out.effects = {"millennium-research-object-list-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](unsigned at, std::uint16_t value, MemoryTransferElementWidth width) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    using W = MemoryTransferElementWidth;
    put(0x9726, 5, W::word); put(0x972a, 0x2aa6, W::word); put(0x972e, 39, W::word);
    for (unsigned i = 0; i < 5; ++i) put(0x9758U + 2U * i, layout[i], W::word);
    put(0x7c13, layout[5], W::word); put(0x9ccf, 8, W::byte); put(0x9cd0, 21, W::byte);
    put(0x7c16, 15, W::byte);
    out.cursor = {MillenniumDosF4DrawCall::template_stream, cs, 0, 0x05f7, 0x7c12, 0x9e30};
    out.accepted = true;
    return out;
}

// The first $05f7 template has returned. $9e30 selects the mode-five
// heading graphics stream ($b1 + $05). The stream itself remains pending.
[[nodiscard]] inline MillenniumDosSecondaryListStep advance_millennium_dos_research_object_list_heading(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosF4DrawCursor& previous, std::uint16_t target, std::uint16_t instruction) {
    MillenniumDosSecondaryListStep out;
    const auto cs = previous.segment;
    if (!detail::millennium_f4_draw_source(game, memory, cs)
        || previous.call != MillenniumDosF4DrawCall::template_stream || previous.index
        || previous.target != 0x05f7 || previous.argument != 0x7c12 || previous.return_instruction != 0x9e30
        || target != previous.target || instruction != previous.return_instruction
        || memory.read_dos_owned_byte(cs, 0xda13) != 5
        || detail::millennium_f4_draw_word(memory, cs, 0x9726) != 5
        || detail::millennium_f4_draw_word(memory, cs, 0x972a) != 0x2aa6
        || detail::millennium_f4_draw_word(memory, cs, 0x972e) != 39
        || detail::millennium_f4_draw_word(memory, cs, 0x975c) != 10
        || detail::millennium_f4_draw_word(memory, cs, 0x975e) != 13
        || detail::millennium_f4_draw_word(memory, cs, 0x9760) != 13
        || detail::millennium_f4_draw_word(memory, cs, 0x9ccf) != 0x1508
        || detail::millennium_f4_draw_word(memory, cs, 0x7c13) != 0x0705) return out;
    out.cursor = {MillenniumDosF4DrawCall::graphics, cs, 0, 0x0666, 0x00b6, 0x9e3f};
    out.accepted = true;
    return out;
}

} // namespace eon
