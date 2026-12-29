#pragma once

#include "engine/millennium_dos_research_executor.hpp"
#include "engine/millennium_dos_mcga_analysis_text.hpp"

namespace eon {

// Service one $0666 request from the bounded $7fb0/$801f panel.
// The caller owns dispatch/return provenance and publishes the returned
// memory, VGA and placements together. No source bytes are retained.
[[nodiscard]] inline MillenniumDosResearchExecution
execute_millennium_dos_research_panel_text(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> driver, const NativeRuntimeMemory& initial_memory,
    const MillenniumDosVirtualVgaEonCompatibilityService& initial_vga,
    std::uint16_t game_segment, std::uint16_t bank_segment, std::uint16_t driver_segment,
    std::uint16_t index, std::uint64_t generation, std::span<const AdmittedGameText> admitted,
    bool target_preview = false) {
    MillenniumDosResearchExecution out;
    out.error = "Research panel text requires an owned indexed call";
    if (!generation || !game_segment || !bank_segment || !driver_segment
        || (index != 0x42 && index != 0x43 && index != 0x45 && index != 0x46 && index != 0x47
            && index != 0x100 && index != 0x120 && index != 0x121 && index != 0x123 && index != 0x128 && index != 0xd6 && index != 0xbf && index != 0x129
            && index != 0x12e && index != 0x184 && index != 0x185 && index != 0x1a2 && index != 0x2f
            && !(target_preview && ((index >= 0x14b && index <= 0x14f) || (index >= 8 && index <= 45))))
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || bank.size() != 12494 || to_hex(sha256(bank))
            != "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d")
        return out;
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return initial_memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    for (const auto& [start, count] : {std::pair{0x0666U, 28U}, {0x05f1U, 0x20U}, {0x077eU, 0x3fU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(game_segment, start + i) != game[start - 0x100U + i]) return out;
    if (byte(game_segment, 0x0116) != static_cast<std::uint8_t>(bank_segment)
        || byte(game_segment, 0x0117) != static_cast<std::uint8_t>(bank_segment >> 8U)) return out;
    const unsigned entry = static_cast<unsigned>(index) * 2U;
    const auto offset = static_cast<std::uint16_t>(bank[entry] | (static_cast<unsigned>(bank[entry + 1U]) << 8U));
    MillenniumDosResearchDrawPlan plan;
    plan.accepted = true;
    plan.operations.push_back({MillenniumDosResearchDrawKind::bank_text, index, offset});
    const auto admission = admit_millennium_dos_research_text(game, bank, initial_memory,
        game_segment, bank_segment, plan, admitted);
    if (!admission.accepted) { out.error = admission.error; return out; }

    auto memory = initial_memory;
    auto vga = initial_vga;
    std::vector<MillenniumDosResearchTextPlacement> placements;
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        if (at >= 0xffffU) return std::nullopt;
        const auto lo = memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
        const auto hi = memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const auto put = [&](std::uint16_t at, MemoryTransferElementWidth width, std::uint16_t value) {
        NativeRuntimeEffectBatch effects{"research-panel-text-" + std::to_string(memory.revision()), true, {}};
        effects.effects.push_back({1, {NativeRuntimeAddressSpace::dos_segmented, game_segment, at},
            width, NativeRuntimeByteOrder::little_endian, value});
        const auto applied = memory.apply(effects);
        if (!applied.accepted) out.error = applied.error;
        return applied.accepted;
    };
    const auto apply = [&](const MillenniumDosF4SelectedTextStep& step) {
        if (!step.accepted) { out.error = step.error; return false; }
        if (!step.ports.empty()) {
            const auto ports = step.ports.size() == 66
                ? vga.execute_ega_opaque_text_ports(driver, step.ports, generation)
                : vga.execute_ega_f4_selected_text_ports(driver, step.ports, generation);
            if (!ports.accepted) { out.error = ports.error; return false; }
        }
        if (!step.effects.effects.empty()) {
            const auto applied = memory.apply(step.effects);
            if (!applied.accepted) { out.error = applied.error; return false; }
        }
        return true;
    };
    unsigned budget = 256;
    const auto stream = [&](auto&& self, std::uint16_t id, unsigned depth) -> bool {
        if (depth > 1 || (depth && id != 0xa6)) return false;
        const unsigned table = static_cast<unsigned>(id) * 2U;
        const auto start = word(bank_segment, table);
        if (!start || table + 1U >= bank.size()
            || *start != static_cast<std::uint16_t>(bank[table] | (static_cast<unsigned>(bank[table + 1U]) << 8U)))
            return false;
        unsigned p = *start;
        // The file-panel heading $12e spans 165 bytes in the admitted
        // English bank. The per-step service already admits 192 bytes for
        // this stream. Keep the same bound here.
        const unsigned limit = id == 0x12e ? 192U : 128U;
        while (p < bank.size() && p - *start < limit && budget--) {
            const auto c = memory.read_dos_owned_byte(bank_segment, static_cast<std::uint16_t>(p));
            if (!c || *c != bank[p]) {
                out.error = "Panel text source detached id=" + std::to_string(id)
                    + " offset=" + std::to_string(p);
                return false;
            }
            if (!*c) return put(0x05ca, MemoryTransferElementWidth::word, static_cast<std::uint16_t>(p + 1U))
                && put(0x05cc, MemoryTransferElementWidth::word, bank_segment);
            for (const auto& range : admission.ranges) {
                if (range.offset != p || !range.text) continue;
                const bool mcga = vga.checkpoint().current_mode == 0x13;
                const auto cursor = word(driver_segment, 0x20);
                const auto color_byte = [&](unsigned at) -> std::optional<std::uint16_t> {
                    const auto value = memory.read_dos_owned_byte(driver_segment, static_cast<std::uint16_t>(at));
                    if (!value) return std::nullopt;
                    return *value;
                };
                const auto fg = mcga ? color_byte(0x24) : word(driver_segment, 0x688);
                const auto bg = mcga ? color_byte(0x25) : word(driver_segment, 0x68a);
                if (!cursor || !fg || !bg) return false;
                auto placement = mcga
                    ? capture_millennium_dos_mcga_research_text_placement(memory, *range.text, *cursor,
                        static_cast<std::uint8_t>(*fg), static_cast<std::uint8_t>(*bg))
                    : capture_millennium_dos_research_text_placement(memory, driver_segment,
                        *range.text, *cursor, *fg, *bg);
                if (!placement) { out.error = "Research panel text lacks an owned EGA preimage"; return false; }
                placements.push_back(std::move(*placement));
            }
            if (*c == 0x1a) {
                if (p + 2U >= bank.size()
                    || memory.read_dos_owned_byte(bank_segment, static_cast<std::uint16_t>(p + 1U)) != bank[p + 1U]
                    || memory.read_dos_owned_byte(bank_segment, static_cast<std::uint16_t>(p + 2U)) != bank[p + 2U]
                    || !self(self, static_cast<std::uint16_t>((static_cast<unsigned>(bank[p + 1U]) << 8U) | bank[p + 2U]), depth + 1U))
                    return false;
                p += 3U;
                continue;
            }
            // $653 repeats the next glyph CX times. Only the MCGA file
            // confirmation's bounded blank run is admitted here.
            if (*c == 0x12 && index == 0x2f && vga.checkpoint().current_mode == 0x13) {
                if (p + 2U >= bank.size() || memory.read_dos_owned_byte(bank_segment,
                    static_cast<std::uint16_t>(p + 1U)) != bank[p + 1U]
                    || memory.read_dos_owned_byte(bank_segment, static_cast<std::uint16_t>(p + 2U)) != bank[p + 2U]
                    || bank[p + 1U] != 14 || bank[p + 2U] != ' ') return false;
                for (unsigned i = 0; i < bank[p + 1U]; ++i) {
                    const auto glyph = step_millennium_dos_mcga_analysis_text(game, driver, memory,
                        vga.checkpoint(), game_segment, driver_segment, 1, bank[p + 2U]);
                    if (!glyph.accepted || (!glyph.effects.effects.empty() && !memory.apply(glyph.effects).accepted))
                        return false;
                }
                p += 3U;
                continue;
            }
            // These are the only controls present in the three admitted
            // streams and their $a6 substream. Reject any other command.
            if (*c < 0x20 && *c != 0x16 && *c != 0x10 && *c != 0x11
                && !(index == 0x12e && (*c == 7 || *c == 8))) {
                out.error = "Panel text unsupported control id=" + std::to_string(id)
                    + " offset=" + std::to_string(p) + " opcode=" + std::to_string(*c);
                return false;
            }
            if (vga.checkpoint().current_mode == 0x13) {
                // MCGA uses the same bank controls, but VGATXT owns the
                // linear aperture and cursor. Admit only these controls.
                if (index == 0x12e && (*c == 7 || *c == 8)) {
                    try {
                        MillenniumDosInt93TextSession session(driver, MillenniumDosTextDriverKind::vga,
                            {to_hex(sha256(driver)), driver_segment, driver_segment, 0});
                        const auto cursor=word(driver_segment,0x20), page=word(driver_segment,0x22);
                        if (!cursor || !page) return false;
                        const auto call=session.observe_call({1,driver_segment,
                            session.profile().handler_offsets[*c],*c,0,0,*cursor,*page});
                        NativeRuntimeEffectBatch effects{"panel-mcga-page-"+std::to_string(memory.revision()),true,{}};
                        for (const auto& w:call.writes)
                            effects.effects.push_back({effects.effects.size()+1U,
                                {NativeRuntimeAddressSpace::dos_segmented,w.segment,w.offset},
                                w.width_bytes==1 ? MemoryTransferElementWidth::byte : MemoryTransferElementWidth::word,
                                NativeRuntimeByteOrder::little_endian,w.value});
                        if (!effects.effects.empty() && !memory.apply(effects).accepted) return false;
                        ++p;
                        continue;
                    } catch (const std::exception&) { return false; }
                }
                std::uint8_t ah = 1;
                std::uint16_t argument = *c;
                unsigned length = 1;
                if (*c == 0x16 || *c == 0x10 || *c == 0x11) {
                    length = *c == 0x16 ? 3U : 2U;
                    if (p + length > bank.size()) return false;
                    for (unsigned j = 1; j < length; ++j)
                        if (memory.read_dos_owned_byte(bank_segment, static_cast<std::uint16_t>(p + j)) != bank[p + j])
                            return false;
                    ah = *c == 0x16 ? 3 : *c == 0x10 ? 4 : 5;
                    argument = bank[p + 1U];
                    if (length == 3) argument |= static_cast<std::uint16_t>(bank[p + 2U] << 8U);
                } else {
                    if (*c < 0x20) return false;
                    const auto transparent = memory.read_dos_owned_byte(game_segment, 0x05c8);
                    if (!transparent || *transparent > 1) return false;
                    ah = *transparent ? 2 : 1;
                }
                const auto step = step_millennium_dos_mcga_analysis_text(game, driver, memory, vga.checkpoint(),
                    game_segment, driver_segment, ah, argument);
                if (!step.accepted) { out.error = step.error; return false; }
                if (!step.effects.effects.empty()) {
                    const auto applied = memory.apply(step.effects);
                    if (!applied.accepted) { out.error = applied.error; return false; }
                }
                p += length;
                continue;
            }
            const auto step = step_millennium_dos_f4_selected_text(game, bank, driver, memory, vga.checkpoint(),
                game_segment, bank_segment, driver_segment, id, static_cast<std::uint16_t>(p),
                true, false, 0, false, false, true, true);
            if (!apply(step) || step.next_offset <= p) return false;
            p = step.next_offset;
        }
        out.error = "Panel text exceeded stream bound id=" + std::to_string(id)
            + " offset=" + std::to_string(p);
        return false;
    };
    if (!put(0x05c8, MemoryTransferElementWidth::byte, 0) || !stream(stream, index, 0)
        || !put(0x05c8, MemoryTransferElementWidth::byte, 0)) {
        if (out.error == "Research panel text requires an owned indexed call")
            out.error = "Research panel text encountered an unsupported source operation";
        return out;
    }
    out.accepted = true;
    out.error.clear();
    out.memory = std::move(memory);
    out.vga = std::move(vga);
    out.placements = std::move(placements);
    return out;
}

} // namespace eon
