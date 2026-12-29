#pragma once

#include "engine/millennium_dos_research_diagram.hpp"
#include "game_text_localization.hpp"

#include <algorithm>
#include <array>

namespace eon {

struct MillenniumDosResearchTextRange {
    std::size_t operation = 0, offset = 0, size = 0;
    std::optional<AdmittedGameText> text;
};

struct MillenniumDosResearchTextAdmission {
    bool accepted = false;
    std::string error;
    // Missing tokens are retained as source ranges for localization work.
    std::vector<MillenniumDosResearchTextRange> ranges;
};

// Inspect the ordered draw plan without executing it or retaining media.
// $1a invokes another bank stream, with its index in big-endian order.
// Spaces at the edges of a run are layout advances, not translated text.
[[nodiscard]] inline MillenniumDosResearchTextAdmission
admit_millennium_dos_research_text(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    const NativeRuntimeMemory& memory, std::uint16_t game_segment, std::uint16_t bank_segment,
    const MillenniumDosResearchDrawPlan& plan, std::span<const AdmittedGameText> admitted) {
    MillenniumDosResearchTextAdmission out;
    out.error = "Research text requires owned English source and a bounded draw plan";
    if (!plan.accepted || !game_segment || !bank_segment || plan.operations.size() > 1024
        || game.size() != 54391 || bank.size() != 12494
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || to_hex(sha256(bank)) != "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d")
        return out;
    const auto byte = [&](std::uint16_t segment, std::size_t at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(segment, static_cast<std::uint16_t>(at));
    };
    const auto range = [&](std::size_t operation, std::size_t start, std::size_t end) {
        const auto definitions = game_text_definitions();
        // Some registered names include their trailing layout space.
        // Prefer that exact source range before removing unregistered padding.
        const bool full_range_registered = std::ranges::any_of(definitions, [&](const GameTextDefinition& d) {
            return d.game == Game::millennium && d.platform == Platform::dos && d.source_language == "en"
                && d.source_leaf == "2200AD4.BIN"
                && d.source_sha256 == "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
                && d.source_offset == start && d.source_size == end - start;
        });
        if (!full_range_registered) {
            while (start < end && bank[start] == ' ') ++start;
            while (end > start && bank[end - 1U] == ' ') --end;
        }
        if (start == end) return;
        // Nested streams may be invoked more than once in one operation.
        // Each invocation is drawn separately at its current cursor.
        if (std::ranges::any_of(out.ranges, [&](const auto& r) {
            return r.operation == operation && r.offset == start && r.size == end - start;
        })) return;
        MillenniumDosResearchTextRange item{operation, start, end - start, std::nullopt};
        for (const auto& token : admitted) {
            if (token.source_language != "en" || token.source_leaf != "2200AD4.BIN"
                || token.source_sha256 != "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
                || token.source_offset != start || token.source_size != end - start
                || token.original_text.size() != end - start) continue;
            bool exact = true;
            for (std::size_t i = start; i < end; ++i)
                if (bank[i] != static_cast<std::uint8_t>(token.original_text[i - start])) exact = false;
            if (!exact) continue;
            const auto def = std::ranges::find_if(definitions, [&](const GameTextDefinition& d) {
                return d.game == Game::millennium && d.platform == Platform::dos && d.id == token.id
                    && d.source_leaf == token.source_leaf && d.source_sha256 == token.source_sha256
                    && d.source_offset == start && d.source_size == end - start
                    && d.original_text == token.original_text && d.canonical_english == token.canonical_english
                    && d.source_language == token.source_language;
            });
            if (def == definitions.end()) continue;
            if (item.text) { item.text.reset(); break; }
            item.text = token;
        }
        out.ranges.push_back(std::move(item));
    };
    std::array<std::uint16_t, 4> stack{};
    const auto scan = [&](auto&& self, std::size_t operation, std::uint16_t id,
                          unsigned depth) -> bool {
        if (depth >= stack.size() || static_cast<unsigned>(id) * 2U + 1U >= bank.size()) return false;
        for (unsigned i = 0; i < depth; ++i) if (stack[i] == id) return false;
        stack[depth] = id;
        const std::size_t entry = static_cast<std::size_t>(id) * 2U;
        if (byte(bank_segment, entry) != bank[entry] || byte(bank_segment, entry + 1U) != bank[entry + 1U])
            return false;
        std::size_t p = static_cast<std::size_t>(bank[entry] | (static_cast<unsigned>(bank[entry + 1U]) << 8U));
        const auto start = p;
        std::optional<std::size_t> run;
        const auto flush = [&]() {
            if (!run) return;
            if (id == 0x12e && depth == 0) {
                // This stream mixes the file menu's text with fixed border,
                // padding and selection glyphs. Admit only the source spans
                // containing words; the renderer still draws every glyph.
                for (const auto& [start, size] : {std::pair{0x159bU, 12U}, {0x15b2U, 9U},
                         {0x1617U, 8U}, {0x1624U, 8U}, {0x1630U, 9U}})
                    if (start >= *run && start + size <= p) range(operation, start, start + size);
            } else if ((id == 0x14d || id == 0x14f) && depth == 0) {
                if (id == 0x14d && 0x1bddU >= *run && 0x1be6U <= p)
                    range(operation, 0x1bddU, 0x1be6U);
                if (id == 0x14f)
                for (const auto& [start, size] : {std::pair{0x1bfcU, 7U}, {0x1c08U, 6U}})
                    if (start >= *run && start + size <= p) range(operation, start, start + size);
            } else if (id == 0x1a2 && depth == 0) {
                // The two asterisks are selection markers in the layout.
                // Only the three visible choice phrases are translated.
                for (const auto& [start, size] : {std::pair{0x2ff3U, 6U},
                         {0x3001U, 11U}, {0x3014U, 6U}})
                    if (start >= *run && start + size <= p) range(operation, start, start + size);
            } else range(operation, *run, p);
            run.reset();
        };
        const unsigned limit = id == 0x12e && depth == 0 ? 192U : 128U;
        while (p < bank.size() && p - start < limit) {
            const auto c = bank[p];
            if (byte(bank_segment, p) != c) return false;
            if (c >= 0x20 && c < 0x80) {
                if (!run) run = p;
                ++p;
                continue;
            }
            flush();
            ++p;
            if (!c) return true;
            unsigned extra = 0;
            if (c == 0x10 || c == 0x11) extra = 1;
            else if (c == 0x16 || c == 0x1a || c == 0x12) extra = 2;
            else if (c != 7 && c != 8 && c != 0x0d) return false;
            if (p + extra > bank.size() || p + extra - start > limit) return false;
            for (unsigned i = 0; i < extra; ++i)
                if (byte(bank_segment, p + i) != bank[p + i]) return false;
            if (c == 0x1a) {
                const auto nested = static_cast<std::uint16_t>((static_cast<unsigned>(bank[p]) << 8U) | bank[p + 1U]);
                if (!self(self, operation, nested, depth + 1U)) return false;
            }
            // Repeated glyphs are accepted only for blank spacing.
            if (c == 0x12 && bank[p] && bank[p + 1U] != ' ') return false;
            p += extra;
        }
        return false;
    };
    using K = MillenniumDosResearchDrawKind;
    for (std::size_t i = 0; i < plan.operations.size(); ++i) {
        const auto& op = plan.operations[i];
        if (op.kind == K::bank_text) {
            const auto entry = static_cast<std::size_t>(op.value) * 2U;
            if (entry + 1U >= bank.size()
                || op.offset != static_cast<std::uint16_t>(bank[entry] | (static_cast<unsigned>(bank[entry + 1U]) << 8U))
                || !scan(scan, i, op.value, 0)) return out;
        } else if (op.kind == K::inline_text) {
            // $bad1 is the diagram's comma-shaped plot marker. $7c12
            // contains position and foreground commands only.
            if (op.value == 0xbad1) {
                for (unsigned n = 0; n < 6; ++n)
                    if (byte(game_segment, 0xbad1U + n) != game[0xb9d1U + n]) return out;
            } else if (op.value == 0x7c12) {
                if (byte(game_segment, 0x7c12) != 0x16 || byte(game_segment, 0x7c15) != 0x10
                    || byte(game_segment, 0x7c17) != 0) return out;
            } else return out;
        }
    }
    if (std::ranges::any_of(out.ranges, [](const auto& r) { return !r.text; })) {
        out.error = "Research draw contains visible text without an admitted localization";
        return out;
    }
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon
