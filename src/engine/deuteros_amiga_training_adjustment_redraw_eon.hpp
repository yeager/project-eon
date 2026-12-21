#pragma once

#include "engine/deuteros_amiga_training_adjustment_eon.hpp"

namespace eon {

struct DeuterosAmigaTrainingAdjustmentRedrawEonResult {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, host_event_count = 0, repeat_pulse = 0;
    std::array<std::uint32_t, 4> values{}, positions{};
    std::uint32_t cursor_after = 0, stop_before_address = 0;
    bool eon_rendered = false, original_execution_observed = false;
};

// $2423c returns through the zero-flag $2e438 branch, resolves the two
// zero coordinate lookups, and formats the live resource and three words.
namespace deuteros_training_redraw_detail {
[[nodiscard]] inline DeuterosAmigaTrainingAdjustmentRedrawEonResult
advance(
    const DeuterosAmigaTrainingAdjustmentEonResult& adjustment,
    const DeuterosAmigaTrainingNumbersEonResult& numbers,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory,
    const std::uint64_t repeat_pulse) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaTrainingAdjustmentRedrawEonResult result;
    const auto flags = memory.read_linear_range(0x2e432, 3);
    if (!adjustment.accepted || !adjustment.eon_applied || adjustment.original_execution_observed
        || !adjustment.changed || adjustment.stop_before_address != 0x2423c || !adjustment.host_event_count
        || !numbers.accepted || !numbers.eon_rendered || numbers.original_execution_observed
        || !graphics.generation || adjustment.generation != graphics.generation || numbers.generation != graphics.generation
        || !numbers.selection_sequence || numbers.stop_before_address != 0x242ca
        || graphics.display_byte_count != 0x7d00 || !flags
        || (((*flags)[0] | (*flags)[1] | (*flags)[2]) & 1U)
        || read(memory, 0x19dfc, 2) != 0 || read(memory, 0x19dc6, 2) != 0
        || read(memory, 0x241ce, 2) != 0xfb || read(memory, 0x241d0, 2) != 0xc9
        || read(memory, 0x241d2, 2) != 0x29 || read(memory, 0x1fe54, 1) != 0
        || read(memory, 0x1f168, 4) != graphics.display_base
        || !matches(memory, 0x2423c, 0x5c, "a3d30b70af8fe18a1ca0aaad8ec7bd20e453ecce54ea8afb5868eb96e5898407")
        || !matches(memory, 0x2e438, 0x26, "9d3b4a854ab869f19ba03ed423a7df8f33b87e14f026e5fdc8b1f13b4ee47ee0")
        || !matches(memory, 0x1fe6c, 0x0e, "93c1d6525f0f3366074ede0064a68436dd42b1c03525880000d3a758499d3bb9")
        || !matches(memory, 0x1fe7a, 0x64, "e8f8207bac8209ddc01e09238cac0d026007fc83135dc914b9319a44edf35e57")
        || !matches(memory, 0x1fc22, 0xe8, "462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548")
        || !matches(memory, 0x1f46e, 0x2f8, "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438")
        || !matches(memory, 0x1f8ec, 0x80, "b1b2d86ced14101641fe6e59b422bb7ac4ba44306a15c9e33b4397334dd349ee")) {
        result.error = "Deuteros Training redraw lacks its owned caller, formatter or display"; return result;
    }
    const auto resource = read(memory, 0x19d54, 4);
    if (!resource || *resource != adjustment.resource_after || (*resource & 0xffffU) > 9999U) {
        result.error = "Deuteros Training redraw resource is unsupported"; return result;
    }
    result.values[0] = *resource & 0xffffU;
    for (std::uint32_t i = 0; i < 3; ++i) {
        const auto gate = read(memory, 0x19d64U + 2U * i, 2);
        const auto value = read(memory, 0x19d5aU + 2U * i, 2);
        if (!gate || *gate || !value || *value > 999U) {
            result.error = "Deuteros Training redraw takes an unsupported field branch"; return result;
        }
        result.values[i + 1U] = *value;
    }
    if (adjustment.field_index > 1 || result.values[1U + adjustment.field_index] != adjustment.value_after) {
        result.error = "Deuteros Training redraw value differs from the adjustment"; return result;
    }
    result.positions = numbers.positions;
    constexpr std::array<std::uint32_t, 4> colors{15, 12, 8, 13};
    const auto font = memory.read_linear_range(0x1f46e, 0x2f8), masks = memory.read_linear_range(0x1f8ec, 0x80);
    if (!font || !masks) { result.error = "Deuteros Training redraw glyphs are unowned"; return result; }
    auto batch_id = "deuteros-training-adjustment-redraw-" + std::to_string(graphics.generation)
        + "-" + std::to_string(adjustment.host_event_count);
    if (repeat_pulse) batch_id += "-vblank-" + std::to_string(repeat_pulse);
    NativeRuntimeEffectBatch batch{batch_id, true, {}};
    const auto add = [&batch](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width, NativeRuntimeByteOrder::big_endian, value});
    };
    for (std::uint32_t field = 0; field < 4; ++field) {
        const auto position = result.positions[field];
        const auto count = field == 0 ? 4U : 3U;
        if (position < graphics.display_base) { result.error = "Deuteros Training redraw position is unowned"; return result; }
        const auto offset = position - graphics.display_base;
        if (offset >= 0x1f40U || offset % 0x28U + count > 0x28U || offset / 0x28U + 8U > 200U) {
            result.error = "Deuteros Training redraw exceeds the display"; return result;
        }
        auto value = result.values[field];
        std::array<std::uint8_t, 4> glyphs{' ', ' ', ' ', ' '};
        for (std::uint32_t n = count; n > 0; --n) {
            glyphs[n - 1U] = static_cast<std::uint8_t>('0' + value % 10U);
            value /= 10U;
            if (!value) break;
        }
        for (std::uint32_t col = 0; col < count; ++col)
            for (std::uint32_t row = 0; row < 8; ++row)
                for (std::uint32_t plane = 0; plane < 4; ++plane) {
                    const auto address = position + col + row * 0x28U + plane * 0x1f40U;
                    if (!memory.read_linear_range(address, 1)) {
                        result.error = "Deuteros Training redraw pixels are unowned"; return result;
                    }
                    const auto bits = (*font)[(static_cast<std::uint32_t>(glyphs[col]) - 0x20U) * 8U + row];
                    const auto pixel = ((*masks)[plane * 2U + 1U] & static_cast<std::uint8_t>(~bits))
                        | ((*masks)[colors[field] * 8U + plane * 2U + 1U] & bits);
                    add(address, MemoryTransferElementWidth::byte, static_cast<std::uint32_t>(pixel));
                }
    }
    result.cursor_after = result.positions[3] + 3U;
    add(0x1f98c, MemoryTransferElementWidth::byte, 0);
    add(0x1fe54, MemoryTransferElementWidth::byte, 0);
    add(0x1f96c, MemoryTransferElementWidth::longword, 0x1f954);
    add(0x1f970, MemoryTransferElementWidth::longword, 0x1f8ec);
    add(0x1f974, MemoryTransferElementWidth::longword, result.cursor_after);
    const auto applied = memory.apply(batch);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = graphics.generation; result.host_event_count = adjustment.host_event_count;
    result.repeat_pulse = repeat_pulse;
    result.stop_before_address = 0x242ca; result.eon_rendered = result.accepted = true;
    return result;
}
} // namespace deuteros_training_redraw_detail

[[nodiscard]] inline DeuterosAmigaTrainingAdjustmentRedrawEonResult
advance_deuteros_amiga_training_adjustment_redraw(
    const DeuterosAmigaTrainingAdjustmentEonResult& adjustment,
    const DeuterosAmigaTrainingNumbersEonResult& numbers,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    return deuteros_training_redraw_detail::advance(adjustment, numbers, graphics, memory, 0);
}

} // namespace eon
