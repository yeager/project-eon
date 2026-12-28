#pragma once

#include "engine/millennium_dos_mcga_analysis_text.hpp"

#include "engine/millennium_dos_research_executor.hpp"

namespace eon {

struct MillenniumDosResearchPrelude {
    bool accepted = false;
    std::string error;
    std::uint16_t next_instruction = 0;
    std::optional<NativeRuntimeMemory> memory;
    std::optional<MillenniumDosVirtualVgaEonCompatibilityService> vga;
    MillenniumDosResearchTextAdmission admission;
};

// $7e56 through the first diagram/fallback draw boundary. The source
// stream and $badd setup run against private state before publication.
[[nodiscard]] inline MillenniumDosResearchPrelude
prepare_millennium_dos_research_draw(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> driver, const NativeRuntimeMemory& initial_memory,
    const MillenniumDosVirtualVgaEonCompatibilityService& initial_vga,
    std::uint16_t game_segment, std::uint16_t bank_segment, std::uint16_t driver_segment,
    std::uint16_t instruction, std::uint64_t generation, std::span<const AdmittedGameText> admitted) {
    MillenniumDosResearchPrelude out;
    out.error = "Research prelude requires the owned $7e56 EGA caller";
    if (instruction != 0x7e56 || !generation || !bank_segment || !driver_segment
        || initial_vga.checkpoint().generation != generation
        || (initial_vga.checkpoint().current_mode != 0x0e && initial_vga.checkpoint().current_mode != 0x13)
        || !initial_vga.checkpoint().function_zero_complete || initial_vga.checkpoint().original_bios_observed)
        return out;
    const bool mcga = initial_vga.checkpoint().current_mode == 0x13;
    const auto prefix = prepare_millennium_dos_research_diagram(game, initial_memory, game_segment, 0x7ea7, mcga);
    if (!prefix.accepted) { out.error = prefix.error; return out; }
    auto memory = initial_memory;
    auto vga = initial_vga;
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
    const auto put = [&](std::uint16_t at, MemoryTransferElementWidth width, std::uint16_t value) {
        NativeRuntimeEffectBatch effects{"research-prelude-" + std::to_string(memory.revision()), true, {}};
        effects.effects.push_back({1, {NativeRuntimeAddressSpace::dos_segmented, game_segment, at},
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
    const auto color = [&](bool background, std::uint8_t value) {
        if (mcga) {
            const auto step = step_millennium_dos_mcga_analysis_text(game, driver, memory, vga.checkpoint(),
                game_segment, driver_segment, background ? 5 : 4, value);
            if (!step.accepted) { out.error = step.error; return false; }
            return apply(step.effects, {});
        }
        const auto step = set_millennium_dos_analysis_color(game, driver, memory, game_segment,
            driver_segment, background, value);
        if (!step.accepted) { out.error = step.error; return false; }
        return apply(step.effects, step.ports);
    };
    const auto finish_inline = [&](std::uint16_t end) {
        return put(0x05ca, MemoryTransferElementWidth::word, end)
            && put(0x05cc, MemoryTransferElementWidth::word, game_segment);
    };
    if (!position(0x0c10) || !color(true, 0x32) || !color(false, 0)
        || !apply(prefix.effects, {}) || !put(0x05c8, MemoryTransferElementWidth::byte, 1)
        || !position(0x0b10) || !color(false, 0x0c) || !finish_inline(0x7c18)) return out;
    const auto route = dispatch_millennium_dos_research_diagram(game, memory, game_segment, 0x7eb8, mcga);
    if (!route.accepted) { out.error = route.error; return out; }
    if (!apply(route.effects, {})) return out;
    if (route.diagram) {
        // $bacc contains the foreground-only stream called at $bb15.
        if (!put(0x05c8, MemoryTransferElementWidth::byte, 1)
            || !color(false, 0) || !finish_inline(0xbacf)) return out;
        out.next_instruction = 0xbb18;
    } else {
        out.next_instruction = 0x7ee2;
    }
    const auto draw = plan_millennium_dos_research_draw(game, bank, memory, game_segment, out.next_instruction, mcga);
    if (!draw.accepted) { out.error = draw.error; return out; }
    out.admission = admit_millennium_dos_research_text(game, bank, memory, game_segment,
        bank_segment, draw, admitted);
    if (!out.admission.accepted) { out.error = out.admission.error; return out; }
    out.memory = std::move(memory);
    out.vga = std::move(vga);
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon
