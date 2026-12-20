#include "engine/millennium_dos_post_gx_changed_dispatch_eon.hpp"

#include "data/sha256.hpp"

namespace eon {

MillenniumDosPostGxChangedDispatchResult MillenniumDosPostGxChangedDispatchEon::execute(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxEgaReturnCheckpoint& previous,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxChangedDispatchResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!previous.generation || !previous.game_segment || !previous.eon_owned
        || previous.original_execution_observed || !previous.value_changed
        || previous.next_instruction != 0xd52c || (previous.ax != 1 && previous.ax != 2 && previous.ax != 3)
        || previous.previous_value == previous.ax
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return reject("Post-GX changed dispatch is detached from the admitted return");

    const auto read = [&](const std::uint16_t offset) {
        return memory.read_byte({NativeRuntimeAddressSpace::dos_segmented, previous.game_segment, offset});
    };
    const auto word = [&](const std::uint16_t offset) -> std::optional<std::uint16_t> {
        const auto lo = read(offset), hi = read(static_cast<std::uint16_t>(offset + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | static_cast<unsigned>(*hi) << 8U);
    };
    const auto matches = [&](const std::uint16_t address, const std::size_t length) {
        for (std::size_t i = 0; i < length; ++i) {
            const auto value = read(static_cast<std::uint16_t>(address + i));
            if (!value || *value != game[static_cast<std::size_t>(address) - 0x100U + i])
                return false;
        }
        return true;
    };
    const auto selected = word(0x4109), last = word(0x55ac);
    const auto mode = read(0xda05);
    if (!selected || *selected != previous.ax || !last || *last != previous.ax || !mode || (*mode != 1 && *mode != 4)
        || !matches(0xd52c, 9) || !matches(0xd515, 6)
        || (previous.ax != 1 && !matches(0xd535, 0x0a))
        || (previous.ax == 2 && !matches(0xd539, 0x37)))
        return reject("Post-GX changed dispatch code or state is not owned");

    // Both branches call $d515 first. Value 3 saves AX for the
    // subsequent table selection, while value 1 enters directly.
    auto& out = result.checkpoint;
    out.generation = previous.generation; out.game_segment = previous.game_segment;
    out.prior_ax = previous.ax; out.ax = 0x21;
    result.accepted = true;
    return result;
}

} // namespace eon
