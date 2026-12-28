#pragma once

#include "engine/deuteros_amiga_callback_button_prefix_eon.hpp"
#include "engine/deuteros_amiga_callback_action_wait_eon.hpp"
#include "engine/deuteros_amiga_title_hit_selection_eon_compatibility_service.hpp"

namespace eon {

struct DeuterosAmigaEarthShuttleActionEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, host_event_count = 0;
    std::uint32_t stop_before_address = 0;
    std::uint32_t clock_before = 0;
};

// $332f4: the newly built shuttle has no pending status, fuel counter,
// or cargo. Follow the clear branches and the two palette queue calls.
// $33386 calls a separate display service, which remains a boundary.
[[nodiscard]] inline DeuterosAmigaEarthShuttleActionEon
advance_deuteros_amiga_earth_shuttle_action(
    const DeuterosAmigaCallbackButtonPrefixEonCheckpoint& button,
    const DeuterosAmigaTitleHitSelectionOutcome& selection,
    const DeuterosAmigaTitlePreDispatchOutcome& dispatch, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    DeuterosAmigaEarthShuttleActionEon out;
    const auto fail = [&out](std::string error) { out.error = std::move(error); return out; };
    if (!button.eon_applied || button.original_execution_observed || !button.generation
        || !button.host_event_count || button.stop_before_address != 0x22354 || !(button.input_word & 1U)
        || !selection.sequence || selection.selector_identity != 0xf4 || selection.selector_index != 0x56
        || selection.dispatch_target != 0x332f4 || selection.mouse_x != button.pointer_x
        || selection.mouse_y != button.pointer_y || dispatch.sequence != selection.sequence
        || dispatch.selector_identity != 0xf4 || dispatch.selector_index != 0x56
        || dispatch.action_target != 0x332f4 || dispatch.stop_before_address != 0x2238e
        || read(memory, 0x22292, 4) != 0xf4 || read(memory, 0x2229e, 2) != 0x56
        || read(memory, 0x222b2, 4) != 0x216ec || read(memory, 0x222b6, 4) != 0x21850
        || read(memory, 0x19d30, 4) != 0x1a376 || read(memory, 0x1a379, 1) != 1
        || read(memory, 0x1a37c, 1) != 0 || read(memory, 0x1a37d, 1) != 0
        || read(memory, 0x1a386, 2) != 0 || read(memory, 0x1c374, 2) != 0
        || read(memory, 0x3f752, 1) != 0
        || !matches(memory, 0x332f4, 0x68, "b1d8f61113cc612df8fe3647bfaa311e9cc2ae6048965476bba13fd420715578")
        || !matches(memory, 0x39982, 0x52, "59233905f1a3a76c3b9e8a622366e6797936a0b4495d96559875030ff1138e5a")
        || !matches(memory, 0x366e8, 0x1e, "86a8fdb6a68311aacdc0bd6fdde2f1f5da611896599181f2b3262e4b9eaf4d8b")
        || !matches(memory, 0x36730, 0x5a, "dabba951f463b19d77316c310d4e747fa6fd6b39e14bf298bf584b43e1dc2b34")
        || !matches(memory, 0x3349e, 0x48, "d4402d7c56f7787a1760c14edf95337933c99046dfd7bb611fa85793a0122b67")
        || !matches(memory, 0x336cc, 0xe, "dcb5e8d6a61ab2704fcc79934f5dc75f5916a229e203fab42369babddeb32bdf")
        || !matches(memory, 0x3fbf8, 0xb8, "a2301bf08c6c1c5615368687c620f17293d3f148e19934092854762ca91507b2"))
        return fail("Earth shuttle action lacks its owned input, record or source");
    const auto first = memory.read_linear_range(0x3f8f6, 14); // D0=$12
    const auto last = memory.read_linear_range(0x3f7fa, 14);  // D0=0
    const auto pending = read(memory, 0x3f7be, 2);
    const auto clock = read(memory, 0x20284, 4);
    if (!first || !last || ((*first)[0] & 0x80U) || ((*last)[0] & 0x80U) || !pending || !clock)
        return fail("Earth shuttle palette rows or queue are unowned");
    // Both calls set bit 3 and write the fourth queue slot. The second
    // replaces the first before the next display service.
    NativeRuntimeEffectBatch effects{"deuteros-earth-shuttle-action-"
        + std::to_string(button.generation) + "-" + std::to_string(button.host_event_count), true, {}};
    effects.effects.push_back({1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x3f7be},
        W::word, NativeRuntimeByteOrder::big_endian, *pending | 8U});
    for (unsigned i = 0; i < 14; ++i) effects.effects.push_back({effects.effects.size() + 1U,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x3f7deU + i},
        W::byte, NativeRuntimeByteOrder::big_endian, (*last)[i]});
    const auto applied = memory.apply(effects);
    if (!applied.accepted) return fail(applied.error);
    out.generation = button.generation; out.host_event_count = button.host_event_count;
    out.clock_before = *clock;
    out.stop_before_address = 0x33386; out.accepted = true;
    return out;
}

} // namespace eon
