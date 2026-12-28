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
deuteros_amiga_shuttle_panel_owned_return(const NativeRuntimeMemory& memory) {
    const auto code = memory.read_linear_range(0x301b2, 0x4e);
    const auto header = memory.read_linear_range(0x3fb7a, 4);
    if (!code || !header || to_hex(sha256(*code)) !=
        "becaa49ea847dbb2af062c0fd4286a51690fdc2271ee1d2bc112dded12595d23") return std::nullopt;
    const auto flags = (*header)[3];
    return DeuterosShuttlePanelReturn{(flags & 12U) ? 0x301c0U : 0x301fcU, flags, (flags & 12U) != 0};
}

} // namespace eon
