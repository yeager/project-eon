#include "engine/millennium_dos_post_gx_palette_eon.hpp"

#include "data/sha256.hpp"

namespace eon {

MillenniumDosPostGxPaletteResult MillenniumDosPostGxPaletteEon::execute(
    const std::span<const std::uint8_t> game,
    const MillenniumDosPostGxVideoSetupCheckpoint& setup,
    const NativeRuntimeMemory& memory,
    const MillenniumDosPaletteBiosPolicy policy) {
    MillenniumDosPostGxPaletteResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (policy != MillenniumDosPaletteBiosPolicy::eon_preserve_loop_registers
        || !setup.generation || !setup.game_segment || !setup.driver_segment
        || !setup.eon_owned || setup.original_bios_observed || setup.next_interrupt != 0x0476
        || setup.bios_ax != 0x1000 || setup.bios_cx != 16
        || setup.bios_ds != setup.game_segment || setup.bios_si != 0x0457
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return reject("Post-GX palette loop is detached from the admitted video setup");
    try {
        const auto callees = parse_millennium_dos_english_game_startup_callees(game);
        const auto profile = parse_millennium_dos_english_game_startup_followups(game, callees);
        if (profile.palette_entry_address != 0x0466 || profile.palette_byte_count != 23
            || profile.palette_table_address != 0x0456 || profile.palette_initial_cx != 16
            || profile.palette_return_address != 0x047c || profile.bios_interrupt != 0x10
            || profile.bios_ax != 0x1000 || callees.other_followup_call_address != 0xd1c0
            || callees.other_followup_target_address != 0x0466
            || setup.bios_bx != static_cast<std::uint16_t>(
                static_cast<unsigned>(profile.palette_table_values[0]) << 8U))
            return reject("Post-GX palette caller differs from its admitted profile");
        const auto read = [&](const std::uint16_t offset) {
            return memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
                setup.game_segment, offset});
        };
        const auto matches = [&](const std::uint16_t address, const std::size_t length) {
            for (std::size_t i = 0; i < length; ++i) {
                const auto value = read(static_cast<std::uint16_t>(address + i));
                if (!value || *value != game[static_cast<std::size_t>(address) - 0x100U + i])
                    return false;
            }
            return true;
        };
        const auto mode = read(0xda05);
        const auto state = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
            setup.driver_segment, setup.state_address});
        if ((setup.state_address != 0x008d && setup.state_address != 0x00af)
            || !state || *state != setup.state_after || !mode || *mode != setup.mode
            || (setup.mode != 1 && setup.mode != 4)
            || !matches(setup.mode == 1 ? 0xd1ac : 0xd1c0, 8)
            || !matches(profile.palette_entry_address, profile.palette_byte_count)
            || !matches(profile.palette_table_address, profile.palette_table_values.size()))
            return reject("Post-GX palette loop code, table or mode is not owned");

        auto& out = result.checkpoint;
        out.generation = setup.generation;
        out.game_segment = setup.game_segment;
        out.mode = setup.mode;
        out.policy = policy;
        out.writes = millennium_dos_startup_ega_palette_register_writes(parse_millennium_dos_game_flow(game));
        for (std::size_t i = 0; i < out.writes.size(); ++i) {
            if (out.writes[i].register_index != i
                || out.writes[i].color_value != profile.palette_table_values[i])
                return reject("Post-GX palette profile tables disagree");
        }
        out.final_bx = static_cast<std::uint16_t>(
            (static_cast<unsigned>(out.writes.back().color_value) << 8U) | 16U);
        result.accepted = true;
        return result;
    } catch (const std::exception&) {
        return reject("Post-GX palette source is not admitted");
    }
}

} // namespace eon
