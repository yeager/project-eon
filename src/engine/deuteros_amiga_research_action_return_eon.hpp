#pragma once

#include "engine/deuteros_amiga_research_marker_suffix_text_eon.hpp"
#include "engine/deuteros_amiga_research_entry_eon.hpp"
#include "engine/deuteros_amiga_research_status_after_none_eon.hpp"

namespace eon {

struct DeuterosAmigaResearchActionReturnEon {
    bool accepted = false, cache_updated = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0, host_event_count = 0;
    std::uint32_t stop_before_address = 0, value = 0, detail = 0;
};

// Both status RTS paths consume the $255ca BSR frame. Restore the dispatcher
// fields and return to $22390, stopping before any changed display service.
[[nodiscard]] inline DeuterosAmigaResearchActionReturnEon
advance_deuteros_amiga_research_action_return_detail(
    const DeuterosAmigaResearchEntryEon& entry,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaResearchActionReturnEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    const auto gate = read(memory, 0x222be, 1);
    if (!entry.accepted || entry.original_execution_observed
        || !entry.generation || entry.generation != graphics.generation
        || !entry.selection_sequence || !entry.host_event_count
        || entry.stop_before_address != 0x255ca || entry.return_address != 0x22390
        || read(memory, 0x1f98c, 1) != 0
        || read(memory, 0x1f168, 4) != graphics.display_base || graphics.display_byte_count != 0x7d00
        || !gate || *gate > 1 || !read(memory, 0x1be86, 1)
        || !read(memory, 0x22d34, 2) || !read(memory, 0x222b2, 4)
        || !matches(memory, 0x255ca, 0x28, "a75daac91669c6531fca0f52d23ea29a9a181539c2356a40e7d77b68f7e15100")
        || !matches(memory, 0x2238e, 0x1c, "beae4df27d2bc8de941028dc37fa9e4c43bf39fa58e36c6166bfe61f3e04626a")
        || !matches(memory, 0x20aa6, 0x16, "7dfe679963892a22157014066b100aadc35510794cca6b00e09136a42164d4af"))
        return reject("Deuteros Research return lacks its owned frame or dispatcher");

    // On a set gate the dispatcher skips the mode service entirely.
    std::uint32_t value = 0, detail = 0;
    bool changed = false;
    if (!*gate) {
        const auto ui_value = read(memory, 0x19d48, 1), ui_detail = read(memory, 0x19d1a, 1);
        const auto cached_value = read(memory, 0x1be88, 4), cached_detail = read(memory, 0x1be8c, 4);
        if (!ui_value || !ui_detail || !cached_value || !cached_detail
            || !matches(memory, 0x20abc, 0x64, "5c666e06f882d040fba79c0826b87292765d1bdfa00843e5a00e58b98ea948bf")
            || !matches(memory, 0x20b20, 0x40, "ce37adf4365e9e70ee31e3b23a56ffac125ba5671ac803aeca64b5e571b7a87e"))
            return reject("Deuteros Research mode cache lacks its owned source or state");
        value = 0x80000000U | *ui_value;
        detail = 0xf0U + (*ui_detail == 0 ? 1U + (*ui_value != 0 ? 1U : 0U) : 0U);
        changed = *cached_value != value || *cached_detail != detail;
    }

    NativeRuntimeEffectBatch effects{"deuteros-research-action-return-" + std::to_string(entry.generation)
        + "-" + std::to_string(entry.host_event_count), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t v) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, v});
    };
    add(0x1f98c, MemoryTransferElementWidth::byte, 0);
    add(0x1be86, MemoryTransferElementWidth::byte, 1);
    add(0x22d34, MemoryTransferElementWidth::word, 5);
    add(0x222b2, MemoryTransferElementWidth::longword, 0x21684);
    if (changed) {
        add(0x1be88, MemoryTransferElementWidth::longword, value);
        add(0x1be8c, MemoryTransferElementWidth::longword, detail);
    }
    const auto applied = memory.apply(effects);
    if (!applied.accepted) return reject(applied.error);
    result.generation = entry.generation; result.selection_sequence = entry.selection_sequence;
    result.host_event_count = entry.host_event_count; result.value = value; result.detail = detail;
    result.cache_updated = changed;
    result.stop_before_address = *gate ? 0x223aaU : changed ? 0x20ae2U : 0x2239eU;
    result.accepted = true;
    return result;
}

[[nodiscard]] inline DeuterosAmigaResearchActionReturnEon
advance_deuteros_amiga_research_action_return(const DeuterosResearchMarkerSuffixTextEon& suffix,
    const DeuterosAmigaResearchEntryEon& entry,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    if (!suffix.accepted || suffix.generation != entry.generation
        || suffix.selection_sequence != entry.selection_sequence || suffix.stop_before_address != 0x253ac
        || read(memory, 0x1f974, 4) != suffix.cursor_after
        || !matches(memory, 0x253ac, 2, "1ceeabf0c6a5a30bad12cdac0e3ab015a7188a42e6aebb556aad00bb9cd693ad"))
        return {false, false, false, "Deuteros Research return lacks its owned suffix", {}};
    return advance_deuteros_amiga_research_action_return_detail(entry, graphics, memory);
}

