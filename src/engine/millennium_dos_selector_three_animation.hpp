#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "data/sha256.hpp"

namespace eon {

struct MillenniumDosSelectorThreeAnimation {
    bool accepted = false;
    std::string error;
    std::optional<NativeRuntimeMemory> memory;
    MillenniumDosPostGxSequenceCheckpoint checkpoint;
};

// $61ab performs 24 passes through $6189 (29 entries each), followed
// by $6178 (9 entries). Reuse the same bounded drawing services as the
// selector-one/two animation, retaining every descriptor update.
[[nodiscard]] inline MillenniumDosSelectorThreeAnimation
render_millennium_dos_selector_three_animation(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& initial) {
    MillenniumDosSelectorThreeAnimation out;
    out.error = "Selector-three animation requires the owned $61ab caller";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || prior.next_instruction != 0x7be1 || prior.next_target != 0x7b86
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto cs = prior.game_segment;
    const auto byte = [&](std::uint16_t at) { return initial.read_dos_owned_byte(cs, at); };
    for (const auto& [start, count] : {std::pair{0x7b86U, 0x3cU}, {0x7bcbU, 0x17U},
             {0x7bc9U, 2U}, {0x61abU, 9U}, {0x6189U, 0x15U}, {0x6178U, 0x11U},
             {0x6baaU, 0x18U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return out;
    if (byte(0xda1d) != 3 || byte(0x7bc9) != 0x86 || byte(0x7bca) != 0x7b) return out;
    auto memory = initial;
    NativeRuntimeEffectBatch copy{"millennium-selector-three-sprite-copy-" + std::to_string(memory.revision()),
        true, {}};
    for (unsigned i = 0; i < 0xa0U; ++i) {
        const auto value = byte(static_cast<std::uint16_t>(0x5fe6U + i));
        if (!value) return out;
        copy.effects.push_back({i + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, 0x6092U + i},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, *value});
    }
    if (!memory.apply(copy).accepted) return out;
    std::uint16_t ax = 0;
    for (unsigned pass = 0; pass <= 24; ++pass) {
        MillenniumDosPostGxTableCallCheckpoint call;
        call.generation = prior.generation; call.game_segment = cs; call.ds = call.saved_ds = cs;
        call.status_update_dispatch = true;
        call.status_animation_phase = pass < 24 ? 1 : 2;
        call.si = pass < 24 ? 0x5fac : 0x5f9a;
        call.bx = pass < 24 ? 0x600a : 0x5fe6;
        call.cx = pass < 24 ? 29 : 9;
        call.next_call = pass < 24 ? 0x6196 : 0x6184;
        const unsigned count = call.cx;
        for (unsigned row = 0; row < count; ++row) {
            const auto table = execute_millennium_dos_post_gx_table_prefix(game, call, memory);
            if (!table.accepted || (!table.effects.effects.empty() && !memory.apply(table.effects).accepted)) {
                out.error = "Selector-three table prefix is detached"; return out;
            }
            const auto drawing = execute_millennium_dos_post_gx_drawing_prefix(game, table.checkpoint, memory);
            if (!drawing.accepted || !memory.apply(drawing.effects).accepted) {
                out.error = "Selector-three drawing prefix is detached"; return out;
            }
            const auto returned = execute_millennium_dos_post_gx_drawing_return(
                game, table.checkpoint, drawing.checkpoint, memory);
            if (!returned.accepted || !memory.apply(returned.effects).accepted) {
                out.error = "Selector-three drawing return is detached"; return out;
            }
            ax = returned.ax;
            call.si = table.checkpoint.si; call.bx = table.checkpoint.bx + 4U;
            call.cx = static_cast<std::uint16_t>(table.checkpoint.remaining - 1U);
            call.next_call = 0x6175;
        }
    }
    out.checkpoint = prior; out.checkpoint.ax = ax;
    out.checkpoint.status_update_dispatch = true; out.checkpoint.status_update_selector_one = false;
    out.checkpoint.next_instruction = 0x7b89; out.checkpoint.next_target = 0x6bc2;
    out.memory = std::move(memory); out.accepted = true; out.error.clear(); return out;
}

} // namespace eon
