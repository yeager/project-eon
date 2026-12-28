#pragma once

#include "engine/millennium_dos_research_resource_debit.hpp"

namespace eon {

enum class MillenniumDosResearchDebitAnimationPhase { graphic, retrace, restore, status_update, complete };

struct MillenniumDosResearchDebitAnimationRequest {
    std::uint16_t target = 0, argument = 0, return_instruction = 0;
    std::uint64_t generation = 0, memory_revision = 0;
    unsigned retrace_index = 0;
    constexpr bool operator==(const MillenniumDosResearchDebitAnimationRequest&) const = default;
};

struct MillenniumDosResearchDebitAnimation {
    bool accepted = false;
    std::string error;
    MillenniumDosResearchDebitAnimationPhase phase = MillenniumDosResearchDebitAnimationPhase::complete;
    MillenniumDosResearchDebitAnimationRequest request;
    NativeRuntimeEffectBatch effects;
    std::uint16_t game_segment = 0, project = 0, next_instruction = 0;
};

// The caller commits $7d12's debit before entering $7f9b. Each request
// must be serviced by the real owned graphics/video/cursor service.
[[nodiscard]] inline MillenniumDosResearchDebitAnimation begin_millennium_dos_research_debit_animation(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    std::uint64_t generation, std::uint16_t cs, const MillenniumDosResearchResourceDebit& debit) {
    MillenniumDosResearchDebitAnimation out;
    out.error = "Research animation requires the committed $807f debit";
    if (!generation || !cs || !debit.accepted || debit.next_instruction != 0x807f
        || debit.next_target != 0x7f9b || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at));
    };
    const auto lo = byte(0x1302), hi = byte(0x1303);
    if (!lo || !hi) return out;
    const auto project = static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    const auto kind = byte(0x281bU + project);
    if (!project || (project - 1U) % 0x1cU || (project - 1U) / 0x1cU >= 23
        || byte(0x1306) != 10 || !kind || (*kind != 0 && *kind != 1 && *kind != 3 && *kind != 5)
        || byte(0x2821U + project) != 10 || byte(0xda13) != 0 || byte(0x07d8) != 0) return out;
    for (const auto& [start, count] : {std::pair{0x807fU, 0x1bU}, {0x7f9bU, 0x15U},
             {0x0124U, 13U}, {0x4bf7U, 0x70U}, {0x863cU, 0x78U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    out.game_segment = cs; out.project = project;
    out.phase = MillenniumDosResearchDebitAnimationPhase::graphic;
    out.request = {0x0666, 0x12c, 0x7fa1, generation, memory.revision(), 0};
    out.next_instruction = 0x7fa1;
    out.accepted = true; out.error.clear(); return out;
}

// A receipt is issued by the host only after servicing the corresponding
// request. $7fa4 repeats $0124 ninety times; $4bf7 then restores the saved
// EGA screen. The outer $8082 clears the slot before $863c refreshes it.
[[nodiscard]] inline MillenniumDosResearchDebitAnimation resume_millennium_dos_research_debit_animation(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosResearchDebitAnimation& prior,
    const MillenniumDosResearchDebitAnimationRequest& receipt) {
    MillenniumDosResearchDebitAnimation out;
    out.error = "Research animation requires its owned serviced request";
    if (!prior.accepted || !prior.game_segment || !prior.project || !prior.request.generation
        || receipt != prior.request || memory.revision() < receipt.memory_revision
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto cs = prior.game_segment;
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at));
    };
    const auto kind = byte(0x281bU + prior.project);
    if (byte(0x1302) != (prior.project & 0xffU) || byte(0x1303) != (prior.project >> 8U)
        || byte(0x1306) != 10 || byte(0x2821U + prior.project) != 10
        || !kind || (*kind != 0 && *kind != 1 && *kind != 3 && *kind != 5)) return out;
    for (const auto& [start, count] : {std::pair{0x807fU, 0x1bU}, {0x7f9bU, 0x15U}, {0x0124U, 13U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    using P = MillenniumDosResearchDebitAnimationPhase;
    out = prior; out.error.clear(); out.effects = {};
    const auto request = [&](P phase, std::uint16_t target, std::uint16_t argument,
                             std::uint16_t ret, unsigned index) {
        out.phase = phase; out.next_instruction = ret;
        // The restore return also clears $1300. Its next request belongs to
        // the memory revision after that effect batch is committed.
        const auto revision = memory.revision() + (out.effects.effects.empty() ? 0U : 1U);
        out.request = {target, argument, ret, receipt.generation, revision, index};
    };
    if (prior.phase == P::graphic && receipt.target == 0x0666 && receipt.argument == 0x12c
        && receipt.return_instruction == 0x7fa1) {
        request(P::retrace, 0x0124, 0x13, 0x7faa, 0);
    } else if (prior.phase == P::retrace && receipt.target == 0x0124 && receipt.argument == 0x13
        && receipt.return_instruction == 0x7faa && receipt.retrace_index < 90) {
        if (receipt.retrace_index + 1U < 90) request(P::retrace, 0x0124, 0x13, 0x7faa, receipt.retrace_index + 1U);
        else request(P::restore, 0x4bf7, 0, 0x7faf, 90);
    } else if (prior.phase == P::restore && receipt.target == 0x4bf7 && receipt.return_instruction == 0x7faf
        && receipt.retrace_index == 90) {
        out.effects = {"millennium-research-debit-return-" + std::to_string(receipt.generation)
            + "-" + std::to_string(memory.revision()), true, {{1,
                {NativeRuntimeAddressSpace::dos_segmented, cs, 0x1300}, MemoryTransferElementWidth::byte,
                NativeRuntimeByteOrder::little_endian, 0}}};
        request(P::status_update, 0x863c, 0, 0x8092, 90);
        // request() already accounts for the pending $8083 effect batch.
    } else if (prior.phase == P::status_update && receipt.target == 0x863c
        && receipt.return_instruction == 0x8092 && receipt.retrace_index == 90) {
        out.phase = P::complete; out.request = {}; out.next_instruction = 0x809a;
    } else return {};
    out.accepted = true; return out;
}

} // namespace eon
