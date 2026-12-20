#pragma once

#include "engine/deuteros_amiga_turn_countdown_expiry_eon.hpp"

namespace eon {

struct DeuterosTurnExpiryGraphicsEon {
    bool accepted = false, eon_applied = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, pulse = 0, caller_event = 0;
    std::uint32_t stop_before_address = 0, draw_value = 0, draw_detail = 0;
};

// $3fbf8 selects row zero and copies it into the fourth panel row for
// D1=$08. Admit the direct row only. The caller then loads the draw
// arguments at $23f0a and tail-jumps to the separate $41a68 service.
[[nodiscard]] inline DeuterosTurnExpiryGraphicsEon advance_deuteros_turn_expiry_graphics(
    const DeuterosTurnCountdownExpiryEon& expiry, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosTurnExpiryGraphicsEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    const auto flags = read(memory, 0x3f7be, 2), row_head = read(memory, 0x3f7fa, 4);
    const auto value = read(memory, 0x20a28, 2), detail = read(memory, 0x20a2a, 2);
    const auto row = memory.read_linear_range(0x3f7fa, 14);
    if (!expiry.accepted || !expiry.eon_applied || expiry.original_execution_observed
        || !expiry.generation || !expiry.pulse || !expiry.caller_event
        || expiry.stop_before_address != 0x3fbf8 || expiry.draw_value != 0 || expiry.draw_detail != 8
        || read(memory, 0x3f752, 1) != 0 || read(memory, 0x1c396, 1) != 0
        || !flags || !row_head || (*row_head & 0x80000000U) || !row || !value || !detail
        || !memory.read_linear_range(0x3f7ec, 14)
        || !matches(memory, 0x3fbf8, 0xb8, "a2301bf08c6c1c5615368687c620f17293d3f148e19934092854762ca91507b2")
        || !matches(memory, 0x23ef8, 0x28, "0fbed19957b7c07a8e5c4cdfd76861aaaa20aab93de41c97d26c35c52398eea2"))
        return reject("Deuteros turn expiry graphics requires its owned direct row and caller");
    NativeRuntimeEffectBatch effects{"deuteros-turn-expiry-graphics-" + std::to_string(expiry.generation)
        + "-" + std::to_string(expiry.pulse), true, {}};
    using Width = MemoryTransferElementWidth;
    effects.effects.push_back({1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x3f7be},
        Width::word, NativeRuntimeByteOrder::big_endian, *flags | 8U});
    for (std::uint32_t i = 0; i < 14; ++i)
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, 0x3f7ecU + i},
            Width::byte, NativeRuntimeByteOrder::big_endian, (*row)[i]});
    const auto applied = memory.apply(effects);
    if (!applied.accepted) return reject(applied.error);
    result.generation = expiry.generation; result.pulse = expiry.pulse; result.caller_event = expiry.caller_event;
    result.draw_value = *value; result.draw_detail = *detail; result.stop_before_address = 0x41a68;
    result.eon_applied = result.accepted = true;
    return result;
}

} // namespace eon
