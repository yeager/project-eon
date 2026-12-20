#pragma once

#include "engine/millennium_dos_planet_info_plan.hpp"
#include "engine/millennium_dos_post_gx_index_setup_eon.hpp"
#include "engine/millennium_dos_post_gx_record_render_eon.hpp"

namespace eon {

// $5b1f resolves the first planet request through the ordinary GX loader.
// The descriptor is used after $44a6 returns, at $5b44.
[[nodiscard]] inline MillenniumDosPostGxIndexSetupResult begin_millennium_dos_planet_gx(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> gx,
    const NativeRuntimeMemory& memory, const MillenniumDosPostGxSequenceCheckpoint& sequence) {
    MillenniumDosPostGxIndexSetupResult out;
    out.error = "Planet GX setup requires the owned first $843f request";
    const auto plan = plan_millennium_dos_planet_info_gx(game, gx, memory, sequence);
    if (!plan.accepted || plan.requests.empty() || plan.requests[0].index != 0x0c) return out;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(sequence.game_segment, at); };
    constexpr unsigned descriptor = 0x55b0U + 0x0cU * 6U;
    for (unsigned i = 0; i < 6; ++i)
        if (byte(static_cast<std::uint16_t>(descriptor + i)) != game[descriptor - 0x100U + i]) return out;
    if (game[descriptor - 0x100U] != 0 || game[descriptor - 0x100U + 2U] != 33
        || game[descriptor - 0x100U + 4U] != 1
        || byte(0x55ae) != 0
        || !byte(0x4109) || !byte(0x410a) || !byte(0x55ac) || !byte(0x55ad)) return out;
    out.checkpoint.generation = sequence.generation;
    out.checkpoint.game_segment = sequence.game_segment;
    out.checkpoint.index = 0x0c;
    out.checkpoint.count = 180;
    out.checkpoint.scaled_offset = 0x48;
    out.accepted = true; out.error.clear(); return out;
}

struct MillenniumDosPlanetGxDescriptorResult {
    bool accepted = false;
    std::string error;
    NativeRuntimeEffectBatch effects;
    std::uint16_t next_instruction = 0;
};

// The normal loader and renderer finish $44a6 first. $5b44..$5b4e
// selects the mode before the caller prepares the display-driver copy.
[[nodiscard]] inline MillenniumDosPlanetGxDescriptorResult resume_millennium_dos_planet_gx_descriptor(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxIndexSetupCheckpoint& index,
    const MillenniumDosPostGxRecordRenderCheckpoint& render) {
    MillenniumDosPlanetGxDescriptorResult out;
    out.error = "Planet GX descriptor requires the owned $5b3a return and index $0c";
    if (!index.generation || !index.game_segment || !index.eon_owned || index.original_execution_observed
        || index.energy_direct || index.index != 0x0c || index.count != 180 || index.scaled_offset != 0x48
        || index.next_call != 0x5b37 || index.next_target != 0x44a6
        || render.generation != index.generation || render.game_segment != index.game_segment
        || !render.eon_owned || render.original_execution_observed || render.energy_direct || render.mcga
        || render.index != 0x0c || render.next_address != 0x5b3a
        || render.width != 167 || render.height != 320 || render.plane_stride != 13360
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(index.game_segment, at); };
    for (const auto& [start, count] : {std::pair{0x5b3aU, 0x4bU}, {0x55f8U, 6U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i]) return out;
    if (byte(0x55f8) != 0 || byte(0x55fa) != 33 || byte(0x55fc) != 1
        || byte(0x55ae) != 0 || !byte(0x4109) || !byte(0x410a)
        || !byte(0x55ac) || !byte(0x55ad)
        || byte(0x4362) != 167 || byte(0x4363) != 0 || byte(0x4364) != 0x40 || byte(0x4365) != 1)
        return out;
    out.effects = {"millennium-planet-gx-descriptor-" + std::to_string(memory.revision()), true, {}};
    out.effects.effects.push_back({1, {NativeRuntimeAddressSpace::dos_segmented, index.game_segment, 0x4109},
        MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, 1});
    out.next_instruction = 0x5b4e; out.accepted = true; out.error.clear(); return out;
}

} // namespace eon
