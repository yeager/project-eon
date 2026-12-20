#include "engine/millennium_dos_post_gx_video_setup_eon.hpp"

#include "data/millennium_dos_video_driver.hpp"
#include "data/sha256.hpp"

namespace eon {

MillenniumDosPostGxVideoSetupResult MillenniumDosPostGxVideoSetupEon::execute(
    const std::span<const std::uint8_t> game,
    const std::span<const std::uint8_t> driver_bytes,
    const MillenniumDosVideoDriverEonCheckpoint& driver,
    const MillenniumDosPostGxModeCheckpoint& mode,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxVideoSetupResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!mode.generation || !mode.game_segment || !mode.eon_owned
        || mode.original_bios_observed || mode.original_private_interrupt_observed
        || !((mode.mode == 4 && mode.boundary == MillenniumDosPostGxModeBoundary::video_setup_private_call
                && mode.next_call == 0xd1bd && mode.ax == 4)
            || (mode.mode == 1 && mode.mcga_eon_caller_return == 0xd394
                && mode.mcga_eon_bios_returned && mode.next_call == 0x10de
                && mode.next_target == 0x48f5))
        || (mode.mode == 4 && (mode.next_target != 0x0124
            || mode.es != mode.game_segment || mode.bx != 0xd19f))
        || !driver.load_segment || !driver.exact_leaf_hash_admitted || !driver.driver_bytes_loaded
        || !driver.eon_owned_vector_installed || driver.interrupt_number != 0x91
        || driver.vector_segment != driver.load_segment || driver.vector_offset != 0
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return reject("Post-GX video setup is detached from the admitted mode check");

    try {
        const auto profile = parse_millennium_dos_video_driver(driver_bytes, driver.driver_kind);
        const auto read = [&](const std::uint16_t segment, const std::uint16_t offset) {
            return memory.read_byte({NativeRuntimeAddressSpace::dos_segmented, segment, offset});
        };
        const auto game_matches = [&](const std::uint16_t address, const std::size_t length) {
            for (std::size_t i = 0; i < length; ++i) {
                const auto value = read(mode.game_segment, static_cast<std::uint16_t>(address + i));
                if (!value || *value != game[static_cast<std::size_t>(address) - 0x100U + i])
                    return false;
            }
            return true;
        };
        const bool ega = driver.driver_kind == MillenniumDosVideoDriverKind::ega640;
        if (mode.mode == 1 && ega)
            return reject("MCGA video setup requires the admitted MCGA driver");
        const std::size_t leaf_size = ega ? 17U : 11U;
        if (profile.function_four_address != (ega ? 0x0c17 : 0x0815)
            || profile.function_four_state_address != (ega ? 0x008d : 0x00af)
            || !(mode.mode == 1 ? game_matches(0xd1a1, 20) : game_matches(0xd1b5, 14))
            || !game_matches(0x0124, 13)
            || !game_matches(0x0466, 23) || !game_matches(0x0456, 16))
            return reject("Post-GX video setup caller or palette differs from the admitted image");
        const auto mode_byte = read(mode.game_segment, 0xda05);
        const auto record = read(mode.game_segment, 0xd19f);
        const auto state = read(driver.load_segment, profile.function_four_state_address);
        if (!mode_byte || *mode_byte != mode.mode || !record || !state)
            return reject("Post-GX video setup requires the owned mode, record and driver state");
        const auto ivt_lo = read(0, 0x244), ivt_hi = read(0, 0x245);
        const auto seg_lo = read(0, 0x246), seg_hi = read(0, 0x247);
        if (!ivt_lo || !ivt_hi || *ivt_lo || *ivt_hi || !seg_lo || !seg_hi
            || (*seg_lo | (static_cast<unsigned>(*seg_hi) << 8U)) != driver.load_segment)
            return reject("Post-GX video setup requires the owned private vector");
        for (std::size_t i = 0; i < leaf_size; ++i) {
            const auto value = read(driver.load_segment,
                static_cast<std::uint16_t>(profile.function_four_address + i));
            if (!value || *value != driver_bytes[profile.function_four_address + i])
                return reject("Post-GX video setup driver leaf differs from its admitted image");
        }
        auto& out = result.checkpoint;
        out.generation = mode.generation;
        out.mode = mode.mode;
        out.game_segment = mode.game_segment;
        out.driver_segment = driver.load_segment;
        out.state_address = profile.function_four_state_address;
        out.record_byte = *record;
        out.state_before = *state;
        const auto bits = static_cast<std::uint8_t>(*record & profile.function_four_input_mask);
        out.state_after = ega ? static_cast<std::uint8_t>(bits << 3U) : bits;
        out.return_ax = ega ? static_cast<std::uint16_t>(*state >> 3U) : *state;
        // The wrapper returns to the mode-specific palette call. The palette routine sets DS=CS,
        // SI=$0456, CX=16 and BL=0, then loads the first palette value into BH.
        out.bios_ds = mode.game_segment;
        out.bios_bx = static_cast<std::uint16_t>(
            static_cast<unsigned>(game[0x0456U - 0x100U]) << 8U);
        result.effects = {"millennium-dos-post-gx-video-setup-" + std::to_string(mode.generation)
            + "-" + std::to_string(memory.revision()),
            true, {{1, {NativeRuntimeAddressSpace::dos_segmented, driver.load_segment, out.state_address},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, out.state_after}}};
        result.accepted = true;
        return result;
    } catch (const std::exception&) {
        return reject("Post-GX video setup driver is not admitted");
    }
}

} // namespace eon
