#pragma once

#include "engine/deuteros_amiga_released_training_call_eon.hpp"

namespace eon {

// $2e4fa calls $3fbf8 once on the first pending animation frame with
// D0=$35 and D1=$0c. Model the descriptor writes, leaving PCM playback
// and Paula register delivery to the separate audio service.
[[nodiscard]] inline bool advance_deuteros_amiga_training_pending_audio(
    const DeuterosAmigaReleasedTrainingCallEon& call, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    if (!deuteros_released_training_call_valid(call)
        || !matches(memory, 0x3fbf8, 0xb8, "a2301bf08c6c1c5615368687c620f17293d3f148e19934092854762ca91507b2"))
        return false;
    const auto gate = read(memory, 0x3f752, 1);
    if (!gate) return false;
    if (*gate) return true;
    const auto flags = read(memory, 0x3f7be, 2);
    constexpr std::uint32_t descriptor = 0x3f7faU + 0x35U * 14U;
    const auto head = read(memory, descriptor, 4);
    if (!flags || !head) return false;
    auto address = descriptor;
    if (*head & 0x80000000U) {
        const auto indirect = read(memory, descriptor + 4, 4);
        if (!indirect || *indirect > 0xfffff1U) return false;
        address = *indirect;
    }
    // Successive source reads and destination writes must not alias.
    for (const auto dest : {0x3f7beU, 0x3f7deU, 0x3f7ecU}) {
        const auto size = dest == 0x3f7beU ? 2U : 14U;
        if (address < dest + size && dest < address + 14U) return false;
    }
    const auto row = memory.read_linear_range(address, 14);
    if (!row) return false;
    NativeRuntimeEffectBatch effects{"deuteros-training-pending-audio-" + std::to_string(call.generation)
        + "-" + std::to_string(call.host_event_count), true, {}};
    using W = MemoryTransferElementWidth;
    const auto add = [&effects](std::uint32_t dest, W width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, dest}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    // The memory batch admits each byte only once. The two OR operations
    // have no intervening observable consumer, so publish their final word.
    add(0x3f7be, W::word, *flags | 12U);
    for (unsigned i = 0; i < 14; ++i) add(0x3f7deU + i, W::byte, (*row)[i]);
    for (unsigned i = 0; i < 14; ++i) add(0x3f7ecU + i, W::byte, (*row)[i]);
    return memory.apply(effects).accepted;
}

} // namespace eon
