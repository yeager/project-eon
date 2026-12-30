#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "engine/millennium_dos_virtual_vga_eon_compatibility.hpp"
#include "data/sha256.hpp"

namespace eon {

struct MillenniumDosStatusAnimationControls {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxSequenceCheckpoint checkpoint;
    std::optional<NativeRuntimeMemory> memory;
};

// $a3e7 calls $068a with $cf. The bank stream has only foreground,
// background and position controls. Execute each through the normal stream
// service and record its actual terminal SI/DS before returning to $a3ea.
[[nodiscard]] inline MillenniumDosStatusAnimationControls
advance_millennium_dos_status_animation_controls(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> driver,
    std::uint16_t driver_segment, const MillenniumDosVirtualVgaEonCheckpoint& vga,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& initial) {
    MillenniumDosStatusAnimationControls out;
    out.error = "Status controls require owned $068a/$cf caller and bank";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.status_update_dispatch || prior.status_callsite == MillenniumDosStatusCallsite::none
        || prior.next_instruction != 0xa3ea || prior.next_target != 0x068a || prior.ax != 0xcf
        || prior.remaining || prior.stream_call_depth || !driver_segment || vga.generation != prior.generation
        || !vga.function_zero_complete || vga.original_bios_observed
        || game.size() != 54391 || bank.size() != 12494
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || to_hex(sha256(bank)) != "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d") return out;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return initial.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto cs = prior.game_segment;
    for (const auto& [start, count] : {std::pair{0xa3e4U, 0x0bU}, {0x068aU, 0x1cU}, {0x05f7U, 27U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    const auto lo = byte(cs, 0x116), hi = byte(cs, 0x117);
    if (!lo || !hi) return out;
    const auto segment = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    constexpr unsigned table = 0xcfU * 2U;
    if (!segment || byte(segment, table) != bank[table] || byte(segment, table + 1U) != bank[table + 1U]
        || (bank[table] | (static_cast<unsigned>(bank[table + 1U]) << 8U)) != 0xd2f) return out;
    const auto controls = bank.subspan(0xd2f, 8);
    if (to_hex(sha256(controls)) != "d5e5797bae61e9e9bfababf61d1009d58d5f526a2e22eb4a86a77c9af4245fa6") return out;
    for (unsigned i = 0; i < controls.size(); ++i)
        if (byte(segment, 0xd2fU + i) != controls[i]) return out;
    auto memory = initial;
    if (!memory.apply({"status-controls-mode-" + std::to_string(memory.revision()), true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0x05c8}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::little_endian, 0}}}).accepted) return out;
    auto stream = prior;
    stream.next_instruction = 0x067b; stream.next_target = 0x05f7;
    stream.helper_segment = segment; stream.helper_offset = 0xd2f; stream.remaining = 1;
    for (const unsigned offset : {0xd31U, 0xd33U, 0xd36U}) {
        const auto step = advance_millennium_dos_post_gx_stream(game, stream, memory, driver, driver_segment, &vga);
        if (!step.accepted || step.checkpoint.helper_segment != segment
            || step.checkpoint.helper_offset != offset || step.checkpoint.stream_call_depth
            || step.effects.effects.empty()) { out.error = step.error; return out; }
        const auto applied = memory.apply(step.effects);
        if (!applied.accepted) { out.error = applied.error; return out; }
        stream = step.checkpoint;
    }
    if (!memory.apply({"status-controls-return-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x05ca}, MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian, 0xd37},
        {2, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x05cc}, MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian, segment}}}).accepted) return out;
    out.checkpoint = prior; out.checkpoint.next_instruction = 0xa3ea; out.checkpoint.next_target = 0;
    out.memory = std::move(memory); out.accepted = true; out.error.clear(); return out;
}

} // namespace eon
