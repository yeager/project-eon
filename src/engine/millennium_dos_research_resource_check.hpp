#pragma once

#include "engine/millennium_dos_research_panel_text.hpp"
#include "engine/millennium_dos_mcga_analysis_text.hpp"

namespace eon {

// $7c68 in the Research panel. Executes the source's bounded six-entry
// resource check against private memory/VGA copies. The caller owns the
// $8055 return and must publish all results together.
[[nodiscard]] inline MillenniumDosResearchExecution execute_millennium_dos_research_resource_check(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> driver, const NativeRuntimeMemory& initial,
    const MillenniumDosVirtualVgaEonCompatibilityService& initial_vga,
    std::uint16_t cs, std::uint16_t bs, std::uint16_t ds, std::uint16_t source,
    std::uint16_t position, std::uint16_t count, std::uint64_t generation,
    std::span<const AdmittedGameText> admitted) {
    MillenniumDosResearchExecution out;
    out.error = "Research resource check requires owned panel state";
    const bool mcga = initial_vga.checkpoint().current_mode == 0x13;
    if (!cs || !bs || !ds || !generation || position != 0x0b17 || count != 6
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || bank.size() != 12494 || to_hex(sha256(bank))
            != "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
        || driver.size() != (mcga ? 1024U : 2040U) || to_hex(sha256(driver))
            != (mcga ? "c31cb760d5f62a21b3baf9c09a6be413514780bd88eeac0273620e81b5d69318"
                : "063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20"))
        return out;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return initial.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(seg, at), hi = byte(seg, at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, size] : {std::pair{0x7c68U, 0xaaU}, {0x801fU, 0x36U},
             {0x06ecU, 0x50U}, {0x05f1U, 0x20U}, {0x077eU, 0x3fU}})
        for (unsigned i = 0; i < size; ++i)
            if (byte(cs, start + i) != game[start - 0x100U + i]) return out;
    const auto project = word(cs, 0x1302);
    if (!project || !*project || (*project - 1U) % 0x1cU || (*project - 1U) / 0x1cU >= 23
        || source != 0x2823U + *project || word(cs, 0xda20) != 0x12cc
        || byte(cs, 0xda13) != 0 || byte(cs, 0x07d8) != 0
        || word(cs, 0x0116) != bs || word(cs, 0x7c66) != 0x0c0a || byte(cs, 0x7c1e) != 15
        || byte(cs, 0x7c12) != 0x16 || byte(cs, 0x7c15) != 0x10 || byte(cs, 0x7c17) != 0)
        return out;

