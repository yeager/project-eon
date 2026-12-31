#pragma once

#include "engine/deuteros_amiga_post_timer_view_input_send_eon.hpp"

namespace eon {

struct DeuterosPostTimerViewInputReturnEon {
    bool accepted = false, eon_remove_requested = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0;
    std::uint32_t request = 0, descriptor = 0, next_call_address = 0, next_argument = 0, stop_before_address = 0;
    std::int16_t next_vector = 0;
};

// Project the successful Eon SendIO policy for IND_REMHANDLER. The
// coordinator must retire its input registration before continuing. The
// next source instruction sequence prepares CloseDevice at $37fd8.
[[nodiscard]] inline DeuterosPostTimerViewInputReturnEon resume_deuteros_restored_view_input_remove(
    const DeuterosPostTimerViewInputSendEon& sent, const std::uint64_t active_generation,
    const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosPostTimerViewInputReturnEon out;
    if (!sent.accepted || sent.original_execution_observed || !active_generation
        || sent.generation != active_generation || sent.request != 0x1eefa || sent.descriptor != 0x1ef48
        || sent.call_address != 0x37fca || sent.return_address != 0x37fce || sent.vector != -462
        || sent.stop_before_address != 0x37fca || read(memory, 0x1ef16, 2) != 10
        || read(memory, 0x1ef22, 4) != 0x1ef48
        || !matches(memory, 0x37fca, 4, "be5bc8cd078f1277b6f0151c0eca528ee22df965fb3141c3048563d718023b87")
        || !matches(memory, 0x37fce, 0x1c, "aad1fa87f1b1b4bb7fa08f39ac2a4bd78fec8c24fa4180eb6fa43a427bb473d3")) {
        out.error = "Restored view input return lacks its owned command or generation";
        return out;
    }
    out.generation = active_generation; out.request = 0x1eefa; out.descriptor = 0x1ef48;
    out.next_call_address = out.stop_before_address = 0x37fd8;
    out.next_argument = 0x1eefa; out.next_vector = -450;
    out.eon_remove_requested = out.accepted = true;
    return out;
}

} // namespace eon
