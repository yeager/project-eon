#pragma once

#include "engine/millennium_dos_f4_selected_text.hpp"
#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "engine/millennium_dos_research_presentation.hpp"
#include <map>

namespace eon {

struct MillenniumDosBaseEmptySlotRender {
    MillenniumDosPostGxSequenceResult sequence;
    std::vector<std::vector<MillenniumDosInt93EgaPortWrite>> ports;
    std::optional<MillenniumDosResearchTextPlacement> vacant;
};

// $8562 draws the slot number. For a vacant slot $85a2 then draws
// $b9. An occupied slot uses a separate $5a44 sprite call. Stop at
// $85a5 before the loop restores CX and advances BX.
[[nodiscard]] inline MillenniumDosBaseEmptySlotRender render_millennium_dos_base_first_empty_slot(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> driver, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCheckpoint& vga, std::uint16_t driver_segment,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const AdmittedGameText* vacant = nullptr) {
    MillenniumDosBaseEmptySlotRender out;
    auto& r = out.sequence;
    r.error = "Base slot text requires the owned vacant slot";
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
    const auto data = word(cs, 0x0116);
    if (word(cs, 0x0112) != 4 || !data || !*data || word(cs, 0xda20) != 0x12cc
        || word(cs, 0x75a6) != 0x317f || byte(cs, 0x75a8) != 9
        || word(cs, 0x1356U + 4U * slot) != 0 || (slot && prior.remaining != 8U - slot)) return out;
    for (unsigned i = 0; i < 0x86; ++i)
        if (byte(cs, 0x8528U + i) != game[0x8428U + i]) return out;
    auto staged = memory;
    r.effects = {"millennium-base-first-slot-" + std::to_string(prior.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    std::map<NativeRuntimeLocation, std::uint8_t> final_bytes;
    const auto append = [&](NativeRuntimeEffectBatch batch) {
        if (!staged.apply(batch).accepted) return false;
        for (const auto& e : batch.effects) {
            if (e.byte_order != NativeRuntimeByteOrder::little_endian) return false;
            const unsigned size = e.width == MemoryTransferElementWidth::byte ? 1U
                : e.width == MemoryTransferElementWidth::word ? 2U : 0U;
            if (!size) return false;
            for (unsigned i = 0; i < size; ++i) {
                auto at = e.location; at.offset += i;
                final_bytes[at] = static_cast<std::uint8_t>(e.value >> (8U * i));
            }
        }
        return true;
    };
    for (const std::uint16_t index : {prior.ax, std::uint16_t{0xb9}}) {
        if (index == 0xb9 && vacant) {
            const auto cursor = word(driver_segment, 0x20), fg = word(driver_segment, 0x688), bg = word(driver_segment, 0x68a);
            if (vacant->id != "millennium.dos.base-slot.vacant" || vacant->source_offset != 0xb74
                || vacant->source_size != 6 || !cursor || !fg || !bg) return out;
            out.vacant = capture_millennium_dos_research_text_placement(staged, driver_segment, *vacant, *cursor, *fg, *bg);
            if (!out.vacant) return out;
        }
        const auto start = static_cast<std::uint16_t>(bank[index * 2U]
            | (static_cast<unsigned>(bank[index * 2U + 1U]) << 8U));
        if (word(*data, index * 2U) != start || start >= bank.size()) return out;
        NativeRuntimeEffectBatch call{"millennium-base-slot-call-" + std::to_string(index)
            + "-" + std::to_string(memory.revision()), true, {{1,
            {NativeRuntimeAddressSpace::dos_segmented, cs, 0x05c8}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, 1}}};
        if (!append(call)) return out;
        auto offset = start;
        bool complete = false;
        for (unsigned step = 0; step < 32; ++step) {
            const auto part = step_millennium_dos_f4_selected_text(game, bank, driver, staged, vga,
                cs, *data, driver_segment, index, offset, false, false, 0, false, false, false, false,
                false, std::nullopt, true);
            if (!part.accepted || part.next_offset <= offset
                || (!part.effects.effects.empty() && !append(part.effects))) {
                r.error = part.error.empty() ? "Base slot text step is detached" : part.error;
                return out;
            }
            if (!part.ports.empty()) out.ports.push_back(part.ports);
            offset = part.next_offset;
            if (part.complete) { complete = true; break; }
        }
        if (!complete) return out;
        NativeRuntimeEffectBatch returned{"millennium-base-slot-text-return-" + std::to_string(index)
            + "-" + std::to_string(memory.revision()), true, {
            {1, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x05ca}, MemoryTransferElementWidth::word,
                NativeRuntimeByteOrder::little_endian, offset},
            {2, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x05cc}, MemoryTransferElementWidth::word,
                NativeRuntimeByteOrder::little_endian, *data}}};
        if (!append(returned)) return out;
    }
    r.checkpoint = prior;
    r.checkpoint.next_instruction = 0x85a5;
    r.checkpoint.next_target = 0;
    r.checkpoint.ax = 0xb9;
    r.checkpoint.dx = static_cast<std::uint16_t>(0xa9U + slot);
    r.checkpoint.remaining = static_cast<std::uint8_t>(8U - slot);
    for (const auto& [at, value] : final_bytes)
        r.effects.effects.push_back({r.effects.effects.size() + 1U, at, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    r.accepted = true; r.error.clear(); return out;
}

} // namespace eon
