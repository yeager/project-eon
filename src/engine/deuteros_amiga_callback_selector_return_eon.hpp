#pragma once

#include "engine/deuteros_amiga_callback_post_text_input_eon.hpp"
#include "engine/deuteros_amiga_title_hit_selection_eon_compatibility_service.hpp"

namespace eon {

struct DeuterosAmigaCallbackSelectorReturnEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t stop_before_address = 0, timer_after = 0;
    std::uint16_t pointer_x = 0, previous_x = 0;
    bool timer_reset = false, eon_applied = false, original_execution_observed = false;
};

struct DeuterosAmigaCallbackSelectorReturnEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaCallbackSelectorReturnEonCheckpoint checkpoint;
};

namespace deuteros_selector_return_detail {
struct Boundary {
    std::uint64_t generation;
    std::uint32_t stop_before_address;
    bool admitted;
};

// Continue only an unchanged hit-map branch that actually reaches RTS.
// A changed selection may call an action and cannot use this return path.
[[nodiscard]] inline DeuterosAmigaCallbackSelectorReturnEonResult
advance(
    const Boundary input,
    const DeuterosAmigaTitleHitSelectionOutcome& selection, NativeRuntimeMemory& memory) {
    DeuterosAmigaCallbackSelectorReturnEonResult result;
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
    const auto word = read(0x1ffd4, 2);
    const auto x = read(0x1ffc8, 2), y = read(0x1ffce, 2);
    const auto identity = read(0x22292, 4);
    const bool earth_secondary = selection.stop_before_address == 0x2265c
        && selection.selector_index == 0x56 && selection.selector_identity == 0xf4
        && selection.dispatch_target == 0x332f4
        && read(0x222b2, 4) == std::optional<std::uint32_t>{0x216ec}
        && read(0x222b6, 4) == std::optional<std::uint32_t>{0x21850}
        && matches(0x2265e, 10, "51cb005403061d9cba834a4b948fb18acf04010c8a2d8a77d04b55fd1fc1b5b1");
    if (!input.admitted || !input.generation || input.stop_before_address != 0x223f0
        || !selection.sequence || selection.selector_changed
        || (selection.stop_before_address != 0x22466 && selection.stop_before_address != 0x22566
            && selection.stop_before_address != 0x224fc && !earth_secondary)
        || !word || (*word & 3U) || x != std::optional<std::uint32_t>{selection.mouse_x}
        || y != std::optional<std::uint32_t>{selection.mouse_y} || identity != selection.selector_identity
        || !matches(0x223f0, 0x24, "8524af81984f1a9eeab6b6f214aca4b93040fed7830586ad6d8e846867d75179")
        || !matches(selection.stop_before_address, 2, "1ceeabf0c6a5a30bad12cdac0e3ab015a7188a42e6aebb556aad00bb9cd693ad")
        || !matches(0x40574, 12, "0c676a12208e4a1fe7a8a84a202c655eb7674a5a63cb2bcf5259e0cf67944e49")
        || !matches(0x23e4e, 14, "3a2a425355d3646950f226a7e75ba5be922d3912f0a0503c9ff20bad089af4c1")
        || !matches(0x22bb4, 22, "ba78a4c7a736442cecfdc2d386f78f739f534681ab1dd51fadb4d7bbfffd17c9")
        || !matches(0x40580, 0x50, "30d6e88c20d6d8c2b47a52bec6ecc7b1cfa45fb90b99e7d02648c8c642742a61")) {
        result.error = "Deuteros selector return lacks its owned unchanged branch or caller";
        return result;
    }
    auto& out = result.checkpoint;
    out.generation = input.generation;
    const auto finish = [&](std::uint32_t stop) {
        out.stop_before_address = stop; out.eon_applied = true; result.accepted = true;
    };
    const auto service = read(0x20291, 1);
    if (!service) { result.error = "Deuteros selector service state is unowned"; return result; }
    if (*service) { finish(0x22bbc); return result; }
    const auto graphics = read(0x20290, 1);
    if (!graphics) { result.error = "Deuteros selector graphics state is unowned"; return result; }
    if (*graphics) { finish(0x23e60); return result; }
    const auto previous_x = read(0x40414, 2), timer = read(0x40410, 4);
    if (!previous_x || !timer) { result.error = "Deuteros selector timer state is unowned"; return result; }
    out.pointer_x = selection.mouse_x;
    out.previous_x = static_cast<std::uint16_t>(*previous_x);
    out.timer_reset = out.pointer_x != out.previous_x;
    out.timer_after = out.timer_reset ? 0U : *timer;
    if (out.timer_after >= 0xea60U) {
        const auto inhibit = read(0x22d34, 2);
        if (!inhibit) { result.error = "Deuteros selector timer inhibit is unowned"; return result; }
        if (*inhibit != 0x11U) { finish(0x405b6); return result; }
    }
    const auto display = read(0x1bf36, 1);
    if (!display) { result.error = "Deuteros selector display state is unowned"; return result; }
    if (out.timer_reset) {
        const auto applied = memory.apply({"deuteros-callback-selector-return-"
            + std::to_string(input.generation) + "-" + std::to_string(selection.sequence), true, {
                {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x40414},
                    MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, out.pointer_x},
                {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x40410},
                    MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, 0}}});
        if (!applied.accepted) { result.error = applied.error; return result; }
    }
    finish(*display ? 0x405d0U : 0x40638U);
    return result;
}
} // namespace deuteros_selector_return_detail

[[nodiscard]] inline DeuterosAmigaCallbackSelectorReturnEonResult
advance_deuteros_amiga_callback_selector_return(
    const DeuterosAmigaCallbackPostTextInputEonCheckpoint& input,
    const DeuterosAmigaTitleHitSelectionOutcome& selection, NativeRuntimeMemory& memory) {
    return deuteros_selector_return_detail::advance(
        {input.generation, input.stop_before_address,
            input.eon_applied && !input.original_execution_observed}, selection, memory);
}

} // namespace eon
