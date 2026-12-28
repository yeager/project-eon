#pragma once

#include "engine/millennium_dos_analysis_short.hpp"
#include "engine/millennium_dos_research_text_admission.hpp"
#include "engine/millennium_dos_research_presentation.hpp"
#include "engine/millennium_dos_mcga_analysis_text.hpp"

namespace eon {

struct MillenniumDosResearchExecution {
    bool accepted = false;
    std::string error;
    // The caller publishes these together only after the entire draw succeeds.
    std::optional<NativeRuntimeMemory> memory;
    std::optional<MillenniumDosVirtualVgaEonCompatibilityService> vga;
    std::vector<MillenniumDosResearchTextPlacement> placements;
};

// Execute a bounded source plan against private copies. No partial memory,
// VGA register state or presentation placement is returned on failure.
[[nodiscard]] inline MillenniumDosResearchExecution execute_millennium_dos_research_draw(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> driver, const NativeRuntimeMemory& initial_memory,
    const MillenniumDosVirtualVgaEonCompatibilityService& initial_vga,
    std::uint16_t game_segment, std::uint16_t bank_segment, std::uint16_t driver_segment,
    std::uint16_t instruction, std::uint64_t generation, std::span<const AdmittedGameText> admitted) {
    MillenniumDosResearchExecution out;
    out.error = "Research execution requires owned generation and driver";
    const bool mcga = initial_vga.checkpoint().current_mode == 0x13;
    if (!generation || !driver_segment || !bank_segment || (mcga
        ? (driver.size() != 1024 || to_hex(sha256(driver)) != "c31cb760d5f62a21b3baf9c09a6be413514780bd88eeac0273620e81b5d69318")
        : (driver.size() != 2040 || to_hex(sha256(driver)) != "063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20")))
        return out;
    const auto plan = plan_millennium_dos_research_draw(game, bank, initial_memory, game_segment, instruction, mcga);
    if (!plan.accepted) { out.error = plan.error; return out; }
    const auto admission = admit_millennium_dos_research_text(game, bank, initial_memory,
        game_segment, bank_segment, plan, admitted);
    if (!admission.accepted) { out.error = admission.error; return out; }
    auto memory = initial_memory;
    auto vga = initial_vga;
    std::vector<MillenniumDosResearchTextPlacement> placements;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(seg, at), hi = byte(seg, at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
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
    const auto put = [&](std::uint16_t offset, MemoryTransferElementWidth width, std::uint16_t value) {
        NativeRuntimeEffectBatch effects{"research-executor-" + std::to_string(memory.revision()), true, {}};
        effects.effects.push_back({1, {NativeRuntimeAddressSpace::dos_segmented, game_segment, offset},
            width, NativeRuntimeByteOrder::little_endian, value});
        return apply(effects, {});
    };
    const auto position = [&](std::uint16_t pos) {
        if (mcga) {
            const auto step = step_millennium_dos_mcga_analysis_text(game, driver, memory, vga.checkpoint(),
                game_segment, driver_segment, 3, pos);
            if (!step.accepted) { out.error = step.error; return false; }
            return apply(step.effects, {});
        }
        const auto step = position_millennium_dos_f4_selected_text(game, driver, memory,
            game_segment, driver_segment, pos, false, false, false, true);
        if (!step.accepted) { out.error = step.error; return false; }
        return apply(step.effects, step.ports);
    };
    const auto color = [&](std::uint8_t c) {
        if (mcga) {
            const auto step = step_millennium_dos_mcga_analysis_text(game, driver, memory, vga.checkpoint(),
                game_segment, driver_segment, 4, c);
            if (!step.accepted) { out.error = step.error; return false; }
            return apply(step.effects, {});
        }
        const auto step = set_millennium_dos_analysis_color(game, driver, memory,
            game_segment, driver_segment, false, c);
        if (!step.accepted) { out.error = step.error; return false; }
        return apply(step.effects, step.ports);
    };
    const auto glyph = [&](std::uint8_t c, bool marker = false) {
        if (mcga) {
            const auto transparent = byte(game_segment, 0x05c8);
            if (!transparent) return false;
            const auto step = step_millennium_dos_mcga_analysis_text(game, driver, memory, vga.checkpoint(),
                game_segment, driver_segment, *transparent ? 2 : 1, c);
            if (!step.accepted) { out.error = step.error; return false; }
            return apply(step.effects, {});
        }
        const auto step = draw_millennium_dos_analysis_digit(game, driver, memory, vga.checkpoint(),
            game_segment, driver_segment, c, marker);
        if (!step.accepted) { out.error = step.error; return false; }
        return apply(step.effects, step.ports);
    };
    std::size_t budget = 8192;
    const auto stream = [&](auto&& self, std::uint16_t id, std::size_t operation, unsigned depth) -> bool {
        if (depth >= 4 || static_cast<unsigned>(id) * 2U + 1U >= bank.size()) return false;
        const unsigned entry = static_cast<unsigned>(id) * 2U;
        const auto start = word(bank_segment, entry);
        if (!start || *start != static_cast<std::uint16_t>(bank[entry] | (static_cast<unsigned>(bank[entry + 1U]) << 8U)))
            return false;
        unsigned p = *start;
        while (p < bank.size() && p - *start < 128U && budget--) {
            const auto c = byte(bank_segment, p);
            if (!c || *c != bank[p]) return false;
            if (!*c) return put(0x05ca, MemoryTransferElementWidth::word, static_cast<std::uint16_t>(p + 1U))
                && put(0x05cc, MemoryTransferElementWidth::word, bank_segment);
            for (const auto& range : admission.ranges) {
                if (range.operation != operation || range.offset != p || !range.text) continue;
                const auto cursor = word(driver_segment, 0x20);
                const auto mcga_fg = byte(driver_segment, 0x24), mcga_bg = byte(driver_segment, 0x25);
                const auto fg = mcga ? (mcga_fg ? std::optional<std::uint16_t>{*mcga_fg} : std::nullopt)
                                     : word(driver_segment, 0x688);
                const auto bg = mcga ? (mcga_bg ? std::optional<std::uint16_t>{*mcga_bg} : std::nullopt)
                                     : word(driver_segment, 0x68a);
                if (!cursor || !fg || !bg) return false;
                auto placement = mcga
                    ? capture_millennium_dos_mcga_research_text_placement(memory, *range.text, *cursor,
                        static_cast<std::uint8_t>(*fg), static_cast<std::uint8_t>(*bg))
                    : capture_millennium_dos_research_text_placement(memory, driver_segment,
                        *range.text, *cursor, *fg, *bg);
                if (!placement) {
                    out.error = "Research text lacks a bounded EGA preimage id=" + range.text->id
                        + " offset=" + std::to_string(range.offset) + " size=" + std::to_string(range.size)
                        + " cursor=" + std::to_string(*cursor) + " fg=" + std::to_string(*fg)
                        + " bg=" + std::to_string(*bg);
                    return false;
                }
                placements.push_back(std::move(*placement));
            }
            if (*c == 0x1a || *c == 0x12) {
                const auto a = byte(bank_segment, p + 1U), b = byte(bank_segment, p + 2U);
                if (!a || !b || p + 2U >= bank.size() || *a != bank[p + 1U] || *b != bank[p + 2U]) return false;
                if (*c == 0x1a) {
                    if (!self(self, static_cast<std::uint16_t>((static_cast<unsigned>(*a) << 8U) | *b), operation, depth + 1U))
                        return false;
                } else {
                    if (*b != ' ') return false;
                    for (unsigned n = 0; n < *a; ++n) if (!glyph(' ')) return false;
                }
                p += 3U;
                continue;
            }
            if (*c == 0x0d) { ++p; continue; }
            if (mcga) {
                if (*c == 0x16) {
                    if (p + 2U >= bank.size() || byte(bank_segment, p + 1U) != bank[p + 1U]
                        || byte(bank_segment, p + 2U) != bank[p + 2U]
                        || !position(static_cast<std::uint16_t>(bank[p + 1U] | (static_cast<unsigned>(bank[p + 2U]) << 8U))))
                        return false;
                    p += 3U;
                } else if (*c == 0x10 || *c == 0x11) {
                    const auto value = byte(bank_segment, p + 1U);
                    if (!value || p + 1U >= bank.size() || *value != bank[p + 1U]) return false;
                    const auto step = step_millennium_dos_mcga_analysis_text(game, driver, memory, vga.checkpoint(),
                        game_segment, driver_segment, *c == 0x10 ? 4 : 5, *value);
                    if (!step.accepted || !apply(step.effects, {})) return false;
                    p += 2U;
                } else if (*c == 7 || *c == 8) {
                    try {
                        MillenniumDosInt93TextSession session(driver, MillenniumDosTextDriverKind::vga,
                            {to_hex(sha256(driver)), driver_segment, driver_segment, 0});
                        const auto handler = session.profile().handler_offsets[*c];
                        const auto cursor = word(driver_segment, 0x20), page = word(driver_segment, 0x22);
                        if (!cursor || !page) return false;
                        const auto call = session.observe_call({1, driver_segment, handler, *c, 0, 0, *cursor, *page});
                        NativeRuntimeEffectBatch effects{"research-mcga-page-" + std::to_string(memory.revision()), true, {}};
                        for (const auto& w : call.writes) effects.effects.push_back({effects.effects.size()+1U,
                            {NativeRuntimeAddressSpace::dos_segmented, w.segment, w.offset},
                            w.width_bytes == 1 ? MemoryTransferElementWidth::byte : MemoryTransferElementWidth::word,
                            NativeRuntimeByteOrder::little_endian, w.value});
                        if (!apply(effects, {})) return false;
                    } catch (const std::exception&) { return false; }
                    ++p;
                } else {
                    if (*c < 0x20 || !glyph(*c)) return false;
                    ++p;
                }
                continue;
            }
            const auto step = step_millennium_dos_f4_selected_text(game, bank, driver, memory, vga.checkpoint(),
                game_segment, bank_segment, driver_segment, id, static_cast<std::uint16_t>(p),
                true, false, 0, false, false, false, true);
            if (!step.accepted || !apply(step.effects, step.ports) || step.next_offset <= p) return false;
            p = step.next_offset;
        }
        return false;
    };
    using K = MillenniumDosResearchDrawKind;
    for (std::size_t i = 0; i < plan.operations.size(); ++i) {
        const auto& op = plan.operations[i];
        bool ok = false;
        switch (op.kind) {
        case K::position: ok = position(op.value); break;
        case K::foreground: ok = color(static_cast<std::uint8_t>(op.value)); break;
        case K::store_byte: ok = put(op.offset, MemoryTransferElementWidth::byte, op.value); break;
        case K::store_word: ok = put(op.offset, MemoryTransferElementWidth::word, op.value); break;
        case K::bank_text:
            ok = put(0x05c8, MemoryTransferElementWidth::byte, 1) && stream(stream, op.value, i, 0);
            break;
        case K::inline_text:
            if (op.value == 0x7c12) {
                const auto pos = word(game_segment, 0x7c13);
                const auto fg = byte(game_segment, 0x7c16);
                ok = pos && fg && put(0x05c8, MemoryTransferElementWidth::byte, 1)
                    && position(*pos) && color(*fg)
                    && put(0x05ca, MemoryTransferElementWidth::word, 0x7c18)
                    && put(0x05cc, MemoryTransferElementWidth::word, game_segment);
            } else if (op.value == 0xbad1) {
                ok = put(0x05c8, MemoryTransferElementWidth::byte, 1)
                    && color(7) && glyph(',', true) && color(0)
                    && put(0x05ca, MemoryTransferElementWidth::word, 0xbad7)
                    && put(0x05cc, MemoryTransferElementWidth::word, game_segment);
            }
            break;
        case K::decimal_word: {
            auto flag = byte(game_segment, 0x06db);
            if (op.initialize_decimal) {
                if (!put(0x06db, MemoryTransferElementWidth::byte, 2)) break;
                flag = 2;
            }
            if (!flag) break;
            unsigned remainder = op.value;
            ok = true;
            for (const unsigned divisor : {10000U, 1000U, 100U, 10U}) {
                const unsigned digit = remainder / divisor;
                remainder %= divisor;
                if (digit) {
                    if (!put(0x06db, MemoryTransferElementWidth::byte, 1)
                        || !glyph(static_cast<std::uint8_t>('0' + digit))) { ok = false; break; }
                    flag = 1;
                } else if (*flag != 2 && !glyph(*flag ? '0' : ' ')) { ok = false; break; }
            }
            if (ok) ok = put(0x06db, MemoryTransferElementWidth::byte, 0)
                && glyph(static_cast<std::uint8_t>('0' + remainder));
            break;
        }
        }
        if (!ok) {
            if (out.error == "Research execution requires owned generation and driver")
                out.error = "Research draw encountered an unsupported owned state";
            return out;
        }
    }
    out.memory = std::move(memory);
    out.vga = std::move(vga);
    out.placements = std::move(placements);
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon
