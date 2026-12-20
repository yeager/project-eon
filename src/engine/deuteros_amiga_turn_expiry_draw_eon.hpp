#pragma once

#include "engine/deuteros_amiga_turn_expiry_graphics_eon.hpp"

namespace eon {

struct DeuterosTurnExpiryDrawEon {
    bool accepted = false, eon_copied = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, pulse = 0, caller_event = 0;
    std::uint32_t source = 0, destination = 0, copied_bytes = 0, stop_before_address = 0;
};

// The countdown's $23ef8 tail-jump draws the admitted $41a68 image.
// Its RTS resumes the simulation at $23cd6.
[[nodiscard]] inline DeuterosTurnExpiryDrawEon advance_deuteros_turn_expiry_draw(
    const DeuterosTurnExpiryGraphicsEon& graphics_call,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosTurnExpiryDrawEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    if (!graphics_call.accepted || !graphics_call.eon_applied || graphics_call.original_execution_observed
        || !graphics_call.generation || graphics_call.generation != graphics.generation
        || !graphics_call.pulse || !graphics_call.caller_event || graphics_call.stop_before_address != 0x41a68
        || graphics_call.draw_value != 0x35 || graphics_call.draw_detail != 0x330
        || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || read(memory, 0x410d8, 4) != graphics.display_base || read(memory, 0x42086, 4) != 0x22748
        || read(memory, 0x20a28, 2) != graphics_call.draw_value
        || read(memory, 0x20a2a, 2) != graphics_call.draw_detail
        || !matches(memory, 0x23ef8, 0x28, "0fbed19957b7c07a8e5c4cdfd76861aaaa20aab93de41c97d26c35c52398eea2")
        || !matches(memory, 0x41a68, 0x56, "4a5f97b6de4b66f79ed2cbb2d74d052c215813b5cf4ffb9c9119d4e29d9052d8")
        || !matches(memory, 0x41b24, 0x2a, "617f61c21c0657b6b8bccc2df9bbeee455f12a049831624f42e69c5cfbe722ec"))
        return reject("Deuteros turn expiry draw lacks its owned caller, source or display");
    const auto source = 0x422faU + 0x22748U + 4U + (0x35U / 9U) * 0x700U + (0x35U % 9U) * 12U;
    const auto destination = graphics.display_base + 3U + 0x30U * 0x28U;
    std::vector<std::uint8_t> pixels;
    pixels.reserve(192);
    for (std::uint32_t row = 0; row < 16; ++row) {
        const auto bytes = memory.read_linear_range(source + row * 0x70U, 12);
        if (!bytes) return reject("Deuteros turn expiry draw source is unowned");
        pixels.insert(pixels.end(), bytes->begin(), bytes->end());
    }
    if (to_hex(sha256(pixels)) != "7789d8047de2a8aa36d670c81460e25ad0ff50ba2adb0f7cc003235abf5a216a")
        return reject("Deuteros turn expiry draw image differs");
    NativeRuntimeEffectBatch effects{"deuteros-turn-expiry-draw-" + std::to_string(graphics_call.generation)
        + "-" + std::to_string(graphics_call.pulse), true, {}};
    for (std::uint32_t row = 0; row < 16; ++row)
        for (std::uint32_t column = 0; column < 3; ++column)
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto address = destination + row * 0x28U + column + plane * 0x1f40U;
                if (!memory.read_linear_range(address, 1)) return reject("Deuteros turn expiry draw destination is unowned");
                effects.effects.push_back({effects.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::linear, std::nullopt, address}, MemoryTransferElementWidth::byte,
                    NativeRuntimeByteOrder::big_endian, pixels[row * 12U + column * 4U + plane]});
            }
    const auto applied = memory.apply(effects);
    if (!applied.accepted) return reject(applied.error);
    result.generation = graphics_call.generation; result.pulse = graphics_call.pulse;
    result.caller_event = graphics_call.caller_event; result.source = source; result.destination = destination;
    result.copied_bytes = 192; result.stop_before_address = 0x23cd6;
    result.eon_copied = result.accepted = true;
    return result;
}

} // namespace eon
