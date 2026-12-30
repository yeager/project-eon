#pragma once

#include "engine/deuteros_amiga_research_named_team_status_eon.hpp"
#include "engine/deuteros_amiga_research_descriptor_service_eon.hpp"
#include "engine/deuteros_amiga_research_descriptor_status_tail_eon.hpp"

namespace eon {

// The selected project returns to $252c6 with a named, qualified team.
// Position the status row before rendering the same team status as the
// ordinary entry path. The unchanged progress-two comparison enters $25374.
[[nodiscard]] inline DeuterosResearchNamedTeamStatusEon
advance_deuteros_research_named_descriptor_status(
    const DeuterosResearchDescriptorServiceEon& service,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory,
    std::string_view selected_language, const Translator& translator) {
    using namespace deuteros_action_button_detail;
    DeuterosResearchNamedTeamStatusEon rejected;
    rejected.error = "Deuteros named Research descriptor lacks its owned status prefix";
    if (!service.accepted || service.original_execution_observed || !service.generation
        || service.generation != graphics.generation || !service.selection_sequence
        || service.stop_before_address != 0x252c6
        || (service.record < 0x19e54U + 2U * 0x28U || service.record > 0x19e54U + 5U * 0x28U || (service.record - 0x19e54U) % 0x28U)
        || (read(memory, 0x19dfc, 2) != 1 && read(memory, 0x19dfc, 2) != 2)
        || read(memory, 0x19d24, 4) != 0x19dfc
        || read(memory, 0x19dff, 1) != (service.record - 0x19e54U) / 0x28U + 1U
        || !read(memory, 0x19dfe, 1) || !read(memory, 0x19e01, 1)
        || read(memory, 0x1f974, 4) != service.cursor_after
        || read(memory, 0x1f97c, 4) != 0x1c482 || read(memory, 0x1f98c, 1) != 1
        || read(memory, 0x1f98e, 1) != 0 || read(memory, 0x1fe54, 1) != 0
        || read(memory, 0x1f96c, 4) != 0x1f964 || read(memory, 0x1f970, 4) != 0x1f8ec
        || read(memory, 0x1f168, 4) != graphics.display_base || graphics.display_byte_count != 0x7d00
        || !matches(memory, 0x252c6, 0x44, "d82006bda6f5890da0c3ae64c53ae3c40e3a51b596d22e43d9abd4367d6db16e")
        || !matches(memory, 0x1fbce, 0x18, "2e3e72a406b9cc938d7429a29c7bdd70ab89e0683a6898df77226306d83269c9")
        || !matches(memory, 0x1f9ae, 0x24, "018a392989b7d394b882876f2083c87992cd352fbd5dcecf267cfda97bdd3c43")
        || !matches(memory, 0x1fa00, 0xbc, "d352d7f90052423ad8792cf2d0a5c849d1d830c10f1bbb7df9ce7e2c46467874")
        || !matches(memory, 0x1fb00, 0x3a, "617e05e145ee984b224a3e2c58bcc7dfaa0cf66b91dfff98ecda2d7aca94a660"))
        return rejected;
    const auto cursor = (graphics.display_base & 0xffff0000U)
        | ((graphics.display_base + 0x27U * 0xa0U + 0x0dU) & 0xffffU);
    if (cursor != graphics.display_base + 0x186dU) return rejected;
    auto next = memory;
    using Width = MemoryTransferElementWidth;
    const auto applied = next.apply({"deuteros-research-named-descriptor-position-"
        + std::to_string(service.generation) + "-" + std::to_string(service.selection_sequence), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f98c}, Width::byte, NativeRuntimeByteOrder::big_endian, 0},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1faec}, Width::word, NativeRuntimeByteOrder::big_endian, 0x0d27},
        {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f974}, Width::longword, NativeRuntimeByteOrder::big_endian, cursor},
        {4, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f970}, Width::longword, NativeRuntimeByteOrder::big_endian, 0x1f8ec},
        {5, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f96c}, Width::longword, NativeRuntimeByteOrder::big_endian, 0x1f964}}});
    if (!applied.accepted) { rejected.error = applied.error; return rejected; }
    const auto item = (service.record - 0x19e54U) / 0x28U + 1U;
    auto result = render_deuteros_research_named_team_status(service.generation,
        service.selection_sequence, item, *read(memory, 0x19dfe, 1), graphics, next, selected_language, translator,
        "-descriptor");
    if (result.accepted) memory = std::move(next);
    return result;
}

// The dispatcher and marker services use the same comparison receipt as
// the unassigned-team path. Preserve the native cursor and localized text
// when presenting the named path through that shared interface.
[[nodiscard]] inline DeuterosResearchDescriptorStatusTailEon
deuteros_research_named_descriptor_tail_receipt(const DeuterosResearchNamedTeamStatusEon& named) {
    DeuterosResearchDescriptorStatusTailEon tail;
    tail.accepted = named.accepted; tail.error = named.error;
    tail.generation = named.generation; tail.selection_sequence = named.selection_sequence;
    tail.comparison = named.comparison;
    if (!named.accepted) return tail;
    for (std::size_t i = 0; i < tail.text.size(); ++i) {
        auto& cell = tail.text[i];
        cell.accepted = true; cell.generation = named.generation;
        cell.selection_sequence = named.selection_sequence;
        cell.position = i ? named.label_cursor : named.name_cursor;
        cell.cursor_after = cell.position + (i ? named.localized[i].source_size : named.name.size());
        cell.source = i ? (named.localized[i].id == "deuteros.amiga.research.status-technician-german"
            ? 0x1cf34U : 0x1ce5eU) : named.name_source;
        cell.foreground = 0x1f964; cell.localized = named.localized[i];
    }
    return tail;
}

} // namespace eon
