#pragma once

#include "engine/deuteros_amiga_research_team_completion_packed_eon.hpp"

namespace eon {

struct DeuterosResearchCompletionReturnEon {
    bool accepted = false, original_execution_observed = false, alternate = false, production_display_applied = false;
    std::string error;
    std::uint64_t generation = 0, pulse = 0;
    std::uint32_t stop_before_address = 0;
};

// $24e5a tail-jumps to $250cc. The non-mode-4 path clears $202c8
// and returns to $23418. Mode 4 enters a separate display service.
[[nodiscard]] inline DeuterosResearchCompletionReturnEon advance_deuteros_research_completion_return(
    const DeuterosResearchTeamPackedCompletionEon& packed, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosResearchCompletionReturnEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    const auto mode = read(memory, 0x22d34, 2);
    if (!packed.accepted || packed.original_execution_observed || !packed.generation || !packed.pulse
        || packed.stop_before_address != 0x24e5a
        || !(packed.packed_address == 0x19dfa || (packed.packed_address == 0x19dee
            && read(memory, 0x19dc6, 2) == 2) || (packed.packed_address == 0x19ded
            && (read(memory, 0x19dc6, 2) == 1 || read(memory, 0x19dc6, 2) == 2)))
        || read(memory, packed.packed_address, 1) != packed.packed_value || read(memory, 0x19dc9, 1) != 0 || !mode
        || !matches(memory, 0x24e5a, 6, "116156b633d2e76c9035058f627fe3dc1ef6bbac98a8e95ef56b834a5c28a43d")
        || !matches(memory, 0x250cc, 0x5c, "3fa9a7a859bd7aba8b3b16d6523434fdbc1597a1fdeeb65ea5ec519892a196e9"))
        return reject("Deuteros Research completion return lacks its owned caller or source");
    if (*mode != 4) {
        const auto applied = memory.apply({"deuteros-research-completion-return-" + std::to_string(packed.generation)
            + "-" + std::to_string(packed.pulse), true,
            {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x202c8}, MemoryTransferElementWidth::word,
                NativeRuntimeByteOrder::big_endian, 0}}});
        if (!applied.accepted) return reject(applied.error);
    }
    result.generation = packed.generation; result.pulse = packed.pulse; result.alternate = *mode == 4;
    result.stop_before_address = result.alternate ? 0x250e0U : 0x23418U;
    result.accepted = true;
    return result;
}

// $250e0 returns through $255f2 and $3fbf8 when the cached display
// selection changes. Completion clears the record's detail byte first.
[[nodiscard]] inline DeuterosResearchCompletionReturnEon advance_deuteros_research_completion_production_display(
    const DeuterosResearchCompletionReturnEon& returned, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    DeuterosResearchCompletionReturnEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    const auto old = read(memory, 0x250ca, 2), selector = read(memory, 0x20a12, 1);
    auto mask = read(memory, 0x3f7be, 2);
    if (!returned.accepted || returned.original_execution_observed || !returned.alternate
        || !returned.generation || !returned.pulse || returned.stop_before_address != 0x250e0
        || read(memory, 0x22d34, 2) != 4 || read(memory, 0x19d1e, 4) != 0x19dc6
        || read(memory, 0x19dc9, 1) != 0 || !old || !selector || !mask
        || read(memory, 0x3f752, 1) != 0
        || !matches(memory, 0x250cc, 0x5c, "3fa9a7a859bd7aba8b3b16d6523434fdbc1597a1fdeeb65ea5ec519892a196e9")
        || !matches(memory, 0x255f2, 0x2e, "54e6c5fe2aab7411570f6d4b3f9b2cf201593e2853a85cb3dd57ceed22d2e6d9")
        || !matches(memory, 0x3fbf8, 0xb8, "a2301bf08c6c1c5615368687c620f17293d3f148e19934092854762ca91507b2"))
        return reject("Deuteros Research production completion display is unowned");
    NativeRuntimeEffectBatch effects{"deuteros-research-completion-display-" + std::to_string(returned.generation)
        + "-" + std::to_string(returned.pulse), true, {}};
    const auto add = [&effects](std::uint32_t at, W width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, value});
    };
    const auto shadow = [&](unsigned index, unsigned bit) {
        const auto row = 0x3f7faU + index * 14U;
        const auto first = read(memory, row, 4);
        const auto source = first && (*first & 0x80000000U) ? read(memory, row + 4U, 4)
            : std::optional<std::uint32_t>{row};
        const auto bytes = source ? memory.read_linear_range(*source, 14) : std::nullopt;
        if (!first || !bytes) return false;
        *mask |= bit;
        const auto target = 0x3f7c2U + (bit == 1 ? 0U : bit == 2 ? 14U : 28U);
        for (unsigned i = 0; i < 7; ++i)
            add(target + 2U * i, W::word, (std::uint32_t{(*bytes)[2U * i]} << 8U) | (*bytes)[2U * i + 1U]);
        return true;
    };
    add(0x202c8, W::word, 0);
    if (*old != 13) {
        const auto index = *selector ? 0x36U : 13U;
        if (!shadow(index, 1) || !shadow(index + 1U, 2) || !shadow(13, 4))
            return reject("Deuteros Research production completion shadow is unowned");
        add(0x250ca, W::word, 13);
        add(0x20a13, W::byte, *selector);
        add(0x3f7be, W::word, *mask);
    }
    const auto applied = memory.apply(effects);
    if (!applied.accepted) return reject(applied.error);
    result = returned;
    result.alternate = false;
    result.production_display_applied = true;
    result.stop_before_address = 0x23418;
    return result;
}

} // namespace eon
