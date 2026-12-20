#pragma once

#include "engine/deuteros_amiga_research_selector_eon.hpp"
#include "engine/deuteros_amiga_callback_hover_text_eon.hpp"
#include "engine/deuteros_amiga_callback_button_prefix_eon.hpp"
#include "engine/deuteros_amiga_input_device_eon_compatibility_service.hpp"
#include "engine/deuteros_amiga_graphics_eon_compatibility_service.hpp"

namespace eon {

struct DeuterosAmigaResearchHoverLoopEon {
    bool accepted = false, queue_empty = false, timer_reset = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0, host_event_count = 0;
    std::uint32_t stop_before_address = 0;
};

// The unchanged selector's existing return model already handles the
// service and timer prefix. Continue only the empty response path here.
[[nodiscard]] inline DeuterosAmigaResearchHoverLoopEon
advance_deuteros_amiga_research_hover_loop_after_return(const DeuterosAmigaResearchSelectorEon& selected,
    const DeuterosAmigaCallbackSelectorReturnEonCheckpoint& returned, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaResearchHoverLoopEon result;
    if (!selected.accepted || selected.selection.selector_changed || !selected.generation
        || !selected.host_event_count || !selected.selection.sequence || !returned.eon_applied
        || returned.original_execution_observed || returned.generation != selected.generation
        || read(memory, 0x22292, 4) != selected.selection.selector_identity
        || !matches(memory, 0x40574, 12, "0c676a12208e4a1fe7a8a84a202c655eb7674a5a63cb2bcf5259e0cf67944e49")) {
        result.error = "Deuteros Research loop lacks its owned selector return"; return result;
    }
    const auto stop = returned.stop_before_address;
    if (stop != 0x22bbc && stop != 0x23e60 && stop != 0x405b6 && stop != 0x405d0 && stop != 0x40638) {
        result.error = "Deuteros Research selector return is outside the loop"; return result;
    }
    result.stop_before_address = stop;
    if (stop == 0x40638) {
        const auto pending = read(memory, 0x1eed6, 2);
        if (!pending || !matches(memory, 0x40638, 6, "88e2b3531aa5cb582d1ed1a672f9a524c89cbdf572c7a7d77c8cc7f4e6db695d")
            || !matches(memory, 0x1f238, 0x22, "9c0ffcff9d88feedca2b8079b14f5a32fb51dac94bee60e1c477c746e7c6c4f0")
            || !matches(memory, 0x4063e, 4, "bf0171baee0f81083b9f6115600dfc7cc54cfc2ffd13d770b217289f7d2d2236")
            || !matches(memory, 0x40670, 4, "946d17008ce7695dd09395a09a29cc1134317a6bdbb5a44798c6756d63a616d3")) {
            result.error = "Deuteros Research response queue lacks its owned source or state"; return result;
        }
        if (!*pending) { result.queue_empty = true; result.stop_before_address = 0x40574; }
    }
    result.generation = selected.generation; result.selection_sequence = selected.selection.sequence;
    result.host_event_count = selected.host_event_count; result.timer_reset = returned.timer_reset;
    result.accepted = true; return result;
}

// SDL motion updates the two pointer words by Eon host policy. The original
// hit map then runs on those owned coordinates.
[[nodiscard]] inline DeuterosAmigaResearchSelectorEon
advance_deuteros_amiga_research_hover_motion(const DeuterosAmigaResearchHoverLoopEon& loop,
    const DeuterosAmigaResearchSelectorEon& previous, const DeuterosAmigaInputDeviceEonHostEvent& event,
    const DeuterosAmigaInputDeviceEonResult& input, DeuterosAmigaTitleHitSelectionEonCompatibilityService& hit,
    const DeuterosAmigaTitleActionDispatchProfile& profile, std::span<const std::uint8_t> stage,
    std::uint32_t destination, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaResearchSelectorEon result;
    const auto& prior = hit.last_selection_outcome();
    const auto word = read(memory, 0x1ffd4, 2);
    if (!loop.accepted || !loop.queue_empty || loop.stop_before_address != 0x40574
        || !previous.accepted || loop.generation != previous.generation
        || loop.selection_sequence != previous.selection.sequence || !prior || *prior != previous.selection
        || hit.generation() != loop.generation || !input.accepted || input.checkpoint.generation != loop.generation
        || input.checkpoint.host_event_count <= loop.host_event_count
        || input.checkpoint.last_event_code != std::optional<std::uint16_t>{0xff}
        || input.checkpoint.last_mouse_x != std::optional{event.mouse_x}
        || input.checkpoint.last_mouse_y != std::optional{event.mouse_y}
        || event.kind != DeuterosAmigaInputDeviceEonHostEventKind::mouse_motion || event.repeated
        || event.mouse_x >= 320 || event.mouse_y >= 200 || !word || (*word & 3U)
        || !matches(memory, 0x40574, 12, "0c676a12208e4a1fe7a8a84a202c655eb7674a5a63cb2bcf5259e0cf67944e49")) {
        result.error = "Deuteros Research motion lacks its owned loop or later host event"; return result;
    }
    auto next = memory;
    auto next_hit = hit;
    const auto mapped = next.apply({"deuteros-research-hover-motion-" + std::to_string(loop.generation)
        + "-" + std::to_string(input.checkpoint.host_event_count), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffc8},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, event.mouse_x},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffce},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, event.mouse_y}}});
    if (!mapped.accepted) { result.error = mapped.error; return result; }
    const auto selected = next_hit.advance(next_hit.last_sequence() + 1U, 0x223f0, profile, stage, destination, next);
    if (!selected.accepted || !selected.outcome) { result.error = selected.error; return result; }
    result.generation = loop.generation; result.host_event_count = input.checkpoint.host_event_count;
    result.previous_selection_sequence = previous.selection.sequence;
    result.selection = *selected.outcome; result.accepted = true;
    memory = std::move(next); hit = std::move(next_hit); return result;
}

