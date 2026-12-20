#pragma once

#include "engine/deuteros_amiga_title_clock_prefix_eon.hpp"

namespace eon {

struct DeuterosClockActiveSequenceDrawEon {
    bool accepted = false, eon_copied = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, pulse = 0;
    std::uint32_t image_index = 0, source = 0, destination = 0, stop_before_address = 0;
};

// $20364 handles the active sequence on phase 4. The phase byte has
// already been incremented at $2034c by the caller. The phase-0 path
// uses the independent $202bc word and is deliberately excluded.
[[nodiscard]] inline DeuterosClockActiveSequenceDrawEon advance_deuteros_clock_active_sequence_draw(
    std::uint64_t generation, std::uint64_t pulse, const DeuterosAmigaTitleVblankCounterEonResult& counter,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosClockActiveSequenceDrawEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    const auto phase = read(memory, 0x202ba, 1), active = read(memory, 0x1c396, 1);
    if (!generation || !pulse || !counter.accepted || read(memory, 0x20284, 4) != counter.after
        || !phase || (*phase & 7U) != 4U || !active || !*active
        || graphics.generation != generation || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || read(memory, 0x410d8, 4) != graphics.display_base || read(memory, 0x42086, 4) != 0x22748
        || read(memory, 0x20a3a, 2) != 0x330
        || !matches(memory, 0x20364, 0x40, "7cf40e26aaab40a730ddbabb7a6ce54dd1720fa58e8b34407ed0ffef101d161b")
        || !matches(memory, 0x41a68, 0x56, "4a5f97b6de4b66f79ed2cbb2d74d052c215813b5cf4ffb9c9119d4e29d9052d8")
        || !matches(memory, 0x41b24, 0x2a, "617f61c21c0657b6b8bccc2df9bbeee455f12a049831624f42e69c5cfbe722ec"))
        return reject("Deuteros active clock sequence lacks its owned phase, caller or display");
    const auto frame = (*phase & 0x3fU) >> 3U;
    const auto index = 81U + frame;
    constexpr std::string_view hashes[] = {
        "d93848f76663d25c22029850bb5862328af3e05696ef3cf91b77ddaed52bc81b",
        "46363103988a18298d2136b314fde01aa24efcef0c26ce53b756679bb1dfbbf1",
        "80aedb78eb9dbae60d11a21cbb2975c1a56f746d886c71ff6d3aede69af18e80",
        "46363103988a18298d2136b314fde01aa24efcef0c26ce53b756679bb1dfbbf1",
        "d93848f76663d25c22029850bb5862328af3e05696ef3cf91b77ddaed52bc81b",
        "46363103988a18298d2136b314fde01aa24efcef0c26ce53b756679bb1dfbbf1",
        "80aedb78eb9dbae60d11a21cbb2975c1a56f746d886c71ff6d3aede69af18e80",
        "46363103988a18298d2136b314fde01aa24efcef0c26ce53b756679bb1dfbbf1"};
    const auto source = 0x422faU + 0x22748U + 4U + (index / 9U) * 0x700U + (index % 9U) * 12U;
    const auto destination = graphics.display_base + 3U + 0x30U * 0x28U;
    std::vector<std::uint8_t> pixels;
    for (unsigned row = 0; row < 16; ++row) {
        const auto bytes = memory.read_linear_range(source + row * 0x70U, 12);
        if (!bytes) return reject("Deuteros active clock sequence image is unowned");
        pixels.insert(pixels.end(), bytes->begin(), bytes->end());
    }
    const auto actual_hash = to_hex(sha256(pixels));
    if (actual_hash != hashes[frame])
        return reject("Deuteros active clock sequence image differs at frame " + std::to_string(frame)
            + ": " + actual_hash);
    NativeRuntimeEffectBatch effects{"deuteros-clock-active-sequence-" + std::to_string(generation)
        + "-" + std::to_string(pulse), true, {}};
    for (unsigned row = 0; row < 16; ++row)
        for (unsigned column = 0; column < 3; ++column)
            for (unsigned plane = 0; plane < 4; ++plane) {
                const auto address = destination + row * 0x28U + column + plane * 0x1f40U;
                if (!memory.read_linear_range(address, 1)) return reject("Deuteros active clock sequence destination is unowned");
                effects.effects.push_back({effects.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::linear, std::nullopt, address}, MemoryTransferElementWidth::byte,
                    NativeRuntimeByteOrder::big_endian, pixels[row * 12U + column * 4U + plane]});
            }
    const auto applied = memory.apply(effects);
    if (!applied.accepted) return reject(applied.error);
    result.generation = generation; result.pulse = pulse; result.image_index = index;
    result.source = source; result.destination = destination; result.stop_before_address = 0x203a4;
    result.eon_copied = result.accepted = true;
    return result;
}

} // namespace eon
