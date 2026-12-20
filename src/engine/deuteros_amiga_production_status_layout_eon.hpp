#pragma once

#include "engine/deuteros_amiga_production_status_graphics_eon.hpp"
#include <tuple>

namespace eon {

// The saved status pointer at $24cc0 is still on the caller's stack at
// $24d0c. Only the zero-value branch is admitted here. The descriptor is
// written by the source before the separate graphics service is called.
[[nodiscard]] inline DeuterosAmigaProductionStatusLayoutEon
advance_deuteros_amiga_production_status_layout(const DeuterosAmigaProductionStatusKnownTextEon& text,
    const DeuterosAmigaProductionStatusGraphicsEon& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaProductionStatusLayoutEon result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!text.accepted || !text.eon_rendered || text.original_execution_observed
        || !graphics.accepted || !graphics.eon_rendered || graphics.original_execution_observed
        || !text.generation || text.generation != graphics.generation || !text.selection_sequence
        || text.selection_sequence != graphics.selection_sequence || !text.host_event_count
        || text.host_event_count != graphics.host_event_count || text.stop_before_address != 0x24d06
        || text.d0 || text.d1 != 0x881 || text.call_target != 0x41966
        || graphics.stop_before_address != 0x24d0c || graphics.source != 0x6c762
        || graphics.copied_bytes != 1104 || read(memory, 0x1f974, 4) != text.cursor_after
        || read(memory, 0x19d1e, 4) != 0x19dc6 || read(memory, 0x19dc9, 1) != 0)
        return reject("Deuteros Production layout lacks its owned zero-status caller");
    if (!matches(memory, 0x24cba, 10, "898895855e79162c616eaa2788d3ea29805f390841b209fe459124241b43d088")
        || !matches(memory, 0x24d06, 6, "ffdb1b64237a01c8a3b3897eb15fe56ea4b61e85311ae7727f854ca4c9cd2092")
        || !matches(memory, 0x24d0c, 0x16, "3662fe0b27d7ee84befe838838d2c74f38940d87426d2998834ba341fe95abf3")
        || !matches(memory, 0x24d80, 0x18, "ba75e8ad50f02fc4c2f3027556948b4dcba013ec6c0a55286ba6872970719979")
        || !matches(memory, 0x24d98, 6, "d24863f099c973ddfd0f1567378d2a5e15b9753567fb3e6f71f75f19b10471c6"))
        return reject("Deuteros Production layout code differs or is unowned");
    const auto progress = read(memory, 0x19dc8, 1);
    if (!progress) return reject("Deuteros Production layout progress is unowned");
    // Either zero test at $24d16/$24d1c reaches $24d80. The second
    // test is zero by the caller guard, even when progress is nonzero.
    NativeRuntimeEffectBatch effects{"deuteros-production-layout-" + std::to_string(text.generation)
        + "-" + std::to_string(text.host_event_count), true, {}};
    using Width = MemoryTransferElementWidth;
    for (const auto& [address, width, value] : std::array{
        std::tuple{0x41652U, Width::word, 0x72U},
        std::tuple{0x41654U, Width::longword, 0x0004002cU}}) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    }
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = text.generation; result.selection_sequence = text.selection_sequence;
    result.host_event_count = text.host_event_count; result.status_pointer = 0x19dc6;
    result.progress = *progress; result.descriptor = 0x41652;
    result.d0 = 0x44; result.d1 = 4; result.d2_low = *progress; result.a4 = 0x41654;
    result.stop_before_address = 0x24d98;
    result.eon_applied = result.accepted = true;
    return result;
}

} // namespace eon
