#include "engine/millennium_dos_post_gx_buffer_return_eon.hpp"

#include "data/sha256.hpp"

namespace eon {

MillenniumDosPostGxBufferReturnResult MillenniumDosPostGxBufferReturnEon::execute(
    const std::span<const std::uint8_t> game,
    const MillenniumDosPostGxBufferSetupCheckpoint& previous,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxBufferReturnResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!previous.generation || !previous.game_segment || !previous.eon_owned
        || previous.original_execution_observed || previous.next_address != 0x4497
        || previous.ax != previous.source_segment || previous.dx != previous.derived_segment
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return reject("Post-GX buffer return is detached from the admitted setup");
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
    const auto offset = word(0x434c), segment = word(0x434e), derived = word(0x4352);
    const auto mode = read(0xda05);
    if (!offset || *offset != previous.source_offset || !segment || *segment != previous.source_segment
        || !derived || *derived != previous.derived_segment || !mode || (*mode != 1 && *mode != 4)
        || !matches(0x4497, 10) || !matches(0xd39d, 9))
        return reject("Post-GX buffer return code or pointer state is not owned");
    auto& out = result.checkpoint;
    out.generation = previous.generation;
    out.game_segment = previous.game_segment;
    // The local return restores DS and ES to CS. The caller then clears AX
    // before its next call.
    out.ds = out.es = out.game_segment;
    out.ax = 0;
    result.effects = {"millennium-dos-post-gx-buffer-return-" + std::to_string(out.generation)
        + "-" + std::to_string(memory.revision()),
        true, {{1, {NativeRuntimeAddressSpace::dos_segmented, out.game_segment, 0x4356},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian,
            out.game_segment}}};
    result.accepted = true;
    return result;
}

} // namespace eon
