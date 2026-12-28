#pragma once

#include "engine/millennium_dos_save_load_return.hpp"
#include "engine/millennium_dos_save_writer_projection.hpp"
#include "engine/millennium_dos_post_gx_table_call_eon.hpp"

namespace eon {

namespace detail {
[[nodiscard]] inline bool save_panel_code(const NativeRuntimeMemory& memory, std::uint16_t cs,
    std::span<const std::uint8_t> game,
    std::initializer_list<std::pair<unsigned, unsigned>> ranges) {
    if (!cs || game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return false;
    for (const auto& [start, count] : ranges)
        for (unsigned i = 0; i < count; ++i)
            if (memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(start + i))
                != game[start + i - 0x100U]) return false;
    return true;
}
} // namespace detail

// $7500 is No. Unlike Yes ($74fc), it passes a nonzero argument
// through $0b0c and returns to the saved map list, never to $d413.
[[nodiscard]] inline std::optional<MillenniumDosPostGxSequenceCheckpoint>
advance_millennium_dos_file_no(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, const MillenniumDosPostGxSequenceCheckpoint& prior) {
    if (!prior.generation || !prior.eon_owned || prior.original_execution_observed
        || prior.cx != 0x7500 || prior.next_target != (prior.next_instruction == 0x76e8 ? 0x7500 : 0x0b0c)
        || (prior.next_instruction != 0x76e8 && prior.next_instruction != 0x7504)
        || (prior.next_instruction == 0x7504 && prior.ax != 1)
        || memory.read_dos_owned_byte(prior.game_segment, 0x07d8) != 0
        || memory.read_dos_owned_byte(prior.game_segment, 0x75a9) != 0xdb
        || memory.read_dos_owned_byte(prior.game_segment, 0xda13) != 0
        || !detail::save_panel_code(memory, prior.game_segment, game,
            {{0x74c4, 3}, {0x74fc, 0x15}, {0x0b0c, 0x2f}})) return std::nullopt;
    auto next = prior;
    if (prior.next_instruction == 0x76e8) {
        next.next_instruction = 0x7504; next.next_target = 0x0b0c; next.ax = 1;
    } else {
        next.next_instruction = 0x7455; next.next_target = 0; next.ax = 0x76e9;
        next.map_navigation = false;
    }
    return next;
}

// $74fc supplies zero to $7503. The shared $0b0c limits are restored
// before the branch to $d413. Teardown at $d413 remains a separate boundary.
[[nodiscard]] inline std::optional<MillenniumDosPostGxSequenceCheckpoint>
advance_millennium_dos_file_yes(std::span<const std::uint8_t> game,
    NativeRuntimeMemory& memory, const MillenniumDosPostGxSequenceCheckpoint& prior) {
    if (!prior.generation || !prior.eon_owned || prior.original_execution_observed
        || prior.cx != 0x74fc
        || (prior.next_instruction != 0x76e8 && prior.next_instruction != 0x7504)
        || prior.next_target != (prior.next_instruction == 0x76e8 ? 0x74fc : 0x0b0c)
        || (prior.next_instruction == 0x7504 && prior.ax != 0)
        || memory.read_dos_owned_byte(prior.game_segment, 0x07d8) != 0
        || memory.read_dos_owned_byte(prior.game_segment, 0x75a9) != 0xda
        || memory.read_dos_owned_byte(prior.game_segment, 0xda13) != 0
        || !detail::save_panel_code(memory, prior.game_segment, game,
            {{0x74fc, 0x15}, {0x0b0c, 0x2f}, {0xd413, 6}})) return std::nullopt;
    auto next = prior;
    if (prior.next_instruction == 0x76e8) {
        next.next_instruction = 0x7504; next.next_target = 0x0b0c; next.ax = 0;
        return next;
    }
    NativeRuntimeEffectBatch effects{"millennium-file-yes-bounds-" + std::to_string(memory.revision()), true, {}};
    for (const auto& [at, value] : {std::pair{0x07e2U, 0U}, {0x07e3U, 0U},
            {0x07e4U, 0x70U}, {0x07e5U, 2U}, {0x07e6U, 8U}, {0x07e7U, 0U},
            {0x07e8U, 0xbcU}, {0x07e9U, 0U}}) {
        if (!memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at)))
            return std::nullopt;
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    }
    if (!memory.apply(effects).accepted) return std::nullopt;
    next.next_instruction = 0xd413; next.next_target = 0; next.ax = 0;
    return next;
}