// The rendered stream returns through $1fbae to $4057a. Admit the
// clear-service, non-expired timer path, then the empty response queue.
[[nodiscard]] inline DeuterosAmigaResearchHoverLoopEon
advance_deuteros_amiga_research_hover_loop(const DeuterosAmigaResearchSelectorEon& selected,
    const DeuterosAmigaHoverTextEonCheckpoint& text, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaResearchHoverLoopEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    if (!selected.accepted || !selected.generation || !selected.host_event_count
        || !selected.selection.selector_changed || !selected.selection.selector_identity
        || selected.selection.selector_identity >= 0x200U
        || !text.eon_rendered || text.original_execution_observed || text.generation != selected.generation
        || text.selection_sequence != selected.selection.sequence || text.stop_before_address != 0x1fbae
        || !text.source_size || text.cursor_after != text.cursor + text.source_size
        || read(memory, 0x1f974, 4) != text.cursor_after || read(memory, 0x1f98c, 1) != 0
        || read(memory, 0x22292, 4) != selected.selection.selector_identity
        || read(memory, 0x2229e, 2) != selected.selection.selector_index
        || read(memory, 0x20291, 1) != 0 || read(memory, 0x20290, 1) != 0
        || read(memory, 0x222be, 1) != 0
        || !matches(memory, 0x2248c, 0x14, "8d502b5f1305218a1c6470f721be3bf1f310a4cbc9ed746de30120fa4878615a")
        || !matches(memory, 0x1fbae, 4, "d3df7f0d34f02070fec81ffbad9a42fb8db973fa596356bf3e6ec16cd63be3ab")
        || !matches(memory, 0x40574, 12, "0c676a12208e4a1fe7a8a84a202c655eb7674a5a63cb2bcf5259e0cf67944e49")
        || !matches(memory, 0x23e4e, 14, "3a2a425355d3646950f226a7e75ba5be922d3912f0a0503c9ff20bad089af4c1")
        || !matches(memory, 0x22bb4, 22, "ba78a4c7a736442cecfdc2d386f78f739f534681ab1dd51fadb4d7bbfffd17c9")
        || !matches(memory, 0x40580, 0x50, "30d6e88c20d6d8c2b47a52bec6ecc7b1cfa45fb90b99e7d02648c8c642742a61"))
        return reject("Deuteros Research hover return lacks its owned text or clear service path");
    const auto old_x = read(memory, 0x40414, 2), timer = read(memory, 0x40410, 4);
    const auto x = read(memory, 0x1ffc8, 2), y = read(memory, 0x1ffce, 2);
    const auto display = read(memory, 0x1bf36, 1);
    if (!old_x || !timer || !x || !y || *x != selected.selection.mouse_x
        || *y != selected.selection.mouse_y || !display)
        return reject("Deuteros Research hover loop state is unowned");
    const bool reset = *old_x != *x;
    const auto after = reset ? 0U : *timer;
    if (after >= 0xea60U) {
        const auto inhibit = read(memory, 0x22d34, 2);
        if (!inhibit) return reject("Deuteros Research hover timer inhibit is unowned");
        if (*inhibit != 0x11U) {
            result.generation = selected.generation; result.selection_sequence = selected.selection.sequence;
            result.host_event_count = selected.host_event_count; result.stop_before_address = 0x405b6;
            result.accepted = true; return result;
        }
    }
    std::uint32_t stop = *display ? 0x405d0U : 0x40638U;
    bool empty = false;
    if (stop == 0x40638) {
        const auto pending = read(memory, 0x1eed6, 2);
        if (!pending || !matches(memory, 0x40638, 6, "88e2b3531aa5cb582d1ed1a672f9a524c89cbdf572c7a7d77c8cc7f4e6db695d"))
            return reject("Deuteros Research response queue is unowned");
        // The six-byte call is checked separately below. A queued byte
        // requires the response service and remains at its call boundary.
        if (!*pending) {
            if (!matches(memory, 0x1f238, 0x22, "9c0ffcff9d88feedca2b8079b14f5a32fb51dac94bee60e1c477c746e7c6c4f0")
                || !matches(memory, 0x4063e, 4, "bf0171baee0f81083b9f6115600dfc7cc54cfc2ffd13d770b217289f7d2d2236")
                || !matches(memory, 0x40670, 4, "946d17008ce7695dd09395a09a29cc1134317a6bdbb5a44798c6756d63a616d3"))
                return reject("Deuteros Research empty response path lacks its owned source");
            empty = true; stop = 0x40574;
        }
    }
    if (reset) {
        const auto applied = memory.apply({"deuteros-research-hover-loop-" + std::to_string(selected.generation)
            + "-" + std::to_string(selected.selection.sequence), true, {
            {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x40414},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, *x},
            {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x40410},
                MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, 0}}});
        if (!applied.accepted) return reject(applied.error);
    }
    result.generation = selected.generation; result.selection_sequence = selected.selection.sequence;
    result.host_event_count = selected.host_event_count; result.stop_before_address = stop;
    result.queue_empty = empty; result.timer_reset = reset; result.accepted = true;
    return result;
}

