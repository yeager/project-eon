#pragma once

#include "engine/deuteros_amiga_title_hit_selection_eon_compatibility_service.hpp"
#include "data/sha256.hpp"
#include "engine/deuteros_amiga_earth_city_released_selector_eon.hpp"

#include <algorithm>

namespace eon {

struct DeuterosAmigaResearchDispatchEon {
    bool accepted = false;
    std::string error;
    std::uint64_t selection_sequence = 0;
    std::uint32_t table_entry = 0, target = 0, call = 0, return_address = 0;
    bool original_execution_observed = false;
};

// Resolve the source's indexed MOVE.L and indirect JSR for Research only.
// The existing 16-entry table boundary excludes index 16, whose longword
// immediately follows that span. No callee execution or button is inferred.
[[nodiscard]] inline DeuterosAmigaResearchDispatchEon resolve_deuteros_amiga_research_dispatch_eon(
    const DeuterosAmigaTitleHitSelectionOutcome& selection,
    std::span<const std::uint8_t> stage, const NativeRuntimeMemory& memory) {
    DeuterosAmigaResearchDispatchEon result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!selection.sequence || !selection.map_slot_valid
        || selection.branch != DeuterosAmigaTitleHitMapBranch::lower
        || selection.selector_identity != 12 || selection.selector_index != 16
        || selection.dispatch_target || selection.caller_indirect_call_address != 0x2238e
        || stage.size() != 0x6ca00 || to_hex(sha256(stage)) !=
            "48d65260e9b5f5cbf8d8b3675a178c81b8764810b61a6a2539a56dcb40a8de03")
        return reject("Deuteros Research dispatch lacks its admitted selection or title image");
    const auto matches = [&memory, stage](std::uint32_t address, std::size_t count) {
        const auto bytes = memory.read_linear_range(address, count);
        const auto offset = static_cast<std::size_t>(address - 0x13000U);
        return bytes && offset <= stage.size() && count <= stage.size() - offset
            && std::equal(bytes->begin(), bytes->end(), stage.begin() + static_cast<std::ptrdiff_t>(offset));
    };
    const auto identity = memory.read_linear_range(0x22292, 4);
    const auto index = memory.read_linear_range(0x2229e, 2);
    const auto entry = memory.read_linear_range(0x212f0, 4);
    if (!identity || *identity != std::vector<std::uint8_t>{0, 0, 0, 12}
        || !index || *index != std::vector<std::uint8_t>{0, 16}
        || !entry || *entry != std::vector<std::uint8_t>{0, 2, 0x55, 0xc0}
        || !matches(0x2237c, 0x14) || !matches(0x212f0, 4) || !matches(0x255c0, 0x32))
        return reject("Deuteros Research dispatch lacks its owned caller, index or target");
    result.selection_sequence = selection.sequence;
    result.table_entry = 0x212f0;
    result.target = 0x255c0;
    result.call = 0x2238e;
    result.return_address = 0x22390;
    result.accepted = true;
    return result;
}

struct DeuterosAmigaResearchClickEon {
    bool accepted = false;
    std::string error;
    DeuterosAmigaCallbackButtonPrefixEonCheckpoint button;
    DeuterosAmigaTitlePreDispatchOutcome dispatch;
    DeuterosAmigaResearchDispatchEon target;
};

