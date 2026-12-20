#pragma once

#include "engine/millennium_atari_bootstrap_session.hpp"
#include "engine/millennium_atari_config_consumer_session.hpp"
#include "data/sha256.hpp"

#include <limits>
#include <optional>
#include <exception>
#include <string>
#include <utility>

namespace eon {

// A narrow Eon compatibility policy for the supplied read-only file. These
// results are virtual service results, never observations of original TOS.
struct MillenniumAtariPostConfigReadPolicyResult {
    std::uint64_t generation = 0, sequence = 0;
    std::uint32_t trap_address = 0;
    std::uint16_t selector = 0, handle = 0;
    std::int32_t result_d0 = 0;
    bool eon_policy = false, original_execution_observed = false;
};

[[nodiscard]] inline std::optional<MillenniumAtariPostConfigReadPolicyResult>
plan_millennium_atari_post_config_read_policy(const MillenniumAtariBootstrapSession& bootstrap,
    const MillenniumAtariConfigConsumerCheckpoint& consumer, const NativeRuntimeMemory& memory) {
    using State = MillenniumAtariConfigConsumerState;
    if (!consumer.generation || consumer.last_sequence == std::numeric_limits<std::uint64_t>::max()
        || consumer.game_init_post_config_caller_sha256
            != "dc2a50400e22fdbe4870f790d4f70c7446caa379dc68281a0445db4ee027fe4d") return std::nullopt;
    const auto payload = bootstrap.post_config_payload();
    if (payload.size() != 84720U || to_hex(sha256(payload))
        != "e315b0ec01f2fe429fdce101765577b893d031389c540de1fbe43eca121d53e9") return std::nullopt;
    const auto& target = bootstrap.target().bytes;
    const auto caller = memory.read_linear_range(0x77042, 22);
    if (!caller || target.size() < 0x58U
        || to_hex(sha256(*caller)) != "dc2a50400e22fdbe4870f790d4f70c7446caa379dc68281a0445db4ee027fe4d") return std::nullopt;
    if (consumer.state == State::game_init_post_config_gemdos_62_boundary) {
        // Fread overwrites the original filename address in the destination.
        const auto loaded = memory.read_linear_range(0x11e00, payload.size());
        if (!loaded || to_hex(sha256(*loaded))
            != "e315b0ec01f2fe429fdce101765577b893d031389c540de1fbe43eca121d53e9") return std::nullopt;
    } else {
        const auto filename = memory.read_linear_range(0x1d6d8, 12);
        if (!filename || to_hex(sha256(*filename))
            != "393a936fc20d9f40ecace75f74947833d28e947e3ba9a987761a7d1eb92a575b") return std::nullopt;
    }
    MillenniumAtariPostConfigReadPolicyResult result;
    result.generation = consumer.generation;
    result.sequence = consumer.last_sequence + 1U;
    result.eon_policy = true;
    if (consumer.state == State::game_init_post_config_gemdos_61_boundary
        && consumer.gemdos_trap_address == 0x77056 && consumer.gemdos_selector == 0x3d
        && consumer.gemdos_open_mode == 2 && consumer.gemdos_filename_pointer == 0x1d6d8) {
        result.trap_address = 0x77056; result.selector = 0x3d;
        result.handle = 1; result.result_d0 = 1;
    } else if (consumer.state == State::game_init_post_config_gemdos_63_boundary
        && consumer.gemdos_trap_address == 0x77074 && consumer.gemdos_selector == 0x3f
        && consumer.game_init_post_config_fread_buffer == 0x11e00
        && consumer.game_init_post_config_fread_count == 0x20000
        && consumer.game_init_post_config_fopen_result_d0 == 1
        && consumer.game_init_post_config_handle_word == 1) {
        result.trap_address = 0x77074; result.selector = 0x3f;
        result.handle = 1; result.result_d0 = static_cast<std::int32_t>(payload.size());
    } else if (consumer.state == State::game_init_post_config_gemdos_62_boundary
        && consumer.gemdos_trap_address == 0x7707c && consumer.gemdos_selector == 0x3e
        && consumer.game_init_post_config_handle_word == 1
        && consumer.game_init_post_config_fread_result_d0 == static_cast<std::int32_t>(payload.size())) {
        result.trap_address = 0x7707c; result.selector = 0x3e;
        result.handle = 1; result.result_d0 = 0;
    } else return std::nullopt;
    return result;
}

// Advance one already reached caller boundary atomically. The consumer owns
// instruction transitions; the bootstrap owns the immutable file transfer.
// Neither the final RTS nor an original TOS observation is synthesized.
[[nodiscard]] inline MillenniumAtariConfigConsumerResult
advance_millennium_atari_post_config_read_policy(const MillenniumAtariBootstrapSession& bootstrap,
    MillenniumAtariConfigConsumerSession& consumer, NativeRuntimeMemory& memory) {
    const auto policy = plan_millennium_atari_post_config_read_policy(
        bootstrap, consumer.checkpoint(), memory);
    if (!policy) return {false, "Millennium Atari post-config read policy is unavailable"};
    auto next_consumer = consumer;
    auto next_memory = memory;
    const auto result = [&]() -> MillenniumAtariConfigConsumerResult {
        switch (policy->selector) {
        case 0x3d:
            return next_consumer.observe_game_init_post_config_fopen(
                {policy->generation, policy->sequence, policy->trap_address, policy->selector, policy->result_d0});
        case 0x3f:
            return next_consumer.observe_game_init_post_config_fread(
                {policy->generation, policy->sequence, policy->trap_address, policy->selector, policy->result_d0});
        case 0x3e:
            return next_consumer.observe_game_init_post_config_fclose(
                {policy->generation, policy->sequence, policy->trap_address, policy->selector, policy->result_d0});
        default: return {false, "Unsupported Millennium Atari post-config selector"};
        }
    }();
    if (!result.accepted) return result;
    const auto id = "millennium-atari-eon-post-config-" + std::to_string(policy->generation)
        + "-" + std::to_string(policy->sequence);
    try {
        if (policy->selector == 0x3f) {
            const auto applied = next_memory.apply(bootstrap.make_post_config_fread_effect_batch(policy->result_d0, id));
            if (!applied.accepted) return {false, applied.error};
        } else if (policy->selector == 0x3e) {
            const auto applied = next_memory.apply(next_consumer.make_game_init_post_config_effect_batch(id));
            if (!applied.accepted) return {false, applied.error};
        }
    } catch (const std::exception& error) { return {false, error.what()}; }
    consumer = std::move(next_consumer);
    memory = std::move(next_memory);
    return {true, {}};
}

} // namespace eon
