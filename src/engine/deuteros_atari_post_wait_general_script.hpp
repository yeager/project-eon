#pragma once

#include "engine/deuteros_atari_state0_initial_payload.hpp"

namespace eon {

enum class AtariPostWaitScriptEffectKind { palette, sprite_descriptors, set_gate };
struct AtariPostWaitScriptEffect {
    AtariPostWaitScriptEffectKind kind{};
    std::uint16_t first = 0, second = 0;
    std::uint32_t instruction_offset = 0;
};
struct AtariPostWaitScriptEffects {
    std::array<AtariPostWaitScriptEffect, 64> entries{};
    std::size_t count = 0;
};

// Project the slot loop at $1529a and the observed script commands at
// $153a6. Display, descriptor and gate effects are receipts for separately
// owned services. Unsupported commands and exhausted budgets reject the
// whole pass without changing the slots or effect receipts.
[[nodiscard]] inline std::optional<AtariPostWaitScriptEffects>
advance_post_wait_scripts(
    const DeuterosAtariState0InitialPayload& payload,
    const std::span<std::uint8_t> slots, const std::uint16_t source_clock) {
    if (!payload.generation || payload.logical_offset != 0x3de00
        || payload.requested_bytes != 0xde10 || payload.payload_read.size() != 0xe000
        || slots.size() != 6 * 0x18
        || to_hex(sha256(payload.payload_read)) != "519a348b5aa239bb8a73c6973cf922449bc3faa3bd61bb0bedb3cc8772224717")
        return std::nullopt;
    constexpr std::uint32_t base = 0x273a2;
    std::array<std::uint8_t, 6 * 0x18> next{};
    std::copy(slots.begin(), slots.end(), next.begin());
    AtariPostWaitScriptEffects effects;
    const auto bytes = std::span(payload.payload_read);
    const auto word = [&](std::size_t at) -> std::uint16_t {
        return static_cast<std::uint16_t>((bytes[at] << 8U) | bytes[at + 1]);
    };
    const auto sw = [&](std::size_t at) -> std::uint16_t {
        return static_cast<std::uint16_t>((next[at] << 8U) | next[at + 1]);
    };
    const auto put = [&](std::size_t at, std::uint16_t v) {
        next[at] = static_cast<std::uint8_t>(v >> 8U);
        next[at + 1] = static_cast<std::uint8_t>(v);
    };
    const auto ptr = [&](std::size_t at, std::uint32_t v) {
        put(at, static_cast<std::uint16_t>(v >> 16U)); put(at + 2, static_cast<std::uint16_t>(v));
    };
    const auto effect = [&](AtariPostWaitScriptEffectKind kind, std::uint16_t a,
                            std::uint16_t b, std::uint32_t at) {
        if (effects.count == effects.entries.size()) return false;
        effects.entries[effects.count++] = {kind, a, b, at};
        return true;
    };
    for (std::size_t slot = 0; slot < next.size(); slot += 0x18) {
        std::size_t budget = 64;
        while (true) {
            if (!budget--) return std::nullopt;
            const auto pointer = (static_cast<std::uint32_t>(sw(slot + 0x10)) << 16U)
                | sw(slot + 0x12);
            if (!pointer) break;
            const auto type = sw(slot + 6);
            if (!type) { ptr(slot + 0x10, 0); break; }
            if (type == 6) {
                const auto sub = sw(slot + 0x0e);
                if (sub & 0xffU) { put(slot + 0x0e, static_cast<std::uint16_t>(sub - 1)); break; }
                put(slot + 0x0e, sw(slot + 0x0c));
                put(slot + 4, static_cast<std::uint16_t>(sw(slot + 4) + sw(slot + 0x0a)));
            } else if (type == 5) {
                const auto target = sw(slot + 0x0a);
                // The caller supplies the source VBL clock in the same word.
                const auto clock = source_clock;
                if (target >= clock || clock - target > 12) break;
            } else if (type == 0x14) break;
            else if (type != 3) return std::nullopt;
            if (type != 5 && sw(slot + 8)) {
                put(slot + 8, static_cast<std::uint16_t>(sw(slot + 8) - 1));
                break;
            }
            if (pointer < base || (pointer & 1U) || pointer - base > payload.requested_bytes - 2)
                return std::nullopt;
            std::size_t cursor = pointer - base;
            while (true) {
                if (!budget-- || cursor > payload.requested_bytes - 2) return std::nullopt;
                const auto instruction = static_cast<std::uint32_t>(cursor);
                const auto op = word(cursor); cursor += 2;
                const auto take = [&](std::uint16_t& v) {
                    if (cursor > payload.requested_bytes - 2) return false;
                    v = word(cursor); cursor += 2; return true;
                };
                std::uint16_t a = 0, b = 0;
                if (op == 0) { put(slot + 6, 0); ptr(slot + 0x10, 0); break; }
                if (op == 3) {
                    if (!take(a)) return std::nullopt;
                    put(slot + 6, 3); put(slot + 8, a);
                    ptr(slot + 0x10, base + static_cast<std::uint32_t>(cursor)); break;
                }
                if (op == 5) {
                    if (!take(a) || !take(b)) return std::nullopt;
                    put(slot + 6, 5); put(slot + 8, a); put(slot + 0x0a, b);
                    ptr(slot + 0x10, base + static_cast<std::uint32_t>(cursor)); break;
                }
                if (op == 0x14) {
                    if (!take(a)) return std::nullopt;
                    put(slot + 6, 0x14); put(slot + 8, a);
                    ptr(slot + 0x10, base + static_cast<std::uint32_t>(cursor)); break;
                }
                if (op == 6) {
                    if (!take(a) || !take(b)) return std::nullopt;
                    put(slot + 6, 6); put(slot + 8, a); put(slot + 0x0a, b);
                    if (!take(a) || !take(b)) return std::nullopt;
                    put(slot + 0x0c, a); put(slot + 0x0e, b);
                    ptr(slot + 0x10, base + static_cast<std::uint32_t>(cursor)); break;
                }
                if (op == 1 || op == 7 || op == 8) {
                    if (!take(a)) return std::nullopt;
                    if (op == 1) put(slot, a);
                    else if (op == 7) put(slot + 2, static_cast<std::uint16_t>(sw(slot + 2) + a));
                    else put(slot + 4, static_cast<std::uint16_t>(sw(slot + 4) + a));
                } else if (op == 2) {
                    if (!take(a) || !take(b)) return std::nullopt;
                    put(slot + 2, a); put(slot + 4, b);
                } else if (op == 4) {
                    if (!take(a) || !effect(AtariPostWaitScriptEffectKind::palette, a, 0, instruction))
                        return std::nullopt;
                } else if (op == 0x0b) {
                    if (!take(a) || !take(b)
                        || !effect(AtariPostWaitScriptEffectKind::sprite_descriptors, a, b, instruction))
                        return std::nullopt;
                } else if (op == 0x13) {
                    if (!effect(AtariPostWaitScriptEffectKind::set_gate, 1, 0, instruction))
                        return std::nullopt;
                } else return std::nullopt;
            }
            // $152bc revisits the slot after a script returns.
            if (!sw(slot + 0x10) && !sw(slot + 0x12)) break;
        }
    }
    std::copy(next.begin(), next.end(), slots.begin());
    return effects;
}

} // namespace eon
