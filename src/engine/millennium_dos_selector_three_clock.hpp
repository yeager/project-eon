#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "data/sha256.hpp"
#include <map>
#include <stdexcept>

namespace eon {

enum class MillenniumDosSelectorThreeClockBoundary {
    status_position, first_research_sound, second_research_dispatch, base_sound
};

struct MillenniumDosSelectorThreeClock {
    bool accepted = false;
    std::string error;
    std::optional<NativeRuntimeMemory> memory;
    MillenniumDosPostGxSequenceCheckpoint checkpoint;
    MillenniumDosSelectorThreeClockBoundary boundary = MillenniumDosSelectorThreeClockBoundary::status_position;
    // $86d6 saves this word on the caller's stack until $86e2.
    std::uint16_t saved_da20 = 0;
};

// $7b89 may first restore a cursor. Only the already inactive $6bc2
// branch is admitted here. $86c7 uses 24 units for both research events
// and the base loop. Stop before any sound or production dispatch.
[[nodiscard]] inline MillenniumDosSelectorThreeClock
advance_millennium_dos_selector_three_clock(std::span<const std::uint8_t> game,
    const MillenniumDosPostGxSequenceCheckpoint& prior, const NativeRuntimeMemory& initial,
    std::optional<std::uint16_t> resumed_da20 = std::nullopt, bool second_completed = false) {
    MillenniumDosSelectorThreeClock out;
    out.error = "Selector-three clock requires the owned inactive cursor return";
    const bool restored = prior.next_instruction == 0x7b8c && prior.next_target == 0x86c7
        && prior.status_sprite_restore_phase == 4;
    if ((second_completed && !resumed_da20) || !prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.status_update_dispatch || prior.status_update_selector_one
        || (resumed_da20 ? (prior.next_instruction != 0x8846 || prior.next_target
                || prior.status_sprite_restore_phase)
            : (!restored && (prior.next_instruction != 0x7b89 || prior.next_target != 0x6bc2
                || prior.status_sprite_restore_phase)))
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto cs = prior.game_segment;
    std::map<std::uint16_t, std::uint8_t> writes;
    const auto byte = [&](unsigned at) -> std::uint8_t {
        if (at > 0xffffU) throw std::runtime_error("Clock address wraps");
        const auto key = static_cast<std::uint16_t>(at);
        if (const auto it = writes.find(key); it != writes.end()) return it->second;
        const auto v = initial.read_dos_owned_byte(cs, key);
        if (!v) throw std::runtime_error("Clock data is not owned");
        return *v;
    };
    const auto word = [&](unsigned at) -> std::uint16_t {
        return static_cast<std::uint16_t>(byte(at) | (static_cast<unsigned>(byte(at + 1U)) << 8U));
    };
    const auto put = [&](unsigned at, std::uint8_t v) {
        if (at > 0xffffU) throw std::runtime_error("Clock write wraps");
        (void)byte(at);
        writes[static_cast<std::uint16_t>(at)] = v;
    };
    const auto put_word = [&](unsigned at, std::uint16_t v) {
        put(at, static_cast<std::uint8_t>(v)); put(at + 1U, static_cast<std::uint8_t>(v >> 8U));
    };
    try {
        for (const auto& [start, count] : {std::pair{0x7b89U, 6U}, {0x6bc2U, 8U},
                 {0x86b6U, 0x11U}, {0x86c7U, 0x10cU}, {0x87d4U, 0xf1U}})
            for (unsigned i = 0; i < count; ++i)
                if (byte(start + i) != game[start - 0x100U + i]) return out;
        if (byte(0xda1d) != 3 || (!resumed_da20 && byte(0xda09) != (restored ? 1 : 0))) return out;
        if (restored)
            for (unsigned i = 0; i < 3; ++i)
                if (byte(0x7b8cU + i) != game[0x7a8cU + i]) return out;
        out.saved_da20 = resumed_da20 ? *resumed_da20 : word(0xda20);
        if (!resumed_da20) {
            put_word(0x86b4, 24); put_word(0xda35, 0);
            put_word(0xda20, 0x12cc); put_word(0xda22, 0x12cc);
        } else if (word(0x86b4) != 24 || word(0xda20) != 0x12cc || word(0xda22) != 0x12cc) {
            return out;
        }
        out.checkpoint = prior; out.checkpoint.next_target = 0;
        out.checkpoint.status_sprite_restore_phase = 0;
        const auto finish = [&](MillenniumDosSelectorThreeClockBoundary boundary,
                                std::uint16_t instruction, std::uint16_t target) {
            NativeRuntimeEffectBatch effects{"millennium-selector-three-clock-"
                + std::to_string(initial.revision()), true, {}};
            for (const auto& [at, value] : writes)
                effects.effects.push_back({effects.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::byte,
                    NativeRuntimeByteOrder::little_endian, value});
            auto memory = initial;
            if (!memory.apply(effects).accepted) throw std::runtime_error("Clock effects rejected");
            out.boundary = boundary; out.checkpoint.next_instruction = instruction;
            out.checkpoint.next_target = target; out.memory = std::move(memory);
            out.accepted = true; out.error.clear();
        };
        // $86b6 multiplies the rate by $86b4 and adds the fraction.
        const auto scale = [&](unsigned rate, unsigned fraction) {
            return static_cast<unsigned>(byte(rate)) * 24U + byte(fraction);
        };
        const auto valid_project = [](unsigned p) { return p && (p - 1U) % 0x1cU == 0 && (p - 1U) / 0x1cU < 23; };
        const auto first = word(0x12fa);
        if (first && !resumed_da20) {
            if (!valid_project(first)) return out;
            const unsigned record = 0x281bU + first;
            const auto progress = byte(record + 7U);
            if (progress) {
                const unsigned sum = (byte(record + 1U) & 0x40U)
                    ? byte(record + 0x19U) : scale(record + 0x18U, record + 0x19U);
                put(record + 0x19U, static_cast<std::uint8_t>(sum));
                const unsigned carry = sum >> 8U;
                if (carry && progress < 100) {
                    if (static_cast<unsigned>(progress) + carry >= 100U) {
                        finish(MillenniumDosSelectorThreeClockBoundary::first_research_sound, 0x8823, 0xbcf4);
                        return out;
                    }
                    const auto next = static_cast<std::uint8_t>(progress + carry);
                    put(record + 7U, next); put(0x12ff, next);
                }
            }
        }
        const auto second = word(0x1302);
        if (!second_completed && second && (!byte(0x1300) || byte(0x1301) >= 3)) {
            if (!valid_project(second)) return out;
            if (word(0x12dc) < 7) put_word(0x1300, 0x0701);
            else {
                const unsigned record = 0x281bU + second;
                const unsigned sum = scale(record + 0x18U, record + 0x19U);
                put(record + 0x19U, static_cast<std::uint8_t>(sum));
                const auto progress = byte(record + 6U);
                if ((sum >> 8U) && progress < 100) {
                    const auto next = static_cast<std::uint8_t>(
                        std::min(100U, static_cast<unsigned>(progress) + (sum >> 8U)));
                    put(record + 6U, next); put(0x1306, next);
                    if (next == 100) {
                        finish(MillenniumDosSelectorThreeClockBoundary::second_research_dispatch, 0x88a5, 0);
                        return out;
                    }
                }
            }
        }
        put_word(0xda20, out.saved_da20);
        const unsigned count = byte(0xda26);
        if (!count || count > 2) return out;
        std::uint16_t total = 0;
        for (unsigned i = 0; i < count; ++i) {
            const auto base = word(0x27c4U + i * 2U);
            if (base != (i ? 0x1384 : 0x12cc)) return out;
            put_word(0xda22, base);
            const auto value = word(base + 0x10U);
            if (byte(base + 0x2bU)) {
                if (value < 50) put(base + 0x2bU, 0);
                else for (unsigned n = 0; n < 15; ++n) {
                    const unsigned source = base + 0x5eU + 2U * n, dest = base + 0x3eU + 2U * n;
                    const unsigned sum = (byte(source) >> 2U) * 24U + byte(source + 1U);
                    put(source + 1U, static_cast<std::uint8_t>(sum));
                    const auto next = static_cast<std::uint16_t>(word(dest) + (sum >> 8U));
                    if ((sum >> 8U) && next < 0xc351) put_word(dest, next);
                }
            }
            const unsigned sum = scale(base + 0x0cU, base + 0x0dU);
            put(base + 0x0dU, static_cast<std::uint8_t>(sum));
            const auto carry = static_cast<std::uint8_t>(sum >> 8U);
            if (carry) {
                if (byte(base + 0x0eU)) {
                    const bool empty = word(base + 4U) == 0;
                    if (!empty) put_word(base + 4U, 0);
                    put(base + 0x0eU, empty ? 1 : 0);
                    const auto n = word(base + 0x10U);
                    if (n >= 7) put_word(base + 0x10U, static_cast<std::uint16_t>(n - 1U));
                } else {
                    const unsigned limit = byte(base + 9U) == 1 ? byte(base + 8U) * 100U : 2000U;
                    const auto n = word(base + 0x10U);
                    if (n >= 3 && n < limit) put_word(base + 0x10U, static_cast<std::uint16_t>(n + carry));
                }
            }
            total = static_cast<std::uint16_t>(total + word(base + 0x10U));
        }
        put_word(0xda35, total);
        if (byte(0xdb44)) {
            put_word(0xda2e, word(0xdb44)); put_word(0xdb44, 0);
            finish(MillenniumDosSelectorThreeClockBoundary::base_sound, 0x87d0, 0xbcf4);
        } else finish(MillenniumDosSelectorThreeClockBoundary::status_position, 0x7b8f, 0xa144);
        return out;
    } catch (const std::runtime_error& error) {
        out.error = error.what(); return out;
    }
}

} // namespace eon
