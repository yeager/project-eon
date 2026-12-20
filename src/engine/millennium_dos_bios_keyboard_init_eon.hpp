#pragma once

#include "engine/native_runtime_memory.hpp"
#include <array>

namespace eon {

// Explicit Eon BIOS data policy for a newly owned, empty PC keyboard ring.
// The host supplies the BIOS shift flags. No keystroke or buffer contents are
// inferred. Physical addresses use segment zero, as the game's INT 1Ch does.
struct MillenniumDosBiosKeyboardInitialization {
    std::uint64_t generation = 0;
    std::uint8_t host_shift_flags = 0;
    bool host_flags_confirmed = false;
};

struct MillenniumDosBiosKeyboardInitializationResult {
    bool accepted = false;
    std::string error;
    NativeRuntimeEffectBatch effects;
};

[[nodiscard]] inline MillenniumDosBiosKeyboardInitializationResult
prepare_millennium_dos_bios_keyboard(const NativeRuntimeMemory& memory,
    const MillenniumDosBiosKeyboardInitialization& request) {
    MillenniumDosBiosKeyboardInitializationResult result;
    result.error = "BIOS keyboard initialization requires a new owned generation and host flags";
    if (!request.generation || !request.host_flags_confirmed) return result;
    for (const auto at : std::array<std::uint16_t, 5>{0x417, 0x41a, 0x41b, 0x41c, 0x41d}) {
        if (memory.read_dos_owned_byte(0, at)) {
            result.error = "BIOS keyboard initialization would replace owned state";
            return result;
        }
    }
    result.effects = {"millennium-bios-keyboard-init-" + std::to_string(request.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](unsigned at, MemoryTransferElementWidth width, std::uint16_t value) {
        result.effects.effects.push_back({result.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, 0, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    // IBM PC BIOS data area 0040:0017, 001A and 001C. The empty ring
    // begins at 0040:001E. This is a declared virtual BIOS policy.
    put(0x417, MemoryTransferElementWidth::byte, request.host_shift_flags);
    put(0x41a, MemoryTransferElementWidth::word, 0x1e);
    put(0x41c, MemoryTransferElementWidth::word, 0x1e);
    result.accepted = true;
    result.error.clear();
    return result;
}

} // namespace eon