// Successful $c6ea..$c7e4 with Eon's complete in-memory stream and virtual
// close. The surviving machine writes are $db47 and the final scratch buffer.
// String operations use Eon's forward policy. No DOS or host I/O occurs.
[[nodiscard]] inline std::optional<MillenniumDosPostGxSequenceCheckpoint>
finish_millennium_dos_save_writer(std::span<const std::uint8_t> game,
    NativeRuntimeMemory& memory, const MillenniumDosPostGxSequenceCheckpoint& prior,
    std::span<const std::uint8_t> stored, bool virtual_close_returned) {
    if (!virtual_close_returned || !prior.generation || !prior.eon_owned
        || prior.original_execution_observed || !prior.map_navigation || prior.cx != 0x7511
        || prior.next_instruction != 0xc6ea || prior.next_target
        || memory.read_dos_owned_byte(prior.game_segment, 0x6e92) != 0
        || memory.read_dos_owned_byte(prior.game_segment, 0xda00) != 1
        || memory.read_dos_owned_byte(prior.game_segment, 0xda01) != 0
        || !detail::save_panel_code(memory, prior.game_segment, game, {{0x596, 0x11}}))
        return std::nullopt;
    const auto slot = memory.read_dos_owned_byte(prior.game_segment, 0xda13);
    if (!slot || *slot < 1 || *slot > 4) return std::nullopt;
    const auto projected = project_millennium_dos_save_writer(game, memory, prior.game_segment);
    if (!projected || stored.size() != projected->size()
        || !std::equal(stored.begin(), stored.end(), projected->begin())
        || !memory.read_dos_owned_byte(prior.game_segment, 0xdb47)) return std::nullopt;
    NativeRuntimeEffectBatch effects{"millennium-save-writer-finish-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        if (!memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at))) return false;
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
        return true;
    };
    if (!put(0xdb47, 0x56)) return std::nullopt;
    // $c6a9 last wrote 152 bytes from the primary rows. $c6c3
    // subsequently replaced the first 76 with the +8 words.
    for (unsigned i = 0; i < 152; ++i) {
        const auto value = stored[i < 76 ? 0x24f6U + i : 0x245eU + i];
        if (!put(0xc56cU + i, value)) return std::nullopt;
    }
    if (!memory.apply(effects).accepted) return std::nullopt;
    auto next = prior;
    next.next_instruction = 0xc974;
    return next;
}

// The verified $c958 dispatch pushes $c974 above $76e9. The file panel
// hides the cursor before invoking the callback. These are Eon's logical
// call frames, established by the admitted slot transitions, not a DOS SS:SP.
[[nodiscard]] inline std::optional<MillenniumDosPostGxSequenceCheckpoint>
finish_millennium_dos_save_panel_return(std::span<const std::uint8_t> game,
    NativeRuntimeMemory& memory, const MillenniumDosPostGxSequenceCheckpoint& prior) {
    const bool load = prior.cx == 0x7519;
    if (!prior.generation || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || (!load && prior.cx != 0x7511)
        || (load ? (prior.next_instruction != 0xc955 || prior.next_target != 0x9cdd)
                 : (prior.next_instruction != 0xc974 || prior.next_target))
        || memory.read_dos_owned_byte(prior.game_segment, 0x6e92) != (load ? 1 : 0)
        || memory.read_dos_owned_byte(prior.game_segment, 0x07d8) != 0
        || !detail::save_panel_code(memory, prior.game_segment, game,
            {{0xc958, 0x1c}, {0xc974, 0x0c}, {0x76cf, 0x21}, {0xbd7, 8}, {0x7455, 0x55}}))
        return std::nullopt;
    auto staged = memory;
    if (load) {
        if (!rebuild_millennium_dos_save_load_indexes(staged, prior.game_segment, game))
            return std::nullopt;
    } else {
        if (!staged.read_dos_owned_byte(prior.game_segment, 0xda1b)) return std::nullopt;
        NativeRuntimeEffectBatch effects{"millennium-save-panel-return-" + std::to_string(staged.revision()), true,
            {{1, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0xda1b},
              MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 1}}};
        if (!staged.apply(effects).accepted) return std::nullopt;
    }
    memory = std::move(staged);
    auto next = prior;
    next.next_instruction = 0x7455;
    next.next_target = 0;
    next.ax = 0x76e9;
    next.map_navigation = false;
    return next;
}

