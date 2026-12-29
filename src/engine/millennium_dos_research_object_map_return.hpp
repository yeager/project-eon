#pragma once

#include "engine/millennium_dos_research_object_list_schedule.hpp"

namespace eon {

// $b063 tail-jumps to $75f3, which clears the action and tail-jumps
// through $666($2f). Its RET resumes the original $76e9 caller.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult begin_millennium_dos_research_object_map_return(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Research map return requires the owned mode-five list";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.cx != 0xb01b || prior.next_instruction != 0x75f3
        || prior.next_target || prior.f4_draw.call != MillenniumDosF4DrawCall::complete
        || prior.f4_draw.index != 39 || prior.f4_draw.return_instruction != 0xb063
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    for (const auto& [start, count] : {std::pair{0xb063U, 8U}, {0x75f3U, 0x0bU}, {0x0666U, 28U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(prior.game_segment, start + i) != game[start - 0x100U + i]) return out;
    if (byte(prior.game_segment, 0xda13) != 5 || byte(prior.game_segment, 0xda1e) != 5)
        return out;
    const auto lo = byte(prior.game_segment, 0x0116), hi = byte(prior.game_segment, 0x0117);
    if (!lo || !hi) return out;
    const auto seg = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    const auto a = byte(seg, 0x5e), b = byte(seg, 0x5f);
    if (!seg || !a || !b) return out;
    const auto offset = static_cast<std::uint16_t>(*a | (static_cast<unsigned>(*b) << 8U));
    if (!byte(seg, offset)) return out;
    out.effects = {"millennium-research-object-map-clear-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x75a9},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0},
        {2, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x75aa},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, 0},
        {3, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x05c8},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0}}};
    out.checkpoint = prior;
    out.checkpoint.helper_segment = seg; out.checkpoint.helper_offset = offset;
    out.checkpoint.ax = 0x2f; out.checkpoint.remaining = 1;
    out.checkpoint.next_instruction = 0x067b; out.checkpoint.next_target = 0x05f7;
    out.accepted = true; out.error.clear(); return out;
}

// Run ordinary stream commands through the shared executor. Only its outer
// terminator is intercepted, so nested calls retain their normal returns.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult advance_millennium_dos_research_object_map_stream(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& memory, std::span<const std::uint8_t> driver,
    std::uint16_t driver_segment, const MillenniumDosVirtualVgaEonCheckpoint* vga) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Research map clear requires its owned stream";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.next_instruction != 0x067b || prior.next_target != 0x05f7
        || prior.remaining != 1 || prior.ax != 0x2f || !prior.helper_segment
        || prior.f4_draw.call != MillenniumDosF4DrawCall::complete || prior.f4_draw.index != 39)
        return out;
    const auto opcode = memory.read_dos_owned_byte(prior.helper_segment, prior.helper_offset);
    if (!opcode) return out;
    if (*opcode || prior.stream_call_depth)
        return advance_millennium_dos_post_gx_stream(game, prior, memory, driver, driver_segment, vga);
    if (game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    for (const auto& [start, count] : {std::pair{0x75f3U, 0x0bU}, {0x76e9U, 7U}, {0x0b76U, 0x27U}})
        for (unsigned i = 0; i < count; ++i)
            if (memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(start + i))
                != game[start - 0x100U + i]) return out;
    const auto cs = prior.game_segment;
    if (memory.read_dos_owned_byte(cs, 0xda13) != 5 || memory.read_dos_owned_byte(cs, 0xda1e) != 5
        || memory.read_dos_owned_byte(cs, 0x75a9) != 0 || memory.read_dos_owned_byte(cs, 0x75aa) != 0
        || memory.read_dos_owned_byte(cs, 0x75ab) != 0) return out;
    out.effects = {"millennium-research-object-map-clear-return-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x05ca}, MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian, static_cast<std::uint16_t>(prior.helper_offset + 1U)},
        {2, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x05cc}, MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian, prior.helper_segment}}};
    out.checkpoint = prior;
    out.checkpoint.helper_segment = out.checkpoint.helper_offset = out.checkpoint.remaining = 0;
    out.checkpoint.next_instruction = 0x76e9; out.checkpoint.next_target = 0x0b76;
    out.accepted = true; out.error.clear(); return out;
}

[[nodiscard]] inline std::optional<MillenniumDosPostGxSequenceCheckpoint>
wait_millennium_dos_research_object_map_return(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory,
    std::optional<MillenniumDosMouseState> mouse) {
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.next_instruction != 0x76e9 || prior.next_target != 0x0b76
        || prior.f4_draw.call != MillenniumDosF4DrawCall::complete || prior.f4_draw.index != 39
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return std::nullopt;
    const auto cs = prior.game_segment;
    const auto byte = [&](unsigned at) { return memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at)); };
    for (const auto& [start, count] : {std::pair{0x76e9U, 7U}, {0x0b76U, 0x27U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return std::nullopt;
    if (byte(0xda13) != 5 || byte(0xda1e) != 5 || byte(0x75a9) != 0
        || byte(0x75aa) != 0 || byte(0x75ab) != 0 || byte(0x07d8) != 0) return std::nullopt;
    const auto keyboard = byte(0x07f9);
    if (!keyboard || *keyboard > 1) return std::nullopt;
    bool held;
    if (*keyboard) {
        const auto a = byte(0x2f36), b = byte(0x2f23);
        if (!a || !b) return std::nullopt;
        held = *a || *b;
    } else {
        if (byte(0x07d9) != 1 || !mouse || mouse->buttons > 3) return std::nullopt;
        held = mouse->buttons != 0;
    }
    auto next = prior;
    if (!held) { next.next_instruction = 0x76ec; next.next_target = 0x0bdf; }
    return next;
}

// The cursor show has returned at $76ef. RET resumes the outer map caller.
[[nodiscard]] inline std::optional<MillenniumDosPostGxSequenceCheckpoint>
finish_millennium_dos_research_object_map_return(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory) {
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.next_instruction != 0x76ef || prior.next_target
        || prior.f4_draw.call != MillenniumDosF4DrawCall::complete || prior.f4_draw.index != 39
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return std::nullopt;
    const auto cs = prior.game_segment;
    const auto byte = [&](unsigned at) { return memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at)); };
    for (const auto& [start, count] : {std::pair{0x76e9U, 7U}, {0xd3d5U, 6U}, {0x7601U, 0x0fU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return std::nullopt;
    if (byte(0xda13) != 5 || byte(0xda1e) != 5 || byte(0x75b9) != 0x6b || byte(0x75ba) != 0xb0
        || byte(0x75a9) != 0 || byte(0x75aa) != 0 || byte(0x75ab) != 0 || byte(0x07d8) != 1)
        return std::nullopt;
    auto next = prior;
    next.target_list_active = true; next.f4_draw = {};
    next.next_instruction = 0x760f; next.next_target = 0xb06b;
    next.ax = 0xb06b;
    return next;
}

} // namespace eon
