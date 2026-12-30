#include "engine/millennium_dos_post_gx_ega_return_eon.hpp"

#include "data/sha256.hpp"
#include "engine/millennium_dos_map_high_gx_geometry.hpp"
#include "engine/millennium_dos_base_status_gx.hpp"
#include "engine/millennium_dos_energy_gx.hpp"
#include "engine/millennium_dos_research_status_sprite_geometry.hpp"

namespace eon {

MillenniumDosPostGxEgaReturnResult MillenniumDosPostGxEgaReturnEon::execute(
    const std::span<const std::uint8_t> game, const std::span<const std::uint8_t> driver,
    const MillenniumDosPostGxEgaCopyCheckpoint& copy, const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxEgaReturnResult result;
    const auto high = copy.research_status ? millennium_dos_research_status_sprite_geometry(copy.index)
        : millennium_dos_map_or_base_status_gx_geometry(copy.index);
    const auto energy = millennium_dos_energy_gx_geometry(copy.index);
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!copy.generation || !copy.game_segment || !copy.driver_segment || !copy.eon_owned
        || copy.original_execution_observed || copy.next_instruction != 0x09fd
        || !((copy.index == 0 && copy.height == 33 && copy.planar_write_count == 7920)
            || (((copy.index >= 1 && copy.index <= 15) || copy.index == 0x6e) && copy.height == 167
                && copy.planar_write_count == 53440)
            || ((copy.index >= 40 && copy.index <= 55) && copy.height == 7
                && copy.width_bytes && copy.width_bytes <= 23 && copy.planar_write_count
                && copy.planar_write_count <= 644)
            || (energy && copy.height == energy->rows && copy.width_bytes == energy->row_bytes()
                && copy.destination_offset == energy->destination()
                && copy.planar_write_count == 4U * energy->plane_stride()
                && copy.port_write_count == 8U + 4U * copy.height)
            || (copy.research_status && high && copy.height == high->rows
                && copy.width_bytes && copy.width_bytes <= 80
                && static_cast<unsigned>(copy.destination_offset) + (copy.height - 1U) * 80U
                    + copy.width_bytes <= 65536U
                && static_cast<std::uint64_t>(copy.planar_write_count) + copy.unknown_planar_write_count
                    == 4U * copy.height * copy.width_bytes)
            || (high && !copy.research_status
                && copy.height == high->rows && copy.width_bytes == high->row_bytes()
                && copy.destination_offset == high->destination()
                && copy.planar_write_count == 4U * high->rows * high->row_bytes()))
        || ((copy.index < 40 || copy.index == 0x6e) && copy.port_write_count != 8U + 4U * copy.height) || copy.source_sha256.empty()
        || (copy.index == 0 && copy.source_sha256 != "a72878aacedc281f0f21430552168d769c0fe90b8eeb629329c92f1c9d56da48")
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || driver.size() != 4632 || to_hex(sha256(driver))
            != "ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a"
        || to_hex(sha256(game.subspan(0x5a82, 0x13)))
            != "01842f758ed7e8fab9545b226da2399310e10d2b95e124917beb06c02c684d57")
        return reject("EGA return is detached from the admitted copy or source");

    const auto read = [&](const std::uint16_t segment, const std::uint16_t offset) {
        return memory.read_byte({NativeRuntimeAddressSpace::dos_segmented, segment, offset});
    };
    // Code may be sparsely owned. Any initialized code byte must agree with
    // the admitted image before the return can be translated.
    const auto ret = read(copy.driver_segment, 0x09fd);
    if (ret && *ret != driver[0x09fd]) return reject("EGA handler return differs from source");
    for (std::uint16_t i = 0; i < 0x13; ++i) {
        const auto value = read(copy.game_segment, static_cast<std::uint16_t>(0x5b82 + i));
        if (value && *value != game[0x5a82 + i])
            return reject("EGA game return differs from source");
    }
    return execute_game_comparison(game, copy.generation, copy.game_segment, memory);
}

MillenniumDosPostGxEgaReturnResult MillenniumDosPostGxEgaReturnEon::execute_game_comparison(
    const std::span<const std::uint8_t> game, const std::uint64_t generation,
    const std::uint16_t game_segment, const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxEgaReturnResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!generation || !game_segment || game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return reject("Game comparison lacks admitted source");
    for (std::uint16_t i = 0; i < 0x13; ++i) {
        const auto value = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
            game_segment, static_cast<std::uint16_t>(0x5b82 + i)});
        if (!value || *value != game[0x5a82 + i]) return reject("Game comparison code is not owned");
    }
    const auto read = [&](std::uint16_t segment, std::uint16_t offset) {
        return memory.read_byte({NativeRuntimeAddressSpace::dos_segmented, segment, offset});
    };
    const auto word = [&](const std::uint16_t offset) -> std::optional<std::uint16_t> {
        const auto lo = read(game_segment, offset);
        const auto hi = read(game_segment, static_cast<std::uint16_t>(offset + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const auto ax = word(0x4109);
    const auto previous_low = read(game_segment, 0x55ac);
    const auto previous_high = read(game_segment, 0x55ad);
    if (!ax || previous_low.has_value() != previous_high.has_value())
        return reject("EGA return comparison requires a complete owned word or an unowned image word");
    // The exact file's initial word is zero. Direct references in the image
    // occur at the comparison and store, but indirect writes cannot be ruled
    // out. Use the initial image only as first-return Eon policy. An owned
    // value always takes precedence and a partial word is never filled in.
    constexpr std::size_t image_offset = 0x55acU - 0x100U;
    const bool from_image = !previous_low;
    const auto previous = static_cast<std::uint16_t>(from_image
        ? game[image_offset] | (static_cast<unsigned>(game[image_offset + 1U]) << 8U)
        : *previous_low | (static_cast<unsigned>(*previous_high) << 8U));
    const bool changed = *ax != previous;
    result.checkpoint = {generation, game_segment, *ax, previous,
        static_cast<std::uint16_t>(changed ? 0xd52c : 0x5b94), changed, from_image};
    result.effects = {"millennium-dos-post-gx-game-return-" + std::to_string(generation)
        + "-" + std::to_string(*ax) + "-" + std::to_string(memory.revision()), true, {}};
    // The store supersedes the initial image value when the comparison differs.
    if (changed || from_image) result.effects.effects.push_back({1,
        {NativeRuntimeAddressSpace::dos_segmented, game_segment, 0x55ac},
        MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian,
        changed ? *ax : previous});
    result.accepted = true;
    return result;
}

} // namespace eon
