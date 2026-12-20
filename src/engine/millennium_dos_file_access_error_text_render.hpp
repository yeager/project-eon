#pragma once

#include "engine/millennium_dos_research_executor.hpp"
#include "engine/millennium_dos_file_access_error_text.hpp"

namespace eon {

// Service the bounded $c669 $0666 request after the file-error rectangle.
// The caller owns dispatch/return provenance and publishes the returned
// memory, VGA and placements together. No source bytes are retained.
[[nodiscard]] inline MillenniumDosResearchExecution
execute_millennium_dos_file_access_error_text(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> driver, const NativeRuntimeMemory& initial_memory,
    const MillenniumDosVirtualVgaEonCompatibilityService& initial_vga,
    std::uint16_t game_segment, std::uint16_t bank_segment, std::uint16_t driver_segment,
    const MillenniumDosFileAccessContinuation& returned, MillenniumDosFilePanelStep call,
    std::uint64_t generation, std::span<const AdmittedGameText> admitted) {
    MillenniumDosResearchExecution out;
    out.error = "File error text requires an owned indexed call";
    const auto selected = select_millennium_dos_file_access_error_message(initial_memory, game_segment, game, returned);
    if (!generation || initial_vga.checkpoint().generation != generation || !driver_segment || !bank_segment || !selected
        || driver.size() != 2040 || to_hex(sha256(driver)) != "063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20"
        || !plan_millennium_dos_file_access_error_text(initial_memory, bank, bank_segment,
            game_segment, game, returned, call)) return out;
    for (const auto& [start, count] : {std::pair{0x0666U, 28U}, {0x05f1U, 0x20U}, {0x077eU, 0x3fU}})
        for (unsigned i = 0; i < count; ++i)
            if (initial_memory.read_dos_owned_byte(game_segment, static_cast<std::uint16_t>(start + i))
                != game[start - 0x100U + i]) return out;
    if (initial_memory.read_dos_owned_byte(game_segment, 0x0116) != (bank_segment & 0xffU)
        || initial_memory.read_dos_owned_byte(game_segment, 0x0117) != (bank_segment >> 8U)) return out;
    const auto index = selected->message;
    MillenniumDosResearchDrawPlan plan;
    plan.accepted = true;
    const auto entry = static_cast<unsigned>(index) * 2U;
    plan.operations.push_back({MillenniumDosResearchDrawKind::bank_text, index,
        static_cast<std::uint16_t>(bank[entry] | (static_cast<unsigned>(bank[entry + 1U]) << 8U))});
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
        NativeRuntimeEffectBatch effects{"file-access-error-text-" + std::to_string(memory.revision()), true, {}};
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
                out.error = "File error text source detached id=" + std::to_string(id)
                    + " offset=" + std::to_string(p);
                return false;
            }
            if (!*c) return put(0x05ca, MemoryTransferElementWidth::word, static_cast<std::uint16_t>(p + 1U))
                && put(0x05cc, MemoryTransferElementWidth::word, bank_segment);
            for (const auto& range : admission.ranges) {
                if (range.offset != p || !range.text) continue;
                const auto cursor = word(driver_segment, 0x20), fg = word(driver_segment, 0x688), bg = word(driver_segment, 0x68a);
                if (!cursor || !fg || !bg) return false;
                auto placement = capture_millennium_dos_research_text_placement(memory, driver_segment,
                    *range.text, *cursor, *fg, *bg);
                if (!placement) { out.error = "File error text lacks an owned EGA preimage"; return false; }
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
            // These are the only controls present in the three admitted
            // streams and their $a6 substream. Reject any other command.
            if (*c < 0x20 && *c != 0x16 && *c != 0x10 && *c != 0x11
                && !(index == 0x12e && (*c == 7 || *c == 8))) {
                out.error = "File error text unsupported control id=" + std::to_string(id)
                    + " offset=" + std::to_string(p) + " opcode=" + std::to_string(*c);
                return false;
            }
            const auto step = step_millennium_dos_f4_selected_text(game, bank, driver, memory, vga.checkpoint(),
                game_segment, bank_segment, driver_segment, id, static_cast<std::uint16_t>(p),
                true, false, 0, false, false, true, true);
            if (!apply(step) || step.next_offset <= p) return false;
            p = step.next_offset;
        }
        out.error = "File error text exceeded stream bound id=" + std::to_string(id)
            + " offset=" + std::to_string(p);
        return false;
    };
    if (!put(0x05c8, MemoryTransferElementWidth::byte, 0) || !stream(stream, index, 0)
        || !put(0x05c8, MemoryTransferElementWidth::byte, 0)) {
        if (out.error == "File error text requires an owned indexed call")
            out.error = "File error text encountered an unsupported source operation";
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
