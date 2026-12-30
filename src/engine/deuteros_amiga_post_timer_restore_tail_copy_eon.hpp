#pragma once

#include "engine/deuteros_amiga_post_timer_restore_register_eon.hpp"

namespace eon {

struct DeuterosPostTimerRestoreTailCopyEon {
    bool accepted = false, eon_copied = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0;
    std::uint32_t source = 0, destination = 0, byte_count = 0, stop_before_address = 0;
};

// $37f62 copies the current owned runtime bytes, including any mutations.
// The word-sized DBF count is $9392 bytes after the initial subtraction.
[[nodiscard]] inline DeuterosPostTimerRestoreTailCopyEon copy_deuteros_restored_view_tail(
    const DeuterosPostTimerVblankRegisterEon& registration, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosPostTimerRestoreTailCopyEon out;
    if (!registration.accepted || !registration.eon_registered || registration.original_execution_observed
        || !registration.generation || registration.stop_before_address != 0x37f62
        || registration.node != 0x204aa || registration.handler != 0x202ca || registration.data != 0x204c0
        || read(memory, 0x204b2, 1) != 2 || read(memory, 0x204b3, 1) != 0xc4
        || read(memory, 0x204b8, 4) != 0x204c0 || read(memory, 0x204bc, 4) != 0x202ca
        || !matches(memory, 0x37f62, 0x18, "baf6a553891a822783eb4b669432349c31304a65636b242135800327d32b36d3")) {
        out.error = "Restored view tail copy lacks its owned registration or source";
        return out;
    }
    const auto source = memory.read_linear_range(0x13006, 0x9392);
    if (!source) { out.error = "Restored view tail copy source is unowned"; return out; }
    NativeRuntimeEffectBatch effects{"deuteros-restored-view-tail-copy-" + std::to_string(registration.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    effects.effects.reserve(source->size());
    for (std::uint32_t i = 0; i < source->size(); ++i)
        effects.effects.push_back({i + 1U, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x66000U + i},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, (*source)[i]});
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { out.error = applied.error; return out; }
    out.generation = registration.generation; out.source = 0x13006; out.destination = 0x66000;
    out.byte_count = 0x9392; out.stop_before_address = 0x37f7a;
    out.eon_copied = out.accepted = true;
    return out;
}

} // namespace eon
