#pragma once

#include "engine/millennium_dos_home_order_inline.hpp"
#include "engine/millennium_dos_target_order_text.hpp"

namespace eon {

// State 3 shares the $aec5 inline call with state 14. The preceding
// indexed text must have returned in the owned bank before entering it.
[[nodiscard]] inline std::optional<MillenniumDosHomeOrderInlineCursor>
begin_millennium_dos_target_order_inline(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& caller) {
    if (caller.next_instruction != 0xaec5 || caller.next_target || (caller.ax != 0x42 && caller.ax != 0x47))
        return std::nullopt;
    auto text_call = caller;
    text_call.next_target = 0x0666;
    const auto text = begin_millennium_dos_target_order_text(game, bank, memory, text_call);
    if (!text) return std::nullopt;
    const auto word = [&](std::uint16_t offset) -> std::optional<std::uint16_t> {
        const auto lo = memory.read_dos_owned_byte(caller.game_segment, offset);
        const auto hi = memory.read_dos_owned_byte(caller.game_segment, offset + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    if (word(0x05ca) != text->end + 1U || word(0x05cc) != text->stream.helper_segment)
        return std::nullopt;
    return begin_millennium_dos_home_order_inline(game, memory, caller);
}

[[nodiscard]] inline MillenniumDosHomeOrderInlineStep
advance_millennium_dos_target_order_inline(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> driver,
    const NativeRuntimeMemory& memory, const MillenniumDosVirtualVgaEonCheckpoint& vga,
    std::uint16_t driver_segment, const MillenniumDosHomeOrderInlineCursor& cursor) {
    MillenniumDosHomeOrderInlineStep out;
    out.result.error = "Target order inline stream requires its owned state 3 caller";
    auto text_call = cursor.caller;
    if (text_call.next_instruction != 0xaec5 || text_call.next_target
        || (text_call.ax != 0x42 && text_call.ax != 0x47))
        return out;
    text_call.next_target = 0x0666;
    if (!begin_millennium_dos_target_order_text(game, bank, memory, text_call)) return out;
    return advance_millennium_dos_home_order_inline(game, driver, memory, vga, driver_segment, cursor);
}

} // namespace eon
