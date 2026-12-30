#pragma once

#include "engine/deuteros_amiga_post_timer_empty_bitmap_graphics_eon.hpp"
#include "engine/deuteros_amiga_graphics_eon_compatibility_service.hpp"

namespace eon {

struct DeuterosPostTimerEmptyBitmapDrawEon {
    bool accepted = false, eon_copied = false, original_execution_observed = false;
    std::string error;
    std::uint32_t index = 0, source = 0, destination = 0, copied_bytes = 0, stop_before_address = 0;
};

// $41a68 selects a 3-byte, 16-row, four-plane image. The $23ef8
// tail jump leaves the $3648e JSR return at $36494 on the stack.
[[nodiscard]] inline DeuterosPostTimerEmptyBitmapDrawEon draw_deuteros_post_timer_empty_bitmap_image(
    const DeuterosPostTimerEmptyBitmapGraphicsEon& call,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosPostTimerEmptyBitmapDrawEon out;
    const auto reject = [&out](std::string error) { out.error = std::move(error); return out; };
    if (!call.accepted || call.index >= 9 || call.stop_before_address != 0x41a68
        || !graphics.generation || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || read(memory, 0x38cb8, 2) != call.index
        || read(memory, 0x410d8, 4) != graphics.display_base
        || read(memory, 0x42086, 4) != 0x22748
        || read(memory, 0x20a28, 2) != call.draw_value
        || read(memory, 0x20a2a, 2) != call.draw_detail
        || !matches(memory, 0x23ef8, 0x28, "0fbed19957b7c07a8e5c4cdfd76861aaaa20aab93de41c97d26c35c52398eea2")
        || !matches(memory, 0x41a68, 0x56, "4a5f97b6de4b66f79ed2cbb2d74d052c215813b5cf4ffb9c9119d4e29d9052d8")
        || !matches(memory, 0x41b24, 0x2a, "617f61c21c0657b6b8bccc2df9bbeee455f12a049831624f42e69c5cfbe722ec"))
        return reject("Deuteros post-timer image lacks its owned caller, source or display");
    const auto value = call.draw_value & 0xffU;
    const auto offset = (call.draw_detail >> 8U) + (call.draw_detail & 0xffU) * 0x28U;
    if (offset + 15U * 0x28U + 3U > 0x1f40U)
        return reject("Deuteros post-timer image exceeds the display");
    const auto source = 0x422faU + 0x22748U + 4U + (value / 9U) * 0x700U + (value % 9U) * 12U;
    const auto destination = graphics.display_base + offset;
    std::vector<std::uint8_t> pixels;
    pixels.reserve(192);
    for (std::uint32_t row = 0; row < 16; ++row) {
        const auto bytes = memory.read_linear_range(source + row * 0x70U, 12);
        if (!bytes) return reject("Deuteros post-timer image source is unowned");
        pixels.insert(pixels.end(), bytes->begin(), bytes->end());
    }
    // The independently identified timer image has a known source hash.
    // Other indices still require identification before this path admits them.
    if (value != 0x35 || to_hex(sha256(pixels)) != "7789d8047de2a8aa36d670c81460e25ad0ff50ba2adb0f7cc003235abf5a216a")
        return reject("Deuteros post-timer image is not identified");
    NativeRuntimeEffectBatch effects{"deuteros-post-timer-image-" + std::to_string(memory.revision()), true, {}};
    for (std::uint32_t row = 0; row < 16; ++row)
        for (std::uint32_t column = 0; column < 3; ++column)
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto address = destination + row * 0x28U + column + plane * 0x1f40U;
                if (!memory.read_linear_range(address, 1)) return reject("Deuteros post-timer image destination is unowned");
                effects.effects.push_back({effects.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::linear, std::nullopt, address}, MemoryTransferElementWidth::byte,
                    NativeRuntimeByteOrder::big_endian, pixels[row * 12U + column * 4U + plane]});
            }
    const auto applied = memory.apply(effects);
    if (!applied.accepted) return reject(applied.error);
    out.index = call.index; out.source = source; out.destination = destination; out.copied_bytes = 192;
    out.stop_before_address = 0x36494; out.eon_copied = out.accepted = true;
    return out;
}

} // namespace eon
