#pragma once

#include "engine/millennium_dos_home_order_eta_tail.hpp"
#include "engine/millennium_dos_home_order_existing_redraw.hpp"

namespace eon {

// A relative near-call receipt. The source establishes the return IP, but
// the original SS:SP is unknown and is never synthesized.
class MillenniumDosHomeOrderCallerFrame final {
public:
    [[nodiscard]] static std::optional<MillenniumDosHomeOrderCallerFrame> begin_existing(
        std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
        const MillenniumDosPostGxSequenceCheckpoint& prior) {
        if (!begin_millennium_dos_existing_home_order_redraw(game, memory, prior).accepted)
            return std::nullopt;
        const auto lo = memory.read_dos_owned_byte(prior.game_segment, 0x114);
        const auto hi = memory.read_dos_owned_byte(prior.game_segment, 0x115);
        if (!lo || !hi) return std::nullopt;
        const auto pool = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
        if (!pool || (memory.read_dos_owned_byte(pool, prior.si) != 6 && memory.read_dos_owned_byte(pool, prior.si) != 1)) return std::nullopt;
        const auto displacement = static_cast<std::uint16_t>(game[0xb26cU - 0x100U]
            | (static_cast<unsigned>(game[0xb26dU - 0x100U]) << 8U));
        if (game[0xb26bU - 0x100U] != 0xe8
            || static_cast<std::uint16_t>(0xb26eU + displacement) != 0xae89) return std::nullopt;
        return MillenniumDosHomeOrderCallerFrame(prior.generation, prior.game_segment, prior.si);
    }
    [[nodiscard]] static std::optional<MillenniumDosHomeOrderCallerFrame> begin(
        std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
        const MillenniumDosCommandHomeOrder& order) {
        const auto redraw = begin_millennium_dos_home_order_redraw(game, memory, order);
        if (!redraw.accepted) return std::nullopt;
        const auto& prior = order.checkpoint;
        const auto lo = memory.read_dos_owned_byte(prior.game_segment, 0x114);
        const auto hi = memory.read_dos_owned_byte(prior.game_segment, 0x115);
        if (!lo || !hi) return std::nullopt;
        const auto pool = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
        if (!pool || (memory.read_dos_owned_byte(pool, order.object) != 6 && memory.read_dos_owned_byte(pool, order.object) != 1)) return std::nullopt;
        // $b269 push CS / pop DS; $b26b CALL $ae89 pushes $b26e.
        const auto displacement = static_cast<std::uint16_t>(game[0xb26cU - 0x100U]
            | (static_cast<unsigned>(game[0xb26dU - 0x100U]) << 8U));
        if (game[0xb26bU - 0x100U] != 0xe8
            || static_cast<std::uint16_t>(0xb26eU + displacement) != 0xae89) return std::nullopt;
        return MillenniumDosHomeOrderCallerFrame(prior.generation, prior.game_segment, order.object);
    }