struct DeuterosAmigaResearchHoverClickEon {
    bool accepted = false;
    std::string error;
    DeuterosAmigaCallbackButtonPrefixEonCheckpoint button;
    std::optional<DeuterosAmigaTitlePreDispatchOutcome> dispatch;
};

// A later left press re-enters $40574 and $222c0. The button prefix
// precedes the selected action's pre-dispatch service.
[[nodiscard]] inline DeuterosAmigaResearchHoverClickEon
advance_deuteros_amiga_research_hover_click(const DeuterosAmigaResearchHoverLoopEon& loop,
    const DeuterosAmigaResearchSelectorEon& selected,
    const DeuterosAmigaInputDeviceEonHostEvent& event, const DeuterosAmigaInputDeviceEonResult& input,
    DeuterosAmigaTitleHitSelectionEonCompatibilityService& hit,
    const DeuterosAmigaTitleActionDispatchProfile& profile, std::span<const std::uint8_t> stage,
    std::uint32_t destination, NativeRuntimeMemory& memory,
    DeuterosAmigaGraphicsEonCompatibilityService* graphics = nullptr) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaResearchHoverClickEon result;
    const auto& prior = hit.last_selection_outcome();
    if (!loop.accepted || !loop.queue_empty || loop.stop_before_address != 0x40574
        || !selected.accepted || loop.generation != selected.generation
        || loop.selection_sequence != selected.selection.sequence || !prior || *prior != selected.selection
        || hit.generation() != loop.generation || !selected.selection.selector_identity
        || !input.accepted || input.checkpoint.generation != loop.generation
        || input.checkpoint.host_event_count <= loop.host_event_count
        || input.disposition != DeuterosAmigaInputDeviceEonHostEventDisposition::wrote_rawmouse_state
        || input.checkpoint.last_event_code != std::optional<std::uint16_t>{0x68}
        || event.kind != DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_down
        || event.mouse_button != 1 || event.repeated
        || read(memory, 0x1ffc8, 2) != selected.selection.mouse_x
        || read(memory, 0x1ffce, 2) != selected.selection.mouse_y
        || !matches(memory, 0x40574, 12, "0c676a12208e4a1fe7a8a84a202c655eb7674a5a63cb2bcf5259e0cf67944e49")
        || !matches(memory, 0x222c0, 12, "bf6ba02a13452012285da2d42206886fe60363e05819d4ce8c7c7f4d3dd4d1c9")) {
        result.error = "Deuteros Research hover click lacks its owned loop, selection or left press";
        return result;
    }
    auto next = memory;
    auto next_hit = hit;
    std::optional<DeuterosAmigaGraphicsEonCompatibilityService> next_graphics;
    if (graphics) next_graphics = *graphics;
    const auto button = advance_deuteros_amiga_callback_button_prefix_owned(
        loop.generation, 0x222cc, input.checkpoint.host_event_count, next);
    if (!button.accepted || button.checkpoint.pointer_x != selected.selection.mouse_x
        || button.checkpoint.pointer_y != selected.selection.mouse_y) {
        result.error = button.accepted ? "Deuteros Research hover click moved outside its selection" : button.error;
        return result;
    }
    if (button.checkpoint.stop_before_address == 0x22354 && selected.selection.dispatch_target) {
        const auto dispatch = next_hit.advance_pre_dispatch(selected.selection.sequence, selected.selection,
            profile, stage, destination, next, next_graphics ? &*next_graphics : nullptr);
        if (!dispatch.accepted || !dispatch.outcome) { result.error = dispatch.error; return result; }
        result.dispatch = *dispatch.outcome;
    }
    result.button = button.checkpoint; result.accepted = true;
    memory = std::move(next); hit = std::move(next_hit);
    if (graphics) *graphics = std::move(*next_graphics);
    return result;
}

} // namespace eon
