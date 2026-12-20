#pragma once

#include "engine/deuteros_amiga_research_descriptor_status_tail_eon.hpp"
#include "engine/deuteros_amiga_research_action_return_eon.hpp"

namespace eon {

struct DeuterosResearchDescriptorNoneEon {
    bool accepted = false;
    std::string error;
    DeuterosResearchStatusNoneEon text;
    DeuterosResearchAfterNoneEon comparison;
};

// $252f8 branches to $2532c when no team is assigned. The selected
// project remains selected; only the displayed team name is None.
[[nodiscard]] inline DeuterosResearchDescriptorNoneEon
advance_deuteros_research_descriptor_none(const DeuterosResearchDescriptorServiceEon& service,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosResearchDescriptorNoneEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    if (!service.accepted || service.original_execution_observed || !service.generation
        || service.generation != graphics.generation || !service.selection_sequence
        || service.stop_before_address != 0x252c6 || read(memory, 0x19dfc, 2) != 0
        || read(memory, 0x19d24, 4) != 0x19dfc
        || read(memory, 0x19dff, 1) != (service.record - 0x19e54U) / 0x28U + 1U
        || read(memory, 0x19dfe, 1) != 3 || read(memory, 0x19e01, 1) != 3
        || read(memory, 0x1f974, 4) != service.cursor_after
        || read(memory, 0x1f168, 4) != graphics.display_base || graphics.display_byte_count != 0x7d00
        || !matches(memory, 0x252c6, 0x44, "d82006bda6f5890da0c3ae64c53ae3c40e3a51b596d22e43d9abd4367d6db16e")
        || !matches(memory, 0x2532c, 0x32, "86ac7faa5a76eb07ccdaa49d0b18dff4b87475f75e80c4b082cb7820b8cdbd61"))
        return reject("Deuteros Research descriptor None lacks its owned status caller");
    const auto cursor = (graphics.display_base & 0xffff0000U)
        | ((graphics.display_base + 0x27U * 0xa0U + 0x0dU) & 0xffffU);
    if (cursor != graphics.display_base + 0x27U * 0xa0U + 0x0dU)
        return reject("Deuteros Research descriptor None crosses the display segment");
    auto next = memory;
    using Width = MemoryTransferElementWidth;
    const auto applied = next.apply({"deuteros-research-descriptor-none-" + std::to_string(service.generation)
        + "-" + std::to_string(service.selection_sequence), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f98c}, Width::byte, NativeRuntimeByteOrder::big_endian, 0},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1faec}, Width::word, NativeRuntimeByteOrder::big_endian, 0x0d27},
        {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f974}, Width::longword, NativeRuntimeByteOrder::big_endian, cursor},
        {4, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f970}, Width::longword, NativeRuntimeByteOrder::big_endian, 0x1f8ec},
        {5, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f96c}, Width::longword, NativeRuntimeByteOrder::big_endian, 0x1f964}}});
    if (!applied.accepted) return reject(applied.error);
    DeuterosAmigaResearchStatusZeroReturnEon positioned;
    positioned.accepted = positioned.eon_applied = true; positioned.generation = service.generation;
    positioned.selection_sequence = service.selection_sequence; positioned.cursor = cursor;
    positioned.stop_before_address = 0x2532e;
    result.text = advance_deuteros_research_status_none(positioned, graphics, next);
    if (!result.text.accepted) return reject(result.text.error);
    if (read(next, 0x19dfe, 1) != 3 || read(next, 0x19e01, 1) != 3
        || !matches(next, 0x2534e, 0x26, "461859409fd74b2d8b1a183fa81df9ebac16719176e51a378a2b83ec21b297af"))
        return reject("Deuteros Research descriptor None comparison changed");
    const auto clear = next.apply({"deuteros-research-descriptor-none-return-" + std::to_string(service.generation)
        + "-" + std::to_string(service.selection_sequence), true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f98c}, Width::byte, NativeRuntimeByteOrder::big_endian, 0}}});
    if (!clear.accepted) return reject(clear.error);
    result.comparison.accepted = true; result.comparison.generation = service.generation;
    result.comparison.selection_sequence = service.selection_sequence; result.comparison.status_pointer = 0x19dfc;
    result.comparison.path = DeuterosResearchAfterNonePath::return_to_caller;
    result.comparison.stop_before_address = 0x25372;
    result.accepted = true; memory = std::move(next);
    return result;
}

