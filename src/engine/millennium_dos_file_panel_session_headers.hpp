#pragma once

#include "engine/native_runtime_memory.hpp"
#include <array>
#include <optional>
#include <cstdint>

namespace eon {
using MillenniumDosFilePanelSessionHeaders =
    std::array<std::optional<std::array<std::uint8_t, 4>>, 4>;

// Overlay only explicitly owned session headers after the reference scan.
// The original release's bytes remain untouched.
[[nodiscard]] inline bool stage_millennium_dos_session_headers(
    NativeRuntimeMemory& memory, std::uint16_t cs, const MillenniumDosFilePanelSessionHeaders& headers) {
    if (!cs) return false;
    NativeRuntimeEffectBatch effects{"millennium-session-headers-" + std::to_string(memory.revision()), true, {}};
    for (unsigned slot = 0; slot < headers.size(); ++slot) {
        if (!headers[slot]) continue;
        const auto& h = *headers[slot];
        if (!h[0] || h[0] > 31 || h[1] < 1 || h[1] > 12) return false;
        for (unsigned i = 0; i < 4; ++i) {
            const auto offset = static_cast<std::uint16_t>(0xc642U + 4U * slot + i);
            if (!memory.read_dos_owned_byte(cs, offset)) return false;
            effects.effects.push_back({effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, cs, offset},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, h[i]});
        }
    }
    return effects.effects.empty() || memory.apply(effects).accepted;
}
} // namespace eon
