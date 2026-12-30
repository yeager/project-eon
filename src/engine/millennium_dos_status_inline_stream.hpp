#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"

namespace eon {

struct MillenniumDosStatusInlineStream {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxSequenceCheckpoint checkpoint;
    std::optional<NativeRuntimeMemory> memory;
};

// $a37d calls $05f7 with CS:SI=$a368. The seven-byte template
// contains three driver controls and a terminator. Return to $a380
// only after each control has actually been serviced.
[[nodiscard]] inline MillenniumDosStatusInlineStream render_millennium_dos_status_inline_stream(
    std::span<const std::uint8_t> game, const MillenniumDosPostGxSequenceCheckpoint& prior,
    const NativeRuntimeMemory& initial, std::span<const std::uint8_t> driver,
    std::uint16_t driver_segment, const MillenniumDosVirtualVgaEonCheckpoint& vga) {
    MillenniumDosStatusInlineStream out;
    out.error = "Status inline stream requires owned $a37a caller";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.status_update_dispatch || prior.next_instruction != 0xa37a || prior.next_target
        || prior.si != 0xa368 || prior.remaining || prior.stream_call_depth || !driver_segment
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    for (const auto& [start, count] : {std::pair{0xa368U, 0x18U}, {0x05f7U, 0x1bU}})
        for (unsigned i = 0; i < count; ++i)
            if (initial.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(start + i))
                != game[start - 0x100U + i]) return out;
    auto memory = initial;
    auto stream = prior;
    stream.next_instruction = 0x067b; stream.next_target = 0x05f7;
    stream.helper_segment = prior.game_segment; stream.helper_offset = 0xa368; stream.remaining = 1;
    for (unsigned i = 0; i < 4; ++i) {
        const auto opcode = memory.read_dos_owned_byte(stream.helper_segment, stream.helper_offset);
        const unsigned expected = i == 0 ? 0x10 : i == 1 ? 0x11 : i == 2 ? 0x16 : 0;
        if (opcode != expected) return out;
        if (!expected) {
            NativeRuntimeEffectBatch finish{"millennium-status-inline-return-" + std::to_string(memory.revision()),
                true, {{1, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x05ca},
                    MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, 0xa370},
                {2, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x05cc},
                    MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, prior.game_segment}}};
            if (!memory.apply(finish).accepted) return out;
            out.checkpoint = prior; out.checkpoint.next_instruction = 0xa380;
            const auto lo = memory.read_dos_owned_byte(prior.game_segment, 0xa19e);
            const auto hi = memory.read_dos_owned_byte(prior.game_segment, 0xa19f);
            if (!lo || !hi) return out;
            out.checkpoint.ax = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
            out.memory = std::move(memory);
            out.accepted = true; out.error.clear(); return out;
        }
        const auto step = advance_millennium_dos_post_gx_stream(game, stream, memory, driver, driver_segment, &vga);
        if (!step.accepted || step.checkpoint.helper_offset != stream.helper_offset + (i < 2 ? 2 : 3)
            || step.checkpoint.helper_segment != prior.game_segment) { out.error = step.error; return out; }
        if (!step.effects.effects.empty() && !memory.apply(step.effects).accepted) return out;
        stream = step.checkpoint;
    }
    return out;
}

} // namespace eon