// Shared dispatcher epilogue for the two verified descriptor return paths.
[[nodiscard]] inline DeuterosAmigaResearchActionReturnEon
finish_deuteros_research_descriptor_return(std::uint64_t generation, std::uint64_t sequence,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaResearchActionReturnEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    const auto gate = read(memory, 0x222be, 1);
    if (!generation || generation != graphics.generation || !sequence
        || read(memory, 0x1f98c, 1) != 0 || read(memory, 0x1f168, 4) != graphics.display_base
        || graphics.display_byte_count != 0x7d00 || !gate || *gate > 1 || !read(memory, 0x1be86, 1)
        || !read(memory, 0x22d34, 2) || !read(memory, 0x222b2, 4)
        || read(memory, 0x212b0U + 55U * 4U, 4) != 0x2553e
        || !matches(memory, 0x2553e, 0x82, "e0352038b08fd71b25481100913c88d412491ce87809c4bc01895bd5c32c69a3")
        || !matches(memory, 0x2238e, 0x1c, "beae4df27d2bc8de941028dc37fa9e4c43bf39fa58e36c6166bfe61f3e04626a")
        || !matches(memory, 0x20aa6, 0x16, "7dfe679963892a22157014066b100aadc35510794cca6b00e09136a42164d4af"))
        return reject("Deuteros Research grid return lacks its owned dispatcher");
    std::uint32_t value = 0, detail = 0;
    bool changed = false;
    if (!*gate) {
        const auto ui_value = read(memory, 0x19d48, 1), ui_detail = read(memory, 0x19d1a, 1);
        const auto cached_value = read(memory, 0x1be88, 4), cached_detail = read(memory, 0x1be8c, 4);
        if (!ui_value || !ui_detail || !cached_value || !cached_detail
            || !matches(memory, 0x20abc, 0x64, "5c666e06f882d040fba79c0826b87292765d1bdfa00843e5a00e58b98ea948bf")
            || !matches(memory, 0x20b20, 0x40, "ce37adf4365e9e70ee31e3b23a56ffac125ba5671ac803aeca64b5e571b7a87e"))
            return reject("Deuteros Research grid return lacks its mode cache");
        value = 0x80000000U | *ui_value;
        detail = 0xf0U + (*ui_detail == 0 ? 1U + (*ui_value != 0 ? 1U : 0U) : 0U);
        changed = *cached_value != value || *cached_detail != detail;
    }
    NativeRuntimeEffectBatch effects{"deuteros-research-grid-return-" + std::to_string(generation)
        + "-" + std::to_string(sequence), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t v) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, v});
    };
    using Width = MemoryTransferElementWidth;
    add(0x1f98c, Width::byte, 0); add(0x1be86, Width::byte, 1);
    add(0x22d34, Width::word, 5); add(0x222b2, Width::longword, 0x21684);
    if (changed) { add(0x1be88, Width::longword, value); add(0x1be8c, Width::longword, detail); }
    const auto applied = memory.apply(effects);
    if (!applied.accepted) return reject(applied.error);
    result.generation = generation; result.selection_sequence = sequence; result.host_event_count = sequence;
    result.value = value; result.detail = detail; result.cache_updated = changed;
    result.stop_before_address = *gate ? 0x223aaU : changed ? 0x20ae2U : 0x2239eU;
    result.accepted = true;
    return result;
}

[[nodiscard]] inline DeuterosAmigaResearchActionReturnEon
advance_deuteros_research_descriptor_none_return(const DeuterosResearchDescriptorNoneEon& none,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    if (!none.accepted || !none.text.accepted || !none.comparison.accepted
        || none.comparison.path != DeuterosResearchAfterNonePath::return_to_caller
        || none.comparison.stop_before_address != 0x25372 || none.comparison.status_pointer != 0x19dfc
        || none.text.generation != none.comparison.generation
        || none.text.selection_sequence != none.comparison.selection_sequence
        || read(memory, 0x1f974, 4) != none.text.cursor_after
        || read(memory, 0x19dfc, 2) != 0 || read(memory, 0x19dfe, 1) != 3
        || read(memory, 0x19e01, 1) != 3 || !matches(memory, 0x25372, 2,
            "1ceeabf0c6a5a30bad12cdac0e3ab015a7188a42e6aebb556aad00bb9cd693ad")) {
        DeuterosAmigaResearchActionReturnEon result;
        result.error = "Deuteros Research descriptor None return lacks its owned comparison";
        return result;
    }
    return finish_deuteros_research_descriptor_return(none.comparison.generation,
        none.comparison.selection_sequence, graphics, memory);
}