// $7455 restores the saved hit-list fields, then $0b0c sets mouse limits.
// Eon's virtual mouse retains these limits without issuing INT 33h.
[[nodiscard]] inline std::optional<MillenniumDosPostGxSequenceCheckpoint>
advance_millennium_dos_save_panel_restore_bounds(std::span<const std::uint8_t> game,
    NativeRuntimeMemory& memory, const MillenniumDosPostGxSequenceCheckpoint& prior) {
    if (!prior.generation || !prior.eon_owned || prior.original_execution_observed
        || prior.map_navigation || (prior.cx != 0x7511 && prior.cx != 0x7519 && prior.cx != 0x7500)
        || prior.next_instruction != 0x7455 || prior.next_target || prior.ax != 0x76e9
        || memory.read_dos_owned_byte(prior.game_segment, 0x07d8) != 0
        || !detail::save_panel_code(memory, prior.game_segment, game, {{0x7455, 0x19}, {0x0b0c, 0x2f}}))
        return std::nullopt;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(prior.game_segment, at); };
    const auto count = byte(0x740f), lo = byte(0x7410), hi = byte(0x7411), second = byte(0x7412);
    if (!count || !lo || !hi || !second) return std::nullopt;
    NativeRuntimeEffectBatch effects{"millennium-save-panel-bounds-" + std::to_string(memory.revision()), true, {}};
    for (const auto& [at, value] : {std::pair{0x75aeU, static_cast<unsigned>(*count)},
            {0x75acU, static_cast<unsigned>(*lo)}, {0x75adU, static_cast<unsigned>(*hi)},
            {0x75a8U, static_cast<unsigned>(*second)}, {0x07e2U, 0U}, {0x07e3U, 0U},
            {0x07e4U, 0x70U}, {0x07e5U, 2U}, {0x07e6U, 8U}, {0x07e7U, 0U},
            {0x07e8U, 0xbcU}, {0x07e9U, 0U}}) {
        if (!byte(static_cast<std::uint16_t>(at))) return std::nullopt;
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    }
    if (!memory.apply(effects).accepted) return std::nullopt;
    auto next = prior;
    next.next_instruction = 0x746e;
    next.next_target = 0x7b47;
    // $7b47 consumes AL. Eon normalizes the unobserved high byte.
    next.ax = 0x2e;
    return next;
}

// $746e calls $7b47 with AL=$2e. The source table at $7b43
// selects one entry, selector 1. Its tail jump through $7a9d
// enters the existing $7948 sprite renderer.
[[nodiscard]] inline std::optional<MillenniumDosPostGxSequenceCheckpoint>
begin_millennium_dos_save_panel_redraw(std::span<const std::uint8_t> game,
    NativeRuntimeMemory& memory, const MillenniumDosPostGxSequenceCheckpoint& prior) {
    if (!prior.generation || !prior.eon_owned || prior.original_execution_observed
        || prior.map_navigation || prior.file_slot_redraw_phase
        || (prior.cx != 0x7511 && prior.cx != 0x7519 && prior.cx != 0x7500)
        || prior.next_instruction != 0x746e || prior.next_target != 0x7b47 || prior.ax != 0x2e
        || !detail::save_panel_code(memory, prior.game_segment, game,
            {{0x746e, 3}, {0x7b43, 0x2c}, {0x7a9d, 0x0e}, {0x7948, 0x54}}))
        return std::nullopt;
    for (const auto& [at, value] : {std::pair{0x7b43U, 1U}, {0x7b44U, 1U}, {0x7b45U, 0U},
            {0x7b46U, 0U}}) {
        if (memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at)) != value)
            return std::nullopt;
    }
    NativeRuntimeEffectBatch effects{"millennium-slot-redraw-setup-" + std::to_string(memory.revision()), true, {}};
    for (const auto& [at, value] : {std::pair{0xda39U, 0U}, {0xdb4bU, 0U},
             {0xda0aU, 1U}, {0xdb4cU, 1U}, {0xda09U, 1U}}) {
        // $7b5d stores the first byte at $db4b and $7b6d copies
        // the selected table to $db4c. A first No return may be
        // the first use of these two scratch bytes.
        if (!memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at))
            && !(prior.cx == 0x7500 && (at == 0xdb4b || at == 0xdb4c)))
            return std::nullopt;
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    }
    if (!memory.apply(effects).accepted) return std::nullopt;
    auto next = prior;
    next.map_navigation = true;
    next.file_slot_redraw_phase = 1;
    next.file_slot_redraw_load = prior.cx == 0x7519;
    next.next_instruction = 0x7948;
    next.next_target = 0;
    next.ax = 1;
    return next;
}

