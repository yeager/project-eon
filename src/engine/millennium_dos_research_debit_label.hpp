#pragma once

#include "engine/millennium_dos_research_debit_animation.hpp"
#include "engine/millennium_dos_research_panel_text.hpp"

namespace eon {

// Service only the $0666/$012c call in $7f9b. The bank stream has two
// positioned labels and a final color command. All effects remain private
// until the entire source stream, including its terminator, has returned.
[[nodiscard]] inline MillenniumDosResearchExecution execute_millennium_dos_research_debit_label(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> driver, const NativeRuntimeMemory& initial,
    const MillenniumDosVirtualVgaEonCompatibilityService& initial_vga,
    const MillenniumDosResearchDebitAnimation& animation, std::uint16_t bs, std::uint16_t ds,
    std::span<const AdmittedGameText> admitted) {
    MillenniumDosResearchExecution out;
    out.error = "Research debit label requires the owned $7fa1 request";
    const auto& q = animation.request;
    const auto cs = animation.game_segment;
    if (!animation.accepted || !cs || !bs || !ds || !q.generation
        || animation.phase != MillenniumDosResearchDebitAnimationPhase::graphic
        || q.target != 0x0666 || q.argument != 0x12c || q.return_instruction != 0x7fa1
        || initial.revision() != q.memory_revision || initial_vga.checkpoint().generation != q.generation
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || driver.size() != 2040
        || to_hex(sha256(driver)) != "063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20") return out;
    for (const auto& [start, count] : {std::pair{0x0666U, 28U}, {0x7f9bU, 0x15U}})
        for (unsigned i = 0; i < count; ++i)
            if (initial.read_dos_owned_byte(cs, static_cast<std::uint16_t>(start + i))
                != game[start - 0x100U + i]) return out;
    MillenniumDosResearchDrawPlan plan;
    plan.accepted = true;
    plan.operations.push_back({MillenniumDosResearchDrawKind::bank_text, 0x12c, 0x1551});
    const auto admission = admit_millennium_dos_research_text(game, bank, initial, cs, bs, plan, admitted);
    if (!admission.accepted) { out.error = admission.error; return out; }
    if (admission.ranges.size() != 2 || admission.ranges[0].offset != 0x155b
        || admission.ranges[1].offset != 0x156d) return out;
    auto memory = initial;
    auto vga = initial_vga;
    std::vector<MillenniumDosResearchTextPlacement> placements;
    const auto put = [&](unsigned at, MemoryTransferElementWidth width, std::uint16_t value) {
        NativeRuntimeEffectBatch effects{"research-debit-label-" + std::to_string(memory.revision()), true,
            {{1, {NativeRuntimeAddressSpace::dos_segmented, cs, at}, width,
              NativeRuntimeByteOrder::little_endian, value}}};
        const auto applied = memory.apply(effects);
        if (!applied.accepted) out.error = applied.error;
        return applied.accepted;
    };
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = memory.read_dos_owned_byte(ds, static_cast<std::uint16_t>(at));
        const auto hi = memory.read_dos_owned_byte(ds, static_cast<std::uint16_t>(at + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    using W = MemoryTransferElementWidth;
    // $0666 clears the stream mode; $05f7 restores its saved continuation
    // when the terminator is reached.
    if (!put(0x05c8, W::byte, 0)) return out;
    unsigned offset = 0x1551;
    for (unsigned budget = 0; budget < 64 && offset < 0x157c; ++budget) {
        for (const auto& range : admission.ranges) {
            if (range.offset != offset) continue;
            const auto cursor = word(0x20), fg = word(0x688), bg = word(0x68a);
            if (!cursor || !fg || !bg) return out;
            auto placement = capture_millennium_dos_research_text_placement(memory, ds, *range.text,
                *cursor, *fg, *bg);
            if (!placement) { out.error = "Research debit label lacks owned EGA preimage"; return out; }
            placements.push_back(std::move(*placement));
        }
        auto step = step_millennium_dos_f4_selected_text(game, bank, driver, memory, vga.checkpoint(),
            cs, bs, ds, 0x12c, static_cast<std::uint16_t>(offset),
            true, false, 0, false, false, true, true);
        if (!step.accepted) { out.error = step.error; return out; }
        if (step.complete) {
            if (offset != 0x157b || placements.size() != 2 || !put(0x05ca, W::word, step.next_offset)
                || !put(0x05cc, W::word, bs)) return out;
            out.accepted = true; out.error.clear(); out.memory = std::move(memory);
            out.vga = std::move(vga); out.placements = std::move(placements); return out;
        }
        if (!step.ports.empty()) {
            const auto ports = step.ports.size() == 66
                ? vga.execute_ega_opaque_text_ports(driver, step.ports, q.generation)
                : vga.execute_ega_f4_selected_text_ports(driver, step.ports, q.generation);
            if (!ports.accepted) { out.error = ports.error; return out; }
        }
        if (!step.effects.effects.empty()) {
            const auto applied = memory.apply(step.effects);
            if (!applied.accepted) { out.error = applied.error; return out; }
        }
        if (step.next_offset <= offset) return out;
        offset = step.next_offset;
    }
    return out;
}

} // namespace eon
