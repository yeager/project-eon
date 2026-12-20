#pragma once

#include "engine/deuteros_amiga_research_dispatch_eon.hpp"

namespace eon {

struct DeuterosAmigaResearchProjectSelectEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint64_t selection_sequence = 0;
    std::uint32_t project_address = 0, stop_before_address = 0;
    std::uint8_t project = 0;
};

// $2133c dispatches to $24e62. Admit the new-project branch only when
// the Research department has no previous selection and all costs fit.
// The caller must separately own the indirect dispatch and its input.
[[nodiscard]] inline DeuterosAmigaResearchProjectSelectEon
advance_deuteros_amiga_research_project_select(
    const DeuterosAmigaTitleHitSelectionOutcome& selection,
    const DeuterosAmigaTitlePreDispatchOutcome& dispatch, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaResearchProjectSelectEon result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!selection.sequence || !selection.map_slot_valid || selection.selector_index != 35
        || !selection.selector_identity || dispatch.sequence != selection.sequence
        || dispatch.selector_index != 35 || dispatch.selector_identity != selection.selector_identity
        || dispatch.action_target != 0x24e62 || dispatch.stop_before_address != 0x2238e
        || dispatch.original_action_call_executed || read(memory, 0x2229e, 2) != 35
        || read(memory, 0x22292, 4) != selection.selector_identity
        || read(memory, 0x2133c, 4) != 0x24e62
        || !matches(memory, 0x2237c, 0x14, "b7d28be851de12036cb80c48ec272210abfd52955e0ea337a81ffe45908270f6")
        || !matches(memory, 0x24e62, 0xa, "64d583a051c71038570400edf7e4b5a5d205d6e7be958bc061c4ef3d92cc2320")
        || !matches(memory, 0x24e6c, 0x64, "cdf2083f72e8d8fa095d097b2a2adf825a56cef136056ab54bfe8afaeaa93d7b")
        || !matches(memory, 0x24ed0, 0x62, "f39676f3f195847ed4de0193bd17b1e2f6e54438691df3e4a2cdc1453fa350a1")
        || !matches(memory, 0x24f32, 0xe4, "2c774012575fb8b4824fec573537ecd294a103bba848985d05ba1b6ab382d682")
        || !matches(memory, 0x25034, 0x3e, "b3b05e592387e97b7d6fb12fa15e977db29860d9c4831be6bc9a07faeeabf364"))
        return reject("Deuteros Research project selection lacks its owned dispatch or source");
    const auto index = read(memory, 0x222a0, 2);
    if (!index || *index >= 32 || *index == 18 || *index == 23
        || read(memory, 0x19d1e, 4) != 0x19dc6 || read(memory, 0x19d16, 4) != 0x19d84
        || read(memory, 0x19dc9, 1) != 0)
        return reject("Deuteros Research project selection requires an empty selection and owned department");
    const auto project = read(memory, 0x19e12U + *index * 2U, 2);
    const auto technology = read(memory, 0x19dc6, 2);
    if (!project || !*project || *project > 32 || !technology || !*technology || *technology > 170)
        return reject("Deuteros Research project or technology is outside the owned range");
    const auto record = 0x19e54U + (*project - 1U) * 0x28U;
    const auto identity = read(memory, record, 1), restriction = read(memory, record + 1U, 1);
    const auto required = read(memory, record + 3U, 1);
    const auto skill = read(memory, 0x197c2U + (*technology - 1U) * 8U, 1);
    const auto packed = read(memory, 0x19dc6U + 0x26U + (*project - 1U) / 2U, 1);
    if (!identity || *identity != *project || !restriction || !required || !skill
        || (*restriction && read(memory, 0x19d22, 1) != *restriction)
        || (*required > 7U) || ((*skill & 7U) < *required) || !packed
        || ((*project & 1U) ? (*packed >> 4U) : (*packed & 15U)))
        return reject("Deuteros Research project requires an unsupported queue or prerequisite");
    const auto rate = read(memory, record + 0x24U, 2);
    if (!rate) return reject("Deuteros Research project rate is unowned");
    NativeRuntimeEffectBatch effects{"deuteros-research-project-select-" + std::to_string(dispatch.sequence), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address},
            width, NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x24e60, MemoryTransferElementWidth::byte, 0);
    add(0x19d85, MemoryTransferElementWidth::byte, *project);
    for (std::uint32_t i = 0; i < 16; ++i) {
        const auto available = read(memory, 0x19d86U + i * 2U, 2);
        const auto cost = read(memory, record + 4U + i * 2U, 2);
        if (!available || !cost || *available < *cost)
            return reject("Deuteros Research project resources are unowned or insufficient");
        add(0x19d86U + i * 2U, MemoryTransferElementWidth::word, *available - *cost);
    }
    add(0x19dc9, MemoryTransferElementWidth::byte, *identity);
    add(0x19dca, MemoryTransferElementWidth::word, *rate);
    add(0x19dc8, MemoryTransferElementWidth::byte, 1);
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.accepted = true; result.selection_sequence = selection.sequence;
    result.project_address = record; result.project = static_cast<std::uint8_t>(*project);
    result.stop_before_address = 0x250cc;
    return result;
}

} // namespace eon
