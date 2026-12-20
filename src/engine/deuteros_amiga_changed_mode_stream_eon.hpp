#pragma once

#include "engine/deuteros_amiga_training_mode_return_eon.hpp"

namespace eon {

struct DeuterosAmigaChangedModeStreamEonResult {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0;
    std::uint32_t stream_address = 0, cursor = 0, stop_before_address = 0;
    std::uint16_t blank_count = 0;
    bool eon_rendered = false, original_execution_observed = false;
};

// $20ae2 calls the $ac stream before the high-bit packed label. This
// bounded primitive admits only the two verified selected-copy streams.
namespace deuteros_changed_mode_stream_detail {
[[nodiscard]] inline DeuterosAmigaChangedModeStreamEonResult advance(
    std::uint64_t generation, std::uint64_t sequence, std::uint32_t value, std::uint32_t detail,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaChangedModeStreamEonResult result;
    const auto offset = read(memory, 0x1c5da, 2);
    const std::uint32_t stream = offset == 0x0c33 ? 0x1d0b5U : offset == 0x0d22 ? 0x1d1a4U : 0U;
    if (!generation || !sequence || generation != graphics.generation || !stream
        || (value & 0xffffff00U) != 0x80000000U || detail < 0xf0 || detail > 0xf2
        || read(memory, 0x1be88, 4) != value || read(memory, 0x1be8c, 4) != detail
        || read(memory, 0x222be, 1) != 0 || read(memory, 0x1f97c, 4) != 0x1c482
        || read(memory, 0x1f98e, 1) != 0 || read(memory, 0x1f99c, 4) != 0x1f46e
        || read(memory, 0x1f9a0, 4) != 1 || read(memory, 0x1f168, 4) != graphics.display_base
        || graphics.display_byte_count != 0x7d00
        || !matches(memory, 0x20ad2, 0x1a, "ce2e4a7ffe4e7f110b00155866713d8ce57495cc15d27e2c0a1258131ffceb9d")
        || !matches(memory, 0x1fb9a, 0x18, "173ecec3e880b6b6d9022567622548e25629dd23d671f6f8f9e46fe700edcbbb")
        || !matches(memory, 0x1fa00, 0x40, "d059ef11b33642b1552eea10313a2d80200339498892d9d90cfdaf0822cf998e")
        || !matches(memory, 0x1fb00, 0x3a, "617e05e145ee984b224a3e2c58bcc7dfaa0cf66b91dfff98ecda2d7aca94a660")
        || !matches(memory, 0x1f9b8, 0x1a, "d15a4fe158160fd3aee3a439755fa108a403d09bd0d92c72ce0fea3505c1f3e5")
        || !matches(memory, 0x1f9d2, 0x1a, "f488d16abd19300d49deeb62d7d4227c0bdbb1b0d40b7bc305383414f1d195d3")
        || !matches(memory, 0x1fe3c, 0x18, "59c2d528a565a523205ce7506fa7e1c7ba8c26a2e6a7246c28ee5b7607f8837e")
        || !matches(memory, 0x1fbe6, 8, "bf29f469ea5c1961f937bbf8e9004a581799f25a6ee64742304bf3f499de263e")
        || !matches(memory, 0x1fc22, 0xe8, "462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548")
        || !matches(memory, 0x1f46e, 8, "af5570f5a1810b7af78caf4bc70a660f0df51e42baf91d4de5b2328de0e83dfc")
        || !matches(memory, stream, 14, "0759c155d502195c74bef8b0ab33f630d38fbcd5b94fb9e5e6a63e36068d007f")) {
        result.error = "Deuteros changed mode stream lacks its owned source or cache";
        return result;
    }
    const auto row = read(memory, stream + 2U, 1), column = read(memory, stream + 1U, 1);
    const auto bg = memory.read_linear_range(0x1f8ec, 8);
    if (!row || !column || !bg || *row >= 0x31U || *column + 18U > 0x28U) {
        result.error = "Deuteros changed mode stream cursor or colour is unowned"; return result;
    }
    const auto offset_bytes = *row * 0xa0U + *column;
    const auto cursor = (graphics.display_base & 0xffff0000U)
        | ((graphics.display_base + offset_bytes) & 0xffffU);
    if (cursor != graphics.display_base + offset_bytes || offset_bytes + 7U * 0x28U + 18U > 0x1f40U) {
        result.error = "Deuteros changed mode stream exceeds its owned display"; return result;
    }
    NativeRuntimeEffectBatch effects{"deuteros-changed-mode-stream-" + std::to_string(generation)
        + "-" + std::to_string(sequence), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t v) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, v});
    };
    add(0x1f98c, MemoryTransferElementWidth::byte, 0);
    add(0x1f974, MemoryTransferElementWidth::longword, cursor);
    add(0x1f970, MemoryTransferElementWidth::longword, 0x1f8ec);
    for (std::uint32_t col = 0; col < 18; ++col)
        for (std::uint32_t y = 0; y < 8; ++y)
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto address = cursor + col + y * 0x28U + plane * 0x1f40U;
                if (!memory.read_linear_range(address, 1)) {
                    result.error = "Deuteros changed mode stream pixels are unowned"; return result;
                }
                add(address, MemoryTransferElementWidth::byte, (*bg)[plane * 2U + 1U]);
            }
    auto next = memory;
    const auto painted = next.apply(effects);
    if (!painted.accepted) { result.error = painted.error; return result; }
    const auto advanced = next.apply({effects.id + "-advance", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f974}, MemoryTransferElementWidth::longword,
        NativeRuntimeByteOrder::big_endian, cursor + 18U}}});
    if (!advanced.accepted) { result.error = advanced.error; return result; }
    const auto final = next.apply({effects.id + "-final", true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f974}, MemoryTransferElementWidth::longword,
            NativeRuntimeByteOrder::big_endian, cursor},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f96c}, MemoryTransferElementWidth::longword,
            NativeRuntimeByteOrder::big_endian, 0x1f964}}});
    if (!final.accepted) { result.error = final.error; return result; }
    memory = std::move(next);
    result.generation = generation; result.selection_sequence = sequence;
    result.stream_address = stream; result.cursor = cursor; result.blank_count = 18;
    result.stop_before_address = 0x1ff08; result.eon_rendered = result.accepted = true;
    return result;
}
} // namespace deuteros_changed_mode_stream_detail

[[nodiscard]] inline DeuterosAmigaChangedModeStreamEonResult
advance_deuteros_amiga_training_changed_mode_stream(const DeuterosAmigaTrainingModeReturnEonResult& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    if (!previous.accepted || !previous.cache_updated || previous.original_execution_observed
        || previous.stop_before_address != 0x20ae2 || deuteros_action_button_detail::read(memory, 0x1be86, 1) != 1) {
        DeuterosAmigaChangedModeStreamEonResult result;
        result.error = "Deuteros Training stream lacks its changed-mode return";
        return result;
    }
    return deuteros_changed_mode_stream_detail::advance(previous.generation, previous.selection_sequence,
        previous.value, previous.detail, graphics, memory);
}

} // namespace eon
