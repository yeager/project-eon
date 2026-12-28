#pragma once

#include "data/sha256.hpp"
#include "engine/native_runtime_memory.hpp"
#include <cstdint>
#include <optional>

namespace eon {

struct DeuterosShuttlePanelReturn {
    std::uint32_t next_address;
    std::uint16_t flags;
    bool draw_indicator;
};
[[nodiscard]] inline std::optional<DeuterosShuttlePanelReturn>
deuteros_amiga_shuttle_panel_owned_return(const NativeRuntimeMemory& memory, std::uint32_t record) {
    if (record < 0x1a376 || record >= 0x1a376 + 16 * 0x18
        || (record - 0x1a376) % 0x18 != 0) return std::nullopt;
    const auto code = memory.read_linear_range(0x301b2, 0x4e);
    // $301b0 restores A0 to the selected shuttle record after drawing.
    const auto header = memory.read_linear_range(record, 4);
    if (!code || !header || to_hex(sha256(*code)) !=
        "becaa49ea847dbb2af062c0fd4286a51690fdc2271ee1d2bc112dded12595d23") return std::nullopt;
    const auto flags = (*header)[3];
    if (flags == 1) {
        const auto continuation = memory.read_linear_range(0x301fc, 0x1e);
        if (!continuation || to_hex(sha256(*continuation)) !=
            "0210986b0c713fc9fe3b90cbf8a4a20849d795c54d78e8c5de0613d085d0bc52")
            return std::nullopt;
        // The new shuttle's low two bits select $3021a with D1=0,
        // D3.w=$8100 and D7=0. The next instruction remains separate.
        return DeuterosShuttlePanelReturn{0x3021a, flags, false};
    }
    return DeuterosShuttlePanelReturn{(flags & 12U) ? 0x301c0U : 0x301fcU, flags, (flags & 12U) != 0};
}

} // namespace eon