    // $7c8e checks the next word before reading each mask byte. At most
    // sixteen mask bits are owned by this record. A longer list is rejected.
    struct Row { unsigned column; std::uint16_t value; };
    std::vector<Row> rows;
    unsigned value_at = source + 2U;
    for (unsigned bit = 0; bit < 16 && rows.size() < count; ++bit) {
        const auto value = word(cs, value_at);
        if (!value) return out;
        if (!*value) break;
        const auto mask = byte(cs, source + bit / 8U);
        if (!mask) return out;
        if (!(*mask & (0x80U >> (bit % 8U)))) continue;
        if (*value > 9999U) { out.error = "Research resource number exceeds admitted decimal range"; return out; }
        rows.push_back({bit, *value});
        value_at += 2U;
    }
    if (rows.size() < count && word(cs, value_at) != 0) {
        out.error = "Research resource mask exceeds the owned record"; return out;
    }
    MillenniumDosResearchDrawPlan plan;
    plan.accepted = true;
    for (const auto& row : rows) {
        const unsigned id = 0xe1U + row.column, table = id * 2U;
        const auto offset = word(bs, table);
        if (!offset) return out;
        plan.operations.push_back({MillenniumDosResearchDrawKind::bank_text,
            static_cast<std::uint16_t>(id), *offset});
    }
    const auto admission = admit_millennium_dos_research_text(game, bank, initial, cs, bs, plan, admitted);
    if (!admission.accepted) { out.error = admission.error; return out; }
    auto memory = initial;
    auto vga = initial_vga;
    std::vector<MillenniumDosResearchTextPlacement> placements;
    const auto apply = [&](const NativeRuntimeEffectBatch& effects,
                           std::span<const MillenniumDosInt93EgaPortWrite> ports) {
        if (!ports.empty()) {
            const auto result = ports.size() == 66
                ? vga.execute_ega_opaque_text_ports(driver, ports, generation)
                : vga.execute_ega_f4_selected_text_ports(driver, ports, generation);
            if (!result.accepted) { out.error = result.error; return false; }
        }
        if (!effects.effects.empty()) {
            const auto result = memory.apply(effects);
            if (!result.accepted) { out.error = result.error; return false; }
        }
        return true;
    };
    const auto put = [&](unsigned at, MemoryTransferElementWidth width, std::uint16_t value) {
        NativeRuntimeEffectBatch effects{"research-resource-check-" + std::to_string(memory.revision()), true,
            {{1, {NativeRuntimeAddressSpace::dos_segmented, cs, at}, width,
              NativeRuntimeByteOrder::little_endian, value}}};
        return apply(effects, {});
    };
    const auto place = [&](std::uint16_t pos, std::uint8_t color) {
        if (mcga) {
            const auto p = step_millennium_dos_mcga_analysis_text(game, driver, memory, vga.checkpoint(),
                cs, ds, 3, pos);
            if (!p.accepted) { out.error = p.error; return false; }
            if (!apply(p.effects, {})) return false;
            const auto c = step_millennium_dos_mcga_analysis_text(game, driver, memory, vga.checkpoint(),
                cs, ds, 4, color);
            if (!c.accepted) { out.error = c.error; return false; }
            return apply(c.effects, {});
        }
        const auto p = position_millennium_dos_f4_selected_text(game, driver, memory,
            cs, ds, pos, false, false, false, true);
        if (!p.accepted) { out.error = p.error; return false; }
        if (!apply(p.effects, p.ports)) return false;
        const auto c = set_millennium_dos_analysis_color(game, driver, memory, cs, ds, false, color);
        if (!c.accepted) { out.error = c.error; return false; }
        return apply(c.effects, c.ports);
    };
    const auto glyph = [&](std::uint8_t ch) {
        if (mcga) {
            const auto g = step_millennium_dos_mcga_analysis_text(game, driver, memory, vga.checkpoint(),
                cs, ds, 2, ch);
            if (!g.accepted) { out.error = g.error; return false; }
            return apply(g.effects, {});
        }
        const auto g = draw_millennium_dos_analysis_digit(game, driver, memory, vga.checkpoint(), cs, ds, ch);
        if (!g.accepted) { out.error = g.error; return false; }
        return apply(g.effects, g.ports);
    };
    using W = MemoryTransferElementWidth;
    if (!put(0x7c65, W::byte, 0) || !put(0x7c64, W::byte, count)
        || !put(0x7c13, W::word, position) || !put(0x7c16, W::byte, 15)
        || !put(0x05c8, W::byte, 1) || !place(position, 15)
        || !put(0x05ca, W::word, 0x7c18) || !put(0x05cc, W::word, cs)) return out;
    auto pos = position;
    for (unsigned n = 0; n < rows.size(); ++n) {
        const auto& row = rows[n];
        const auto limit_lo = memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(0x130aU + row.column * 2U));
        const auto limit_hi = memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(0x130bU + row.column * 2U));
        if (!limit_lo || !limit_hi) { out.error = "Research resource limit is unowned"; return out; }
        const auto limit = static_cast<std::uint16_t>(*limit_lo | (static_cast<unsigned>(*limit_hi) << 8U));
        const unsigned id = 0xe1U + row.column;
        const auto& range = admission.ranges[n];
        const auto cursor = memory.read_dos_owned_byte(ds, 0x20);
        if (!cursor || !put(0x05c8, W::byte, 1)) return out;
        unsigned offset = plan.operations[n].offset;
        bool captured = false, ended = false;
        for (unsigned budget = 0; budget < 32; ++budget) {
            if (!captured && range.text && offset == range.offset) {
                const auto lo = memory.read_dos_owned_byte(ds, 0x20);
                const auto hi = memory.read_dos_owned_byte(ds, 0x21);
                const auto fl = memory.read_dos_owned_byte(ds, mcga ? 0x24 : 0x688);
                const auto fh = mcga ? std::optional<std::uint8_t>{0} : memory.read_dos_owned_byte(ds, 0x689);
                const auto bl = memory.read_dos_owned_byte(ds, mcga ? 0x25 : 0x68a);
                const auto bh = mcga ? std::optional<std::uint8_t>{0} : memory.read_dos_owned_byte(ds, 0x68b);
                if (!lo || !hi || !fl || !fh || !bl || !bh) return out;
                const auto pair = [](std::uint8_t l, std::uint8_t h) {
                    return static_cast<std::uint16_t>(l | (static_cast<unsigned>(h) << 8U));
                };
                auto p = mcga
                    ? capture_millennium_dos_mcga_research_text_placement(memory, *range.text,
                        pair(*lo, *hi), *fl, *bl)
                    : capture_millennium_dos_research_text_placement(memory, ds, *range.text,
                        pair(*lo, *hi), pair(*fl, *fh), pair(*bl, *bh));
                if (!p) { out.error = "Research resource label lacks an owned preimage"; return out; }
                placements.push_back(std::move(*p)); captured = true;
            }
            MillenniumDosF4SelectedTextStep step;
            if (mcga) {
                if (offset >= bank.size() || memory.read_dos_owned_byte(bs, static_cast<std::uint16_t>(offset)) != bank[offset])
                    return out;
                const auto op = bank[offset];
                if (!op || op == 0x0d) {
                    step.accepted = true; step.complete = !op; step.next_offset = offset + 1U;
                } else {
                    const bool color_op = op == 0x10 || op == 0x11;
                    if (op == 0x16 || (op < 0x20 && !color_op)
                        || (color_op && (offset + 1U >= bank.size()
                            || memory.read_dos_owned_byte(bs, static_cast<std::uint16_t>(offset + 1U)) != bank[offset + 1U])))
                        return out;
                    const auto value = static_cast<std::uint16_t>(color_op ? bank[offset + 1U] : op);
                    const auto drawn = step_millennium_dos_mcga_analysis_text(game, driver, memory, vga.checkpoint(),
                        cs, ds, color_op ? (op == 0x10 ? 4 : 5) : 1, value);
                    if (!drawn.accepted) { out.error = drawn.error; return out; }
                    step.effects = drawn.effects; step.accepted = true;
                    step.next_offset = offset + (color_op ? 2U : 1U);
                }
            } else step = step_millennium_dos_f4_selected_text(game, bank, driver, memory, vga.checkpoint(),
                cs, bs, ds, static_cast<std::uint16_t>(id), static_cast<std::uint16_t>(offset),
                true, false, 0, false, true);
            if (!step.accepted) { out.error = step.error; return out; }
            if (step.complete) {
                if (!put(0x05ca, W::word, step.next_offset) || !put(0x05cc, W::word, bs)) return out;
                ended = true; break;
            }
            if (!apply(step.effects, step.ports) || step.next_offset <= offset) return out;
            offset = step.next_offset;
        }
        if (!ended || !captured) return out;
        const bool shortage = limit < row.value;
        if ((shortage && !put(0x7c65, W::byte, 1))
            || !put(0x7c16, W::byte, shortage ? 12 : 10)
            || !put(0x7c13, W::word, static_cast<std::uint16_t>(pos + 10U))
            || !place(static_cast<std::uint16_t>(pos + 10U), shortage ? 12 : 10)
            || !put(0x05c8, W::byte, 1) || !put(0x05ca, W::word, 0x7c18)
            || !put(0x05cc, W::word, cs)) return out;
        const auto flag = memory.read_dos_owned_byte(cs, 0x06db);
        if (!flag || *flag > 2) return out;
        unsigned remainder = row.value;
        std::uint8_t format = *flag;
        for (const unsigned divisor : {1000U, 100U, 10U}) {
            const unsigned digit = remainder / divisor;
            remainder %= divisor;
            if (digit) {
                if (!put(0x06db, W::byte, 1) || !glyph(static_cast<std::uint8_t>('0' + digit))) return out;
                format = 1;
            } else if (format != 2 && !glyph(format ? '0' : ' ')) return out;
        }
        if (!put(0x06db, W::byte, 0) || !glyph(static_cast<std::uint8_t>('0' + remainder))
            || !put(0x05c8, W::byte, 0) || !put(0x7c13, W::word, pos)
            || !put(0x7c16, W::byte, 15) || !put(0x7c64, W::byte, static_cast<std::uint16_t>(count - n - 1U)))
            return out;
        pos = static_cast<std::uint16_t>(pos + 0x100U);
    }
    out.accepted = true; out.error.clear(); out.memory = std::move(memory);
    out.vga = std::move(vga); out.placements = std::move(placements);
    return out;
}

} // namespace eon
