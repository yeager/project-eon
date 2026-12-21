#pragma once

#include "engine/deuteros_amiga_training_released_selector_eon.hpp"
#include "engine/deuteros_amiga_training_complete_eon.hpp"

namespace eon {

struct DeuterosAmigaTrainingControlHit {
    std::uint16_t slot = 0, identity = 0, index = 0;
    std::uint32_t target = 0;
};

// The second pair lies beyond the 320-wide viewport in the original
// descriptor's horizontal coordinates. Use the same sprite transform as
// the Research grid for this pair.
[[nodiscard]] inline std::pair<std::uint16_t, std::uint16_t>
deuteros_training_control_pointer(std::uint16_t x, std::uint16_t y) {
    if (x >= 191 && x < 223 && y >= 114 && y < 130)
        return {static_cast<std::uint16_t>(x * 2U + 16U), static_cast<std::uint16_t>(y + 6U)};
    return {x, y};
}

// $225ce follows the callback pointer to a count followed by 12-byte
// rectangles. Admit the two adjustment pairs.
[[nodiscard]] inline std::optional<DeuterosAmigaTrainingControlHit>
resolve_deuteros_amiga_training_control(const NativeRuntimeMemory& memory, std::uint16_t x, std::uint16_t y) {
    using namespace deuteros_action_button_detail;
    const auto [native_x, native_y] = deuteros_training_control_pointer(x, y);
    if (native_x < 0x61 || native_y >= 200 || read(memory, 0x222b2, 4) != 0x215b6
        || !matches(memory, 0x22584, 0x4a, "ff6cd388a467271f0d53930664a58620584faa156386fc947d5d6bb76418cfc9")
        || !matches(memory, 0x225ce, 0xc2, "17d785f365e8fcae43ba10f4e028e3dc85bf0f8fe1aa8b9a3e465bbbbcf5bb63")
        || !matches(memory, 0x215b6, 86, "b7ed473eb7e95227099c0232bec2a4e1ab7fcf7707ecdfcc91757af6d80c1834"))
        return std::nullopt;
    // The remaining records are outside the viewport except a separate
    // callback at slot 6. Do not interpret that callback as an adjustment.
    for (std::uint16_t slot = 0; slot < 4; ++slot) {
        const auto base = 0x215b8U + static_cast<std::uint32_t>(slot) * 12U;
        const auto left = read(memory, base, 2), right = read(memory, base + 2, 2);
        const auto top = read(memory, base + 4, 2), bottom = read(memory, base + 6, 2);
        const auto identity = read(memory, base + 8, 2), index = read(memory, base + 10, 2);
        if (!left || !right || !top || !bottom || !identity || !index
            || *left > 0x7fff || *right > 0x7fff || *top > 0x7fff || *bottom > 0x7fff)
            return std::nullopt;
        if (native_x < *left || native_x >= *right || native_y < *top || native_y >= *bottom) continue;
        const auto target_address = 0x212b0U + *index * 4U;
        if ((slot == 0 && (*identity != 43 || *index != 23
                || !matches(memory, target_address, 4, "526ebe8b7700b53faf30efd0069d3ef790b6c96ea2a32554e558782d4bd37f8e")))
            || (slot == 1 && (*identity != 44 || *index != 24
                || !matches(memory, target_address, 4, "aa42c1e9e86875f6c7794dfa9736441dd78e049edade692ffbd178770ea5196f"))))
            return std::nullopt;
        if (slot >= 2) {
            const auto target = read(memory, target_address, 4);
            if (*identity != (slot == 2 ? 43U : 44U) || *index != slot + 23U
                || !target || *target != (slot == 2 ? 0x242feU : 0x24342U))
                return std::nullopt;
            return DeuterosAmigaTrainingControlHit{slot, static_cast<std::uint16_t>(*identity),
                static_cast<std::uint16_t>(*index), *target};
        }
        const auto target = read(memory, target_address, 4);
        if (!target || *target != (slot == 0 ? 0x242faU : 0x2433eU)) return std::nullopt;
        return DeuterosAmigaTrainingControlHit{slot, static_cast<std::uint16_t>(*identity),
            static_cast<std::uint16_t>(*index), *target};
    }
    return std::nullopt;
}

struct DeuterosAmigaTrainingControlSelectionEonResult {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, host_event_count = 0;
    std::uint32_t stop_before_address = 0;
    std::uint16_t mouse_x = 0, mouse_y = 0;
    DeuterosAmigaTrainingControlHit hit;
    bool changed = false, eon_applied = false, original_execution_observed = false;
};

// $223f0 -> $22584 -> $225ce selects a pointer-table rectangle after a
// real mouse-motion event. Stop before the changed-label rendering call.
[[nodiscard]] inline DeuterosAmigaTrainingControlSelectionEonResult
advance_deuteros_amiga_training_control_selection(
    const DeuterosAmigaActionInputReturnEonCheckpoint& input,
    const DeuterosAmigaTrainingCompleteEonResult& completion,
    const DeuterosAmigaInputDeviceEonHostEvent& event,
    const DeuterosAmigaInputDeviceEonResult& device, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaTrainingControlSelectionEonResult result;
    const auto word = read(memory, 0x1ffd4, 2), x = read(memory, 0x1ffc8, 2);
    const auto y = read(memory, 0x1ffce, 2), identity = read(memory, 0x22292, 4);
    const auto mode = read(memory, 0x3f77e, 2);
    if (!completion.accepted || !completion.eon_applied || completion.original_execution_observed
        || completion.callback_pointer != 0x215b6 || !completion.generation
        || !input.eon_applied || input.original_execution_observed || !input.selector_resumed
        || input.waiting_for_release || input.stop_before_address != 0x223f0
        || input.generation != completion.generation || !device.accepted
        || device.checkpoint.generation != input.generation
        || device.checkpoint.host_event_count <= input.host_event_count
        || event.kind != DeuterosAmigaInputDeviceEonHostEventKind::mouse_motion || event.repeated
        || device.disposition != DeuterosAmigaInputDeviceEonHostEventDisposition::stopped_before_unknown_service
        || device.callback_stop_address != 0x20118 || !device.selection_checkpoint
        || device.selection_checkpoint->generation != input.generation
        || device.selection_checkpoint->last_host_event_count != device.checkpoint.host_event_count
        || device.checkpoint.last_event_code != std::optional<std::uint16_t>{0xff}
        || !word || (*word & 3U) || !x || !y || !identity || !mode
        || std::pair{*x, *y} != std::pair<std::uint32_t, std::uint32_t>(
            deuteros_training_control_pointer(event.mouse_x, event.mouse_y))
        || !matches(memory, 0x223f0, 0x24, "8524af81984f1a9eeab6b6f214aca4b93040fed7830586ad6d8e846867d75179")
        || !matches(memory, 0x22484, 0x8e, "396d4be76a908b3fa49f665210877d4e3f0ac9a433086dbbee1de715eb84f75d")) {
        result.error = "Deuteros Training control selection lacks its owned input or source"
            " (device=" + std::to_string(static_cast<unsigned>(device.disposition))
            + ", callback=" + std::to_string(device.callback_stop_address)
            + ", selection=" + std::to_string(device.selection_checkpoint.has_value())
            + ", word=" + (word ? std::to_string(*word) : "unowned")
            + ", identity=" + (identity ? std::to_string(*identity) : "unowned")
            + ", mode=" + (mode ? std::to_string(*mode) : "unowned")
            + ", selector-code=" + std::to_string(matches(memory, 0x223f0, 0x24,
                "8524af81984f1a9eeab6b6f214aca4b93040fed7830586ad6d8e846867d75179"))
            + ", highlight-code=" + std::to_string(matches(memory, 0x22484, 0x8e,
                "396d4be76a908b3fa49f665210877d4e3f0ac9a433086dbbee1de715eb84f75d")) + ")";
        return result;
    }
    const auto hit = resolve_deuteros_amiga_training_control(memory, event.mouse_x, event.mouse_y);
    if (!hit) { result.error = "Deuteros Training control rectangle is not admitted"; return result; }
    const auto changed = *identity != hit->identity;
    NativeRuntimeEffectBatch effects{"deuteros-training-control-select-" + std::to_string(input.generation)
        + "-" + std::to_string(device.checkpoint.host_event_count), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width, NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x20a13, MemoryTransferElementWidth::byte, 0);
    // $2258c writes 1 before $225d4 replaces it with $3f77e.
    // Publish the final value once in the atomic batch.
    add(0x3f77c, MemoryTransferElementWidth::word, *mode);
    add(0x222a0, MemoryTransferElementWidth::word, hit->slot);
    add(0x2229e, MemoryTransferElementWidth::word, hit->index);
    if (changed) add(0x22292, MemoryTransferElementWidth::longword, hit->identity);
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = input.generation; result.host_event_count = device.checkpoint.host_event_count;
    result.mouse_x = static_cast<std::uint16_t>(*x); result.mouse_y = static_cast<std::uint16_t>(*y); result.hit = *hit;
    result.changed = changed; result.stop_before_address = changed ? 0x22484U : 0x2265cU;
    result.eon_applied = result.accepted = true;
    return result;
}

} // namespace eon
