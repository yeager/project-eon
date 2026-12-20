#pragma once

#include "engine/deuteros_amiga_news_bulletins_eon.hpp"

namespace eon {

struct DeuterosAmigaNewsBulletinsDrawEonResult {
    bool accepted = false;
    std::string error;
    std::uint64_t selection_sequence = 0;
    std::uint32_t source = 0, destination = 0, copied_bytes = 0, stop_before_address = 0;
    bool eon_copied = false, original_execution_observed = false;
};

// $41a68 copies a 3-byte by 16-row, four-plane image. Its RTS consumes
// the $39632 caller frame through the two intervening tail jumps.
[[nodiscard]] inline DeuterosAmigaNewsBulletinsDrawEonResult
advance_deuteros_amiga_news_bulletins_draw(
    const DeuterosAmigaNewsBulletinsActionEonResult& action,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaNewsBulletinsDrawEonResult result;
    if (!action.accepted || !action.eon_applied || action.original_execution_observed
        || !action.selection_sequence || action.stop_before_address != 0x41a68
        || action.draw_value != 0x35 || action.draw_detail != 0x330
        || !graphics.generation || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + graphics.display_byte_count > 0x1000000U
        || read(memory, 0x410d8, 4) != graphics.display_base
        || read(memory, 0x42086, 4) != 0x22748
        || read(memory, 0x20a28, 2) != action.draw_value || read(memory, 0x20a2a, 2) != action.draw_detail
        || !matches(memory, 0x20a14, 32, "972b54c64d95b17049337ffb96e7a5c98b32f332e4b8e29d59ef6f83578591bb")
        || !matches(memory, 0x41a68, 0x56, "4a5f97b6de4b66f79ed2cbb2d74d052c215813b5cf4ffb9c9119d4e29d9052d8")
        || !matches(memory, 0x41b24, 0x2a, "617f61c21c0657b6b8bccc2df9bbeee455f12a049831624f42e69c5cfbe722ec")) {
        result.error = "Deuteros News Bulletins draw lacks its owned caller, source or display";
        return result;
    }
    const auto source = 0x422faU + 0x22748U + 4U
        + (action.draw_value / 9U) * 0x700U + (action.draw_value % 9U) * 12U;
    const auto offset = (action.draw_detail >> 8U) + (action.draw_detail & 0xffU) * 0x28U;
    if (offset + 15U * 0x28U + 3U > 0x1f40U) {
        result.error = "Deuteros News Bulletins draw exceeds the display";
        return result;
    }
    const auto destination = graphics.display_base + offset;
    std::vector<std::uint8_t> pixels;
    pixels.reserve(192);
    for (std::uint32_t row = 0; row < 16; ++row) {
        const auto bytes = memory.read_linear_range(source + row * 0x70U, 12);
        if (!bytes) { result.error = "Deuteros News Bulletins image is unowned"; return result; }
        pixels.insert(pixels.end(), bytes->begin(), bytes->end());
    }
    if (to_hex(sha256(pixels)) != "7789d8047de2a8aa36d670c81460e25ad0ff50ba2adb0f7cc003235abf5a216a") {
        result.error = "Deuteros News Bulletins image differs from its source";
        return result;
    }
    NativeRuntimeEffectBatch effects{"deuteros-news-bulletins-draw-"
        + std::to_string(graphics.generation) + "-" + std::to_string(action.selection_sequence)
        + "-" + std::to_string(memory.revision()), true, {}};
    for (std::uint32_t row = 0; row < 16; ++row)
        for (std::uint32_t column = 0; column < 3; ++column)
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto address = destination + row * 0x28U + column + plane * 0x1f40U;
                if (!memory.read_linear_range(address, 1)) {
                    result.error = "Deuteros News Bulletins draw destination is unowned";
                    return result;
                }
                effects.effects.push_back({effects.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::linear, std::nullopt, address},
                    MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian,
                    pixels[row * 12U + column * 4U + plane]});
            }
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.selection_sequence = action.selection_sequence;
    result.source = source; result.destination = destination; result.copied_bytes = 192;
    result.stop_before_address = 0x39638;
    result.eon_copied = true; result.accepted = true;
    return result;
}

} // namespace eon