// The $799a RET returns through $7b47's tail call to $7471.
[[nodiscard]] inline std::optional<MillenniumDosPostGxSequenceCheckpoint>
finish_millennium_dos_save_panel_redraw(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, const MillenniumDosPostGxSequenceCheckpoint& prior) {
    if (!prior.generation || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.file_slot_redraw_phase != 1 || prior.next_instruction != 0x799a
        || prior.next_target || prior.remaining
        || !detail::save_panel_code(memory, prior.game_segment, game,
            {{0x799a, 2}, {0x746e, 6}, {0x0edb, 0x0f}})) return std::nullopt;
    auto next = prior;
    next.map_navigation = false;
    next.file_slot_redraw_phase = 2;
    next.cx = prior.cx == 0x7500 ? 0x7500 : prior.file_slot_redraw_load ? 0x7519 : 0x7511;
    next.next_instruction = 0x7471;
    next.next_target = 0x0edb;
    return next;
}

// $7471 saves the hidden cursor state. $6baa copies the status background
// and $7477 selects it as the source for the following sprite pass.
[[nodiscard]] inline std::optional<MillenniumDosPostGxSequenceCheckpoint>
advance_millennium_dos_save_panel_sprite_restore(std::span<const std::uint8_t> game,
    NativeRuntimeMemory& memory, const MillenniumDosPostGxSequenceCheckpoint& prior) {
    if (!prior.generation || !prior.eon_owned || prior.original_execution_observed
        || prior.map_navigation || prior.file_slot_redraw_phase != 2
        || prior.next_instruction != 0x7471 || prior.next_target != 0x0edb
        || memory.read_dos_owned_byte(prior.game_segment, 0x07d8) != 0
        || !detail::save_panel_code(memory, prior.game_segment, game,
            {{0x7471, 0x0f}, {0x0edb, 0x0f}, {0x6baa, 0x18}, {0x0bd7, 8}})) return std::nullopt;
    NativeRuntimeEffectBatch effects{"millennium-slot-sprite-background-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](unsigned at, std::uint8_t value) {
        if (!memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at))) return false;
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
        return true;
    };
    if (!put(0x0eda, 0) || !put(0x07d9, 0)) return std::nullopt;
    for (unsigned i = 0; i < 160; ++i) {
        const auto value = memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(0x5fe6U + i));
        if (!value || !put(0x6092U + i, *value)) return std::nullopt;
    }
    const auto lo = memory.read_dos_owned_byte(prior.game_segment, 0xda07);
    const auto hi = memory.read_dos_owned_byte(prior.game_segment, 0xda08);
    if (!lo || !hi || !put(0x6132, 0x92) || !put(0x6133, 0x60)
        || !memory.apply(effects).accepted) return std::nullopt;
    auto next = prior;
    next.file_slot_redraw_phase = 3;
    next.si = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    next.next_instruction = 0x747d;
    next.next_target = 0x6a85;
    return next;
}