// The lower-map index 16 uses the same mode-1 descriptor prefix as the
// admitted lower-map actions. The table entry is separately validated above.
// Stop at the indirect call, before executing the Research action.
[[nodiscard]] inline DeuterosAmigaResearchClickEon
advance_deuteros_amiga_research_selected_click_detail(
    std::uint64_t generation, std::uint64_t host_event_count,
    const DeuterosAmigaTitleHitSelectionOutcome& selection,
    const DeuterosAmigaInputDeviceEonHostEvent& event,
    const DeuterosAmigaInputDeviceEonResult& input,
    const DeuterosAmigaTitleHitSelectionEonCompatibilityService& hit,
    std::span<const std::uint8_t> stage, NativeRuntimeMemory& memory,
    DeuterosAmigaGraphicsEonCompatibilityService* graphics = nullptr,
    const DeuterosAmigaCallbackButtonPrefixEonCheckpoint* existing_button = nullptr) {
    DeuterosAmigaResearchClickEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    using Kind = DeuterosAmigaInputDeviceEonHostEventKind;
    using Disposition = DeuterosAmigaInputDeviceEonHostEventDisposition;
    const auto& prior = hit.last_selection_outcome();
    const auto matches = [&memory](std::uint32_t address, std::size_t count, std::string_view hash) {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == hash;
    };
    const auto read = [&memory](std::uint32_t address, std::size_t count)
        -> std::optional<std::uint32_t> {
        const auto bytes = memory.read_linear_range(address, count);
        if (!bytes) return std::nullopt;
        std::uint32_t value = 0;
        for (const auto byte : *bytes) value = (value << 8U) | byte;
        return value;
    };
    if (!generation || !host_event_count || generation != hit.generation())
        return reject("Deuteros Research click lacks its owned selector generation");
    if (!prior || *prior != selection) {
        std::string mismatch = "Deuteros Research click does not match the owned selector receipt"
            " hit_last=" + std::to_string(hit.last_sequence())
            + " selected=" + std::to_string(selection.sequence);
        if (!prior) return reject(mismatch + " prior=missing");
        mismatch += " prior=" + std::to_string(prior->sequence)
            + " index=" + std::to_string(prior->selector_index) + "/" + std::to_string(selection.selector_index)
            + " identity=" + std::to_string(prior->selector_identity) + "/" + std::to_string(selection.selector_identity)
            + " pointer=" + std::to_string(prior->mouse_x) + "," + std::to_string(prior->mouse_y)
            + "/" + std::to_string(selection.mouse_x) + "," + std::to_string(selection.mouse_y)
            + " changed=" + std::to_string(prior->selector_changed) + "/" + std::to_string(selection.selector_changed)
            + " previous=" + std::to_string(prior->previous_selector_identity) + "/"
            + std::to_string(selection.previous_selector_identity);
        return reject(std::move(mismatch));
    }
    if (!input.accepted || input.checkpoint.generation != generation
        || input.checkpoint.host_event_count <= host_event_count)
        return reject("Deuteros Research click lacks a later owned host event");
    if (input.disposition != Disposition::wrote_rawmouse_state
        || input.checkpoint.last_event_code != std::optional<std::uint16_t>{0x68}
        || event.kind != Kind::mouse_button_down || event.mouse_button != 1 || event.repeated)
        return reject("Deuteros Research click lacks a mapped left press: disposition="
            + std::to_string(static_cast<unsigned>(input.disposition))
            + " code=" + (input.checkpoint.last_event_code
                ? std::to_string(*input.checkpoint.last_event_code) : "unowned"));
    if (!matches(0x40574, 12, "0c676a12208e4a1fe7a8a84a202c655eb7674a5a63cb2bcf5259e0cf67944e49")
        || !matches(0x222c0, 12, "bf6ba02a13452012285da2d42206886fe60363e05819d4ce8c7c7f4d3dd4d1c9"))
        return reject("Deuteros Research click lacks its owned caller or button gate");
    const auto target = resolve_deuteros_amiga_research_dispatch_eon(selection, stage, memory);
    if (!target.accepted) return reject(target.error);
    auto next = memory;
    std::optional<DeuterosAmigaGraphicsEonCompatibilityService> next_graphics;
    if (graphics) next_graphics = *graphics;
    DeuterosAmigaCallbackButtonPrefixEonResult button;
    if (existing_button) {
        if (!existing_button->eon_applied || existing_button->original_execution_observed
            || !existing_button->cleared_descriptor || existing_button->generation != generation
            || existing_button->host_event_count != input.checkpoint.host_event_count
            || existing_button->stop_before_address != 0x22354 || !(existing_button->input_word & 1U))
            return reject("Deuteros Research lacks its owned button prefix");
        button.accepted = true;
        button.checkpoint = *existing_button;
    } else {
        button = advance_deuteros_amiga_callback_button_prefix_owned(
            generation, 0x222cc, input.checkpoint.host_event_count, next);
    }
    if (!button.accepted || button.checkpoint.stop_before_address != 0x22354
        || button.checkpoint.pointer_x != selection.mouse_x || button.checkpoint.pointer_y != selection.mouse_y)
        return reject(button.accepted ? "Deuteros Research button stopped at another branch" : button.error);

    // Same hash-bound local descriptor/service prefix as the existing mode-1
    // pre-dispatch path. The source does not use the action index until $22384.
    const auto flags = read(0x3f7be, 2);
    const auto sprite = read(0x1ffd8, 1);
    if (read(0x222be, 1) != 0 || read(0x3f77c, 2) != 1 || read(0x3f752, 1) != 0
        || read(0x1c396, 1) != 0 || !flags || !sprite || !read(0x1ffd9, 1)
        || !matches(0x22354, 58, "e543ac987121ca17ae7f082cfe31199278534bdf34558a50d4c9baec16d7f59d")
        || !matches(0x3f780, 38, "3a0c36ae7e9faf679fe471c56653bff3ed5fab8891f30c11106ab08c0e4bf2d0")
        || !matches(0x3fbf8, 184, "a2301bf08c6c1c5615368687c620f17293d3f148e19934092854762ca91507b2")
        || !matches(0x2021e, 66, "4d13cb27a54d8550032f29b1a2ff608b085b36522498c890fcc2c944f1487bea")
        || !matches(0x3f912, 14, "700466801210b7bc0f52f676f6a7103b53bf47bb562f54782639fe8614ab242f"))
        return reject("Deuteros Research lacks the owned mode-one descriptor prefix");
    const auto row = memory.read_linear_range(0x3f912, 14);
    if (!row || ((*row)[0] & 0x80U)) return reject("Deuteros Research descriptor pointer is unsupported");
    const auto flags_after = static_cast<std::uint16_t>(*flags | 0x000cU);
    NativeRuntimeEffectBatch effects{"deuteros-research-pre-dispatch-"
        + std::to_string(generation) + "-" + std::to_string(selection.sequence), true, {}};
    effects.effects.push_back({1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x3f7be},
        MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, flags_after});
    std::size_t order = 2;
    for (const auto destination : {0x3f7deU, 0x3f7ecU})
        for (std::size_t i = 0; i < row->size(); ++i)
            effects.effects.push_back({order++, {NativeRuntimeAddressSpace::linear, std::nullopt, destination + i},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, (*row)[i]});
    effects.effects.push_back({order, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffd9},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 1});
    const auto applied = next.apply(effects);
    if (!applied.accepted) return reject(applied.error);
    if (*sprite != 0) {
        const auto library = read(0x12fec, 4);
        if (!next_graphics || !library
            || !matches(0x20258, 30, "98ec05a7bd2fa7ca0f9d02ac74b3f7cee701915b09c795eef47af2d108328dea")
            || !matches(0x200fa, 28, "898e793ace4fa4176884cfc4ae475326874b51de2cb4f802534b223847137f40")
            || !matches(0x2021e, 12, "87fc038aef3f6ba811dfa5517c5e681031db7919d869bc11573092f756e0ef6a"))
            return reject("Deuteros Research sprite clear lacks owned code or graphics");
        const auto cleared = next.apply({"deuteros-research-sprite-clear-"
            + std::to_string(generation) + "-" + std::to_string(selection.sequence), true, {
            {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffd8},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0},
            {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x2008e},
                MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, 0x2001e}}});
        if (!cleared.accepted || !next_graphics->hide_title_sprite_eon(0x1ffda, 0x2001e, *library, next))
            return reject("Deuteros Research sprite clear is outside the owned graphics subset");
    }
    result.button = button.checkpoint;
    result.dispatch = {selection.sequence, 16, 12, 0x3f912, 1,
        static_cast<std::uint16_t>(*flags), flags_after, target.target, 0x2238e, false};
    result.target = target;
    memory = std::move(next);
    if (graphics) *graphics = std::move(*next_graphics);
    result.accepted = true;
    return result;
}

