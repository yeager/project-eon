#pragma once

#include "engine/deuteros_amiga_earth_shuttle_action_eon.hpp"
#include "engine/deuteros_amiga_earth_zoom_eon.hpp"

namespace eon {

struct DeuterosAmigaEarthShuttleDisplayEon {
    bool accepted = false, eon_rendered = false, original_execution_observed = false;
    std::string error;
    std::uint32_t stop_before_address = 0;
};

// $31e5a returns immediately for the clear context byte. $1f452 waits
// until the low word of the VBL counter advances by more than $28.
// $33394 takes the empty-record branch and calls the forward $2f7e8 zoom.
// Publish its final frame at $2f872, before the remaining palette/return
// service. The original code does not execute in this projection.
[[nodiscard]] inline DeuterosAmigaEarthShuttleDisplayEon
project_deuteros_amiga_earth_shuttle_display(const DeuterosAmigaEarthShuttleActionEon& action,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    DeuterosAmigaEarthShuttleDisplayEon out;
    const auto fail = [&out](std::string error) { out.error = std::move(error); return out; };
    const auto clock = read(memory, 0x20284, 4);
    if (!action.accepted || action.original_execution_observed || !action.generation
        || !action.host_event_count || action.stop_before_address != 0x33386
        || action.generation != graphics.generation || !clock
        || static_cast<std::uint16_t>(*clock - action.clock_before) <= 0x28U
        || static_cast<std::uint16_t>(*clock - action.clock_before) >= 0x8000U
        || graphics.display_byte_count != 0x7d00
        || graphics.display_base > 0x1000000U - 0x7d00U
        || (graphics.display_base < 0x2d3c0U && graphics.display_base + 0x7d00U > 0x256c0U)
        || read(memory, 0x1f168, 4) != graphics.display_base
        || read(memory, 0x19d28, 4) != 0x19e04 || read(memory, 0x19e08, 1) != 0
        || read(memory, 0x19d30, 4) != 0x1a376 || read(memory, 0x1a376, 2) != 0
        || read(memory, 0x1a379, 1) != 1 || read(memory, 0x3187a, 1) != 0
        || read(memory, 0x3f752, 1) != 0 || !read(memory, 0x3f7be, 2)
        || !matches(memory, 0x33386, 0x4e, "1d898d2ba492569f51ae43e13cfdfba606168cd4d779f8f998c907725cf0489a")
        || !matches(memory, 0x31e5a, 0x12, "e229c59150773c4b3eda031c3af0b41e3721b600c1a4c56d47a98c8ccd4d01e1")
        || !matches(memory, 0x1f452, 0x1c, "a2f70f353bed21b8a323b113454e2d89177240752b48d449417c9b31b045c3e1")
        || !matches(memory, 0x2f7e8, 0xa6, "e506ab960e700c4d306f7de98ec09f925390ca2916ac018a3e5db97535c77e30")
        || !matches(memory, 0x2f72e, 0xba, "f166a3ffaeb1d338247ea168a6d98ad23a43c7ab441560bd17c0fbe89aadbd3b")
        || !matches(memory, 0x2e1ae, 0x6a, "1fc371bcc5e13fc37556c7f2e5e45ab2337ee2d15ac12981ccee748eed87dc3c")
        || !matches(memory, 0x41bb4, 0xbe, "178f8da539c39647891d5a3c6c102f208446872a4b3f363e3eb8e47267bc8e8f")
        || !matches(memory, 0x41c72, 0x1d0, "2da98198508e0b825a55dc08377507d59100485f90849a6042b69b04d430952b")
        || !matches(memory, 0x41d44, 0xfe, "2735ba17fe828ae742140ae0e56eb04f6888887780b181d23745e38a6ad39351")
        || !matches(memory, 0x3fbf8, 0xb8, "a2301bf08c6c1c5615368687c620f17293d3f148e19934092854762ca91507b2")
        || !matches(memory, 0x75582, 6303, "0e996dcf5a3f8f2aa3e1de00b51eb9f832d7fa8c9995f2ae4bd66d4bc339e071")
        || !matches(memory, 0x44f10, 2272, "5f6b3702ac56c7992142db83dec8366aacaa704c615b7e254af843f9e94dfc50")
        || !matches(memory, 0x43940, 1152, "4dddf0c6780f091edd65387aa3818ac8c5ccc54a537124d0c65d68198f450ff1"))
        return fail("Earth shuttle display lacks its elapsed clock, owned source or state");
    const auto scratch_before = memory.read_linear_range(0x256c0, 0x7d00);
    const auto display_before = memory.read_linear_range(graphics.display_base, 0x7d00);
    const auto first = memory.read_linear_range(0x75582, 6303);
    const auto second = memory.read_linear_range(0x44f10, 2272);
    const auto third = memory.read_linear_range(0x43940, 1152);
    const auto row = memory.read_linear_range(0x3f7fa + 0x34 * 14, 14);
    const auto pending = read(memory, 0x3f7be, 2);
    if (!scratch_before || !display_before || !first || !second || !third || !row || !pending || ((*row)[0] & 0x80U))
        return fail("Earth shuttle display buffers or palette are unowned");
    auto scratch = *scratch_before;
    auto display = *display_before;
    const std::array<std::span<const std::uint8_t>, 3> sprites{*first, *second, *third};
    if (!deuteros_amiga_earth_zoom_detail::reconstruct(scratch, display, sprites, true))
        return fail("Earth shuttle display sprite geometry differs");
    NativeRuntimeEffectBatch effects{"deuteros-earth-shuttle-display-" + std::to_string(action.generation)
        + "-" + std::to_string(action.host_event_count), true, {}};
    const auto add = [&effects](std::uint32_t at, W width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    const auto publish = [&add](std::uint32_t base, const auto& before, const auto& after) {
        for (std::size_t i = 0; i < after.size(); ++i)
            if (before[i] != after[i]) add(base + static_cast<std::uint32_t>(i), W::byte, after[i]);
    };
    publish(0x256c0, *scratch_before, scratch);
    publish(graphics.display_base, *display_before, display);
    // $2f7e8 queues descriptor $34 for slots 2 and 3. $3fcb0
    // restores the saved final longword, which is the same descriptor.
    add(0x3f7be, W::word, *pending | 12U);
    for (unsigned slot : {2U, 3U}) for (unsigned i = 0; i < 14; ++i)
        add(0x3f7c2U + slot * 14U + i, W::byte, (*row)[i]);
    add(0x1f98e, W::word, 0);
    const auto applied = memory.apply(effects);
    if (!applied.accepted) return fail(applied.error);
    out.stop_before_address = 0x2f872;
    out.eon_rendered = out.accepted = true;
    return out;
}

} // namespace eon