// $7480..$749b calls $6178 once and $6189 with CX=1, then clears
// $613a. Both use the same verified $613c/$3f6a table machinery.
[[nodiscard]] inline std::optional<MillenniumDosPostGxSequenceCheckpoint>
advance_millennium_dos_save_panel_tables(std::span<const std::uint8_t> game,
    NativeRuntimeMemory& memory, const MillenniumDosPostGxSequenceCheckpoint& prior) {
    if (!prior.generation || !prior.eon_owned || prior.original_execution_observed
        || prior.map_navigation || prior.file_slot_redraw_phase != 4
        || prior.next_instruction != 0x7480 || prior.next_target
        || !detail::save_panel_code(memory, prior.game_segment, game,
            {{0x7480, 0x1e}, {0x6178, 0x25}, {0x613c, 0x3c}})) return std::nullopt;
    auto staged = memory;
    const auto apply = [&](NativeRuntimeEffectBatch effects) {
        if (effects.effects.empty()) return true;
        effects.id += "-slot-" + std::to_string(staged.revision());
        return staged.apply(effects).accepted;
    };
    for (unsigned pass = 0; pass < 2; ++pass) {
        const unsigned count = pass ? 29U : 9U;
        MillenniumDosPostGxTableCallCheckpoint call;
        call.generation = prior.generation;
        call.game_segment = call.ds = call.saved_ds = prior.game_segment;
        call.si = pass ? 0x5fac : 0x5f9a;
        call.bx = pass ? 0x600a : 0x5fe6;
        call.cx = static_cast<std::uint16_t>(count);
        call.status_animation_phase = pass ? 1 : 0;
        call.next_call = pass ? 0x6196 : 0x6184;
        for (unsigned i = 0; i < count; ++i) {
            const auto table = execute_millennium_dos_post_gx_table_prefix(game, call, staged);
            if (!table.accepted || !apply(table.effects)) return std::nullopt;
            const auto drawing = execute_millennium_dos_post_gx_drawing_prefix(game, table.checkpoint, staged);
            if (!drawing.accepted || !apply(drawing.effects)) return std::nullopt;
            const auto returned = execute_millennium_dos_post_gx_drawing_return(
                game, table.checkpoint, drawing.checkpoint, staged);
            if (!returned.accepted || !apply(returned.effects)) return std::nullopt;
            call.si = table.checkpoint.si;
            call.bx = static_cast<std::uint16_t>(table.checkpoint.bx + 4U);
            call.cx = static_cast<std::uint16_t>(table.checkpoint.remaining - 1U);
            call.next_call = 0x6175;
        }
    }
    NativeRuntimeEffectBatch clear{"millennium-slot-table-clear-" + std::to_string(staged.revision()), true,
        {{1, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x613a},
          MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0}}};
    if (!staged.apply(clear).accepted) return std::nullopt;
    const auto lo = staged.read_dos_owned_byte(prior.game_segment, 0xda07);
    const auto hi = staged.read_dos_owned_byte(prior.game_segment, 0xda08);
    if (!lo || !hi || !staged.read_dos_owned_byte(prior.game_segment, 0x6132)
        || !staged.read_dos_owned_byte(prior.game_segment, 0x6133)) return std::nullopt;
    NativeRuntimeEffectBatch source{"millennium-slot-table-source-" + std::to_string(staged.revision()), true,
        {{1, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x6132},
          MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, 0x5fe6}}};
    if (!staged.apply(source).accepted) return std::nullopt;
    memory = std::move(staged);
    auto next = prior;
    next.file_slot_redraw_phase = 5;
    next.si = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    next.next_instruction = 0x749b;
    next.next_target = 0x6a85;
    return next;
}

