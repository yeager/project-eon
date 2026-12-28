#pragma once

#include "engine/deuteros_amiga_callback_post_text_input_eon.hpp"
#include <tuple>

namespace eon {

struct DeuterosAmigaCallbackButtonPrefixEonCheckpoint {
    std::uint64_t generation = 0, host_event_count = 0;
    std::uint32_t stop_before_address = 0;
    std::uint16_t pointer_x = 0, pointer_y = 0, input_word = 0;
    bool cleared_descriptor = false, eon_applied = false, original_execution_observed = false;
};

struct DeuterosAmigaCallbackButtonPrefixEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaCallbackButtonPrefixEonCheckpoint checkpoint;
};

// $222cc is entered by the left-button branch of $222c0, before the
// separate hover selector. Coordinates come from the owned motion state.
[[nodiscard]] inline DeuterosAmigaCallbackButtonPrefixEonResult
advance_deuteros_amiga_callback_button_prefix_owned(
    std::uint64_t generation, std::uint32_t stop_before_address,
    std::uint64_t host_event_count, NativeRuntimeMemory& memory,
    bool research_descriptor_coordinates = false, bool production_coordinates = false,
    bool training_coordinates = false) {
    DeuterosAmigaCallbackButtonPrefixEonResult result;
    const auto digest = [&memory](std::uint32_t address, std::size_t count) -> std::string {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes ? to_hex(sha256(*bytes)) : "unowned";
    };
    const auto read = [&memory](std::uint32_t address, std::size_t count) -> std::optional<std::uint32_t> {
        const auto bytes = memory.read_linear_range(address, count);
        if (!bytes) return std::nullopt;
        std::uint32_t value = 0;
        for (const auto byte : *bytes) value = (value << 8U) | byte;
        return value;
    };
    const auto input = read(0x1ffd4, 2), x = read(0x1ffc8, 2), y = read(0x1ffce, 2);
    const auto production_identity = read(0x22292, 4);
    // The Research descriptor uses native coordinates outside the SDL
    // viewport. Admit that range only while its own descriptor is installed.
    const bool descriptor_position = research_descriptor_coordinates && x && y
        && *x >= 548 && *x < 611 && *y >= 26 && *y < 154 && read(0x222b2, 4) == 0x21684;
    const bool production_position = production_coordinates && !research_descriptor_coordinates && x && y
        && read(0x222b2, 4) == 0x2165c && read(0x22d34, 2) == 4
        && ((*x >= 336 && *x < 384 && *y >= 163 && *y < 179
                && read(0x22292, 4) == 173 && read(0x2229e, 2) == 60)
            || (*x >= 548 && *x < 611 && *y >= 18 && *y < 146
                && production_identity && *production_identity >= 0x53 && *production_identity <= 0x56
                && read(0x2229e, 2) == 35));
    const bool training_position = training_coordinates && !research_descriptor_coordinates && !production_coordinates
        && x && y && *x >= 398 && *x < 462 && *y >= 120 && *y < 136
        && read(0x222b2, 4) == 0x215b6
        && (read(0x2229e, 2) == 25 || read(0x2229e, 2) == 26);
    const bool viewport_position = !research_descriptor_coordinates && !production_coordinates && !training_coordinates
        && x && y && *x < 320 && *y < 200;
    if (!generation || stop_before_address != 0x222cc || !host_event_count
        || !input || !(*input & 1U) || (!descriptor_position && !viewport_position && !production_position && !training_position)) {
        result.error = "Deuteros left-button prefix lacks owned input or coordinates";
        return result;
    }
    for (const auto& [address, size, expected] : {
        std::tuple<std::uint32_t, std::size_t, std::string_view>{0x222cc, 0x88, "56df1afc73e35a074c8d18898371f177344cd939ca1ed2690476a706242631bf"},
        {0x22344, 14, "1b0178e09866961e2f388cc05ee580fa0993a93e30282a6f745ee03a0685a8c1"},
        {0x22354, 58, "e543ac987121ca17ae7f082cfe31199278534bdf34558a50d4c9baec16d7f59d"}}) {
        const auto actual = digest(address, size);
        if (actual != expected) {
            result.error = "Deuteros left-button prefix source mismatch at "
                + std::to_string(address) + " SHA-256 " + actual;
            return result;
        }
    }
    std::uint32_t stop = 0x22354;
    if (*x >= 0x61U) {
        const auto flag = read(0x20a12, 1);
        if (!flag) { result.error = "Deuteros button gate is unowned"; return result; }
        if (*flag) {
            const auto identity = read(0x22292, 4);
            if (!identity) { result.error = "Deuteros button identity is unowned"; return result; }
            if (*identity && *y < 0xb9U) {
                const auto mode = read(0x22d34, 2);
                if (!mode) { result.error = "Deuteros button mode is unowned"; return result; }
                switch (*mode & 0xffU) {
                case 2: case 3: case 4: case 6: case 8: stop = 0x22344; break;
                default: break;
                }
            }
        }
    }
    NativeRuntimeEffectBatch effects{"deuteros-callback-button-prefix-"
        + std::to_string(generation) + "-" + std::to_string(host_event_count), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x222ba, MemoryTransferElementWidth::word, *x);
    add(0x222bc, MemoryTransferElementWidth::word, *y);
    if (*x < 0x61U) {
        add(0x202c8, MemoryTransferElementWidth::word, 0);
        add(0x222a2, MemoryTransferElementWidth::longword, 0);
        add(0x20a13, MemoryTransferElementWidth::byte, 0);
    }
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.checkpoint = {generation, host_event_count, stop,
        static_cast<std::uint16_t>(*x), static_cast<std::uint16_t>(*y),
        static_cast<std::uint16_t>(*input), *x < 0x61U, true, false};
    result.accepted = true;
    return result;
}

[[nodiscard]] inline DeuterosAmigaCallbackButtonPrefixEonResult
advance_deuteros_amiga_callback_button_prefix(
    const DeuterosAmigaCallbackPostTextInputEonCheckpoint& previous,
    std::uint64_t host_event_count, NativeRuntimeMemory& memory) {
    if (!previous.eon_applied || previous.original_execution_observed
        || previous.stop_before_address != ((previous.input_word & 1U) ? 0x222ccU
            : (previous.input_word & 2U) ? 0x223bcU : 0x223f0U))
        return {false, "Deuteros left-button prefix has a detached input gate", {}};
    // The earlier checkpoint describes the preceding callback, not this
    // event. The next $222c0 invocation reads the new live input word.
    const auto caller = memory.read_linear_range(0x40574, 12);
    const auto gate = memory.read_linear_range(0x222c0, 12);
    const auto input = memory.read_linear_range(0x1ffd4, 2);
    if (!caller || to_hex(sha256(*caller)) != "0c676a12208e4a1fe7a8a84a202c655eb7674a5a63cb2bcf5259e0cf67944e49"
        || !gate || to_hex(sha256(*gate)) != "bf6ba02a13452012285da2d42206886fe60363e05819d4ce8c7c7f4d3dd4d1c9"
        || !input || !((*input)[1] & 1U))
        return {false, "Deuteros left-button prefix lacks the new owned left-button gate", {}};
    return advance_deuteros_amiga_callback_button_prefix_owned(
        previous.generation, 0x222cc, host_event_count, memory);
}

} // namespace eon
