#pragma once

#include "engine/deuteros_amiga_post_timer_bootstrap_request_return_eon.hpp"

namespace eon {

struct DeuterosPostTimerBootstrapProfileEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0;
    std::uint32_t table_address = 0, target = 0, stop_before_address = 0, return_address = 0;
    std::uint16_t d0_low = 0;
};

// ADF $2e92/30 SHA-256 e9099863e2bfeb07f63a6de1f95c378e7dd66cd6157ce2e8950eb40be77a2516.
// ADF $2e36/24 SHA-256 eb2233fd43e521b4881eb69c3ae28e81bb1ca6e33cd011e5f16e188d03fdfd4f.
// The service's D0 upper word is unobserved. Only the resulting low word
// and the indirect target are projected here.
[[nodiscard]] inline DeuterosPostTimerBootstrapProfileEon
advance_deuteros_post_timer_bootstrap_profile(const DeuterosPostTimerBootstrapHandoffEon& handoff,
    const DeuterosPostTimerBootstrapRequestReturnEon& returned, const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosPostTimerBootstrapProfileEon out;
    const auto profile = read(memory, 0x12a34, 2);
    if (!begin_deuteros_post_timer_bootstrap_reset(handoff, memory) || !returned.accepted
        || returned.original_execution_observed || returned.generation != handoff.generation
        || returned.stop_before_address != 0x12a92 || returned.call_address != 0x12a92
        || returned.vector != -0x1c8 || !returned.exec_base || read(memory, 4, 4) != returned.exec_base
        || read(memory, returned.request + 28, 2) != 0x8005 || !profile
        || !matches(memory, 0x12a92, 0x1e, "e9099863e2bfeb07f63a6de1f95c378e7dd66cd6157ce2e8950eb40be77a2516")
        || !matches(memory, 0x12a36, 24, "eb2233fd43e521b4881eb69c3ae28e81bb1ca6e33cd011e5f16e188d03fdfd4f")) {
        out.error = "Bootstrap profile lacks its owned service or source"; return out;
    }
    const auto index = static_cast<std::uint16_t>(*profile << 2U);
    const auto displacement = index < 0x8000U ? static_cast<std::int32_t>(index)
        : static_cast<std::int32_t>(index) - 0x10000;
    const auto address = static_cast<std::uint32_t>(0x12a36 + displacement);
    const auto target = read(memory, address, 4);
    if (!target || (*target & 1U) || *target >= 0x1000000U) {
        out.error = "Bootstrap profile target is unowned or invalid"; return out;
    }
    out.generation = handoff.generation; out.table_address = address; out.target = *target;
    out.d0_low = index; out.stop_before_address = 0x12aa8; out.return_address = 0x12aaa;
    out.accepted = true;
    return out;
}

} // namespace eon
