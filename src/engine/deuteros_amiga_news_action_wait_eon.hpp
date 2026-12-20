#pragma once

#include "engine/deuteros_amiga_news_mode_return_eon.hpp"
#include "engine/deuteros_amiga_earth_city_graphics_service_eon.hpp"

namespace eon {

struct DeuterosAmigaNewsActionWaitEonResult {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, host_event_count = 0;
    std::uint32_t stop_before_address = 0;
    std::uint16_t input_word = 0;
    bool waiting_for_release = false, original_execution_observed = false;
};

// $223e4 waits, then $223ea tail-calls $2022a. A changed display
// stream must finish before this gate can be entered. The enclosing
// return frame is not inferred from the tail call.
[[nodiscard]] inline DeuterosAmigaNewsActionWaitEonResult
advance_deuteros_amiga_news_action_wait(const DeuterosAmigaNewsModeReturnEonResult& mode,
    const std::optional<DeuterosAmigaNewsActionWaitEonResult>& waiting,
    std::uint64_t host_event_count, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaNewsActionWaitEonResult result;
    if (!mode.accepted || mode.original_execution_observed || mode.cache_updated
        || !mode.generation || !mode.host_event_count || mode.stop_before_address != 0x223e4
        || !host_event_count
        || (waiting ? (!waiting->accepted || !waiting->waiting_for_release
            || waiting->generation != mode.generation || host_event_count <= waiting->host_event_count)
            : host_event_count != mode.host_event_count)
        || !matches(memory, 0x223de, 0x12, "1ce1a9b34b365e64b85f9dc961c634d9ddbd1525c6dc56f46ef080115117ee4a")
        || !matches(memory, 0x1f3e0, 0x18, "9375aa20ec5c6e7b136c76e3abdc7985aa5776d1fd11c59b1312ae154f9e323c")
        || !matches(memory, 0x2022a, 0xe, "d531500266a7f83626929266c34b919d4f283ea69520dd1dc7e94eede39a4379")
        || !matches(memory, 0x20238, 0x26, "197bd1cfa04de53069f1521f9cdcedab3f9d35ac9341efb2493f69ecfd84c2fd")) {
        result.error = "Deuteros News action wait lacks its owned caller or source";
        return result;
    }
    const auto inhibit = read(memory, 0x1ee16, 1), input = read(memory, 0x1ffd4, 2);
    if (!inhibit || !input || read(memory, 0x222be, 1) != 0) {
        result.error = "Deuteros News action wait input is unowned";
        return result;
    }
    result.generation = mode.generation;
    result.host_event_count = host_event_count;
    result.input_word = static_cast<std::uint16_t>(*input);
    if (!*inhibit && (*input & 3U)) {
        result.waiting_for_release = true;
        result.stop_before_address = 0x1f3ea;
        result.accepted = true;
        return result;
    }
    const auto sprite = read(memory, 0x1ffd8, 1);
    if (!sprite || *sprite > 1) {
        result.error = "Deuteros News action wait sprite state is unowned";
        return result;
    }
    if (!*sprite) {
        result.stop_before_address = 0x20238;
        result.accepted = true;
        return result;
    }
    const auto applied = memory.apply({"deuteros-news-action-wait-"
        + std::to_string(mode.generation) + "-" + std::to_string(host_event_count), true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffd9},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0}}});
    if (!applied.accepted) { result.error = applied.error; return result; }
    // $20236 consumes the enclosing frame. Its owner is not established here.
    result.stop_before_address = 0x20236;
    result.accepted = true;
    return result;
}

// $20238 activates the sprite, then $2022e clears the transition.
// The $20236 return still requires an enclosing caller frame.
[[nodiscard]] inline DeuterosAmigaNewsActionWaitEonResult
advance_deuteros_amiga_news_action_wait_graphics(
    const DeuterosAmigaNewsActionWaitEonResult& wait,
    DeuterosAmigaGraphicsEonCompatibilityService& graphics, NativeRuntimeMemory& memory) {
    DeuterosAmigaNewsActionWaitEonResult result;
    if (!wait.accepted || wait.original_execution_observed || wait.waiting_for_release
        || !wait.generation || !wait.host_event_count || wait.stop_before_address != 0x20238) {
        result.error = "Deuteros News action graphics lacks its owned wait";
        return result;
    }
    DeuterosAmigaEarthCityInputGateEonResult gate;
    gate.accepted = gate.eon_applied = true;
    gate.generation = wait.generation;
    gate.input_word = wait.input_word;
    gate.stop_before_address = wait.stop_before_address;
    gate.boundary = DeuterosAmigaEarthCityInputBoundary::graphics_service;
    const auto service = deuteros_title_graphics_service_detail::advance(gate, graphics, memory, 9, false);
    if (!service.accepted) { result.error = service.error; return result; }
    result = wait;
    result.stop_before_address = 0x20236;
    return result;
}

} // namespace eon
