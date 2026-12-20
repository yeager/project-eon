#pragma once

#include "engine/deuteros_amiga_callback_selector_eon.hpp"
#include "engine/deuteros_amiga_post_copy_descriptor_eon.hpp"

namespace eon {

struct DeuterosAmigaCallbackCopyReturnEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t pointer_value = 0, tested_address = 0, return_address = 0x20e02;
    std::uint8_t tested_byte = 0;
    bool eon_returned = false, original_execution_observed = false;
};

struct DeuterosAmigaCallbackCopyReturnEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaCallbackCopyReturnEonCheckpoint checkpoint;
};

// The callback invocation reaches the nonzero-pointer branch. Its first
// unsigned byte comparison can return without reading the remaining fields.
[[nodiscard]] inline DeuterosAmigaCallbackCopyReturnEonResult
advance_deuteros_amiga_callback_copy_return(
    const DeuterosAmigaCallbackSelectorEonCheckpoint& selector,
    const DeuterosAmigaPostCopyDescriptorEonCheckpoint& previous, const NativeRuntimeMemory& memory) {
    DeuterosAmigaCallbackCopyReturnEonResult result;
    const auto matches = [&memory](std::uint32_t address, std::size_t count,
                                std::string_view expected) {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == expected;
    };
    const auto pointer = memory.read_linear_range(0x19d1e, 4);
    if (!selector.eon_selected || !previous.eon_decoded || !previous.generation
        || selector.generation != previous.generation || selector.return_address != 0x20e02
        || previous.stop_before_address != 0x20c80 || previous.saved_word != 1
        || previous.descriptor != 0xbd || !pointer
        || *pointer != std::vector<std::uint8_t>{0, 1, 0x9d, 0xc6}
        || !matches(0x20c80, 0x3a, "be7307d5d272e3ba3d7386630ce44458220017c78ee790836a57662bec8bcda1")
        || !matches(0x20dfe, 10, "f3ae14b30010a9ad961057a54e3d006b5ed3940c09e6e762e38ce9f50649597f")) {
        result.error = "Deuteros callback copy return lacks its owned caller or nonzero pointer";
        return result;
    }
    const auto tested = memory.read_linear_range(0x19dc6 + 0xee, 1);
    if (!tested || (*tested)[0] >= 8) {
        result.error = "Deuteros callback copy return requires the unsigned early-return branch";
        return result;
    }
    result.checkpoint.generation = previous.generation;
    result.checkpoint.pointer_value = 0x19dc6;
    result.checkpoint.tested_address = 0x19eb4;
    result.checkpoint.tested_byte = (*tested)[0];
    result.checkpoint.eon_returned = true;
    result.accepted = true;
    return result;
}

} // namespace eon
