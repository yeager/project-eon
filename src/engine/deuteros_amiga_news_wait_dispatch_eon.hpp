#pragma once

#include "engine/deuteros_amiga_news_wait_input_eon.hpp"
#include "engine/deuteros_amiga_title_hit_selection_eon_compatibility_service.hpp"

namespace eon {

struct DeuterosAmigaNewsWaitDispatchEonResult {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0, host_event_count = 0;
    std::uint32_t stop_before_address = 0, action_target = 0, action_return = 0;
    std::uint16_t pointer_x = 0, pointer_y = 0;
    bool selector_ready = false, action_pending = false, original_execution_observed = false;
};

// $223ba selects the live hit map or the separate indirect action call.
// The latter remains pending until its target has an admitted adapter.
[[nodiscard]] inline DeuterosAmigaNewsWaitDispatchEonResult
advance_deuteros_amiga_news_wait_dispatch(const DeuterosAmigaNewsWaitInputEonResult& input,
    NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaNewsWaitDispatchEonResult result;
    const bool action = input.stop_before_address == 0x223bc;
    const bool selector = input.stop_before_address == 0x223f0;
    if (!input.accepted || !input.generation || !input.selection_sequence || !input.host_event_count
        || input.original_execution_observed || input.waiting_for_release || (!action && !selector)
        || input.selector_resumed != selector || action != ((input.input_word & 2U) != 0)
        || read(memory, 0x1ffd4, 2) != input.input_word || read(memory, 0x222be, 1) != 0
        || !matches(memory, 0x223aa, 0x16, "97c858771707df668dd25d26ac64e69b03bcb8d76bbd4f51ba6f694004d4d3af")
        || !matches(memory, 0x223bc, 0x24, "7d3189081e6e09cfa0e61fb44a615dd7bab2a46425bcf26431d6e1fc827686d9")
        || !matches(memory, 0x223f0, 0x370, "82dadd8a4a30271e9051f57913a6281a9861c0ff5baa44f0b136443932ed922b")) {
        result.error = "Deuteros News dispatch lacks its owned input or caller";
        return result;
    }
    result.generation = input.generation;
    result.selection_sequence = input.selection_sequence;
    result.host_event_count = input.host_event_count;
    if (selector) {
        const auto x = read(memory, 0x1ffc8, 2), y = read(memory, 0x1ffce, 2);
        if (!x || !y || *x >= 320U || *y >= 200U) {
            result.error = "Deuteros News selector coordinates are unowned or outside the viewport";
            return result;
        }
        result.pointer_x = static_cast<std::uint16_t>(*x);
        result.pointer_y = static_cast<std::uint16_t>(*y);
        result.selector_ready = true;
        result.stop_before_address = 0x223f0;
    } else {
        const auto pointer = read(memory, 0x222a2, 4);
        if (!pointer || (*pointer && ((*pointer & 1U) || *pointer < 0x13000U || *pointer >= 0x7fa00U))) {
            result.error = "Deuteros News action pointer is unowned or outside the title stage";
            return result;
        }
        NativeRuntimeEffectBatch effects{"deuteros-news-wait-dispatch-"
            + std::to_string(input.generation) + "-" + std::to_string(input.selection_sequence)
            + "-" + std::to_string(input.host_event_count), true, {{1,
            {NativeRuntimeAddressSpace::linear, std::nullopt, 0x3f77c},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 0}}};
        if (!*pointer) effects.effects.push_back({2,
            {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20a13},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0});
        const auto applied = memory.apply(effects);
        if (!applied.accepted) { result.error = applied.error; return result; }
        result.action_target = *pointer ? *pointer : 0x36a8cU;
        result.action_return = 0x223de;
        result.stop_before_address = 0x223dc;
        result.action_pending = true;
    }
    result.accepted = true;
    return result;
}

} // namespace eon