[[nodiscard]] inline DeuterosAmigaResearchClickEon
advance_deuteros_amiga_research_released_click_eon(
    const DeuterosAmigaEarthCityReleasedSelectorEonResult& released,
    const DeuterosAmigaInputDeviceEonHostEvent& event,
    const DeuterosAmigaInputDeviceEonResult& input,
    const DeuterosAmigaTitleHitSelectionEonCompatibilityService& hit,
    std::span<const std::uint8_t> stage, NativeRuntimeMemory& memory,
    DeuterosAmigaGraphicsEonCompatibilityService* graphics = nullptr) {
    if (!released.accepted) return {false, "Deuteros Research lacks an owned release", {}, {}, {}};
    return advance_deuteros_amiga_research_selected_click_detail(released.generation,
        released.host_event_count, released.selection, event, input, hit, stage, memory, graphics);
}

[[nodiscard]] inline DeuterosAmigaResearchClickEon
advance_deuteros_amiga_research_hover_click_eon(
    const DeuterosAmigaEarthCityHoverEonResult& hover,
    const DeuterosAmigaInputDeviceEonHostEvent& event,
    const DeuterosAmigaInputDeviceEonResult& input,
    const DeuterosAmigaTitleHitSelectionEonCompatibilityService& hit,
    std::span<const std::uint8_t> stage, NativeRuntimeMemory& memory,
    DeuterosAmigaGraphicsEonCompatibilityService* graphics = nullptr) {
    if (!hover.accepted || !hover.generation || !hover.host_event_count) {
        DeuterosAmigaResearchClickEon result;
        result.error = "Deuteros Research click lacks its owned hover";
        return result;
    }
    const DeuterosAmigaEarthCityReleasedSelectorEonResult released{
        true, {}, hover.generation, hover.host_event_count, hover.selection};
    return advance_deuteros_amiga_research_released_click_eon(
        released, event, input, hit, stage, memory, graphics);
}

} // namespace eon
