#include "engine/millennium_dos_post_gx_caller_preparation_eon.hpp"
#include "engine/millennium_dos_energy_gx.hpp"
#include "engine/millennium_dos_research_status_sprite_geometry.hpp"

#include "data/sha256.hpp"

namespace eon {

MillenniumDosPostGxCallerPreparationResult MillenniumDosPostGxCallerPreparationEon::execute(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxRecordRenderCheckpoint& rendered,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxCallerPreparationResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (rendered.research_status)
        return reject("Research status display requires its owned selector plan");
    if (rendered.base_direct && (rendered.index == 0x7c || rendered.index == 0x7d)) {
        if (!rendered.generation || !rendered.game_segment || !rendered.eon_owned
            || rendered.original_execution_observed || rendered.energy_direct || rendered.next_address != 0x5b08
            || !rendered.decoded_segment || !rendered.planar_segment || !rendered.width || !rendered.height
            || game.size() != 54391 || to_hex(sha256(game))
                != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
            return reject("Probe sprite render is detached");
        const auto cs = rendered.game_segment;
        const auto byte = [&](std::uint16_t at) { return memory.read_dos_owned_byte(cs, at); };
        const auto word = [&](std::uint16_t at) -> std::optional<std::uint16_t> {
            const auto lo = byte(at), hi = byte(static_cast<std::uint16_t>(at + 1U));
            if (!lo || !hi) return std::nullopt;
            return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
        };
        for (const auto& [start, count] : {std::pair{0x5b04U, 0x0bU}, {0x5b4eU, 0x26U}, {0x58f8U, 0x10U}})
            for (unsigned i = 0; i < count; ++i)
                if (byte(static_cast<std::uint16_t>(start + i)) != game[start - 0x100U + i])
                    return reject("Probe sprite caller code or descriptor changed");
        const std::uint16_t descriptor = rendered.index == 0x7c ? 0x5902 : 0x5906;
        const std::uint16_t y = rendered.index == 0x7c ? 95 : 81;
        if (byte(0x55ae) != 0 || byte(0xda05) != 4 || word(0x4362) != rendered.width
            || word(0x4364) != rendered.height || rendered.width != (rendered.index == 0x7c ? 26 : 40)
            || rendered.height != 107 || word(descriptor) != 32 || word(descriptor + 2U) != y)
            return reject("Probe sprite dimensions or position are detached");
        auto& out = result.checkpoint;
        out.generation = rendered.generation; out.game_segment = cs; out.index = rendered.index; out.ax = 6;
        result.effects = {"millennium-probe-sprite-position-" + std::to_string(out.generation)
            + "-" + std::to_string(out.index) + "-" + std::to_string(memory.revision()), true, {}};
        const auto put = [&](std::uint16_t at, std::uint16_t value) {
            result.effects.effects.push_back({result.effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::word,
                NativeRuntimeByteOrder::little_endian, value});
        };
        put(0x4348, rendered.width); put(0x434a, rendered.height); put(0x435c, 32); put(0x435a, y);
        result.accepted = true; return result;
    }
    if (!rendered.generation || !rendered.game_segment || rendered.index >= 180 || !rendered.decoded_segment
        || !rendered.planar_segment || rendered.decoded_segment == rendered.planar_segment
        || !rendered.eon_owned || rendered.original_execution_observed
        || rendered.next_address != (rendered.energy_direct ? 0x5b08 : 0x5b3a)
        || (rendered.energy_direct && !millennium_dos_energy_gx_geometry(rendered.index))
        || !rendered.width || !rendered.height
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return reject("Post-GX caller preparation is detached from the admitted render");

    const auto read = [&](const std::uint16_t offset) {
        return memory.read_byte({NativeRuntimeAddressSpace::dos_segmented, rendered.game_segment, offset});
    };
    const auto word = [&](const std::uint16_t offset) -> std::optional<std::uint16_t> {
        const auto lo = read(offset), hi = read(static_cast<std::uint16_t>(offset + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | static_cast<unsigned>(*hi) << 8U);
    };
    // The branch skips the optional conversion only when the owned flag is zero.
    for (std::size_t i = 0; i < 0x4b; ++i) {
        const auto value = read(static_cast<std::uint16_t>(0x5b3aU + i));
        if (!value || *value != game[0x5b3aU - 0x100U + i])
            return reject("Post-GX caller code is not owned");
    }
    const auto flag = read(0x55ae);
    const auto descriptor = static_cast<std::uint16_t>(rendered.energy_direct
        ? (rendered.index == 0x89 ? 0x5ae9U : 0x5aedU) : 0x55b0U + rendered.index * 6U);
    const auto first = word(descriptor), second = word(descriptor + 2U);
    const auto third = rendered.energy_direct ? std::optional<std::uint16_t>{0} : word(descriptor + 4U);
    const auto width = word(0x4362), height = word(0x4364);
    if (!flag || *flag != 0 || !first || !second || !third
        || (rendered.energy_direct && (word(0x4109) != 3 || !millennium_dos_energy_gx_geometry(rendered.index)
            || *first != millennium_dos_energy_gx_geometry(rendered.index)->x
            || *second != millennium_dos_energy_gx_geometry(rendered.index)->y))
        || (rendered.index == 0 && (*first != 0 || *second != 0 || *third != 1)) || !width || *width != rendered.width
        || !height || *height != rendered.height)
        return reject("Post-GX caller table or dimensions differ from the admitted render");

    auto& out = result.checkpoint;
    out.generation = rendered.generation; out.game_segment = rendered.game_segment;
    out.index = rendered.index; out.ax = 6;
    out.energy_direct = rendered.energy_direct;
    result.effects = {"millennium-dos-post-gx-caller-" + std::to_string(out.generation)
        + "-" + std::to_string(out.index) + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](const std::uint16_t offset, const std::uint16_t value) {
        result.effects.effects.push_back({result.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, out.game_segment, offset},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, value});
    };
    if (*third) put(0x4109, *third);
    put(0x4348, *width); put(0x434a, *height);
    put(0x435c, *first); put(0x435a, *second);
    result.accepted = true;
    return result;
}

} // namespace eon
