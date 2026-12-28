#pragma once

#include "data/sha256.hpp"
#include "engine/millennium_dos_post_gx_table_call_eon.hpp"

namespace eon {

struct MillenniumDosResearchDiagramPrefix {
    bool accepted = false;
    std::string error;
    NativeRuntimeEffectBatch effects;
    std::uint16_t stream_segment = 0;
    std::uint16_t stream_offset = 0;
    std::uint16_t return_instruction = 0;
};

struct MillenniumDosResearchDiagramDispatch {
    bool accepted = false, diagram = false;
    std::string error;
    NativeRuntimeEffectBatch effects;
    std::uint16_t index = 0, record_table = 0, next_instruction = 0, next_target = 0;
    std::uint16_t stream_offset = 0;
};

// $7eb8 follows the completed $7c12 stream. For indices 8..45
// the source enters $badd. Admit its setup through the first text call
// only. The later graph operations remain a separate boundary.
[[nodiscard]] inline MillenniumDosResearchDiagramDispatch
dispatch_millennium_dos_research_diagram(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    std::uint16_t segment, std::uint16_t instruction, bool mcga = false) {
    MillenniumDosResearchDiagramDispatch out;
    out.error = "Research diagram dispatch requires owned source and state";
    if (!segment || instruction != 0x7eb8 || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return out;
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(segment, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0x7eb8U, 0x31U}, {0x7c20U, 12U},
             {0xbaddU, 0x3bU}, {0x05f1U, 0x20U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    if (byte(0xda05) != (mcga ? 1 : 4) || word(0xda20) != 0x12cc || word(0x7c13) != 0x0b10
        || byte(0x7c16) != 0x0c || byte(0x7c12) != 0x16
        || byte(0x7c15) != 0x10 || byte(0x7c17) != 0) return out;
    const auto index = word(0x12fa);
    if (!index || !*index) return out;
    const unsigned table = 0x281cU + *index - 1U;
    const auto label = word(table + 2U);
    const auto progress = byte(table + 7U);
    if (!label || !progress || *progress < 100 || table > 0xffffU) return out;
    out.index = *index;
    out.record_table = static_cast<std::uint16_t>(table);
    out.diagram = *index >= 8 && *index <= 45;
    out.next_instruction = out.diagram ? 0x7edd : 0x7ee2;
    out.next_target = out.diagram ? 0xbadd : 0;
    out.effects = {"millennium-research-diagram-dispatch-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](unsigned at, MemoryTransferElementWidth width, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, segment, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    if (out.diagram) {
        for (unsigned i = 0; i < 3; ++i)
            if (byte(0xbaccU + i) != game[0xb9ccU + i]) return out;
        const auto pointer = word(0x5f9aU + (*index - 8U) * 2U);
        if (!pointer) return out;
        const auto a = byte(*pointer + 8U), b = byte(*pointer + 9U);
        if (!a || !b) return out;
        const auto value = byte(0x2aa6U + static_cast<unsigned>(*b) * 0x1cU + 7U);
        if (!value) return out;
        // $7ed4 sets $7bfa before the call. $badd saves DX and AX,
        // then reads the pointer table and the indexed record.
        put(0x7bfa, MemoryTransferElementWidth::word, 0x000d);
        put(0xbacf, MemoryTransferElementWidth::word, 0x0b10);
        put(0xbad7, MemoryTransferElementWidth::word, *index);
        put(0xbad9, MemoryTransferElementWidth::byte, *a);
        put(0xbadb, MemoryTransferElementWidth::word, *b);
        put(0xbada, MemoryTransferElementWidth::byte, *value);
        // The word at $badb is unaligned, but does not overlap $bada.
        // The stream address is passed to the call at $bb15.
        out.next_instruction = 0xbb15;
        out.next_target = 0x05f1;
        out.stream_offset = 0xbacc;
    }
    out.accepted = true;
    out.error.clear();
    return out;
}

struct MillenniumDosResearchFallbackHeading {
    bool accepted = false;
    std::string error;
    std::uint16_t position = 0, bank_index = 0, bank_offset = 0, bank_segment = 0;
    std::uint16_t after_heading = 0;
};

// $7ee2–$7efb. Only the localized static heading is admitted here.
// The caller runs $073c and $068a in order, then resumes at $7efb.
[[nodiscard]] inline MillenniumDosResearchFallbackHeading
plan_millennium_dos_research_fallback_heading(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    const NativeRuntimeMemory& memory, std::uint16_t segment, std::uint16_t instruction) {
    MillenniumDosResearchFallbackHeading out;
    out.error = "Research fallback requires owned $7ee2 and heading";
    if (instruction != 0x7ee2 || bank.size() != 12494
        || to_hex(sha256(bank)) != "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d")
        return out;
    const auto route = dispatch_millennium_dos_research_diagram(game, memory, segment, 0x7eb8);
    if (!route.accepted || route.diagram) return out;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    for (unsigned i = 0; i < 0x1dU; ++i)
        if (byte(segment, 0x7ee2U + i) != game[0x7de2U + i]) return out;
    const auto lo = byte(segment, 0x0116), hi = byte(segment, 0x0117);
    if (!lo || !hi) return out;
    const auto data = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    constexpr unsigned index = 0x130, at = index * 2U;
    const auto offset = static_cast<std::uint16_t>(bank[at] | (static_cast<unsigned>(bank[at + 1U]) << 8U));
    if (!data || byte(data, at) != static_cast<std::uint8_t>(offset)
        || byte(data, at + 1U) != static_cast<std::uint8_t>(offset >> 8U)
        || offset != 0x165d) return out;
    // $130 starts with a foreground command, then the admitted Analysis
    // heading, then another foreground command and the terminator.
    for (unsigned i = 0; i < 15; ++i)
        if (byte(data, offset + i) != bank[offset + i]) return out;
    out.position = 0x0b10;
    out.bank_index = index;
    out.bank_offset = offset;
    out.bank_segment = data;
    out.after_heading = 0x7efb;
    out.accepted = true;
    out.error.clear();
    return out;
}

// After the heading, $7efb reads the word at the unscaled table
// address in BX and stores it in $7bfa. The next dynamic label and
// numeric fields are intentionally outside this helper.
[[nodiscard]] inline NativeRuntimeEffectBatch
finish_millennium_dos_research_fallback_heading(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    std::uint16_t segment, std::uint16_t instruction) {
    NativeRuntimeEffectBatch effects;
    if (instruction != 0x7efb) return effects;
    const auto route = dispatch_millennium_dos_research_diagram(game, memory, segment, 0x7eb8);
    if (!route.accepted || route.diagram || !segment || route.record_table > 0xfffbU)
        return effects;
    const auto lo = memory.read_dos_owned_byte(segment, static_cast<std::uint16_t>(route.record_table + 4U));
    const auto hi = memory.read_dos_owned_byte(segment, static_cast<std::uint16_t>(route.record_table + 5U));
    if (!lo || !hi) return effects;
    effects = {"millennium-research-fallback-heading-" + std::to_string(memory.revision()), true, {}};
    effects.effects.push_back({1, {NativeRuntimeAddressSpace::dos_segmented, segment, 0x7bfa},
        MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian,
        static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U))});
    return effects;
}

enum class MillenniumDosResearchDrawKind {
    position, bank_text, decimal_word, foreground, store_byte, store_word, inline_text
};

struct MillenniumDosResearchDrawOp {
    MillenniumDosResearchDrawKind kind;
    std::uint16_t value = 0, offset = 0;
    // Decimal calls at $06dc initialize $06db; $06e2 does not.
    bool initialize_decimal = false;
};

struct MillenniumDosResearchDrawPlan {
    bool accepted = false;
    std::string error;
    std::vector<MillenniumDosResearchDrawOp> operations;
    std::uint16_t return_instruction = 0;
};

// Plan the ordered calls, retaining source references rather than copying
// original strings. Execution must use the existing native position, glyph
// and text services and admit each visible text range for localization.
// The flagged bitmap branches and unbounded $7c68 lists remain explicit
// boundaries.
[[nodiscard]] inline MillenniumDosResearchDrawPlan
plan_millennium_dos_research_draw(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    const NativeRuntimeMemory& memory, std::uint16_t segment, std::uint16_t instruction, bool mcga = false) {
    MillenniumDosResearchDrawPlan out;
    out.error = "Research drawing requires owned source and state";
    if (game.size() != 54391 || bank.size() != 12494
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || to_hex(sha256(bank)) != "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d")
        return out;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(seg, at), hi = byte(seg, at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const auto matches = [&](unsigned at, unsigned count) {
        for (unsigned i = 0; i < count; ++i)
            if (byte(segment, at + i) != game[at - 0x100U + i]) return false;
        return true;
    };
    if (!segment || !matches(0x7ee2, 0x90) || !matches(0x06dc, 0x60)
        || !matches(0x7c68, 0xaa) || !matches(0xbb18, 0x47)
        || !matches(0xbc7b, 0x32) || byte(segment, 0xda05) != (mcga ? 1 : 4)
        || word(segment, 0xda20) != 0x12cc) return out;
    const auto data = word(segment, 0x0116), index = word(segment, 0x12fa);
    if (!data || !*data || !index || !*index) return out;
    const unsigned table = 0x281cU + *index - 1U;
    const auto progress = byte(segment, table + 7U);
    if (!progress || *progress < 100) return out;
    using K = MillenniumDosResearchDrawKind;
    const auto op = [&](K kind, std::uint16_t value, std::uint16_t offset = 0, bool init = false) {
        out.operations.push_back({kind, value, offset, init});
    };
    const auto bank_op = [&](std::uint16_t id) {
        const unsigned at = static_cast<unsigned>(id) * 2U;
        const auto offset = word(*data, at);
        if (at + 1U >= bank.size() || !offset || *offset >= bank.size()
            || *offset != static_cast<std::uint16_t>(bank[at] | (static_cast<unsigned>(bank[at + 1U]) << 8U)))
            return false;
        unsigned p = *offset;
        for (unsigned n = 0; n < 128 && p < bank.size(); ++n) {
            const auto code = bank[p];
            if (byte(*data, p) != code) return false;
            ++p;
            if (!code) { op(K::bank_text, id, *offset); return true; }
            const unsigned extra = code == 0x16 || code == 0x1a ? 2U : code == 0x10 || code == 0x11 ? 1U : 0U;
            for (unsigned j = 0; j < extra; ++j, ++p)
                if (p >= bank.size() || byte(*data, p) != bank[p]) return false;
        }
        return false;
    };
    const auto reject = [&]() {
        out.operations.clear();
        return out;
    };
    if (instruction == 0xbb18) {
        const auto pos = word(segment, 0xbacf), ptr = word(segment, 0xbadb);
        const auto value = byte(segment, 0xbada);
        if (*index < 8 || *index > 45 || pos != 0x0b10 || !value || !ptr || *ptr > 255
            || word(segment, 0xbad7) != index || !matches(0xbadd, 0x3b))
            return out;
        const unsigned row = 0x2aa6U + static_cast<unsigned>(*ptr) * 0x1cU;
        const auto flags = byte(segment, row + 1U);
        if (!flags || byte(segment, row + 7U) != value
            || (*value && *value < 100 && (*flags & 0xc0U) == 0x40U)) return out;
        op(K::position, *pos);
        if (!bank_op(0x130) || !bank_op(*index)) return reject();
        auto cursor = *pos;
        const auto advance = [&](unsigned amount) {
            cursor = static_cast<std::uint16_t>(cursor + amount);
            op(K::store_word, cursor, 0xbacf);
            op(K::position, cursor);
        };
        advance(0x100);
        if (*value < 100) {
            if (!bank_op(*value ? 0x13e : 0x13d)) return reject();
        } else {
            // $bb5f–$bc7a, unflagged row only. The sixteen bits at
            // row+$08 are traversed most significant bit first.
            if (*flags & 0xc0U || !matches(0xbb5f, 0x11c) || !matches(0xbad1, 6))
                return reject();
            const auto fourth = byte(segment, row + 4U), fifth = byte(segment, row + 5U);
            const auto marker = byte(segment, 0xbad9);
            if (!fourth || !fifth || !marker || !bank_op(0x131)
                || !bank_op(static_cast<std::uint16_t>(0x70U + *flags)))
                return reject();
            advance(0x100); if (!bank_op(0x132)) return reject();
            advance(0x100); if (!bank_op(static_cast<std::uint16_t>(0x133U + (*fourth != 0)))) return reject();
            if (*fourth && !bank_op(static_cast<std::uint8_t>(*fourth + 0xe0U))) return reject();
            advance(0x100); if (!bank_op(static_cast<std::uint16_t>(0x136U + (*fifth != 0)))) return reject();
            advance(0x200); if (!bank_op(0x138)) return reject();
            advance(0x100); if (!bank_op(0x139)) return reject();
            unsigned column = 0, hits = 1;
            for (unsigned n = 0; n < 2; ++n) {
                const auto bits = byte(segment, row + 8U + n);
                if (!bits) return reject();
                for (unsigned bit = 0; bit < 8; ++bit) {
                    ++column;
                    if (!(*bits & (0x80U >> bit))) continue;
                    if (!bank_op(static_cast<std::uint16_t>(0xe0U + column))) return reject();
                    op(K::inline_text, 0xbad1);
                    if (++hits >= 2) { advance(0x100); hits = 0; }
                }
            }
            advance(0x100);
            std::uint16_t final = 0x13a;
            if (*marker && !(*marker & 0x80U)) { advance(0x100); final = 0x13f; }
            if (!bank_op(final)) return reject();
        }
    } else if (instruction == 0x7ee2) {
        if (*index >= 8 && *index <= 45) return out;
        const auto label = word(segment, table + 2U), stored = word(segment, table + 4U);
        const auto tonnes = word(segment, table + 0x16U), power = word(segment, table + 0x1aU);
        if (!label || !stored || !tonnes || !power) return out;
        op(K::position, 0x0b10);
        if (!bank_op(0x130)) return reject();
        op(K::store_word, *stored, 0x7bfa);
        op(K::position, 0x0b19);
        if (!bank_op(*label)) return reject();
        op(K::position, 0x0c19);
        op(K::decimal_word, *tonnes, 0, true);
        if (!bank_op(0x3c)) return reject();
        op(K::position, 0x0e10);
        if (!bank_op(0x12f)) return reject();
        op(K::position, 0x111a);
        op(K::foreground, 0);
        op(K::decimal_word, *power);
        if (!bank_op(0x3f)) return reject();
        op(K::store_word, 0, 0x7c66);
        op(K::store_byte, 0, 0x7c1e);
        op(K::store_byte, 0, 0x7c65);
        op(K::store_byte, 6, 0x7c64);
        op(K::store_word, 0x1211, 0x7c13);
        op(K::store_byte, 0, 0x7c16);
        op(K::inline_text, 0x7c12);
        // $7c68 starts with a two-byte mask at SI and a word list
        // at SI+2. Admit at most sixteen mask bits and six words.
        // The source returns when the list word is zero or the
        // six-word counter expires.
        unsigned value_at = table + 10U, remaining = 6;
        std::uint16_t cursor = 0x1211;
        for (unsigned n = 0; n < 2 && remaining; ++n) {
            const auto first = word(segment, value_at);
            if (!first) return reject();
            if (!*first) break;
            const auto mask = byte(segment, table + 8U + n);
            if (!mask) return reject();
            for (unsigned bit = 0; bit < 8 && remaining; ++bit) {
                if (!(*mask & (0x80U >> bit))) continue;
                const unsigned column = n * 8U + bit;
                const auto value = word(segment, value_at);
                const auto limit = word(segment, 0x12ccU + 0x3eU + column * 2U);
                if (!value || !*value || !limit || !bank_op(static_cast<std::uint16_t>(0xe1U + column)))
                    return reject();
                value_at += 2U;
                if (*limit < *value) op(K::store_byte, 1, 0x7c65);
                op(K::store_byte, 0, 0x7c16);
                cursor = static_cast<std::uint16_t>(cursor + 10U);
                op(K::store_word, cursor, 0x7c13);
                op(K::inline_text, 0x7c12);
                --remaining;
                op(K::store_byte, static_cast<std::uint16_t>(remaining), 0x7c64);
            }
        }
        if (remaining && word(segment, value_at) != 0) return reject();
    } else return out;
    out.return_instruction = 0x7f5e;
    out.accepted = true;
    out.error.clear();
    return out;
}

// $7ea7–$7eb8. This prepares the original position/foreground stream
// for $05f1. The subsequent diagram drawing is a separate boundary.
[[nodiscard]] inline MillenniumDosResearchDiagramPrefix
prepare_millennium_dos_research_diagram(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    std::uint16_t segment, std::uint16_t instruction, bool mcga = false) {
    MillenniumDosResearchDiagramPrefix out;
    out.error = "Research diagram requires the owned $7ea7 branch";
    if (!segment || instruction != 0x7ea7 || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return out;
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(segment, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0x7e42U, 0x76U}, {0x7c20U, 12U},
             {0x05f1U, 0x21U}, {0x0741U, 0x3dU}, {0x06c3U, 12U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    // The branch follows the unsigned comparison of the progress byte
    // against 100. $7c20 uses the unscaled index as a byte offset.
    const auto record = word(0xda20);
    if (byte(0xda05) != (mcga ? 1 : 4) || record != 0x12cc) return out;
    const auto index = word(*record + 0x2eU);
    if (!index || !*index) return out;
    const unsigned base = 0x281cU + *index - 1U;
    const auto progress = byte(base + 7U);
    if (!progress || *progress < 100 || !word(base + 2U)) return out;
    // The stream's opcode and terminator remain in place. Its position
    // and foreground operands are overwritten by the two instructions.
    if (byte(0x7c12) != 0x16 || byte(0x7c15) != 0x10 || byte(0x7c17) != 0)
        return out;
    out.effects = {"millennium-research-diagram-prefix-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](unsigned at, MemoryTransferElementWidth width, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, segment, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    put(0x7c13, MemoryTransferElementWidth::word, 0x0b10);
    put(0x7c16, MemoryTransferElementWidth::byte, 0x0c);
    out.stream_segment = segment;
    out.stream_offset = 0x7c12;
    out.return_instruction = 0x7eb8;
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon
