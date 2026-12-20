#pragma once

#include "engine/deuteros_amiga_training_conditional_eon.hpp"

namespace eon {

struct DeuterosAmigaTrainingBlitEonResult {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0;
    std::uint32_t source = 0, destination = 0, copied_bytes = 0, stop_before_address = 0;
    bool eon_copied = false, original_execution_observed = false;
};

// The tail target $2d580 copies 22 bytes per row across 78 rows and
// four planes from the offscreen buffer into the display.
[[nodiscard]] inline DeuterosAmigaTrainingBlitEonResult
advance_deuteros_amiga_training_blit(const DeuterosAmigaTrainingConditionalEonResult& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaTrainingBlitEonResult result;
    if (!previous.accepted || !previous.eon_resolved || previous.original_execution_observed
        || !previous.selection_sequence || !graphics.generation || previous.generation != graphics.generation
        || previous.stop_before_address != 0x2e55e || previous.tail_target != 0x2d580
        || previous.skipped_calls != 3 || previous.conditions != std::array<std::uint16_t, 3>{}
        || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || read(memory, 0x1f168, 4) != graphics.display_base
        || !matches(memory, 0x2e55e, 6, "c4efbe32e72abc3b7b2036bf31d99dbdb1722f858af7539745f011deeef35d1b")
        || !matches(memory, 0x2d580, 0x42, "9de158cebcc92555d89d86e05ac3dae9d0396a5f2912df2f1cf11f4edbad0940")) {
        result.error = "Deuteros Training blit lacks its owned tail caller or display";
        return result;
    }
    constexpr std::uint32_t source = 0x256c0;
    const auto destination = graphics.display_base + 0xe98U;
    std::vector<std::uint8_t> pixels;
    pixels.reserve(6864);
    for (std::uint32_t plane = 0; plane < 4; ++plane)
        for (std::uint32_t row = 0; row < 78; ++row) {
            const auto bytes = memory.read_linear_range(source + plane * 0x1a40U + row * 0x38U, 22);
            if (!bytes) { result.error = "Deuteros Training blit source is unowned"; return result; }
            pixels.insert(pixels.end(), bytes->begin(), bytes->end());
        }
    if (to_hex(sha256(pixels)) != "aeef15824609e36e62b3f82c7eb7addc1afb43e17a47c18fa835ca78e3ad6c3a") {
        result.error = "Deuteros Training blit source differs from the admitted offscreen view";
        return result;
    }
    // The source is captured before publishing the copy. Overlap is outside
    // this bounded implementation's admitted display geometry.
    const auto source_end = source + 4U * 0x1a40U;
    if (graphics.display_base < source_end && graphics.display_base + 0x7d00U > source) {
        result.error = "Deuteros Training blit overlaps its offscreen buffer";
        return result;
    }
    NativeRuntimeEffectBatch effects{"deuteros-training-blit-" + std::to_string(graphics.generation)
        + "-" + std::to_string(previous.selection_sequence), true, {}};
    effects.effects.reserve(pixels.size());
    std::size_t cursor = 0;
    for (std::uint32_t plane = 0; plane < 4; ++plane)
        for (std::uint32_t row = 0; row < 78; ++row)
            for (std::uint32_t col = 0; col < 22; ++col)
                effects.effects.push_back({effects.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::linear, std::nullopt,
                        destination + plane * 0x1f40U + row * 0x28U + col},
                    MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, pixels[cursor++]});
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = graphics.generation;
    result.selection_sequence = previous.selection_sequence;
    result.source = source; result.destination = destination; result.copied_bytes = 6864;
    result.stop_before_address = 0x2d5c0;
    result.eon_copied = result.accepted = true;
    return result;
}

} // namespace eon
