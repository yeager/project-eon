#pragma once
#include "engine/deuteros_amiga_research_turn_status_redraw_complete_eon.hpp"
#include "engine/deuteros_amiga_research_turn_glyph_continue_eon.hpp"

namespace eon {
struct DeuterosAmigaAutomaticResearchReturnEon {
    bool accepted = false;
    std::string error;
    std::uint32_t stop_before_address = 0;
};

// $252c6 calls indexed stream $80, then falls through to $252d0.
// $25372 returns directly from the mode handler to the JSR at $23e3e.
// The shared $22bb4 service remains a separate boundary.
[[nodiscard]] inline DeuterosAmigaAutomaticResearchReturnEon advance_deuteros_amiga_automatic_research_zero_return(
    const DeuterosResearchTurnRedrawCompleteEon& completed,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaAutomaticResearchReturnEon out;
    const auto reject = [&out](std::string error) { out.error = std::move(error); return out; };
    if (!completed.accepted || !completed.execution_id || !completed.dispatch.accepted
        || completed.dispatch.selected || completed.dispatch.record
        || completed.dispatch.stop_before_address != 0x252c6
        || read(memory, 0x19dff, 1) != 0 || read(memory, 0x19dfc, 2) != 0
        || read(memory, 0x19d24, 4) != 0x19dfc || read(memory, 0x1f98c, 1) != 0
        || read(memory, 0x1f98e, 1) != 0 || read(memory, 0x1f97c, 4) != 0x1c482
        || read(memory, 0x1f168, 4) != graphics.display_base
        || !matches(memory, 0x252c6, 0x44, "d82006bda6f5890da0c3ae64c53ae3c40e3a51b596d22e43d9abd4367d6db16e")
        || !matches(memory, 0x1fbce, 0x18, "2e3e72a406b9cc938d7429a29c7bdd70ab89e0683a6898df77226306d83269c9")
        || !matches(memory, 0x1f9b8, 0x1a, "d15a4fe158160fd3aee3a439755fa108a403d09bd0d92c72ce0fea3505c1f3e5")
        || !matches(memory, 0x1fa00, 0xbc, "d352d7f90052423ad8792cf2d0a5c849d1d830c10f1bbb7df9ce7e2c46467874")
        || !matches(memory, 0x23e28, 0x26, "e81b50ba1a3882427e4aa58d660e351cc750e6a9d7ad434228aaafb9e00ba526")
        || read(memory, 0x22d34, 2) != 5 || read(memory, 0x22d4a, 4) != 0x252d0)
        return reject("Automatic Research return lacks its owned zero dispatch or caller");
    const auto table = read(memory, 0x1c582, 2);
    if (!table) return reject("Automatic Research color stream table is unowned");
    const auto target = static_cast<std::int64_t>(0x1c482) + static_cast<std::int16_t>(*table);
    if ((target != 0x1ce7f && target != 0x1cf52)
        || !matches(memory, static_cast<std::uint32_t>(target), 3,
            "c1642c92374a3be5d8837e87b7ad7807fd3846e3cdf422daa5d27a1463504046"))
        return reject("Automatic Research color stream differs");
    const auto control = memory.read_linear_range(static_cast<std::uint32_t>(target), 3);
    if (!control || (*control)[0] != 0x10 || (*control)[1] != 15 || (*control)[2] != 0)
        return reject("Automatic Research color control differs");
    auto next = memory;
    const auto reset = next.apply({"automatic-research-reentry-" + std::to_string(completed.execution_id), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f96c}, MemoryTransferElementWidth::longword,
            NativeRuntimeByteOrder::big_endian, 0x1f964},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f98c}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::big_endian, 0}}});
    if (!reset.accepted) return reject(reset.error);
    DeuterosResearchTurnModeEntryEon entry;
    entry.accepted = true; entry.status_pointer = entry.saved_a0 = 0x19dfc;
    entry.d0 = 0xd27; entry.stop_before_address = 0x252e4;
    const auto position = advance_deuteros_research_turn_text_position(entry, graphics, next);
    const auto color = position.accepted ? advance_deuteros_research_turn_color(position, next)
                                         : DeuterosResearchTurnColorEon{};
    const auto first = color.accepted ? advance_deuteros_research_turn_first_glyph(entry, position, color, graphics, next)
                                      : DeuterosResearchTurnFirstGlyphEon{};
    if (!position.accepted || !color.accepted || !first.accepted)
        return reject(!position.accepted ? position.error : !color.accepted ? color.error : first.error);
    auto label = advance_deuteros_research_turn_glyph_continue(first, graphics, next);
    for (unsigned i = 0; label.accepted && !label.terminated && i < 8; ++i)
        label = advance_deuteros_research_turn_glyph_continue(label, graphics, next);
    if (!label.accepted || !label.terminated) return reject(label.error);
    const auto status = advance_deuteros_research_turn_status_after_label(label, graphics, next);
    if (!status.accepted) return reject(status.error);
    if (status.stop_before_address == 0x25372) {
        if (!matches(next, 0x25372, 2, "1ceeabf0c6a5a30bad12cdac0e3ab015a7188a42e6aebb556aad00bb9cd693ad")
            || read(next, 0x22d34, 2) != 5)
            return reject("Automatic Research RTS lacks its owned caller");
        out.stop_before_address = 0x23e40;
    } else if (status.stop_before_address == 0x25374 || status.stop_before_address == 0x25298)
        out.stop_before_address = status.stop_before_address;
    else return reject("Automatic Research status return is unsupported");
    out.accepted = true;
    memory = std::move(next);
    return out;
}
} // namespace eon