// $25372 returns directly to $255ce through the same $255ca BSR frame.
// Admit only the unchanged, non-marker branch of $2534e.
[[nodiscard]] inline DeuterosAmigaResearchActionReturnEon
advance_deuteros_amiga_research_none_action_return(const DeuterosResearchAfterNoneEon& after,
    const DeuterosResearchStatusNoneEon& none, const DeuterosAmigaResearchEntryEon& entry,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    const auto progress = read(memory, 0x19dfe, 1), displayed = read(memory, 0x19e01, 1);
    if (!after.accepted || after.path != DeuterosResearchAfterNonePath::return_to_caller
        || after.stop_before_address != 0x25372 || after.status_pointer != 0x19dfc
        || !none.accepted || after.generation != none.generation
        || after.selection_sequence != none.selection_sequence || after.generation != entry.generation
        || after.selection_sequence != entry.selection_sequence || none.cursor_after != none.position + none.source_size
        || read(memory, 0x1f974, 4) != none.cursor_after || read(memory, 0x19d24, 4) != 0x19dfc
        || read(memory, 0x19dff, 1) != 0 || !progress || !displayed || *progress != *displayed || *progress == 2
        || !matches(memory, 0x2534e, 0x26, "461859409fd74b2d8b1a183fa81df9ebac16719176e51a378a2b83ec21b297af"))
        return {false, false, false, "Deuteros Research None return lacks its owned caller or state", {}};
    return advance_deuteros_amiga_research_action_return_detail(entry, graphics, memory);
}

struct DeuterosAmigaResearchInputWaitEon {
    bool accepted = false, waiting_for_release = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0, host_event_count = 0;
    std::uint32_t stop_before_address = 0;
    std::uint16_t input_word = 0;
};

// Only an unchanged cache reaches $2239e directly. A changed cache must
// finish its drawing service first. A missing sprite has a separate boundary.
[[nodiscard]] inline DeuterosAmigaResearchInputWaitEon
advance_deuteros_amiga_research_input_wait(
    const DeuterosAmigaResearchActionReturnEon& returned,
    const std::optional<DeuterosAmigaResearchInputWaitEon>& waiting,
    std::uint64_t host_event_count, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaResearchInputWaitEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    const auto input = read(memory, 0x1ffd4, 2), bypass = read(memory, 0x1ee16, 1);
    const auto sprite = read(memory, 0x1ffd8, 1);
    if (!returned.accepted || returned.original_execution_observed || (returned.cache_updated && !waiting)
        || !returned.generation || !returned.selection_sequence || !returned.host_event_count
        || returned.stop_before_address != (returned.cache_updated ? 0x20ae2U : 0x2239eU) || !host_event_count
        || !input || !bypass || !sprite || *sprite > 1 || read(memory, 0x222be, 1) != 0
        || read(memory, 0x1be86, 1) != 1 || read(memory, 0x22d34, 2) != 5
        || read(memory, 0x222b2, 4) != 0x21684
        || read(memory, 0x1be88, 4) != returned.value || read(memory, 0x1be8c, 4) != returned.detail
        || !matches(memory, 0x2239e, 0x24, "8f5a2255c086887df8b05701f899057ff14074f58625bae346e1091bfd3084cf")
        || !matches(memory, 0x1f3e0, 0x18, "9375aa20ec5c6e7b136c76e3abdc7985aa5776d1fd11c59b1312ae154f9e323c")
        || !matches(memory, 0x2022a, 0xe, "d531500266a7f83626929266c34b919d4f283ea69520dd1dc7e94eede39a4379")
        || !matches(memory, 0x20238, 0xa, "646470b2cdc4114ecacdaca439fa0edecd8886eb8e365fb49e3b9d44fb7df5d2")
        || !matches(memory, 0x223aa, 0x10, "a8623ed11212fc61e33ea8c6e28db7849a24258843d428661906978441ce7a24"))
        return reject("Deuteros Research input wait lacks its owned dispatcher or state");
    if ((waiting && (!waiting->accepted || !waiting->waiting_for_release
            || waiting->generation != returned.generation
            || waiting->selection_sequence != returned.selection_sequence
            || host_event_count <= waiting->host_event_count))
        || (!waiting && host_event_count != returned.host_event_count))
        return reject("Deuteros Research input wait requires its actual host event");
    result.generation = returned.generation; result.selection_sequence = returned.selection_sequence;
    result.host_event_count = host_event_count; result.input_word = static_cast<std::uint16_t>(*input);
    if (!*bypass && (*input & 3U)) {
        result.waiting_for_release = true; result.stop_before_address = 0x1f3ea;
    } else if (!*sprite) {
        result.stop_before_address = 0x20238;
    } else {
        const auto applied = memory.apply({"deuteros-research-input-wait-"
            + std::to_string(returned.generation) + "-" + std::to_string(host_event_count), true, {
            {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffd9},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0},
            {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x222be},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0}}});
        if (!applied.accepted) return reject(applied.error);
        // LSR.B #2 places original bit 1 in carry.
        result.stop_before_address = (*input & 2U) ? 0x223bcU : 0x223f0U;
    }
    result.accepted = true;
    return result;
}

} // namespace eon
