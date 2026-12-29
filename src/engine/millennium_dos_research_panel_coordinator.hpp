#pragma once

#include "engine/millennium_dos_research_panel_body.hpp"
#include "engine/millennium_dos_research_panel_text.hpp"

namespace eon {

// Local to the panel adapter. The host retains this checkpoint alongside its
// owned memory and services each request before submitting a matching receipt.
enum class MillenniumDosResearchPanelPhase { prefix, body, complete };

struct MillenniumDosResearchPanelRequest {
    std::uint16_t target = 0, argument = 0, return_instruction = 0;
    std::uint16_t source = 0, count = 0;
    std::uint64_t generation = 0, memory_revision = 0;
};

struct MillenniumDosResearchPanelCheckpoint {
    MillenniumDosResearchPanelPhase phase = MillenniumDosResearchPanelPhase::complete;
    std::uint16_t game_segment = 0;
    std::uint64_t generation = 0;
    MillenniumDosResearchPanelRequest request;
};

struct MillenniumDosResearchPanelTransition {
    bool accepted = false;
    std::string error;
    std::optional<NativeRuntimeMemory> memory;
    MillenniumDosResearchPanelCheckpoint checkpoint;
};

// A receipt describes the request actually serviced by the host. A service
// may change memory; memory_revision identifies the state *before* service.
[[nodiscard]] inline bool millennium_dos_research_panel_receipt_matches(
    const MillenniumDosResearchPanelCheckpoint& prior,
    const MillenniumDosResearchPanelRequest& receipt, const NativeRuntimeMemory& memory) {
    const auto& q = prior.request;
    return prior.phase != MillenniumDosResearchPanelPhase::complete && prior.game_segment
        && prior.generation && q.target && q.generation == prior.generation
        && receipt.target == q.target && receipt.argument == q.argument
        && receipt.return_instruction == q.return_instruction && receipt.source == q.source
        && receipt.count == q.count && receipt.generation == q.generation
        && receipt.memory_revision == q.memory_revision && memory.revision() >= q.memory_revision;
}

// Apply only the source transition's writes to a private copy. The caller
// publishes the returned checkpoint and memory together on success.
[[nodiscard]] inline MillenniumDosResearchPanelTransition publish_millennium_dos_research_panel_call(
    const NativeRuntimeMemory& initial, MillenniumDosResearchPanelCheckpoint checkpoint,
    const NativeRuntimeEffectBatch& effects, std::uint16_t target, std::uint16_t argument,
    std::uint16_t return_instruction, std::uint16_t source = 0, std::uint16_t count = 0) {
    MillenniumDosResearchPanelTransition out;
    auto memory = initial;
    if (!effects.effects.empty()) {
        const auto applied = memory.apply(effects);
        if (!applied.accepted) { out.error = applied.error; return out; }
    }
    if (!target) checkpoint.phase = MillenniumDosResearchPanelPhase::complete;
    checkpoint.request = {target, argument, return_instruction, source, count,
        checkpoint.generation, memory.revision()};
    out.checkpoint = checkpoint;
    out.memory = std::move(memory);
    out.accepted = true;
    return out;
}

[[nodiscard]] inline MillenniumDosResearchPanelTransition begin_millennium_dos_research_panel_sequence(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    std::uint16_t cs, std::uint64_t generation, std::uint16_t entry, std::uint16_t caller_return) {
    MillenniumDosResearchPanelTransition out;
    if (!generation) { out.error = "Research panel requires an owned generation"; return out; }
    const auto call = begin_millennium_dos_research_panel(game, memory, cs, entry, caller_return);
    if (!call.accepted) { out.error = "Research panel entry is detached"; return out; }
    MillenniumDosResearchPanelCheckpoint checkpoint{MillenniumDosResearchPanelPhase::prefix, cs, generation, {}};
    return publish_millennium_dos_research_panel_call(memory, checkpoint, call.effects,
        call.target, call.argument, call.return_instruction);
}

// The host must service the outstanding request, including graphics, sound,
// cursor and $7c68 resource calculation. This function never synthesizes a
// service result. In particular $8055 reads the actual $7c65 result.
[[nodiscard]] inline MillenniumDosResearchPanelTransition advance_millennium_dos_research_panel_sequence(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosResearchPanelCheckpoint& prior, const MillenniumDosResearchPanelRequest& receipt) {
    MillenniumDosResearchPanelTransition out;
    if (!millennium_dos_research_panel_receipt_matches(prior, receipt, memory)) {
        out.error = "Research panel service receipt is detached"; return out;
    }
    const auto& q = prior.request;
    auto next = prior;
    if (prior.phase == MillenniumDosResearchPanelPhase::prefix && q.return_instruction != 0x801f) {
        MillenniumDosResearchPanelCall previous;
        previous.accepted = true; previous.target = q.target; previous.argument = q.argument;
        previous.return_instruction = q.return_instruction;
        const auto call = advance_millennium_dos_research_panel(game, memory, prior.game_segment,
            previous, q.target, q.return_instruction);
        if (!call.accepted) { out.error = "Research panel prefix reached an unsupported state"; return out; }
        return publish_millennium_dos_research_panel_call(memory, next, call.effects,
            call.target, call.argument, call.return_instruction);
    }
    if (prior.phase != MillenniumDosResearchPanelPhase::prefix
        && prior.phase != MillenniumDosResearchPanelPhase::body) {
        out.error = "Research panel phase is unsupported"; return out;
    }
    const auto call = advance_millennium_dos_research_panel_body(game, memory, prior.game_segment,
        q.target, q.return_instruction, q.argument);
    if (!call.accepted) { out.error = "Research panel body reached an unsupported state"; return out; }
    next.phase = MillenniumDosResearchPanelPhase::body;
    return publish_millennium_dos_research_panel_call(memory, next, call.effects,
        call.target, call.argument, call.return_instruction, call.source, call.count);
}

// $809a is a local instruction after the debit animation, with no external
// target to acknowledge. Resume only from its published, owned checkpoint.
[[nodiscard]] inline MillenniumDosResearchPanelTransition
advance_millennium_dos_research_panel_after_debit_animation(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosResearchPanelCheckpoint& prior) {
    MillenniumDosResearchPanelTransition out;
    const auto& q = prior.request;
    if (prior.phase == MillenniumDosResearchPanelPhase::complete || !prior.game_segment
        || !prior.generation || q.generation != prior.generation || q.target || q.argument
        || q.return_instruction != 0x809a || memory.revision() != q.memory_revision) {
        out.error = "Research debit animation return is detached"; return out;
    }
    const auto call = advance_millennium_dos_research_panel_body(game, memory, prior.game_segment, 0, 0x809a, 0);
    if (!call.accepted) { out.error = "Research debit animation return lacks its owned status"; return out; }
    auto next = prior;
    next.phase = MillenniumDosResearchPanelPhase::body;
    return publish_millennium_dos_research_panel_call(memory, next, call.effects,
        call.target, call.argument, call.return_instruction, call.source, call.count);
}

struct MillenniumDosResearchPanelTextTransition {
    MillenniumDosResearchPanelTransition transition;
    std::optional<MillenniumDosVirtualVgaEonCompatibilityService> vga;
    std::vector<MillenniumDosResearchTextPlacement> placements;
};

// Optional owned service for the three source-bound text requests. Other
// indexed graphics and inline text are deliberately left to the host.
[[nodiscard]] inline MillenniumDosResearchPanelTextTransition service_millennium_dos_research_panel_text(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> driver, const NativeRuntimeMemory& memory,
    const MillenniumDosVirtualVgaEonCompatibilityService& vga,
    const MillenniumDosResearchPanelCheckpoint& prior, std::uint16_t bank_segment,
    std::uint16_t driver_segment, std::span<const AdmittedGameText> admitted) {
    MillenniumDosResearchPanelTextTransition out;
    const auto& q = prior.request;
    if (!millennium_dos_research_panel_receipt_matches(prior, q, memory)
        || memory.revision() != q.memory_revision || q.target != 0x0666
        || (q.return_instruction != 0x7fc7 && q.return_instruction != 0x803e && q.return_instruction != 0x8118
            && q.return_instruction != 0x811f)
        || (q.return_instruction == 0x7fc7 && q.argument != 0xd6)
        || (q.return_instruction == 0x803e && q.argument != 0x100)
        || (q.return_instruction == 0x8118 && q.argument != 0x121)
        || (q.return_instruction == 0x811f && q.argument != 0x123 && q.argument != 0x128)) {
        out.transition.error = "Research panel text request is detached"; return out;
    }
    auto drawn = execute_millennium_dos_research_panel_text(game, bank, driver, memory, vga,
        prior.game_segment, bank_segment, driver_segment, q.argument, prior.generation, admitted);
    if (!drawn.accepted) { out.transition.error = drawn.error; return out; }
    out.transition = advance_millennium_dos_research_panel_sequence(game, *drawn.memory, prior, q);
    if (!out.transition.accepted) return out;
    out.vga = std::move(drawn.vga);
    out.placements = std::move(drawn.placements);
    return out;
}

} // namespace eon
