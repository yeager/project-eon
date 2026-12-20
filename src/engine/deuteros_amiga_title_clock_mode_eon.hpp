#pragma once

#include "engine/deuteros_amiga_title_clock_status_eon.hpp"

namespace eon {

// The mode test precedes the two distinct service calls. Stop at the
// selected call until its owned service has been established.
[[nodiscard]] inline std::optional<std::uint32_t>
deuteros_amiga_title_clock_mode_call(const DeuterosAmigaTitleClockStatusEonResult& status,
    const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    if (!status.accepted || !status.eon_applied || status.original_execution_observed
        || !status.generation || !status.pulse || status.stop_before_address != 0x20462
        || !matches(memory, 0x20462, 0x16, "db2bc0807cee40062a2dca6eb243060f26434102458146f83ad42c60cef0ad29"))
        return std::nullopt;
    const auto mode = read(memory, 0x22d34, 2);
    if (!mode) return std::nullopt;
    return *mode == 15 ? 0x2046cU : 0x20472U;
}

} // namespace eon
