#pragma once

#include "engine/deuteros_amiga_language_prompt_eon.hpp"

namespace eon {

struct DeuterosAmigaLanguageInputEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t stop_before_address = 0x389ba;
    std::uint64_t flushed_bytes = 0;
    std::uint64_t consumed_bytes = 0;
    std::optional<std::uint16_t> selected_word;
    bool original_input_observed = false;
};

struct DeuterosAmigaLanguageInputEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaLanguageInputEonCheckpoint checkpoint;
};

// Both calls enter the same hash-bound local queue helper. These transitions
// consume only bytes already placed in Eon's queue by the input device.
[[nodiscard]] inline DeuterosAmigaLanguageInputEonResult
advance_deuteros_amiga_language_input(
    const DeuterosAmigaLanguagePromptEonCheckpoint& prompt,
    const std::optional<DeuterosAmigaLanguageInputEonCheckpoint>& previous,
    NativeRuntimeMemory& memory) {
    DeuterosAmigaLanguageInputEonResult result;
    const auto reject = [&result](const char* error) {
        result.error = error;
        return result;
    };
    const auto matches = [&memory](std::uint32_t address, std::size_t count,
                                std::string_view expected) {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == expected;
    };
    const auto selector = memory.read_linear_range(0x12fd8, 2);
    if (!prompt.generation || !prompt.eon_render_completed || prompt.original_key_observed
        || prompt.language_selected || prompt.stop_before_address != 0x389b0
        || !selector || (*selector)[0] || (*selector)[1]
        || !matches(0x389a6, 0x3c,
            "6444e5bb6191a9050f24dbb807bed67bb1952fcca1300b59aaefab8cab5d81b4")
        || !matches(0x1f238, 34,
            "9c0ffcff9d88feedca2b8079b14f5a32fb51dac94bee60e1c477c746e7c6c4f0"))
        return reject("Deuteros language input lacks the owned prompt or queue code");
    if (previous && (previous->generation != prompt.generation
        || previous->stop_before_address != 0x389ba || previous->selected_word))
        return reject("Deuteros language input is outside the waiting boundary");

    auto next = memory;
    auto checkpoint = previous.value_or(DeuterosAmigaLanguageInputEonCheckpoint{});
    checkpoint.generation = prompt.generation;
    // At $389b0 the original discards bytes until the queue is empty.
    // At $389ba it consumes one byte, repeating on values outside 1..3.
    for (unsigned attempt = 0; attempt < (previous ? 1U : 21U); ++attempt) {
        const auto count = next.read_linear_range(0x1eed6, 2);
        if (!count) return reject("Deuteros language input queue count is unowned");
        const auto pending = static_cast<std::uint16_t>(
            (std::uint16_t{(*count)[0]} << 8U) | (*count)[1]);
        if (pending > 20) return reject("Deuteros language input queue count is invalid");
        if (!pending) {
            if (!previous) break;
            result.checkpoint = checkpoint;
            result.accepted = true;
            return result;
        }
        const auto queue = next.read_linear_range(0x1eec0, 21);
        if (!queue) return reject("Deuteros language input queue bytes are unowned");
        NativeRuntimeEffectBatch effects{"deuteros-language-queue-"
            + std::to_string(prompt.generation) + "-"
            + std::to_string(checkpoint.flushed_bytes + checkpoint.consumed_bytes), true, {}};
        for (std::uint32_t i = 0; i < 20; ++i)
            effects.effects.push_back({i + 1U,
                {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1eec0U + i},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian,
                (*queue)[i + 1U]});
        effects.effects.push_back({21,
            {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1eed6},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian,
            static_cast<std::uint16_t>(pending - 1U)});
        const auto applied = next.apply(effects);
        if (!applied.accepted) return reject("Deuteros language input queue update rejected");
        if (!previous) { ++checkpoint.flushed_bytes; continue; }
        ++checkpoint.consumed_bytes;
        if (const auto word = evaluate_deuteros_amiga_title_selector_digit(next, (*queue)[0])) {
            NativeRuntimeEffectBatch selection{"deuteros-language-selector-"
                + std::to_string(prompt.generation), true, {{
                    1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x12fd8},
                    MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, *word}}};
            if (!next.apply(selection).accepted)
                return reject("Deuteros language selector store rejected");
            checkpoint.selected_word = *word;
            checkpoint.stop_before_address = 0x389da;
        }
    }
    memory = std::move(next);
    result.checkpoint = checkpoint;
    result.accepted = true;
    return result;
}

} // namespace eon
