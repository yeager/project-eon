#include "engine/millennium_dos_post_gx_local_return_eon.hpp"

#include "data/sha256.hpp"

namespace eon {

MillenniumDosPostGxLocalReturnResult MillenniumDosPostGxLocalReturnEon::execute(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxFinalVideoReturnCheckpoint& previous,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxLocalReturnResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!previous.generation || !previous.game_segment || !previous.driver_segment || !previous.eon_owned
        || previous.original_interrupt_observed || previous.returned_ax != 0x34
        || previous.next_address != 0xd52b || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return reject("Post-GX local return is detached from the admitted video return");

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
    const auto selected = word(0x4109), last = word(0x55ac), owner = word(0xd513);
    // The local path from the caller through the changed branch balances its
    // nested calls and saved registers before the RET at $d52b.
    if (!selected || *selected != 1 || !last || *last != 1 || !owner || *owner != previous.game_segment
        || !matches(0xd3a0, 9) || !matches(0x5b1f, 0x75) || !matches(0xd515, 0x17)
        || !matches(0xd52b, 10))
        return reject("Post-GX local caller or return path differs from the admitted image");

    const auto call_target = [&](const std::uint16_t address) {
        const auto offset = static_cast<std::size_t>(address) - 0x100U;
        const auto displacement = static_cast<unsigned>(game[offset + 1U])
            | static_cast<unsigned>(game[offset + 2U]) << 8U;
        return static_cast<std::uint16_t>(address + 3U + displacement);
    };
    if (game[0xd3a3U - 0x100U] != 0xe8 || call_target(0xd3a3) != 0x5b1f
        || game[0xd3a6U - 0x100U] != 0xe8 || call_target(0xd3a6) != 0x6178)
        return reject("Post-GX local return has an unexpected caller");

    auto& out = result.checkpoint;
    out.generation = previous.generation; out.game_segment = previous.game_segment;
    out.ax = previous.returned_ax;
    result.accepted = true;
    return result;
}

} // namespace eon
