#pragma once

#include "engine/deuteros_amiga_shuttle_display_status_number_eon.hpp"

namespace eon {

// $4060e tests the full first word, then the low byte of the second
// and bit zero of the third. Only read later words on the taken path.
[[nodiscard]] inline std::optional<std::uint32_t>
advance_deuteros_shuttle_display_input_gate_eon(
    const DeuterosShuttleDisplayCoordinateEon& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    const auto base=static_cast<std::uint64_t>(graphics.display_base);
    if (!graphics.generation || graphics.display_byte_count!=0x7d00
        || base+0x7d00U>0x1000000U || previous.stop_before!=0x4060e
        || (previous.cursor_after!=base+0x2a6U && previous.cursor_after!=base+0x2a7U)
        || read(memory,0x1f168,4)!=graphics.display_base
        || read(memory,0x1f974,4)!=previous.cursor_after
        || !matches(memory,0x4060e,0x20,"d7141455054c35842c0ae1de9abb316f0a09bcb91b26d89b13b8187955943c97"))
        return std::nullopt;
    const auto first=read(memory,0x1ffc8,2);
    if (!first) return std::nullopt;
    if (*first) return 0x40638;
    const auto second=read(memory,0x1ffce,2);
    if (!second) return std::nullopt;
    if ((*second&0xffU)<0xb4U) return 0x40638;
    const auto third=read(memory,0x1ffd4,2);
    if (!third) return std::nullopt;
    if (!(*third&1U)) return 0x40638;
    // The absolute jump operand is relocated from the original image.
    if (read(memory,0x4062e,4)!=0x37f56) return std::nullopt;
    return 0x37f56;
}

} // namespace eon
