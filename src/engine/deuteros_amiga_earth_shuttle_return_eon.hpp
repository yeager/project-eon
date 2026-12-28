#pragma once

#include "engine/deuteros_amiga_earth_shuttle_display_eon.hpp"
#include "engine/deuteros_amiga_earth_shuttle_callback_return_eon.hpp"
#include "engine/deuteros_amiga_display_prepare_eon.hpp"

namespace eon {

struct DeuterosAmigaEarthShuttleReturnEon {
    bool accepted = false, eon_rendered = false, original_execution_observed = false;
    std::string error;
    std::uint32_t stop_before_address = 0;
};

// Follow the empty cargo shuttle branch after the forward zoom. The
// callback has its own frame and effect identity. Publish atomically.
[[nodiscard]] inline DeuterosAmigaEarthShuttleReturnEon
advance_deuteros_amiga_earth_shuttle_return(std::uint64_t generation, std::uint64_t event,
    std::uint32_t boundary, const DeuterosAmigaGraphicsEonCheckpoint& graphics,
    NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    DeuterosAmigaEarthShuttleReturnEon out;
    const auto fail = [&out](std::string error) { out.error = std::move(error); return out; };
    const auto chassis = read(memory, 0x19da8, 1);
    const auto fuel = read(memory, 0x19db5, 1), flags = read(memory, 0x1a37b, 1);
    const auto lower = read(memory, 0x1301e, 2), available = read(memory, 0x1305e, 2);
    if (!generation || !event || generation != graphics.generation || boundary != 0x2f872
        || !chassis || *chassis >= 200 || !fuel || !flags
        || (*flags != 0x17 && *flags != 0x37) || ((*flags & 0x20U) && *fuel >= 200)
        || !lower || !available)
        return fail("Earth shuttle return inventory is unowned or outside the admitted branch");
    if (read(memory, 0x19d28, 4) != 0x19e04 || read(memory, 0x19e04, 2) != 1
        || read(memory, 0x19e06, 1) != 1 || read(memory, 0x19e08, 1) != 0)
        return fail("Earth shuttle return context differs");
    if (read(memory, 0x19d30, 4) != 0x1a376 || read(memory, 0x1a376, 2) != 0
        || read(memory, 0x1a379, 1) != 1 || read(memory, 0x1a37c, 1) != 0
        || read(memory, 0x1a382, 2) != 0 || read(memory, 0x1a38c, 2) != 0)
        return fail("Earth shuttle return record differs");
    if (read(memory, 0x19d16, 4) != 0x19d84
        || read(memory, 0x19d1a, 1) != 0 || read(memory, 0x1c374, 2) != 0
        || read(memory, 0x222aa, 4) != 0x20d62 || read(memory, 0x3f752, 1) != 0
        || !matches(memory, 0x2f872, 0x1c, "f85e49398ee689d282fc0771c85999d52ef69d0300b4cdc5254c999f27daa93e")
        || !matches(memory, 0x333f2, 0x8a, "0b7d4023a5fa8b39dfd0d2639e41acb3ad40d8bce4d7d026ca1e6c41c7205a93")
        || !matches(memory, 0x240e4, 0x74, "fbd373d0b3a4eab5323663c019d4e766724cefc215a2ab6de9b42cbf5e9a0f69")
        || !matches(memory, 0x36210, 0xa6, "8fbb650811050f0f36b989525dd0c96465bc6def5856214b30423a93bd9109c3")
        || !matches(memory, 0x36188, 0x88, "72e2d1eb16a3b32a28c7c38fa0ae46cf67c14f4e450f5607586156a395b0e1d8"))
        return fail("Earth shuttle return lacks its owned empty-shuttle branch");
    const auto row = memory.read_linear_range(0x3f7fa + 12U * 14U, 14);
    const auto pending = read(memory, 0x3f7be, 2);
    if (!row || ((*row)[0] & 0x80U) || !pending) return fail("Earth shuttle return palette is unowned");
    auto next = memory;
    NativeRuntimeEffectBatch effects{"deuteros-earth-shuttle-return-" + std::to_string(generation)
        + "-" + std::to_string(event), true, {}};
    const auto add = [&effects](std::uint32_t at, W width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    // $2f872 restores the normal stride and queues palette $0c.
    add(0x1f98e, W::word, 0); add(0x1f994, W::longword, 40); add(0x1f998, W::longword, 0x1f40);
    add(0x3f7be, W::word, *pending | 12U);
    for (unsigned slot : {2U, 3U}) for (unsigned i = 0; i < 14; ++i)
        add(0x3f7c2U + slot * 14U + i, W::byte, (*row)[i]);
    // $33408 uses type 1 -> index 2; $240e4 increments the chassis.
    add(0x19da8, W::byte, *chassis + 1U);
    if (*flags & 0x20U) add(0x19db5, W::byte, *fuel + 1U);
    // $36210 clears the shuttle type and its availability bit. The
    // cleared first word and $16(a1) prevent further $36188 calls.
    add(0x1a379, W::byte, 0);
    add(0x1301e, W::word, *lower & ~0x10U); add(0x1305e, W::word, *available & ~0x10U);
    auto applied = next.apply(effects);
    if (!applied.accepted) return fail(applied.error);
    const auto command = [&](std::uint16_t kind) {
        NativeRuntimeEffectBatch header{"deuteros-earth-shuttle-command-" + std::to_string(kind)
            + "-" + std::to_string(generation) + "-" + std::to_string(event), true, {
            {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x39396}, W::word,
                NativeRuntimeByteOrder::big_endian, kind},
            {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x3939c}, W::longword,
                NativeRuntimeByteOrder::big_endian, 0}}};
        auto applied_header = next.apply(header);
        std::string error;
        if (!applied_header.accepted) { out.error = applied_header.error; return false; }
        if (!prepare_deuteros_amiga_display(next, error)) { out.error = error; return false; }
        return true;
    };
    if (!command(4)) return out;
    const auto callback = advance_deuteros_amiga_nested_title_callback_owned(generation, 0x20d62,
        next, "-earth-shuttle-return");
    if (!callback.accepted) return fail(callback.error);
    const auto selector = advance_deuteros_amiga_callback_selector_owned(generation,
        callback.checkpoint.stop_before_address, next, "-earth-shuttle-return");
    if (!selector.accepted) return fail(selector.error);
    DeuterosAmigaEarthCityCallbackSelectorEonResult selected;
    selected.accepted = true; selected.callback = callback.checkpoint; selected.selector = selector.checkpoint;
    const auto returned = advance_deuteros_amiga_earth_shuttle_callback_return(selected, graphics, next);
    if (!returned.accepted) return fail(returned.error);
    // $3347c clears the context and jumps to $324f6.
    applied = next.apply({"deuteros-earth-shuttle-context-clear-" + std::to_string(generation)
        + "-" + std::to_string(event), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x19e04}, W::word,
            NativeRuntimeByteOrder::big_endian, 0},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x19e06}, W::byte,
            NativeRuntimeByteOrder::big_endian, 0},
        {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x19e08}, W::byte,
            NativeRuntimeByteOrder::big_endian, 0}}});
    if (!applied.accepted) return fail(applied.error);
    out.stop_before_address = 0x324f6;
    out.accepted = out.eon_rendered = true;
    memory = std::move(next);
    return out;
}

} // namespace eon
