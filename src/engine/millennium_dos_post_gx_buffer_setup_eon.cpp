#include "engine/millennium_dos_post_gx_buffer_setup_eon.hpp"

#include "data/sha256.hpp"

namespace eon {

MillenniumDosPostGxBufferSetupResult MillenniumDosPostGxBufferSetupEon::execute(
    const std::span<const std::uint8_t> game,
    const MillenniumDosPostGxPaletteReturnCheckpoint& previous,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxBufferSetupResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!previous.generation || !previous.game_segment || !previous.eon_owned
        || previous.original_bios_observed || previous.next_call != 0xd39d
        || previous.next_target != 0x446a || previous.ds != previous.game_segment
        || previous.es != previous.game_segment || (previous.ax != 0x1001 && previous.ax != 0x1004)
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return reject("Post-GX buffer setup is detached from the admitted caller");
    const auto read = [&](const std::uint16_t offset) {
        return memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
            previous.game_segment, offset});
    };
    const auto matches = [&](const std::uint16_t address, const std::size_t length) {
        for (std::size_t i = 0; i < length; ++i) {
            const auto value = read(static_cast<std::uint16_t>(address + i));
            if (!value || *value != game[static_cast<std::size_t>(address) - 0x100U + i])
                return false;
        }
        return true;
    };
    const auto word = [&](const std::uint16_t offset) -> std::optional<std::uint16_t> {
        const auto lo = read(offset), hi = read(static_cast<std::uint16_t>(offset + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const auto mode = read(0xda05);
    if (!mode || (*mode != 1 && *mode != 4) || previous.ax != (0x1000U | *mode)
        || !matches(0xd39d, 3) || !matches(0x446a, 55))
        return reject("Post-GX buffer setup code or mode is not owned");
    const auto base_offset = word(0x010a), base_segment = word(0x010c);
    // $4479 skips the second LDS in mode 1. Mode 4 uses the second pointer.
    const auto source_offset = *mode == 1 ? base_offset : word(0x010e);
    const auto source_segment = *mode == 1 ? base_segment : word(0x0110);
    if (!base_offset || !base_segment || !source_offset || !source_segment)
        return reject("Post-GX buffer setup far pointers are not initialized");
    auto& out = result.checkpoint;
    out.generation = previous.generation;
    out.game_segment = previous.game_segment;
    out.source_offset = *source_offset;
    out.source_segment = out.ax = *source_segment;
    out.derived_segment = out.dx = static_cast<std::uint16_t>(*base_segment + 0x07d0U);
    result.effects = {"millennium-dos-post-gx-buffer-setup-" + std::to_string(out.generation)
        + "-" + std::to_string(memory.revision()),
        true, {}};
    const auto put = [&](const std::uint16_t offset, const std::uint16_t value) {
        result.effects.effects.push_back({result.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, out.game_segment, offset},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, value});
    };
    put(0x434c, out.source_offset);
    put(0x434e, out.source_segment);
    put(0x4352, out.derived_segment);
    result.accepted = true;
    return result;
}

} // namespace eon
