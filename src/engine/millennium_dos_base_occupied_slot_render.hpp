#pragma once

#include "engine/millennium_dos_base_empty_slot_render.hpp"

namespace eon {

// Draw the slot number and owned object name, then resolve $5a44 to
// the $5b04 sprite call. The actual sprite is a separate graphics service.
struct MillenniumDosBaseOccupiedSlotRender {
    MillenniumDosPostGxSequenceResult sequence;
    std::vector<std::vector<MillenniumDosInt93EgaPortWrite>> ports;
};

[[nodiscard]] inline MillenniumDosBaseOccupiedSlotRender render_millennium_dos_base_occupied_slot(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> driver, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, std::uint16_t driver_segment,
    const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosBaseOccupiedSlotRender out;
    auto& r = out.sequence;
    r.error = "Occupied base slot requires an owned docked probe";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.next_instruction != 0x8562 || prior.next_target != 0x068a
        || prior.ax < 0xa8 || prior.ax > 0xaf || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || bank.size() != 12494 || to_hex(sha256(bank))
            != "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d") return out;
    const auto cs = prior.game_segment;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(seg, at), hi = byte(seg, at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const unsigned slot = prior.ax - 0xa8U;
    const auto data = word(cs, 0x0116), pool = word(cs, 0x0114);
    const auto object = word(cs, 0x1354U + 4U * slot);
    if (word(cs, 0x0112) != 4 || !data || !*data || !pool || !*pool
        || word(cs, 0xda20) != 0x12cc || word(cs, 0x75a6) != 0x317f || byte(cs, 0x75a8) != 9
        || word(cs, 0x1356U + 4U * slot) != 1 || (slot && prior.remaining != 8U - slot)
        || !object || *object < 4 || (*object - 4U) % 0x50U || (*object - 4U) / 0x50U >= 32
        || byte(*pool, *object) != 1 || word(*pool, *object + 0x1aU) != 2
        || byte(*pool, *object + 0x4fU) != 0) return out;
    for (unsigned i = 0; i < 0x86; ++i)
        if (byte(cs, 0x8528U + i) != game[0x8428U + i]) return out;
    const auto start = static_cast<std::uint16_t>(bank[prior.ax * 2U]
        | (static_cast<unsigned>(bank[prior.ax * 2U + 1U]) << 8U));
    if (word(*data, prior.ax * 2U) != start || start >= bank.size()) return out;
    auto staged = memory;
    r.effects = {"millennium-base-occupied-slot-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    std::map<NativeRuntimeLocation, std::uint8_t> final_bytes;
    const auto append = [&](const NativeRuntimeEffectBatch& batch) {
        if (!staged.apply(batch).accepted) return false;
        for (const auto& e : batch.effects) {
            const unsigned size = e.width == MemoryTransferElementWidth::byte ? 1U
                : e.width == MemoryTransferElementWidth::word ? 2U : 0U;
            if (!size || e.byte_order != NativeRuntimeByteOrder::little_endian) return false;
            for (unsigned i = 0; i < size; ++i) {
                auto at = e.location; at.offset += i;
                final_bytes[at] = static_cast<std::uint8_t>(e.value >> (8U * i));
            }
        }
        return true;
    };
    NativeRuntimeEffectBatch begin{"millennium-base-occupied-number-" + std::to_string(memory.revision()), true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0x05c8}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::little_endian, 1}}};
    if (!append(begin)) return out;
    auto offset = start;
    bool complete = false;
    for (unsigned n = 0; n < 32; ++n) {
        const auto part = step_millennium_dos_f4_selected_text(game, bank, driver, staged, vga,
            cs, *data, driver_segment, prior.ax, offset, false, false, 0, false, false, false,
            false, false, std::nullopt, true);
        if (!part.accepted || part.next_offset <= offset
            || (!part.effects.effects.empty() && !append(part.effects))) {
            r.error = part.error; return out;
        }
        if (!part.ports.empty()) out.ports.push_back(part.ports);
        offset = part.next_offset;
        if (part.complete) { complete = true; break; }
    }
    if (!complete) return out;
    NativeRuntimeEffectBatch returned{"millennium-base-occupied-number-return-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x05ca}, MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian, offset},
        {2, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x05cc}, MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian, *data}}};
    if (!append(returned)) return out;
    for (const auto& [at, count] : {std::pair{0x5a44U, 0x37U}, {0x5b04U, 0x0bU}, {0x06c3U, 0x0cU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cs, at + i) != game[at - 0x100U + i]) return out;
    if (driver.size() != 2040 || to_hex(sha256(driver))
        != "063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20") return out;
    const auto put_byte = [&](unsigned at, std::uint8_t value) {
        return append({"millennium-base-name-state-" + std::to_string(at) + "-" + std::to_string(memory.revision()),
            true, {{1, {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::byte,
                NativeRuntimeByteOrder::little_endian, value}}});
    };
    try {
        MillenniumDosInt93TextSession session(driver, MillenniumDosTextDriverKind::ega6,
            {to_hex(sha256(driver)), driver_segment, driver_segment, 0});
        const auto color_handler = session.profile().handler_offsets[4];
        const auto glyph_handler = session.profile().handler_offsets[2];
        const auto matches_driver = [&](unsigned at, unsigned count) {
            if (at + count > driver.size()) return false;
            for (unsigned i = 0; i < count; ++i) if (byte(driver_segment, at + i) != driver[at + i]) return false;
            return true;
        };
        if (!matches_driver(color_handler, 17) || !matches_driver(glyph_handler, 17) || !put_byte(0x011e, 0x0f))
            return out;
        const auto color = session.observe_call({1, driver_segment, color_handler, 4, 0x0f, 0, 0});
        const auto driver_writes = [&](const auto& writes) {
            NativeRuntimeEffectBatch batch{"millennium-base-name-driver-" + std::to_string(staged.revision()), true, {}};
            for (const auto& w : writes)
                batch.effects.push_back({batch.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::dos_segmented, w.segment, w.offset},
                    w.width_bytes == 1 ? MemoryTransferElementWidth::byte : MemoryTransferElementWidth::word,
                    NativeRuntimeByteOrder::little_endian, w.value});
            return append(batch);
        };
        if (!driver_writes(color.writes)) return out;
        bool terminated = false;
        for (unsigned i = 1; i <= 8; ++i) {
            const auto op = staged.read_dos_owned_byte(*pool, static_cast<std::uint16_t>(*object + i));
            if (!op) return out;
            if (!*op) {
                NativeRuntimeEffectBatch returned{"millennium-base-name-return-" + std::to_string(staged.revision()), true, {
                    {1, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x05ca}, MemoryTransferElementWidth::word,
                        NativeRuntimeByteOrder::little_endian, static_cast<std::uint16_t>(*object + i + 1U)},
                    {2, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x05cc}, MemoryTransferElementWidth::word,
                        NativeRuntimeByteOrder::little_endian, *pool}}};
                if (!append(returned)) return out;
                terminated = true; break;
            }
            if (*op < 0x20 || *op >= 0x7f || !matches_driver(0x58U + (*op - 0x20U) * 16U, 16)) return out;
            // Read the staged cursor and colors after each glyph.
            const auto staged_word = [&](unsigned at) -> std::optional<std::uint16_t> {
                const auto lo = staged.read_dos_owned_byte(driver_segment, static_cast<std::uint16_t>(at));
                const auto hi = staged.read_dos_owned_byte(driver_segment, static_cast<std::uint16_t>(at + 1U));
                if (!lo || !hi) return std::nullopt;
                return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
            };
            const auto pos = staged_word(0x20), foreground = staged_word(0x688), background = staged_word(0x68a);
            if (!pos || *pos > 15438 || !foreground || !background
                || *foreground < 0x608 || *foreground > 0x680 || *background < 0x608 || *background > 0x680)
                return out;
            MillenniumDosInt93EgaDrawObservation draw;
            draw.sequence = i + 1U; draw.handler_segment = driver_segment; draw.handler_offset = glyph_handler;
            draw.ah = 2; draw.al = *op; draw.cursor_word = *pos;
            for (unsigned p = 0; p < 4; ++p) {
                const auto f = staged_word(*foreground + 2U * p), b = staged_word(*background + 2U * p);
                if (!f || !b) return out;
                draw.foreground_plane_words[p] = *f; draw.background_plane_words[p] = *b;
            }
            for (unsigned row = 0; row < 8; ++row) {
                const unsigned at = *pos + row * 80U;
                const auto lo = staged.read_byte({NativeRuntimeAddressSpace::ega_planar, 0, at});
                const auto hi = staged.read_byte({NativeRuntimeAddressSpace::ega_planar, 0, at + 1U});
                if (!lo || !hi) return out;
                draw.read_plane0_words[row] = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
            }
            const auto rendered = session.observe_ega_draw(draw);
            if (!driver_writes(rendered.driver_writes)) return out;
            NativeRuntimeEffectBatch planes{"millennium-base-name-planes-" + std::to_string(staged.revision()), true, {}};
            for (const auto& w : rendered.plane_writes)
                planes.effects.push_back({planes.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::ega_planar, w.plane, w.offset}, MemoryTransferElementWidth::word,
                    NativeRuntimeByteOrder::little_endian, w.value});
            if (!append(planes)) return out;
            out.ports.push_back(rendered.port_writes);
        }
        if (!terminated) return out;
    } catch (const std::exception& e) { r.error = e.what(); return out; }
    // $5a44 indexes a byte by slot kind. The resulting selector chooses a
    // 48-byte table, then the slot chooses one of its eight six-byte entries.
    const auto selector = byte(cs, 0x5a3b);
    if (!selector || !*selector || *selector > 2 || *selector != game[0x593b]
        || byte(cs, 0x5a3a) != game[0x593a]) return out;
    const unsigned entry = 0x594aU + (*selector - 1U) * 0x30U + slot * 6U;
    const auto index = word(cs, entry);
    if (!index || *index > 180 || entry + 1U - 0x100U >= game.size()
        || *index != static_cast<std::uint16_t>(game[entry - 0x100U]
            | (static_cast<unsigned>(game[entry + 1U - 0x100U]) << 8U))
        || !put_byte(0x55ae, 1)) return out;
    r.checkpoint = prior; r.checkpoint.next_instruction = 0x5b05; r.checkpoint.next_target = 0x44a6;
    r.checkpoint.ax = *index; r.checkpoint.si = static_cast<std::uint16_t>(entry + 2U);
    r.checkpoint.helper_segment = cs;
    r.checkpoint.base_occupied_phase = 1;
    for (const auto& [at, value] : final_bytes)
        r.effects.effects.push_back({r.effects.effects.size() + 1U, at, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    r.accepted = true; r.error.clear(); return out;
}

} // namespace eon
