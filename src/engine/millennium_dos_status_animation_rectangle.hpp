#pragma once

#include "engine/millennium_dos_status_animation_continue.hpp"
#include "engine/millennium_dos_int93_text_session.hpp"

namespace eon {

// $4d3b($26) loads row $26, applies its colour, and skips $4e4f
// because the final word is zero. Drawing remains a separate service.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
prepare_millennium_dos_status_animation_rectangle(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Status rectangle requires owned $4d3b row $26";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.status_update_dispatch || prior.status_callsite == MillenniumDosStatusCallsite::none
        || prior.next_instruction != 0xa3e4 || prior.next_target != 0x4d3b || prior.ax != 0x26
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at));
    };
    for (const auto& [start, count] : {std::pair{0xa3d7U, 0x10U}, {0x4d3bU, 0x3bU}, {0x06cfU, 0x0cU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    constexpr unsigned row = 0x4982U + 0x26U * 12U;
    constexpr std::array<std::uint16_t, 6> expected{0x30, 0xf0, 0x38, 0x48, 0x0c, 0};
    for (unsigned i = 0; i < expected.size(); ++i)
        if (byte(row + i * 2U) != static_cast<std::uint8_t>(expected[i])
            || byte(row + i * 2U + 1U) != static_cast<std::uint8_t>(expected[i] >> 8U)) return out;
    out.checkpoint = prior; out.checkpoint.si = row; out.checkpoint.ax = expected[4];
    out.checkpoint.next_instruction = 0x4d53; out.checkpoint.next_target = 0x06cf;
    out.accepted = true; out.error.clear(); return out;
}

// The colour handler is executed with its owned driver and vector.
// $4d61 sees zero and restores the caller's registers without a rectangle.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
finish_millennium_dos_status_animation_rectangle(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory,
    std::span<const std::uint8_t> driver, std::uint16_t driver_segment) {
    MillenniumDosPostGxSequenceResult out;
    const auto prepared = prepare_millennium_dos_status_animation_rectangle(game,
        [&] { auto p = prior; p.next_instruction = 0xa3e4; p.next_target = 0x4d3b; p.ax = 0x26; return p; }(), memory);
    out.error = "Status rectangle colour requires owned text driver";
    if (!prepared.accepted || prior.next_instruction != 0x4d53 || prior.next_target != 0x06cf
        || prior.si != prepared.checkpoint.si || prior.ax != 0x0c || !driver_segment
        || driver.size() != 2040 || to_hex(sha256(driver))
            != "063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20") return out;
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        if (at >= 0xffffU) return std::nullopt;
        const auto lo = memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
        const auto hi = memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    if (word(0, 0x24c) != 0 || word(0, 0x24e) != driver_segment) return out;
    try {
        MillenniumDosInt93TextSession session(driver, MillenniumDosTextDriverKind::ega6,
            {to_hex(sha256(driver)), driver_segment, driver_segment, 0});
        const auto handler = session.profile().handler_offsets[5];
        for (unsigned i = 0; i < 17; ++i)
            if (handler + i >= driver.size() || memory.read_dos_owned_byte(driver_segment, handler + i)
                != driver[handler + i]) return out;
        const auto colour = session.observe_call({1, driver_segment, handler, 5, 0x0c, 0, 0, 0});
        out.effects = {"millennium-status-animation-colour-" + std::to_string(memory.revision()), true, {{1,
            {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x11f},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0x0c}}};
        for (const auto& w : colour.writes)
            out.effects.effects.push_back({out.effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, w.segment, w.offset},
                w.width_bytes == 1 ? MemoryTransferElementWidth::byte : MemoryTransferElementWidth::word,
                NativeRuntimeByteOrder::little_endian, w.value});
        out.checkpoint = prior; out.checkpoint.next_instruction = 0xa3de;
        out.checkpoint.next_target = 0; out.checkpoint.ax = 0x0c;
        out.accepted = true; out.error.clear(); return out;
    } catch (const std::exception& e) { out.error = e.what(); return out; }
}

} // namespace eon
