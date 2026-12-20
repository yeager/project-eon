#pragma once

#include "engine/deuteros_amiga_post_copy_descriptor_eon.hpp"
#include "engine/deuteros_amiga_nested_title_descriptor_eon.hpp"
#include "engine/deuteros_amiga_title_initializer_eon_compatibility_service.hpp"

namespace eon {

struct DeuterosAmigaEarthCityCopyReturnEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t pointer_value = 0, tested_address = 0;
    std::uint32_t return_address = 0x20d04, outer_return_address = 0x22390;
    std::uint8_t tested_byte = 0;
    bool eon_returned = false, original_execution_observed = false;
};

struct DeuterosAmigaEarthCityCopyReturnEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaEarthCityCopyReturnEonCheckpoint checkpoint;
};

// The Earth City action calls $20cfe through the title dispatch table.
// The $20c80 unsigned early return resumes its inner caller at $20d04.
[[nodiscard]] inline DeuterosAmigaEarthCityCopyReturnEonResult
advance_deuteros_amiga_earth_city_copy_return(
    const DeuterosAmigaTitleInitializerEonCheckpoint& entry,
    const DeuterosAmigaPostCopyDescriptorEonCheckpoint& previous, const NativeRuntimeMemory& memory) {
    DeuterosAmigaEarthCityCopyReturnEonResult result;
    const auto matches = [&memory](std::uint32_t address, std::size_t count, std::string_view hash) {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == hash;
    };
    const auto read = [&memory](std::uint32_t address, std::size_t count)
        -> std::optional<std::uint32_t> {
        const auto bytes = memory.read_linear_range(address, count);
        if (!bytes) return std::nullopt;
        std::uint32_t value = 0;
        for (const auto byte : *bytes) value = (value << 8U) | byte;
        return value;
    };
    if (!entry.eon_branch_only || entry.merged_into_observed_guest_state
        || !entry.title_action_candidate || entry.selected_selector_index != 7
        || entry.selected_selector_identity != 4 || entry.selected_action_target != 0x20cfe
        || !previous.eon_decoded || previous.original_execution_observed || !previous.generation
        || entry.generation != previous.generation || previous.stop_before_address != 0x20c80
        || previous.saved_word != 1 || previous.descriptor != 0xbd
        || read(0x22292, 4) != std::optional<std::uint32_t>{4}
        || read(0x2229e, 2) != std::optional<std::uint32_t>{7}
        || read(0x212cc, 4) != std::optional<std::uint32_t>{0x20cfe}
        || !matches(0x22354, 60, "ab8f55945d7b8474064f58cd67151273d6510f6f124f9cbc8f164994af01659c")
        || !matches(0x20cfe, 6, "55cd6e6c47f0da951f9106ee407f016b66a2960ca6a7c5b32733f366cf25c49c")
        || !matches(0x20d00, 4, "dd4bceed8b795dc51244b5753b55f2a2be92af68994158f0efec2f2d36ba9912")
        || !matches(0x20c80, 0x3a, "be7307d5d272e3ba3d7386630ce44458220017c78ee790836a57662bec8bcda1")) {
        result.error = "Deuteros Earth City copy return lacks its owned action or caller";
        return result;
    }
    const auto pointer = read(0x19d1e, 4);
    if (pointer != std::optional<std::uint32_t>{0x19dc6}) {
        result.error = "Deuteros Earth City copy return pointer is unsupported";
        return result;
    }
    const auto tested = read(*pointer + 0xeeU, 1);
    if (!tested || *tested >= 8U) {
        result.error = "Deuteros Earth City copy return requires the unsigned early branch";
        return result;
    }
    result.checkpoint.generation = previous.generation;
    result.checkpoint.pointer_value = *pointer;
    result.checkpoint.tested_address = *pointer + 0xeeU;
    result.checkpoint.tested_byte = static_cast<std::uint8_t>(*tested);
    result.checkpoint.eon_returned = true;
    result.accepted = true;
    return result;
}

struct DeuterosAmigaEarthCityAfterCopyEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaEarthCityCopyReturnEonCheckpoint returned;
    DeuterosAmigaNestedPaletteEonCheckpoint palette;
    DeuterosAmigaNestedTitleDescriptorEonCheckpoint descriptor;
};

// After the inner RTS, $20d04 clears D0 and calls $41170. The next
// descriptor is the same source-bound $1e record reached by the title.
// Keep the complete sequence private until all three steps succeed.
[[nodiscard]] inline DeuterosAmigaEarthCityAfterCopyEonResult
advance_deuteros_amiga_earth_city_after_copy(
    const DeuterosAmigaTitleInitializerEonCheckpoint& entry,
    const DeuterosAmigaPostCopyDescriptorEonCheckpoint& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    DeuterosAmigaEarthCityAfterCopyEonResult result;
    const auto code = memory.read_linear_range(0x20d04, 10);
    if (previous.generation != graphics.generation || !code
        || to_hex(sha256(*code)) != "9079f6e0254f50188085c9ed0b194cad3fbb82b4ce1fc5aba538c6e3b6dd501b") {
        result.error = "Deuteros Earth City after-copy caller is unowned";
        return result;
    }
    auto next = memory;
    const auto returned = advance_deuteros_amiga_earth_city_copy_return(entry, previous, next);
    if (!returned.accepted) { result.error = returned.error; return result; }
    DeuterosAmigaNestedInitializerPassEonCheckpoint local;
    local.generation = returned.checkpoint.generation;
    local.return_address = returned.checkpoint.return_address;
    local.eon_completed = true;
    constexpr std::string_view scope = "-earth-city";
    const auto palette = advance_deuteros_amiga_nested_palette(local, graphics, next, scope);
    if (!palette.accepted) { result.error = palette.error; return result; }
    const auto descriptor = advance_deuteros_amiga_nested_title_descriptor(palette.checkpoint, graphics, next, scope);
    if (!descriptor.accepted) { result.error = descriptor.error; return result; }
    result.returned = returned.checkpoint;
    result.palette = palette.checkpoint;
    result.descriptor = descriptor.checkpoint;
    memory = std::move(next);
    result.accepted = true;
    return result;
}

} // namespace eon
