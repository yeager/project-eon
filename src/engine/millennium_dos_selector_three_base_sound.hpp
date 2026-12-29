#pragma once

#include "engine/millennium_dos_selector_three_clock.hpp"

namespace eon {

// $87d0 tail-calls $bcf4 after the clock has already updated the bases.
// The return goes to $7b8f, without repeating either clock or base updates.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
finish_millennium_dos_selector_three_base_sound(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Base sound requires the owned selector-three pending descriptor";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.status_update_dispatch || prior.status_update_selector_one
        || prior.next_instruction != 0x87d0 || prior.next_target != 0xbcf4
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto cs = prior.game_segment;
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0x87bbU, 0x19U}, {0xbcadU, 0x18U},
             {0xbcc5U, 0x2fU}, {0xbcf4U, 0x38U}, {0xbd2cU, 0x19U}, {0xbe1eU, 0x0aU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    const auto pending = word(0xda2e), table = word(0x0116);
    const auto cursor = byte(0xdad7), enabled = byte(0xda41);
    if (byte(0xda1d) != 3 || word(0x86b4) != 24 || word(0xdb44) != 0
        || !pending || *pending > 0x7fffU || !table || !*table || !cursor || *cursor > 7 || !enabled
        || word(0xbcc3) != 0xbe1e || word(0xbd27) != 0xbd2c) return out;
    const auto pointer = memory.read_dos_owned_byte(*table, static_cast<std::uint16_t>(*pending * 2U));
    const auto high = memory.read_dos_owned_byte(*table, static_cast<std::uint16_t>(*pending * 2U + 1U));
    if (!pointer || !high) return out;
    std::array<std::uint8_t, 0x2a> queue{};
    for (unsigned i = 0; i < queue.size(); ++i) {
        const auto v = byte(0xda6fU + i);
        if (!v) return out;
        queue[i] = *v;
    }
    out.effects = {"millennium-selector-three-base-sound-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    using W = MemoryTransferElementWidth;
    const auto put = [&](unsigned at, W width, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    put(0xda41, W::byte, 1);
    if (*cursor < 7) put(0xdad7, W::byte, static_cast<std::uint8_t>(*cursor + 1U));
    for (unsigned i = 0; i < queue.size(); ++i) put(0xda75U + i, W::byte, queue[i]);
    put(0xda46, W::word, 11); put(0xda48, W::word, static_cast<std::uint16_t>(*pointer | (*high << 8U)));
    put(0xda4a, W::word, 0x15a);
    out.checkpoint = prior;
    out.checkpoint.next_instruction = 0x7b8f;
    out.checkpoint.next_target = 0xa144;
    out.checkpoint.research_timer_saved_da20 = 0;
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon
