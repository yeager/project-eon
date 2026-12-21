#pragma once

#include "engine/deuteros_amiga_title_planar_loop_eon.hpp"

namespace eon {

struct DeuterosAmigaPostPlanarSelectorEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t mask_address = 0, pointer_address = 0, word_address = 0;
    std::uint16_t saved_word = 0, descriptor = 0, d0_word = 0;
    std::uint32_t stop_before_address = 0x20c26, call_target = 0x41bb4;
    bool eon_selected = false, original_execution_observed = false;
};

struct DeuterosAmigaPostPlanarSelectorEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaPostPlanarSelectorEonCheckpoint checkpoint;
};

// The mask selector returns locally. Follow the caller's owned pointer
// chain and descriptor branch, stopping before the descriptor service.
[[nodiscard]] inline DeuterosAmigaPostPlanarSelectorEonResult
advance_deuteros_amiga_post_planar_selector(
    const DeuterosAmigaTitlePlanarLoopEonCheckpoint& previous, NativeRuntimeMemory& memory,
    DeuterosAmigaInvocation invocation = DeuterosAmigaInvocation::initial) {
    DeuterosAmigaPostPlanarSelectorEonResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    const auto matches = [&memory](std::uint32_t address, std::size_t count,
                                std::string_view expected) {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == expected;
    };
    const auto read = [&memory](std::uint32_t address, std::size_t count)
        -> std::optional<std::uint32_t> {
        const auto bytes = memory.read_linear_range(address, count);
        if (!bytes) return std::nullopt;
        std::uint32_t value = 0;
        for (const auto byte : *bytes) value = (value << 8U) | byte;
        return value;
    };
    if (!previous.eon_completed || !previous.generation || previous.stop_before_address != 0x20bf4
        || previous.skipped_calls > 1 || previous.helper_calls != 7U - previous.skipped_calls
        || previous.copied_bytes != previous.helper_calls * 192U || previous.d0_word != 0x0f
        || !(previous.initial_d5_word & 0xffU)
        || previous.d5_word != static_cast<std::uint16_t>((previous.initial_d5_word & 0xff00U)
            | ((previous.initial_d5_word - 7U) & 0xffU))
        || previous.d6_word != 0xffff || previous.d7_word != 0
        || !matches(0x20bf2, 0x3a, "775b48c1f47cc092ec97e854e51c1d8b8dfc4f26aa2aa581a2d3527a13f1c25c")
        || !matches(0x1f9b8, 0x1a, "d15a4fe158160fd3aee3a439755fa108a403d09bd0d92c72ce0fea3505c1f3e5")
        || !matches(0x1f964, 8, "12a3ae445661ce5dee78d0650d33362dec29c4f82af05e7e57fb595bbbacf0ca"))
        return reject("Deuteros post-planar selector lacks its owned caller or mask");
    const auto first = read(0x222ae, 4);
    if (first != std::optional<std::uint32_t>{0x2151a})
        return reject("Deuteros post-planar selector first pointer changed");
    const auto second = read(*first, 4);
    if (second != std::optional<std::uint32_t>{0x13020})
        return reject("Deuteros post-planar selector second pointer changed");
    const auto word = read(*second, 2);
    const auto old_descriptor = invocation == DeuterosAmigaInvocation::nested_initializer ? 0xb0U : 0xbdU;
    const auto prior = read(0x417a2, 2);
    // The title's earlier selector can already have stored $b0 before
    // the Earth City click. This instruction overwrites either value.
    const bool owned_prior = prior == std::optional{old_descriptor}
        || (invocation == DeuterosAmigaInvocation::earth_city && prior == std::optional<std::uint32_t>{0xb0});
    if (word != std::optional<std::uint32_t>{1} || !owned_prior)
        return reject("Deuteros post-planar selector word or destination changed");
    const auto low = static_cast<std::uint8_t>(*word);
    const auto descriptor = static_cast<std::uint16_t>(low && !(low & 0x40U) ? 0xb0U : 0xbdU);
    NativeRuntimeEffectBatch effects{"deuteros-post-planar-selector-"
        + std::to_string(previous.generation) + deuteros_amiga_execution_suffix(invocation, memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f96c},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, 0x1f964},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x417a2},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, descriptor}}};
    auto next = memory;
    const auto applied = next.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.checkpoint.generation = previous.generation;
    result.checkpoint.mask_address = 0x1f964;
    result.checkpoint.pointer_address = *first;
    result.checkpoint.word_address = *second;
    result.checkpoint.saved_word = static_cast<std::uint16_t>(*word);
    result.checkpoint.descriptor = descriptor;
    result.checkpoint.d0_word = 0x5c;
    result.checkpoint.eon_selected = true;
    memory = std::move(next);
    result.accepted = true;
    return result;
}

} // namespace eon
