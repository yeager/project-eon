#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"

#include <array>

namespace eon {

// $abe6 clears 256 words, then fills the table using the selected video
// mode and the remaining animation count. Writes are accumulated because
// the original ORs overlapping words into the cleared table.
[[nodiscard]] inline MillenniumDosPostGxSequenceResult
finish_millennium_dos_status_animation_table(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxSequenceResult out;
    out.error = "Status table requires owned $abe6 and bounded source entries";
    const bool map = prior.map_navigation && prior.map_function_nine != prior.map_function_ten
        && !prior.status_update_dispatch && prior.next_instruction == 0xad2a && prior.next_target == 0xabe6;
    const bool status = prior.status_update_dispatch && prior.status_callsite != MillenniumDosStatusCallsite::none
        && prior.status_animation_stage == MillenniumDosStatusAnimationStage::table_pending
        && prior.status_animation_saved_increment >= 3 && prior.status_animation_saved_increment <= 10
        && prior.next_instruction == 0xa43b && prior.next_target == 0xabe6;
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || (!map && !status)
        || prior.remaining || prior.stream_call_depth || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at));
    };
    for (const auto& [start, count] : {map ? std::pair{0xad21U, 0x18U} : std::pair{0xa438U, 6U},
             {0xabe6U, 0x110U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    const auto lo = byte(0xa19e), hi = byte(0xa19f), mode = byte(0xda05);
    if (!lo || !hi || !mode) return out;
    const unsigned count = *lo | (static_cast<unsigned>(*hi) << 8U);
    std::array<std::uint8_t, 512> table{};
    const auto word = [&](unsigned at) -> std::optional<unsigned> {
        const auto l = byte(at), h = byte(at + 1U);
        if (!l || !h) return std::nullopt;
        return *l | (static_cast<unsigned>(*h) << 8U);
    };
    const auto swap = [](unsigned w) { return ((w & 255U) << 8U) | (w >> 8U); };
    const auto put = [&](unsigned at, unsigned w, bool merge) {
        if (at >= 511U) return false;
        if (merge) { table[at] |= w & 255U; table[at + 1] |= w >> 8U; }
        else { table[at] = w & 255U; table[at + 1] = w >> 8U; }
        return true;
    };
    if (count > 10) {
        const unsigned source = *mode == 1 ? 0xa842 : *mode == 3 ? 0xa6c2 : *mode == 2 ? 0xa942 : 0xa742;
        const unsigned size = (*mode == 1 || (*mode != 2 && *mode != 3)) ? 256 : 128;
        for (unsigned i = 0; i < size; ++i) {
            const auto v = byte(source + i);
            if (!v) return out;
            table[i] = *v;
        }
    } else {
        // LOOP with CX=0 executes 65536 iterations. It is not admitted.
        if (!count) return out;
        unsigned si = *mode == 1 || *mode == 2 || *mode == 3 ? 0xa65c : 0xa684;
        for (unsigned i = 0; i < count; ++i) {
            const auto x = word(si), mask = word(si + 2);
            if (!x || !mask) return out;
            si += 4;
            if (*mode == 3) {
                if (!put(0x40U + ((*x * 2U) & 0xffffU), swap(*mask), true)) return out;
                const unsigned base = 0x40U + ((*x * 2U) & 0xffffU);
                for (unsigned delta : {2U, 32U, 34U}) if (!put(base + delta, swap(*mask), true)) return out;
            } else if (*mode == 1) {
                if (!*mask) return out;
                unsigned shifted = swap(*mask), index = 0;
                while (!(shifted & 0x8000U)) { shifted = (shifted << 1U) & 0xffffU; ++index; }
                const unsigned base = ((*x * 16U) & 0xffffU) + index;
                const unsigned colour = 0x0c0c;
                if (!put(base, colour, false) || !put(base + 16U, colour, false)) return out;
            } else if (*mode == 2) {
                const unsigned base = 0x80U + ((*x * 4U) & 0xffffU);
                const auto second = word(si);
                if (!second) return out;
                si += 2;
                for (unsigned delta : {0U, 64U})
                    if (!put(base + delta, swap(*mask), true)
                        || !put(base + delta + 2U, swap(*second), true)
                        || !put(base + delta + 4U, swap(*mask), true)
                        || !put(base + delta + 6U, swap(*second), true)) return out;
            } else {
                if (!*mask) return out;
                unsigned shifted = swap(*mask), index = 0;
                while (!(shifted & 0x8000U)) { shifted = (shifted << 1U) & 0xffffU; ++index; }
                const bool low = (index & 1U) != 0;
                index /= 2U;
                const unsigned base = ((*x * 8U) & 0xffffU) + index;
                const unsigned colour = low ? 0xc00cU : 0x00ccU;
                if (!put(base, colour, false) || !put(base + 8U, colour, false)) return out;
            }
        }
    }
    out.effects = {"status-animation-table-" + std::to_string(memory.revision()), true, {}};
    for (unsigned i = 0; i < table.size(); ++i)
        out.effects.effects.push_back({i + 1U, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0xa9c2U + i},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, table[i]});
    out.checkpoint = prior; out.checkpoint.next_target = 0;
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon
