#pragma once

#include "engine/millennium_atari_config_consumer_session.hpp"
#include "engine/native_runtime_memory.hpp"

namespace eon {

// The caller must own the current A7. The return address is read from
// native memory and never supplied as a guessed continuation.
[[nodiscard]] inline std::optional<MillenniumAtariGameInitSecondConfigRtsObservation>
plan_millennium_atari_post_config_rts_policy(const MillenniumAtariConfigConsumerCheckpoint& c,
    const NativeRuntimeMemory& memory, std::uint32_t owned_a7, std::uint64_t sequence) {
    using State = MillenniumAtariConfigConsumerState;
    if (c.state != State::game_init_post_config_rts_boundary || !c.generation
        || sequence <= c.last_sequence || c.game_init_post_config_rts_address != 0x770b6
        || c.game_init_post_config_fclose_return_sha256 !=
            "aa177208872c4125af13601feb4566003e5fb01c851c44f8b7f4904fb5f52b52"
        || c.game_init_config_final_rts_stack_address > 0xfffff7U
        || owned_a7 != c.game_init_config_final_rts_stack_address + 4U
        || owned_a7 > 0xfffffbU || (owned_a7 & 1U))
        return std::nullopt;
    const auto opcode = memory.read_linear_range(0x770b6, 2);
    const auto stack = memory.read_linear_range(owned_a7, 4);
    if (!opcode || (*opcode)[0] != 0x4e || (*opcode)[1] != 0x75 || !stack)
        return std::nullopt;
    const auto pc = (static_cast<std::uint32_t>((*stack)[0]) << 24U)
        | (static_cast<std::uint32_t>((*stack)[1]) << 16U)
        | (static_cast<std::uint32_t>((*stack)[2]) << 8U) | (*stack)[3];
    if (!pc || pc > 0xffffffU || (pc & 1U))
        return std::nullopt;
    return MillenniumAtariGameInitSecondConfigRtsObservation{
        c.generation, sequence, 0x770b6, owned_a7, pc};
}

[[nodiscard]] inline MillenniumAtariConfigConsumerResult
advance_millennium_atari_post_config_rts_policy(MillenniumAtariConfigConsumerSession& consumer,
    const NativeRuntimeMemory& memory, std::uint32_t owned_a7, std::uint64_t sequence) {
    const auto plan = plan_millennium_atari_post_config_rts_policy(
        consumer.checkpoint(), memory, owned_a7, sequence);
    if (!plan) return {false, "Post-config RTS lacks owned code, caller or stack"};
    return consumer.observe_game_init_post_config_rts(*plan);
}

} // namespace eon
