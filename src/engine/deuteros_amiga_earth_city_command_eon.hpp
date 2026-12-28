#pragma once

#include "engine/deuteros_amiga_title_initializer_eon_compatibility_service.hpp"
#include "engine/deuteros_amiga_graphics_eon_compatibility_service.hpp"

#include <exception>
#include <utility>

namespace eon {

struct DeuterosAmigaEarthCityCommandEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaTitleInitializerEonCheckpoint checkpoint;
};

namespace deuteros_earth_city_command_detail {

// Hover changes A2's foreground pointer before $20e6a. The $12 command
// repeats the space glyph, whose eight source rows are zero. With the
// verified zero background, the foreground cannot contribute to any plane.
[[nodiscard]] inline bool repeat_space_after_hover(
    DeuterosAmigaTitleInitializerEonCheckpoint& candidate,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    const auto read = [&memory](std::uint32_t address, std::size_t count) -> std::optional<std::uint32_t> {
        const auto bytes = memory.read_linear_range(address, count);
        if (!bytes) return std::nullopt;
        std::uint32_t value = 0;
        for (auto byte : *bytes) value = (value << 8U) | byte;
        return value;
    };
    const auto matches = [&memory](std::uint32_t address, std::size_t size, std::string_view hash) {
        const auto bytes = memory.read_linear_range(address, size);
        return bytes && to_hex(sha256(*bytes)) == hash;
    };
    const auto stream_address = candidate.command_stream_address;
    if ((stream_address != 0x1d807 && stream_address != 0x1d6b7 && stream_address != 0x1d7bb)
        || candidate.command_stream_bytes != 14
        || candidate.command_stream_sha256 !=
            "1bb8a19fd070dac741690775d84b202d24ab418433b235e2a44d90f97792a869"
        || !candidate.generation || candidate.generation != graphics.generation
        || !candidate.eon_branch_only || candidate.merged_into_observed_guest_state
        || !candidate.eon_first_position_applied || candidate.eon_first_repeat_applied
        || candidate.next_command_address != stream_address + 5U || candidate.next_command_opcode != 0x12
        || candidate.stop_before_address != 0x1fa52 || candidate.unresolved_call_target != 0x1fe3c
        || graphics.display_byte_count != 0x7d00
        || graphics.display_base > 0x1000000U - graphics.display_byte_count
        || !matches(stream_address, 14, "1bb8a19fd070dac741690775d84b202d24ab418433b235e2a44d90f97792a869")
        || !matches(0x1fa4c, 12, "0da22550ca905c4aaf9cfd5ffaa182ce6b9c02873b600f82959bdaa26342a053")
        || !matches(0x1fe3c, 24, "59c2d528a565a523205ce7506fa7e1c7ba8c26a2e6a7246c28ee5b7607f8837e")
        || !matches(0x1fbe6, 0x3c, "cbddd93eb43c498079e7e2175f8f7d6178c357aa6b5241631e717f9037cff414")
        || !matches(0x1fc22, 0xe8, "462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548")
        || read(0x1f98c, 1) != 0 || read(0x1f98e, 1) != 0
        || read(0x1f974, 4) != candidate.first_position
        || read(0x1f168, 4) != graphics.display_base || read(0x1f970, 4) != 0x1f8ec
        || read(0x1f96c, 4) != 0x1f964 || read(0x1f99c, 4) != 0x1f46e
        || read(0x1f9a0, 4) != 1
        || !matches(0x1f46e, 8, "af5570f5a1810b7af78caf4bc70a660f0df51e42baf91d4de5b2328de0e83dfc")
        || !matches(0x1f8ec, 8, "af5570f5a1810b7af78caf4bc70a660f0df51e42baf91d4de5b2328de0e83dfc")
        || !memory.read_linear_range(0x1f964, 8)) return false;
    NativeRuntimeEffectBatch batch{"deuteros-earth-city-repeat-" + std::to_string(candidate.generation), true, {}};
    for (std::uint32_t column = 0; column < 8; ++column)
        for (std::uint32_t row = 0; row < 8; ++row)
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto address = static_cast<std::uint64_t>(candidate.first_position)
                    + column + row * 0x28U + plane * 0x1f40U;
                if (address < graphics.display_base
                    || address >= static_cast<std::uint64_t>(graphics.display_base) + graphics.display_byte_count
                    || !memory.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, address})) return false;
                batch.effects.push_back({batch.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::linear, std::nullopt, address},
                    MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0});
            }
    batch.effects.push_back({batch.effects.size() + 1U,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f974},
        MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, candidate.first_position + 8U});
    if (!memory.apply(batch).accepted) return false;
    candidate.eon_first_repeat_applied = true;
    candidate.first_repeat_pointer_after = candidate.first_position + 8U;
    candidate.next_command_address = stream_address + 8U;
    candidate.next_command_opcode = 0x16;
    candidate.stop_before_address = 0x1fa1c;
    candidate.unresolved_call_target = 0x1fb00;
    return true;
}
} // namespace deuteros_earth_city_command_detail

// Index 7 enters the same $20cfe initializer as the title caller. Follow
// the owned $20e6a dispatcher only as far as the existing bounded helpers
// admit. The live source remains unchanged and no original return is claimed.
[[nodiscard]] inline DeuterosAmigaEarthCityCommandEonResult
advance_deuteros_amiga_earth_city_command(
    const DeuterosAmigaTitleInitializerEonCheckpoint& prefix,
    const DeuterosAmigaTrackdiskEonCheckpoint& disk,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const NativeRuntimeMemory& active_memory, NativeRuntimeMemory& branch_memory) {
    DeuterosAmigaEarthCityCommandEonResult result;
    if (&active_memory == &branch_memory || !prefix.generation
        || prefix.generation != graphics.generation || !prefix.eon_branch_only
        || prefix.merged_into_observed_guest_state || !prefix.title_action_candidate
        || prefix.selected_selector_index != 7 || prefix.selected_selector_identity != 4
        || prefix.selected_action_target != 0x20cfe || prefix.title_action_call_executed
        || prefix.eon_command_candidate || prefix.stop_before_address != 0x20e6a
        || prefix.unresolved_call_target != 0x1fb9a) {
        result.error = "Deuteros Earth City command lacks its owned initializer prefix";
        return result;
    }
    auto next = branch_memory;
    auto candidate = prefix;
    using Service = DeuterosAmigaTitleInitializerEonCompatibilityService;
    try {
        Service::advance_first_command_candidate(candidate, disk, active_memory, next);
    } catch (const std::exception& error) {
        result.error = error.what();
        return result;
    }
    if (!Service::advance_first_mask_selection(candidate, next)
        || !Service::advance_first_position(candidate, graphics, next)) {
        result.error = "Deuteros Earth City first command prefix lacks owned state";
        return result;
    }
    // The following repeat writes display bytes. Keep its failure atomic
    // with the prefix so callers can retain the previous boundary.
    if (!(Service::advance_first_repeat(candidate, graphics, next)
            || deuteros_earth_city_command_detail::repeat_space_after_hover(candidate, graphics, next))
        || !Service::advance_second_position(candidate, graphics, next)) {
        result.error = "Deuteros Earth City display repeat lacks owned state";
        return result;
    }
    result.checkpoint = std::move(candidate);
    branch_memory = std::move(next);
    result.accepted = true;
    return result;
}

} // namespace eon