// The grid callback enters $2553e through the dispatch table. The status
// suffix's RTS therefore returns to $22390, without a $255ca BSR frame.
[[nodiscard]] inline DeuterosAmigaResearchActionReturnEon
advance_deuteros_research_descriptor_status_return(
    const DeuterosResearchDescriptorStatusTailEon& tail,
    const DeuterosResearchMarkerSuffixTextEon& suffix,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaResearchActionReturnEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    const auto gate = read(memory, 0x222be, 1);
    if (!tail.accepted || !tail.comparison.accepted || tail.comparison.path != DeuterosResearchAfterNonePath::status_marker
        || tail.comparison.stop_before_address != 0x25374 || !suffix.accepted
        || !tail.generation || tail.generation != graphics.generation || suffix.generation != tail.generation
        || !tail.selection_sequence || suffix.selection_sequence != tail.selection_sequence
        || suffix.stop_before_address != 0x253ac || read(memory, 0x1f974, 4) != suffix.cursor_after
        || read(memory, 0x1f98c, 1) != 0 || read(memory, 0x1f168, 4) != graphics.display_base
        || graphics.display_byte_count != 0x7d00 || !gate || *gate > 1 || !read(memory, 0x1be86, 1)
        || !read(memory, 0x22d34, 2) || !read(memory, 0x222b2, 4)
        || read(memory, 0x212b0U + 55U * 4U, 4) != 0x2553e
        || !matches(memory, 0x2553e, 0x82, "e0352038b08fd71b25481100913c88d412491ce87809c4bc01895bd5c32c69a3")
        || !matches(memory, 0x253ac, 2, "1ceeabf0c6a5a30bad12cdac0e3ab015a7188a42e6aebb556aad00bb9cd693ad")
        || !matches(memory, 0x2238e, 0x1c, "beae4df27d2bc8de941028dc37fa9e4c43bf39fa58e36c6166bfe61f3e04626a")
        || !matches(memory, 0x20aa6, 0x16, "7dfe679963892a22157014066b100aadc35510794cca6b00e09136a42164d4af"))
        return reject("Deuteros Research grid return lacks its owned suffix or dispatch");
    std::uint32_t value = 0, detail = 0;
    bool changed = false;
    if (!*gate) {
        const auto ui_value = read(memory, 0x19d48, 1), ui_detail = read(memory, 0x19d1a, 1);
        const auto cached_value = read(memory, 0x1be88, 4), cached_detail = read(memory, 0x1be8c, 4);
        if (!ui_value || !ui_detail || !cached_value || !cached_detail
            || !matches(memory, 0x20abc, 0x64, "5c666e06f882d040fba79c0826b87292765d1bdfa00843e5a00e58b98ea948bf")
            || !matches(memory, 0x20b20, 0x40, "ce37adf4365e9e70ee31e3b23a56ffac125ba5671ac803aeca64b5e571b7a87e"))
            return reject("Deuteros Research grid return lacks its mode cache");
        value = 0x80000000U | *ui_value;
        detail = 0xf0U + (*ui_detail == 0 ? 1U + (*ui_value != 0 ? 1U : 0U) : 0U);
        changed = *cached_value != value || *cached_detail != detail;
    }
    NativeRuntimeEffectBatch effects{"deuteros-research-grid-return-" + std::to_string(tail.generation)
        + "-" + std::to_string(tail.selection_sequence), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t v) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, v});
    };
    using Width = MemoryTransferElementWidth;
    add(0x1f98c, Width::byte, 0); add(0x1be86, Width::byte, 1);
    add(0x22d34, Width::word, 5); add(0x222b2, Width::longword, 0x21684);
    if (changed) {
        add(0x1be88, Width::longword, value);
        add(0x1be8c, Width::longword, detail);
    }
    const auto applied = memory.apply(effects);
    if (!applied.accepted) return reject(applied.error);
    result.generation = tail.generation; result.selection_sequence = tail.selection_sequence;
    result.host_event_count = tail.selection_sequence; result.value = value; result.detail = detail;
    result.cache_updated = changed;
    result.stop_before_address = *gate ? 0x223aaU : changed ? 0x20ae2U : 0x2239eU;
    result.accepted = true;
    return result;
}

} // namespace eon
