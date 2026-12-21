#pragma once
#include "engine/deuteros_amiga_automatic_research_return_eon.hpp"
#include "engine/deuteros_amiga_research_turn_delivery_eon.hpp"
#include "engine/deuteros_amiga_turn_expiry_draw_eon.hpp"

namespace eon {
struct DeuterosAmigaAutomaticResearchSharedReturnEon {
    bool accepted = false;
    std::string error;
    std::uint32_t stop_before_address = 0;
};

namespace deuteros_automatic_research_shared_detail {
// The button caller at $23f7e receives the $38cba test flags from
// $23e46. Admit the immediate $22bb4 RTS branch only.
[[nodiscard]] inline DeuterosAmigaAutomaticResearchSharedReturnEon advance_deuteros_amiga_automatic_research_shared_return(
    const DeuterosAmigaAutomaticResearchReturnEon& returned,
    std::uint64_t generation, std::uint64_t pulse, std::uint64_t caller_event,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaAutomaticResearchSharedReturnEon out;
    const auto reject = [&out](std::string error) { out.error = std::move(error); return out; };
    if (!returned.accepted || returned.stop_before_address != 0x23e40 || !generation
        || generation != graphics.generation || !pulse || !caller_event
        || read(memory, 0x20291, 1) != 0
        || !matches(memory, 0x22bb4, 0x16, "ba78a4c7a736442cecfdc2d386f78f739f534681ab1dd51fadb4d7bbfffd17c9")
        || !matches(memory, 0x23e40, 0xe, "55cdc20ed2cb246c5d0e2779187c4beaa3f59e0eeb71165182b29c489495c88b")
        || !matches(memory, 0x23f78, 0x28, "c4f4dc081104bc063885f6ea0f0fbf56797c460019d4e75aab011d89a4ee077b"))
        return reject("Automatic Research shared return lacks its owned immediate service or caller");
    const auto busy = read(memory, 0x38cba, 1), paused = read(memory, 0x1c396, 1);
    const auto input = read(memory, 0x1ffd4, 2);
    if (!busy || !paused || !input) return reject("Automatic Research caller state is unowned");
    if (*busy) out.stop_before_address = 0x23fe0;
    else {
        const auto applied = memory.apply({"automatic-research-held-return-" + std::to_string(generation)
            + "-" + std::to_string(pulse) + "-" + std::to_string(caller_event), true, {{1,
            {NativeRuntimeAddressSpace::linear, std::nullopt, 0x202bc},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 1}}});
        if (!applied.accepted) return reject(applied.error);
        out.stop_before_address = *paused ? 0x23fe0U : (*input & 1U) ? 0x23f7eU : 0x23fa0U;
    }
    out.accepted = true;
    return out;
}
} // namespace deuteros_automatic_research_shared_detail

// The non-expiring delivery has already returned from the first Training
// service at $23cda. Its caller identity remains that of the button call.
[[nodiscard]] inline DeuterosAmigaAutomaticResearchSharedReturnEon
advance_deuteros_amiga_automatic_research_shared_return(
    const DeuterosAmigaAutomaticResearchReturnEon& returned,
    const DeuterosAmigaResearchTurnDeliveryEon& delivery,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    if (!delivery.accepted || delivery.original_execution_observed
        || delivery.stop_before_address != 0x23cda) {
        DeuterosAmigaAutomaticResearchSharedReturnEon out;
        out.error = "Automatic Research shared return lacks its owned non-expiring delivery";
        return out;
    }
    return deuteros_automatic_research_shared_detail::advance_deuteros_amiga_automatic_research_shared_return(
        returned, delivery.generation, delivery.pulse, delivery.caller_event, graphics, memory);
}

// The expiry draw returns to $23cd6 before Training, Research and mode
// dispatch. Preserve its own receipt through that path.
[[nodiscard]] inline DeuterosAmigaAutomaticResearchSharedReturnEon
advance_deuteros_amiga_automatic_research_shared_return(
    const DeuterosAmigaAutomaticResearchReturnEon& returned,
    const DeuterosTurnExpiryDrawEon& draw,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    if (!draw.accepted || !draw.eon_copied || draw.original_execution_observed
        || draw.stop_before_address != 0x23cd6 || draw.copied_bytes != 192) {
        DeuterosAmigaAutomaticResearchSharedReturnEon out;
        out.error = "Automatic Research shared return lacks its owned expiry draw";
        return out;
    }
    return deuteros_automatic_research_shared_detail::advance_deuteros_amiga_automatic_research_shared_return(
        returned, draw.generation, draw.pulse, draw.caller_event, graphics, memory);
}
} // namespace eon