// $74a1 enables the cursor without redrawing it because $7471 saved a
// hidden cursor. $0b76 then waits for both inputs to be released. Mouse
// polling is supplied by Eon and never invokes the original interrupt.
[[nodiscard]] inline std::optional<MillenniumDosPostGxSequenceCheckpoint>
advance_millennium_dos_save_panel_cursor_enable(std::span<const std::uint8_t> game,
    NativeRuntimeMemory& memory, const MillenniumDosPostGxSequenceCheckpoint& prior) {
    if (!prior.generation || !prior.eon_owned || prior.original_execution_observed
        || prior.map_navigation || prior.file_slot_redraw_phase != 7
        || prior.next_instruction != 0x74a1 || prior.next_target != 0x0eea
        || memory.read_dos_owned_byte(prior.game_segment, 0x0eda) != 0
        || memory.read_dos_owned_byte(prior.game_segment, 0x07d8) != 0
        || !detail::save_panel_code(memory, prior.game_segment, game,
            {{0x74a1, 0x0a}, {0x0eea, 0x15}, {0x0b76, 0x27}, {0x0bdf, 8}}))
        return std::nullopt;
    NativeRuntimeEffectBatch effects{"millennium-slot-cursor-enable-" + std::to_string(memory.revision()), true,
        {{1, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x07d9},
          MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 1}}};
    if (!memory.apply(effects).accepted) return std::nullopt;
    auto next = prior;
    next.file_slot_redraw_phase = 8;
    next.next_instruction = 0x74a4;
    next.next_target = 0x0b76;
    return next;
}

[[nodiscard]] inline std::optional<MillenniumDosPostGxSequenceCheckpoint>
advance_millennium_dos_save_panel_cursor_wait(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, const MillenniumDosPostGxSequenceCheckpoint& prior,
    std::optional<MillenniumDosMouseState> mouse) {
    if (!prior.generation || !prior.eon_owned || prior.original_execution_observed
        || prior.map_navigation || prior.file_slot_redraw_phase != 8
        || prior.next_instruction != 0x74a4 || prior.next_target != 0x0b76
        || memory.read_dos_owned_byte(prior.game_segment, 0x07d9) != 1
        || memory.read_dos_owned_byte(prior.game_segment, 0x07d8) != 0
        || !detail::save_panel_code(memory, prior.game_segment, game, {{0x0b76, 0x27}}))
        return std::nullopt;
    const auto keyboard = memory.read_dos_owned_byte(prior.game_segment, 0x07f9);
    if (!keyboard || *keyboard > 1) return std::nullopt;
    bool held;
    if (*keyboard) {
        const auto first = memory.read_dos_owned_byte(prior.game_segment, 0x2f36);
        const auto second = memory.read_dos_owned_byte(prior.game_segment, 0x2f23);
        if (!first || !second) return std::nullopt;
        held = *first || *second;
    } else {
        if (!mouse || mouse->buttons > 3) return std::nullopt;
        held = mouse->buttons != 0;
    }
    auto next = prior;
    if (!held) {
        const auto lo = memory.read_dos_owned_byte(prior.game_segment, 0x0107);
        const auto hi = memory.read_dos_owned_byte(prior.game_segment, 0x0108);
        if (!lo || !hi || *lo != 0 || *hi != 0xa0) return std::nullopt;
        next.status_video_segment = 0xa000;
        next.next_instruction = 0x74a7;
        next.next_target = 0x0bdf;
    }
    return next;
}

// $74aa returns from the file action through the $7617 tail jump.
[[nodiscard]] inline std::optional<MillenniumDosPostGxSequenceCheckpoint>
finish_millennium_dos_save_panel_outer_return(std::span<const std::uint8_t> game,
    const NativeRuntimeMemory& memory, const MillenniumDosPostGxSequenceCheckpoint& prior) {
    if (!prior.generation || !prior.eon_owned || prior.original_execution_observed
        || prior.map_navigation || prior.file_slot_redraw_phase != 9
        || prior.next_instruction != 0x74aa || prior.next_target
        || memory.read_dos_owned_byte(prior.game_segment, 0x07d8) != 1
        || !detail::save_panel_code(memory, prior.game_segment, game,
            {{0x74aa, 1}, {0xd3d5, 6}, {0x7601, 0x19}, {0x76cf, 0x21}}))
        return std::nullopt;
    auto next = prior;
    next.file_slot_redraw_phase = 0;
    next.file_slot_redraw_load = false;
    next.next_instruction = 0xd3d8;
    next.next_target = 0x7bcb;
    return next;
}

} // namespace eon
