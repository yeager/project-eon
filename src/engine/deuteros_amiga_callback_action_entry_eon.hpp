#pragma once

#include "engine/deuteros_amiga_callback_button_prefix_eon.hpp"
#include "engine/deuteros_amiga_title_hit_selection_eon_compatibility_service.hpp"

namespace eon {

struct DeuterosAmigaCallbackActionEntryEonCheckpoint {
    std::uint64_t generation = 0, host_event_count = 0;
    std::uint32_t target = 0, return_address = 0, stop_before_address = 0;
    std::uint16_t copied_y = 0, d0_word = 0;
    bool eon_applied = false, original_execution_observed = false;
};

struct DeuterosAmigaCallbackActionEntryEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaCallbackActionEntryEonCheckpoint checkpoint;
};

// Only the $23f60 target has a bounded entry here. Its next local call
// remains a boundary. Other action targets require their own source evidence.
[[nodiscard]] inline DeuterosAmigaCallbackActionEntryEonResult
advance_deuteros_amiga_callback_action_entry(
    const DeuterosAmigaCallbackButtonPrefixEonCheckpoint& button,
    const DeuterosAmigaTitleHitSelectionOutcome& selection,
    const DeuterosAmigaTitlePreDispatchOutcome& dispatch, NativeRuntimeMemory& memory) {
    DeuterosAmigaCallbackActionEntryEonResult result;
    const auto matches = [&memory](std::uint32_t address, std::size_t count, std::string_view hash) {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == hash;
    };
    const auto read = [&memory](std::uint32_t address, std::size_t count) -> std::optional<std::uint32_t> {
        const auto bytes = memory.read_linear_range(address, count);
        if (!bytes) return std::nullopt;
        std::uint32_t value = 0;
        for (const auto byte : *bytes) value = (value << 8U) | byte;
        return value;
    };
    if (!button.eon_applied || !button.generation || !button.host_event_count
        || button.stop_before_address != 0x22354 || !(button.input_word & 1U)
        || selection.mouse_x != button.pointer_x || selection.mouse_y != button.pointer_y
        || selection.selector_index != 1 || selection.dispatch_target != std::optional<std::uint32_t>{0x23f60}
        || dispatch.sequence != selection.sequence || dispatch.selector_index != 1
        || dispatch.selector_identity != selection.selector_identity || dispatch.action_target != 0x23f60
        || dispatch.stop_before_address != 0x2238e
        || !matches(0x2238c, 4, "7a69552dcea15225c5ea0b2f2c0fae5e88979101583599de4633473b733fd9b6")
        || !matches(0x212b4, 4, "5d025ca146588bda6d666d60cbd60b6e4d9e97bca09ad08fc9f783e7be25bcad")
        || !matches(0x23f60, 24, "13bbecb5651d1a609b66c125e889c4081d6a30532af2d59b089b1c6c9182c0e8")
        || !matches(0x2021e, 12, "87fc038aef3f6ba811dfa5517c5e681031db7919d869bc11573092f756e0ef6a")
        || !matches(0x20258, 30, "98ec05a7bd2fa7ca0f9d02ac74b3f7cee701915b09c795eef47af2d108328dea")) {
        result.error = "Deuteros action entry lacks its owned button, dispatch or code";
        return result;
    }
    const auto index = read(0x2229e, 2), identity = read(0x22292, 4);
    const auto sprite = read(0x1ffd8, 1), transition = read(0x1ffd9, 1), y = read(0x202bc, 2);
    if (index != std::optional<std::uint32_t>{1} || identity != selection.selector_identity
        || sprite != std::optional<std::uint32_t>{0} || transition != std::optional<std::uint32_t>{1}
        || !y) {
        result.error = "Deuteros action entry requires the owned zero-sprite return path";
        return result;
    }
    // $2021e writes one to $1ffd9 and $20258 returns on the zero
    // sprite gate. $23f66 then saves the source y word before $23f72.
    const auto applied = memory.apply({"deuteros-callback-action-entry-"
        + std::to_string(button.generation) + "-" + std::to_string(button.host_event_count), true, {
            {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffd9},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 1},
            {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x23f5e},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, *y}}});
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.checkpoint = {button.generation, button.host_event_count, 0x23f60, 0x22390,
        0x23f72, static_cast<std::uint16_t>(*y), 1, true, false};
    result.accepted = true;
    return result;
}

} // namespace eon