    [[nodiscard]] std::uint64_t generation() const { return generation_; }
    [[nodiscard]] std::uint16_t game_segment() const { return game_segment_; }
    [[nodiscard]] std::uint16_t object() const { return object_; }

private:
    MillenniumDosHomeOrderCallerFrame(std::uint64_t generation, std::uint16_t cs, std::uint16_t object)
        : generation_(generation), game_segment_(cs), object_(object) {}
    std::uint64_t generation_;
    std::uint16_t game_segment_, object_;
};

struct MillenniumDosHomeOrderReturnResult {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxSequenceCheckpoint checkpoint;
    std::optional<NativeRuntimeMemory> memory;
};

// $712 jumps to $77e for the last glyph. Its RET consumes the
// $b26b CALL frame because the intervening formatter calls are balanced
// and $af4d is a jump. The return is specific to the new-order path.
[[nodiscard]] inline MillenniumDosHomeOrderReturnResult
finish_millennium_dos_home_order_return(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> driver,
    const NativeRuntimeMemory& initial, const MillenniumDosVirtualVgaEonCheckpoint& vga,
    std::uint16_t driver_segment, const MillenniumDosPostGxSequenceCheckpoint& caller,
    const MillenniumDosHomeOrderCallerFrame& frame) {
    MillenniumDosHomeOrderReturnResult out;
    out.error = "Home order return requires its owned $b26b call frame";
    if (!caller.generation || caller.generation != frame.generation() || caller.game_segment != frame.game_segment()
        || !caller.eon_owned || caller.original_execution_observed || !caller.map_navigation
        || caller.next_instruction != 0x712 || caller.next_target || caller.ax != '5' || caller.dx != 5
        || caller.cx || caller.si != frame.object() + 0x14U || caller.helper_segment || caller.helper_offset
        || caller.remaining || caller.stream_call_depth || game.size() != 54391 || bank.size() != 12494
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || to_hex(sha256(bank)) != "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d")
        return out;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return initial.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(seg, at), hi = byte(seg, at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const auto cs = caller.game_segment;
    for (const auto& [start, count] : {std::pair{0xb269U, 0x0fU}, {0x06f6U, 0x46U}, {0x077eU, 0x3fU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    const auto pool = word(cs, 0x114), bank_segment = word(cs, 0x116);
    if (word(cs, 0x112) != 4 || !pool || !*pool || !bank_segment || !*bank_segment
        || word(cs, 0xda2a) != frame.object() || (byte(*pool, frame.object()) != 6 && byte(*pool, frame.object()) != 1)
        || word(*pool, frame.object() + 0x10U) != 45 || word(*pool, frame.object() + 0x12U) != 0
        || (word(*pool, frame.object() + 0x1aU) != 14
            && word(*pool, frame.object() + 0x1aU) != 8) || byte(cs, 0x05c8) != 0
        || byte(cs, 0x06db) != 0) return out;
    std::uint16_t final_ax = 0;
    if (vga.current_mode == 0x0e && driver.size() == 2040) {
        const unsigned glyph = 0x58U + ('5' - 0x20U) * 16U;
        const auto high = byte(driver_segment, glyph + 14U);
        if (!high || *high != driver[glyph + 14U]) return out;
        // EG6 restores the final glyph word after the plane loop and
        // writes AL=$0f at $71e.
        final_ax = static_cast<std::uint16_t>((static_cast<unsigned>(*high) << 8U) | 0x0fU);
    } else if (vga.current_mode == 0x13 && driver.size() == 1024) {
        const unsigned glyph = 0x58U + ('5' - 0x20U) * 8U;
        const auto row = byte(driver_segment, glyph + 7U);
        if (!row || *row != driver[glyph + 7U]) return out;
        const auto color = byte(driver_segment, (*row & 1U) ? 0x24 : 0x25);
        if (!color) return out;
        // VGATXT shifts the last row to zero in AH and leaves the
        // final pixel's foreground/background index in AL.
        final_ax = *color;
    } else return out;
    auto memory = initial;
    const auto found = std::find(bank.begin(), bank.end(), static_cast<std::uint8_t>('5'));
    if (found == bank.end()) return out;
    const auto at = static_cast<std::uint16_t>(found - bank.begin());
    if (byte(*bank_segment, at) != static_cast<std::uint8_t>('5')) return out;
    auto stream = caller;
    stream.next_instruction = 0x067b; stream.next_target = 0x05f7;
    stream.helper_segment = *bank_segment; stream.helper_offset = at; stream.remaining = 1;
    const auto step = advance_millennium_dos_post_gx_stream(game, stream, memory, driver, driver_segment, &vga);
    if (!step.accepted || step.checkpoint.helper_offset != at + 1U) { out.error = step.error; return out; }
    if (!step.effects.effects.empty() && !memory.apply(step.effects).accepted) return out;
    out.checkpoint = caller; out.checkpoint.next_instruction = 0xb26e;
    out.checkpoint.ax = final_ax;
    out.memory = std::move(memory); out.accepted = true; out.error.clear(); return out;
}

} // namespace eon
