#include "engine/millennium_dos_post_gx_palette_return_eon.hpp"

#include "data/sha256.hpp"

namespace eon {

MillenniumDosPostGxPaletteReturnResult MillenniumDosPostGxPaletteReturnEon::execute(
    const std::span<const std::uint8_t> game,
    const MillenniumDosPostGxPaletteCheckpoint& palette,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxPaletteReturnResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!palette.generation || !palette.game_segment || !palette.eon_owned
        || palette.original_bios_observed
        || palette.policy != MillenniumDosPaletteBiosPolicy::eon_preserve_loop_registers
        || palette.caller_continuation != 0xd1c3 || palette.final_cx != 0
        || palette.final_si != 0x0466 || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return reject("Post-GX palette return is detached from the admitted loop");
    const auto read = [&](const std::uint16_t offset) {
        return memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
            palette.game_segment, offset});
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
    if (!mode || *mode != palette.mode || (palette.mode != 1 && palette.mode != 4)
        || !(palette.mode == 1 ? matches(0xd1af, 6) : matches(0xd1c0, 17)) || !matches(0xd397, 9)
        || !matches(0x0456, 16))
        return reject("Post-GX palette return code, table or mode is not owned");
    for (std::size_t i = 0; i < palette.writes.size(); ++i) {
        if (palette.writes[i].register_index != i
            || palette.writes[i].color_value != game[0x0456U - 0x100U + i])
            return reject("Post-GX palette return writes differ from the admitted table");
    }
    const auto final_bx = static_cast<std::uint16_t>(
        (static_cast<unsigned>(palette.writes.back().color_value) << 8U) | 16U);
    if (palette.final_bx != final_bx)
        return reject("Post-GX palette return registers differ from the Eon BIOS policy");
    auto& out = result.checkpoint;
    out.generation = palette.generation;
    out.game_segment = palette.game_segment;
    // The Eon BIOS policy preserves AX=$1000. MOV AL,[mode] replaces its
    // low byte. The mode-2 store is skipped, then the caller restores DS/ES.
    out.ax = static_cast<std::uint16_t>(0x1000U | *mode);
    out.ds = out.es = palette.game_segment;
    result.accepted = true;
    return result;
}

} // namespace eon
