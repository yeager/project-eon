#pragma once

#include "engine/deuteros_amiga_training_return_eon.hpp"

namespace eon {

struct DeuterosAmigaTrainingControlTextEonResult {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0;
    std::uint32_t source = 0, cursor = 0, stop_before_address = 0;
    bool eon_applied = false, original_execution_observed = false;
};

// $22 selects a control-only string. Its first terminator follows the
// foreground, background and position commands. No glyph is drawn.
[[nodiscard]] inline DeuterosAmigaTrainingControlTextEonResult
advance_deuteros_amiga_training_control_text(const DeuterosAmigaTrainingReturnEonResult& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaTrainingControlTextEonResult result;
    if (!previous.accepted || !previous.eon_applied || previous.original_execution_observed
        || !previous.selection_sequence || !graphics.generation || previous.generation != graphics.generation
        || previous.stop_before_address != 0x24292 || previous.glyph_index != 0x22
        || previous.cursor != 0x241cc || previous.cursor_words != std::array<std::uint16_t, 3>{0xfb, 0xc9, 0x29}
        || read(memory, 0x1f97c, 4) != 0x1c482 || read(memory, 0x1f98e, 1) != 0
        || read(memory, 0x1f168, 4) != graphics.display_base || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || !matches(memory, 0x1fb9a, 24, "173ecec3e880b6b6d9022567622548e25629dd23d671f6f8f9e46fe700edcbbb")
        || !matches(memory, 0x1fa00, 0x40, "d059ef11b33642b1552eea10313a2d80200339498892d9d90cfdaf0822cf998e")
        || !matches(memory, 0x1fb00, 0x3a, "617e05e145ee984b224a3e2c58bcc7dfaa0cf66b91dfff98ecda2d7aca94a660")
        || !matches(memory, 0x1f9b8, 0x1a, "d15a4fe158160fd3aee3a439755fa108a403d09bd0d92c72ce0fea3505c1f3e5")
        || !matches(memory, 0x1f9d2, 0x1a, "f488d16abd19300d49deeb62d7d4227c0bdbb1b0d40b7bc305383414f1d195d3")) {
        result.error = "Deuteros Training control text lacks its owned caller or renderer";
        return result;
    }
    struct Profile { std::uint32_t offset; std::string_view hash; };
    static constexpr std::array<Profile, 3> profiles{{
        {0x491, "2f31377774578885f46bd2c55c6efff4cee48c948c2ff03a713a2e64e1a8f4ae"},
        {0x4ce, "61e3b16d85e8feffb3389cb53fd8b61fbc7f6fb8135262362e47524f2d0e5ddc"},
        {0x4ca, "e4e4e16d65763229628f9072067bb3a6f6cd3b5cf92208c28ee8da141d859523"}}};
    const auto offset = read(memory, 0x1c4c6, 2);
    const auto profile = std::ranges::find(profiles, offset.value_or(0), &Profile::offset);
    if (profile == profiles.end() || !matches(memory, 0x1c4c6, 2, profile->hash)
        || !matches(memory, 0x1c482U + profile->offset, 8,
            "20a4b322bc120b5bb43ef0a4e6b247b780c0e4e9cee9b7890e8eb55e09214b47")) {
        result.error = "Deuteros Training control text differs from the selected language bank";
        return result;
    }
    const auto cursor = graphics.display_base + 26U * 4U * 0x28U + 7U;
    NativeRuntimeEffectBatch effects{"deuteros-training-control-text-" + std::to_string(graphics.generation)
        + "-" + std::to_string(previous.selection_sequence), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f98c},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f96c},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, 0x1f964},
        {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f970},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, 0x1f8ec},
        {4, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f974},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, cursor}}};
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = graphics.generation;
    result.selection_sequence = previous.selection_sequence;
    result.source = 0x1c482U + profile->offset;
    result.cursor = cursor;
    result.stop_before_address = 0x24298;
    result.eon_applied = result.accepted = true;
    return result;
}

} // namespace eon
