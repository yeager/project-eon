#pragma once

#include "engine/millennium_atari_bootstrap_session.hpp"
#include "engine/millennium_atari_config_consumer_session.hpp"
#include "data/sha256.hpp"

#include <limits>
#include <utility>

namespace eon {

// Eon's read-only compatibility service for the second config call. This
// admits only the resident caller, filename and helper from the Equinox disk.
// The returned handle and close result belong to Eon, not to an observed TOS.
[[nodiscard]] inline MillenniumAtariConfigConsumerResult
advance_millennium_atari_second_config_read(const MillenniumAtariBootstrapSession& bootstrap,
    MillenniumAtariConfigConsumerSession& consumer, NativeRuntimeMemory& memory) {
    using State = MillenniumAtariConfigConsumerState;
    const auto& c = consumer.checkpoint();
    if (c.state != State::gemdos_selector_61_boundary || !c.game_init_second_config_open
        || c.generation == 0 || c.last_sequence > std::numeric_limits<std::uint64_t>::max() - 3U
        || c.gemdos_trap_address != 0x2a5b4 || c.gemdos_selector != 0x3d
        || c.gemdos_open_mode != 2 || c.gemdos_filename_pointer != 0x2a634)
        return {false, "Millennium Atari second config call is unavailable"};

    const auto matches = [&memory](std::uint32_t address, std::size_t count, const char* hash) {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == hash;
    };
    if (!matches(0x2a634, 12, "75325f4d2d8631e52f548dd60f3221ff9eb140a0c013c2ab7306131a1859ef43")
        || !matches(0x2a5aa, 0x44, "a5b07aba3ae42fbba09508be482d9396e584480d5e0786fccece0f765545e056")
        || !matches(0x2aa0c, 0x2c, "eb3e58905d7b83fb818bb01402e12cae5391d997067d00e317996c48054df440"))
        return {false, "Millennium Atari second config resident code or filename changed"};

    const auto generation = c.generation;
    const auto sequence = c.last_sequence;
    auto next = consumer;
    auto next_memory = memory;
    try {
        auto result = next.observe_game_init_second_config_fopen(
            {generation, sequence + 1U, 0x2a5b4, 0x3d, 1});
        if (!result.accepted) return result;
        auto applied = next_memory.apply(next.make_gemdos_selector_61_effect_batch(
            "millennium-atari-second-config-open-" + std::to_string(sequence + 1U)));
        if (!applied.accepted) return {false, applied.error};
        result = next.execute_jsr_2a5c2();
        if (!result.accepted) return result;
        if (next.checkpoint().gemdos_63_buffer != 0x2c24a
            || next.checkpoint().gemdos_63_count != 0x7d42
            || next.checkpoint().gemdos_63_handle != 1)
            return {false, "Millennium Atari second config read frame changed"};
        applied = next_memory.apply(bootstrap.make_second_config_fread_effect_batch(
            "millennium-atari-second-config-read-" + std::to_string(sequence + 2U)));
        if (!applied.accepted) return {false, applied.error};
        result = next.observe_game_init_second_config_fread(
            {generation, sequence + 2U, 0x2a5d0, 0x3f,
                static_cast<std::int32_t>(bootstrap.second_config_payload().size())});
        if (!result.accepted) return result;
        result = next.observe_game_init_second_config_fclose(
            {generation, sequence + 3U, 0x2a5e6, 0x3e, 0});
        if (!result.accepted) return result;
        result = next.execute_game_init_second_config_rts(next_memory);
        if (!result.accepted) return result;
    } catch (const std::exception& error) {
        return {false, error.what()};
    }
    consumer = std::move(next);
    memory = std::move(next_memory);
    return {true, {}};
}

} // namespace eon
