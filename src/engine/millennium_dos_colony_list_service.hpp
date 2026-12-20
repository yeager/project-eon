#pragma once

#include "engine/millennium_dos_colony_panel_setup.hpp"

namespace eon {

enum class MillenniumDosColonyListPhase { color, position, text, complete };

// Logical continuation of $72b5. The host must service each requested call
// before supplying its return address. No original stack is reconstructed.
struct MillenniumDosColonyListCursor {
    std::uint64_t generation = 0;
    std::uint16_t cs = 0, index = 0, count = 0;
    std::uint16_t instruction = 0, target = 0, ax = 0;
    MillenniumDosColonyListPhase phase = MillenniumDosColonyListPhase::color;
};

namespace detail {
[[nodiscard]] inline bool colony_list_source(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, std::uint16_t cs, unsigned count) {
    if (!cs || !count || count > 27 || game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return false;
    const auto byte = [&](unsigned at) {
        return memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at));
    };
    for (const auto& [start, size] : {std::pair{0x72b5U, 0x44U}, {0x06c3U, 0x0cU},
             {0x073cU, 0x42U}, {0x0666U, 0x15U}})
        for (unsigned i = 0; i < size; ++i)
            if (byte(start + i) != game[start + i - 0x100U]) return false;
    if (byte(0xda26) != count + 1U || byte(0x6e95) != count) return false;
    for (unsigned i = 0; i < count; ++i) {
        const unsigned record = 0x1384U + i * 0xc0U;
        if (byte(0x6e99U + i * 2U) != (record & 0xffU)
            || byte(0x6e9aU + i * 2U) != (record >> 8U)
            || !byte(record + 2U) || !byte(record + 3U)) return false;
    }
    return true;
}

[[nodiscard]] inline std::uint16_t colony_list_position(unsigned index) {
    // $72c5 copies DX before advancing the row and wrapping after ten.
    return static_cast<std::uint16_t>(((7U + index % 10U) << 8U) | (4U + 12U * (index / 10U)));
}
[[nodiscard]] inline std::uint16_t colony_list_color(unsigned index) {
    return ((7U + index % 10U) & 1U) ? 0x0f : 0x0e;
}
inline void colony_list_request_color(MillenniumDosColonyListCursor& cursor) {
    cursor.phase = MillenniumDosColonyListPhase::color;
    cursor.instruction = 0x72e1; cursor.target = 0x06c3;
    cursor.ax = colony_list_color(cursor.index);
}
} // namespace detail

[[nodiscard]] inline std::optional<MillenniumDosColonyListCursor>
begin_millennium_dos_colony_list(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, const MillenniumDosPostGxSequenceCheckpoint& prior) {
    if (!prior.generation || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.cx != 0x71ca
        || prior.next_instruction != 0x7218 || prior.next_target != 0x72b5) return std::nullopt;
    const auto count = memory.read_dos_owned_byte(prior.game_segment, 0x6e95);
    if (!count || !detail::colony_list_source(game, memory, prior.game_segment, *count)) return std::nullopt;
    MillenniumDosColonyListCursor cursor;
    cursor.generation = prior.generation; cursor.cs = prior.game_segment; cursor.count = *count;
    detail::colony_list_request_color(cursor);
    return cursor;
}

[[nodiscard]] inline std::optional<MillenniumDosColonyListCursor>
resume_millennium_dos_colony_list(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, const MillenniumDosColonyListCursor& prior,
    std::uint16_t returned_target, std::uint16_t returned_to) {
    if (!prior.generation || prior.index >= prior.count
        || !detail::colony_list_source(game, memory, prior.cs, prior.count)) return std::nullopt;
    auto next = prior;
    using Phase = MillenniumDosColonyListPhase;
    if (prior.phase == Phase::color && prior.instruction == 0x72e1 && prior.target == 0x06c3
        && prior.ax == detail::colony_list_color(prior.index)
        && returned_target == 0x06c3 && returned_to == 0x72e1
        && memory.read_dos_owned_byte(prior.cs, 0x011e) == prior.ax) {
        next.phase = Phase::position; next.instruction = 0x72e5; next.target = 0x073c;
        next.ax = detail::colony_list_position(prior.index);
    } else if (prior.phase == Phase::position && prior.instruction == 0x72e5 && prior.target == 0x073c
        && prior.ax == detail::colony_list_position(prior.index)
        && returned_target == 0x073c && returned_to == 0x72e5) {
        const auto lo = memory.read_dos_owned_byte(prior.cs, static_cast<std::uint16_t>(0x1386U + 0xc0U * prior.index));
        const auto hi = memory.read_dos_owned_byte(prior.cs, static_cast<std::uint16_t>(0x1387U + 0xc0U * prior.index));
        if (!lo || !hi) return std::nullopt;
        next.phase = Phase::text; next.instruction = 0x72f3; next.target = 0x0666;
        next.ax = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    } else if (prior.phase == Phase::text && prior.instruction == 0x72f3 && prior.target == 0x0666
        && returned_target == 0x0666 && returned_to == 0x72f3) {
        const unsigned at = 0x1386U + 0xc0U * prior.index;
        const auto lo = memory.read_dos_owned_byte(prior.cs, static_cast<std::uint16_t>(at));
        const auto hi = memory.read_dos_owned_byte(prior.cs, static_cast<std::uint16_t>(at + 1U));
        if (!lo || !hi || prior.ax != static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U)))
            return std::nullopt;
        ++next.index;
        if (next.index == next.count) {
            next.phase = Phase::complete; next.instruction = 0x72f8; next.target = 0;
        } else detail::colony_list_request_color(next);
    } else return std::nullopt;
    return next;
}

} // namespace eon
