#pragma once

#include "engine/deuteros_amiga_shuttle_draw_prefix_eon.hpp"

namespace eon {

// $3024e restores the saved caller registers after the glyph call. With
// D7.w=0, DBRA exits and the caller stores its packed flags at $222a6.
[[nodiscard]] inline bool finish_deuteros_shuttle_record_eon(
    NativeRuntimeMemory& memory, std::uint32_t record, const std::string& identity) {
    const auto prefix = deuteros_shuttle_draw_prefix_eon(memory, record);
    const auto code = memory.read_linear_range(0x3024e, 0x26);
    const auto flags = memory.read_linear_range(record + 3, 3);
    if (!prefix || !code || !flags || identity.empty()
        || to_hex(sha256(*code)) !=
            "cd3f2a2f281bc4b9c0501d4f7362ab97c3611f22d0510b2d54005cf6ddd622a7"
        ) return false;
    std::uint16_t value = static_cast<std::uint16_t>(prefix->d6_word & 0xff00U)
        | static_cast<std::uint8_t>(prefix->d6_word + (*flags)[2]);
    if ((*flags)[0] & 0x80U) {
        const auto condition = memory.read_linear_range(0x1bf36, 1);
        if (!condition) return false;
        if ((*condition)[0] == 0) value = 0;
    }
    return memory.apply({identity, true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x222a6},
        MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, value}}}).accepted;
}

} // namespace eon
