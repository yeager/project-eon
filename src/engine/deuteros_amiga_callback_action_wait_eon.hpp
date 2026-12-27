#pragma once

#include "engine/deuteros_amiga_callback_action_planar_eon.hpp"

namespace eon {

enum class DeuterosAmigaActionButtonPhase { waiting_release, waiting_press, restored };

struct DeuterosAmigaActionButtonEonCheckpoint {
    std::uint64_t generation = 0, host_event_count = 0;
    std::uint16_t saved_word = 0, input_word = 0;
    std::uint32_t stop_before_address = 0;
    DeuterosAmigaActionButtonPhase phase = DeuterosAmigaActionButtonPhase::waiting_release;
    bool eon_applied = false, original_execution_observed = false;
    std::optional<DeuterosAmigaCallbackActionPlanarEonCheckpoint> restored_planar;
    bool initial_time_called = false;
    std::optional<std::uint32_t> initial_status_scan_counter;
    bool held_scan_released = false;
};

struct DeuterosAmigaActionButtonEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaActionButtonEonCheckpoint checkpoint;
};

namespace deuteros_action_button_detail {
[[nodiscard]] inline std::optional<std::uint32_t> read(
    const NativeRuntimeMemory& memory, std::uint32_t address, std::size_t count) {
    const auto bytes = memory.read_linear_range(address, count);
    if (!bytes) return std::nullopt;
    std::uint32_t value = 0;
    for (const auto byte : *bytes) value = (value << 8U) | byte;
    return value;
}

[[nodiscard]] inline bool matches(const NativeRuntimeMemory& memory, std::uint32_t address,
    std::size_t count, std::string_view hash) {
    const auto bytes = memory.read_linear_range(address, count);
    return bytes && to_hex(sha256(*bytes)) == hash;
}

[[nodiscard]] inline bool code_owned(const NativeRuntimeMemory& memory) {
    return matches(memory, 0x20536, 0x26, "39079c131eaa63293207214b2d0f43bf9f19ca8f3faf87c80a36ba310549c7e7")
        && matches(memory, 0x23f78, 0x42, "2e92bf2179fe94c59a5aee537d8881b7195d53f91889a05b8d837d3c8164ef05")
        && matches(memory, 0x23fba, 0x26, "295c4724e3d184dfcebe47f1cf217af598482dfc5c6fa04950ff00fb86191b5d")
        && matches(memory, 0x23ca8, 0x12, "85bef4d2ac9fa1f2538b49a527806e47b1856c976c99f4d1428f461d2a0fc6a9");
}

// $23ca8 returns with Z from its TST.B only when the service flag is clear.
// The other branch calls additional routines and remains a boundary.
[[nodiscard]] inline bool local_return_owned(const NativeRuntimeMemory& memory) {
    return code_owned(memory) && read(memory, 0x20291, 1) == 0
        && read(memory, 0x1c396, 1) == 0;
}

[[nodiscard]] inline NativeRuntimeMemoryApplyResult set_wait(
    NativeRuntimeMemory& memory, std::uint64_t generation, std::uint64_t event,
    bool initialize) {
    NativeRuntimeEffectBatch effects{"deuteros-action-button-wait-"
        + std::to_string(generation) + "-" + std::to_string(event), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width,
                                std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    if (initialize) {
        const auto old_window = read(memory, 0x2027c, 2);
        if (!old_window) return {false, "Deuteros action window is unowned"};
        add(0x20276, MemoryTransferElementWidth::word, *old_window);
        add(0x2027c, MemoryTransferElementWidth::word, 0x38);
        add(0x2027e, MemoryTransferElementWidth::word, 0x3c);
        add(0x20280, MemoryTransferElementWidth::longword, 0x64);
    }
    add(0x38cba, MemoryTransferElementWidth::word, 0);
    add(0x202bc, MemoryTransferElementWidth::word, 1);
    return memory.apply(effects);
}
} // namespace deuteros_action_button_detail

// Execute the bounded local prefix after $20cba. The first loop waits for
// release and the second waits for another press. Only owned input changes
// can advance either phase. No historical timing or library return is claimed.
[[nodiscard]] inline DeuterosAmigaActionButtonEonResult
begin_deuteros_amiga_action_button_wait(
    const DeuterosAmigaCallbackActionPlanarEonCheckpoint& planar, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaActionButtonEonResult result;
    const auto input = read(memory, 0x1ffd4, 2);
    if (!planar.eon_applied || !planar.generation || !planar.host_event_count
        || planar.stop_before_address != 0x23f78 || planar.next_word != 1
        || !input || !(*input & 1U) || read(memory, 0x202bc, 2) != 1
        || read(memory, 0x23f5e, 2) != planar.prior_word || !local_return_owned(memory)) {
        result.error = "Deuteros action wait lacks owned planar, button or local return";
        return result;
    }
    const auto applied = set_wait(memory, planar.generation, planar.host_event_count, true);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.checkpoint = {planar.generation, planar.host_event_count, planar.prior_word,
        static_cast<std::uint16_t>(*input), 0x23f96,
        DeuterosAmigaActionButtonPhase::waiting_release, true, false, std::nullopt, false, std::nullopt, false};
    result.checkpoint.initial_status_scan_counter = read(memory, 0x1bf30, 1);
    result.accepted = true;
    return result;
}

[[nodiscard]] inline DeuterosAmigaActionButtonEonResult
advance_deuteros_amiga_action_button_wait(
    const DeuterosAmigaActionButtonEonCheckpoint& previous, std::uint64_t host_event_count,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaActionButtonEonResult result;
    const auto input = read(memory, 0x1ffd4, 2);
    // A held click can reach the turn's next-status scan after the initial
    // call returned with no pending turn. The counter proves that scan was
    // reached, not that the full turn or the original $23fa0 call returned.
    const auto scan_counter = read(memory, 0x1bf30, 1);
    const auto expected_scan = previous.initial_status_scan_counter
        ? std::optional<std::uint32_t>{((*previous.initial_status_scan_counter + 1U) & 0xffU)
            ? ((*previous.initial_status_scan_counter + 1U) & 0xffU) : 1U} : std::nullopt;
    const bool held_scan_release = !previous.initial_time_called
        && previous.phase == DeuterosAmigaActionButtonPhase::waiting_release
        && previous.stop_before_address == 0x23f96 && (previous.input_word & 1U)
        && input && !(*input & 1U) && read(memory, 0x20291, 1) == 1
        && expected_scan && scan_counter == expected_scan && code_owned(memory);
    // At $23fb0 a new press falls through to the planar restore at $23fba.
    // The pending flag is not tested on this edge. Retain the prior scan
    // evidence and require the exact release checkpoint and real press.
    const bool held_scan_press = !previous.initial_time_called
        && previous.phase == DeuterosAmigaActionButtonPhase::waiting_press
        && previous.stop_before_address == 0x23fb0 && !(previous.input_word & 1U)
        && input && (*input & 1U) && read(memory, 0x20291, 1) == 1
        && expected_scan && (scan_counter == expected_scan
            || scan_counter == previous.initial_status_scan_counter) && code_owned(memory);
    if (!previous.eon_applied || !previous.generation || previous.generation != graphics.generation
        || host_event_count <= previous.host_event_count || !input
        || read(memory, 0x202bc, 2) != 1 || read(memory, 0x23f5e, 2) != previous.saved_word
        || !(previous.initial_time_called
            ? code_owned(memory) && (read(memory, 0x20291, 1) == 0 || read(memory, 0x20291, 1) == 1)
            : (held_scan_release || held_scan_press || local_return_owned(memory)))) {
        result.error = "Deuteros action button continuation lacks owned state or local return";
        return result;
    }
    const bool release = previous.phase == DeuterosAmigaActionButtonPhase::waiting_release
        && (previous.input_word & 1U) && !(*input & 1U);
    const bool press = previous.phase == DeuterosAmigaActionButtonPhase::waiting_press
        && !(previous.input_word & 1U) && (*input & 1U);
    if (!release && !press) {
        result.error = "Deuteros action button requires the next real edge";
        return result;
    }
    auto next = memory;
    const auto applied = set_wait(next, previous.generation, host_event_count, false);
    if (!applied.accepted) { result.error = applied.error; return result; }
    auto out = previous;
    out.host_event_count = host_event_count;
    out.input_word = static_cast<std::uint16_t>(*input);
    if (release) {
        out.phase = DeuterosAmigaActionButtonPhase::waiting_press;
        out.stop_before_address = 0x23fb0;
        out.held_scan_released = held_scan_release;
    } else {
        const auto restored = advance_deuteros_amiga_callback_action_planar_owned(previous.generation,
            host_event_count, previous.saved_word, 1, DeuterosAmigaActionPlanarCaller::restore,
            graphics, next);
        if (!restored.accepted) { result.error = restored.error; return result; }
        out.phase = DeuterosAmigaActionButtonPhase::restored;
        out.stop_before_address = 0x23fc6;
        out.restored_planar = restored.checkpoint;
    }
    memory = std::move(next);
    result.checkpoint = std::move(out);
    result.accepted = true;
    return result;
}
} // namespace eon
