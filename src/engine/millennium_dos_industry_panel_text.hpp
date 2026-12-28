#pragma once

#include "engine/millennium_dos_industry_panel_detail.hpp"
#include "engine/millennium_dos_f4_selected_text.hpp"
#include "engine/millennium_dos_research_presentation.hpp"
#include "engine/millennium_dos_mcga_analysis_text.hpp"

namespace eon {

// Service a complete indexed call on staged memory and VGA state.
[[nodiscard]] inline std::optional<std::vector<MillenniumDosResearchTextPlacement>>
render_millennium_dos_industry_panel_text(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> driver, NativeRuntimeMemory& memory,
    MillenniumDosVirtualVgaEonCompatibilityService& vga, std::uint16_t driver_segment,
    const MillenniumDosPostGxSequenceCheckpoint& prior, std::span<const AdmittedGameText> admitted,
    std::string& error) {
    error = "Industry text requires the owned F7 caller and localized runs";
    const bool continuation = prior.next_target == 0x05ce;
    const bool indexed = prior.next_target == 0x0666
        && (prior.next_instruction == 0x753a || prior.next_instruction == 0x754a);
    constexpr std::array<std::pair<std::uint16_t, std::uint16_t>, 4> continuations{{
        {0x7558, 0x14d9}, {0x7561, 0x14f2}, {0x756c, 0x1503}, {0x7575, 0x1516}}};
    std::optional<std::uint16_t> stream;
    if (continuation) {
        for (const auto& [instruction, offset] : continuations)
            if (prior.next_instruction == instruction) stream = offset;
    }
    if (!prior.generation || !prior.game_segment || !prior.eon_owned || prior.original_execution_observed
        || !prior.map_navigation || prior.cx != 0x7521 || (!indexed && !stream)
        || (indexed && ((prior.next_instruction == 0x753a ? prior.ax != 0x12a : prior.ax < 0x1a2 || prior.ax > 0x1ae)
            || !advance_millennium_dos_industry_panel_prefix(game, memory, prior).accepted))
        || (stream && !advance_millennium_dos_industry_panel_detail(game, memory, prior).accepted)) return std::nullopt;
    error = "Industry text bank or saved cursor is detached";
    const auto byte = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](std::uint16_t seg, unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(seg, at), hi = byte(seg, at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const auto bank_segment = word(prior.game_segment, 0x116);
    if (!bank_segment || !*bank_segment || bank.size() != 12494
        || to_hex(sha256(bank)) != "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
        || (stream && word(prior.game_segment, 0x5ca) != *stream)
        || (prior.next_instruction == 0x754a && word(prior.game_segment, 0x5ca) != prior.industry_panel_saved_bx))
        return std::nullopt;
    const std::uint16_t index = stream ? 0x12a : prior.ax;
    const unsigned table = index * 2U;
    const auto start = stream ? *stream : static_cast<std::uint16_t>(bank[table] | (bank[table + 1U] << 8U));
    if (!stream && word(*bank_segment, table) != start) return std::nullopt;
    if (stream) {
        if (word(*bank_segment, table) != static_cast<std::uint16_t>(bank[table] | (bank[table + 1U] << 8U))
            || word(prior.game_segment, 0x5cc) != *bank_segment || byte(prior.game_segment, 0x5c8) != 0)
            return std::nullopt;
    }
    error = "Industry text operation is detached";
    NativeRuntimeEffectBatch enter{"millennium-industry-indexed-enter-" + std::to_string(memory.revision()), true,
        {{1, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x5c8},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0}}};
    if (!memory.apply(enter).accepted) return std::nullopt;
    std::vector<MillenniumDosResearchTextPlacement> placements;
    unsigned offset = start;
    for (unsigned count = 0; count < 128 && offset < bank.size() && offset - start < 128; ++count) {
        const auto op = byte(*bank_segment, offset);
        if (!op || *op != bank[offset]) return std::nullopt;
        const bool marker = index == 0x1a2 && (offset == 0x2ffe || offset == 0x3011) && *op == '*';
        if (!marker && *op >= 0x20 && (offset == start || bank[offset - 1U] < 0x20)) {
            unsigned end = offset;
            while (end < bank.size() && bank[end] >= 0x20 && end - offset <= 40) ++end;
            const auto token = std::ranges::find_if(admitted, [&](const AdmittedGameText& t) {
                return t.source_language == "en" && t.source_leaf == "2200AD4.BIN"
                    && t.source_sha256 == "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
                    && t.source_offset == offset && t.source_size == end - offset
                    && t.original_text.size() == end - offset;
            });
            if (token == admitted.end()) { error += " at source offset " + std::to_string(offset); return std::nullopt; }
            for (unsigned i = offset; i < end; ++i)
                if (bank[i] != static_cast<std::uint8_t>(token->original_text[i - offset])) return std::nullopt;
            const bool mcga = vga.checkpoint().current_mode == 0x13;
            const auto color = [&](unsigned at) -> std::optional<std::uint16_t> {
                if (!mcga) return word(driver_segment, at);
                const auto value = byte(driver_segment, at);
                if (!value) return std::nullopt;
                return *value;
            };
            const auto cursor = word(driver_segment, 0x20), fg = color(mcga ? 0x24 : 0x688),
                bg = color(mcga ? 0x25 : 0x68a);
            if (!cursor || !fg || !bg) return std::nullopt;
            auto placement = mcga
                ? capture_millennium_dos_mcga_research_text_placement(memory, *token, *cursor,
                    static_cast<std::uint8_t>(*fg), static_cast<std::uint8_t>(*bg))
                : capture_millennium_dos_research_text_placement(memory, driver_segment,
                    *token, *cursor, *fg, *bg);
            if (!placement) return std::nullopt;
            placements.push_back(std::move(*placement));
        }
        if (vga.checkpoint().current_mode == 0x13) {
            std::uint8_t ah = 1;
            std::uint16_t argument = *op;
            unsigned length = 1;
            if (*op == 0) {
                NativeRuntimeEffectBatch finish{"millennium-industry-indexed-return-" + std::to_string(memory.revision()), true,
                    {{1, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x5ca},
                        MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, static_cast<std::uint16_t>(offset + 1U)},
                     {2, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x5cc},
                        MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, *bank_segment}}};
                if (!memory.apply(finish).accepted) return std::nullopt;
                error.clear(); return placements;
            }
            if (*op == 0x16 || *op == 0x10 || *op == 0x11) {
                length = *op == 0x16 ? 3U : 2U;
                if (offset + length > bank.size()) return std::nullopt;
                for (unsigned j = 1; j < length; ++j)
                    if (byte(*bank_segment, offset + j) != bank[offset + j]) return std::nullopt;
                ah = *op == 0x16 ? 3 : *op == 0x10 ? 4 : 5;
                argument = bank[offset + 1U];
                if (length == 3) argument |= static_cast<std::uint16_t>(bank[offset + 2U] << 8U);
            } else {
                if (*op < 0x20) return std::nullopt;
                const auto transparent = byte(prior.game_segment, 0x5c8);
                if (!transparent || *transparent > 1) return std::nullopt;
                ah = *transparent ? 2 : 1;
            }
            const auto step = step_millennium_dos_mcga_analysis_text(game, driver, memory, vga.checkpoint(),
                prior.game_segment, driver_segment, ah, argument);
            if (!step.accepted) { error = step.error; return std::nullopt; }
            if (!step.effects.effects.empty() && !memory.apply(step.effects).accepted) return std::nullopt;
            offset += length;
            continue;
        }
        const auto step = step_millennium_dos_f4_selected_text(game, bank, driver, memory, vga.checkpoint(),
            prior.game_segment, *bank_segment, driver_segment, index, static_cast<std::uint16_t>(offset),
            false, false, 0, false, false, true, true, false, stream);
        if (!step.accepted) { error = step.error; return std::nullopt; }
        if (!step.ports.empty()) {
            const auto ports = step.ports.size() == 66
                ? vga.execute_ega_opaque_text_ports(driver, step.ports, prior.generation)
                : vga.execute_ega_f4_selected_text_ports(driver, step.ports, prior.generation);
            if (!ports.accepted) { error = ports.error; return std::nullopt; }
        }
        if (!step.effects.effects.empty() && !memory.apply(step.effects).accepted) return std::nullopt;
        offset = step.next_offset;
        if (step.complete) {
            NativeRuntimeEffectBatch finish{"millennium-industry-indexed-return-" + std::to_string(memory.revision()), true,
                {{1, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x5ca},
                    MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, static_cast<std::uint16_t>(offset)},
                 {2, {NativeRuntimeAddressSpace::dos_segmented, prior.game_segment, 0x5cc},
                    MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, *bank_segment}}};
            if (!memory.apply(finish).accepted) return std::nullopt;
            error.clear(); return placements;
        }
    }
    return std::nullopt;
}

} // namespace eon
