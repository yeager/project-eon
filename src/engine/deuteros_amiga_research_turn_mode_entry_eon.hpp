#pragma once

#include "engine/deuteros_amiga_turn_mode_dispatch_eon.hpp"

namespace eon {

struct DeuterosResearchTurnModeEntryEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint32_t status_pointer = 0, saved_a0 = 0, d0 = 0, stop_before_address = 0;
};

struct DeuterosResearchTurnTextPositionEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint32_t coordinate = 0, cursor = 0, offset = 0, d0 = 0, stop_before_address = 0;
};

// The mode-five handler saves A0 and enters the first text service.
// Retain the saved value in the checkpoint without fabricating a CPU stack.
[[nodiscard]] inline DeuterosResearchTurnModeEntryEon advance_deuteros_research_turn_mode_entry(
    const DeuterosTurnModeDispatchEon& dispatch, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosResearchTurnModeEntryEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    if (!dispatch.accepted || dispatch.original_execution_observed || dispatch.mode != 5
        || dispatch.target != 0x252d0 || dispatch.stop_before_address != 0x23e3e
        || read(memory, 0x22d34, 2) != 5 || read(memory, 0x22d4a, 4) != 0x252d0
        || !matches(memory, 0x23e28, 0x26, "e81b50ba1a3882427e4aa58d660e351cc750e6a9d7ad434228aaafb9e00ba526")
        || !matches(memory, 0x252d0, 0x1a, "792110e8b70393f1ae8b721081d624dd0b9be5213c1c6c25854a5cc6c469d530"))
        return reject("Deuteros Research turn entry lacks its owned dispatch or source");
    const auto pointer = read(memory, 0x19d24, 4);
    if (!pointer || *pointer != 0x19dfc || !read(memory, *pointer, 2))
        return reject("Deuteros Research turn status pointer is unowned or unsupported");
    const auto applied = memory.apply({"deuteros-research-turn-entry-" + std::to_string(memory.revision()),
        true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f98c},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0}}});
    if (!applied.accepted) return reject(applied.error);
    result.status_pointer = result.saved_a0 = *pointer;
    result.d0 = 0xd27;
    result.stop_before_address = 0x252e4;
    result.accepted = true;
    return result;
}

// $1faee stores the coordinate, calls $1fb00 and restores A4. Admit
// the normal coordinate branch only. The caller resumes at $252ea.
[[nodiscard]] inline DeuterosResearchTurnTextPositionEon advance_deuteros_research_turn_text_position(
    const DeuterosResearchTurnModeEntryEon& entry,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosResearchTurnTextPositionEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    if (!entry.accepted || entry.original_execution_observed || entry.stop_before_address != 0x252e4
        || entry.status_pointer != 0x19dfc || entry.saved_a0 != entry.status_pointer || entry.d0 != 0xd27
        || read(memory, 0x19d24, 4) != entry.status_pointer
        || read(memory, 0x1f98e, 1) != 0 || !read(memory, 0x1faec, 2)
        || !read(memory, 0x1f974, 4) || !graphics.generation || graphics.display_byte_count != 0x7d00
        || read(memory, 0x1f168, 4) != graphics.display_base
        || !matches(memory, 0x252d0, 0x1a, "792110e8b70393f1ae8b721081d624dd0b9be5213c1c6c25854a5cc6c469d530")
        || !matches(memory, 0x1faee, 0x12, "5b8177fa6a2b28835708a19d80e208866faef6e9267491b40f5f623c047acee7")
        || !matches(memory, 0x1fb00, 0x3a, "617e05e145ee984b224a3e2c58bcc7dfaa0cf66b91dfff98ecda2d7aca94a660"))
        return reject("Deuteros Research turn text position lacks its owned caller or display");
    const auto offset = 0x27U * 4U * 0x28U + 0x0dU;
    const auto cursor = (graphics.display_base & 0xffff0000U) | ((graphics.display_base + offset) & 0xffffU);
    if (static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || cursor != graphics.display_base + offset)
        return reject("Deuteros Research turn text cursor exceeds the owned display");
    const auto applied = memory.apply({"deuteros-research-turn-text-position-" + std::to_string(memory.revision()),
        true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1faec},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, entry.d0},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f974},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, cursor}}});
    if (!applied.accepted) return reject(applied.error);
    result.coordinate = entry.d0; result.cursor = cursor; result.offset = result.d0 = offset;
    result.stop_before_address = 0x252ea;
    result.accepted = true;
    return result;
}

} // namespace eon
