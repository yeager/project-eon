#pragma once

#include "engine/deuteros_amiga_callback_post_text_input_eon.hpp"

namespace eon {

struct DeuterosAmigaCallbackPostTextDispatchEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t stop_before_address = 0, target = 0, return_address = 0;
    bool fallback = false, eon_applied = false, original_execution_observed = false;
};

struct DeuterosAmigaCallbackPostTextDispatchEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaCallbackPostTextDispatchEonCheckpoint checkpoint;
};

// Model only the source-bound $223bc prefix. The indirect call itself and
// both possible callees remain outside this projection.
[[nodiscard]] inline DeuterosAmigaCallbackPostTextDispatchEonResult
advance_deuteros_amiga_callback_post_text_dispatch(
    const DeuterosAmigaCallbackPostTextInputEonCheckpoint& previous,
    NativeRuntimeMemory& memory) {
    DeuterosAmigaCallbackPostTextDispatchEonResult result;
    const auto code = memory.read_linear_range(0x223bc, 48);
    const auto pointer = memory.read_linear_range(0x222a2, 4);
    if (!previous.eon_applied || !previous.generation
        || previous.stop_before_address != 0x223bc || (previous.input_word & 3U) != 2U
        || !code || to_hex(sha256(*code)) !=
            "c262070934927dced361b0923bf0ab4c0f752af735f96af065874cd60f67908b"
        || !pointer) {
        result.error = "Deuteros post-credit dispatch lacks its owned caller, code or state";
        return result;
    }
    const auto target = (std::uint32_t{(*pointer)[0]} << 24U)
        | (std::uint32_t{(*pointer)[1]} << 16U)
        | (std::uint32_t{(*pointer)[2]} << 8U) | (*pointer)[3];
    NativeRuntimeEffectBatch effects{"deuteros-callback-post-text-dispatch-"
        + std::to_string(previous.generation), true, {{1,
            {NativeRuntimeAddressSpace::linear, std::nullopt, 0x3f77c},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 0}}};
    if (!target) {
        effects.effects.push_back({2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20a13},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0});
    }
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.checkpoint = {previous.generation, 0x223dcU, target ? target : 0x36a8cU,
        0x223deU, !target, true, false};
    result.accepted = true;
    return result;
}

} // namespace eon
