#pragma once

#include "engine/deuteros_amiga_callback_action_wait_eon.hpp"

namespace eon {

struct DeuterosAmigaResearchTurnStatusEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint32_t stop_before_address = 0, project_address = 0;
    std::uint8_t status = 0, progress = 0, fraction = 0;
};

// Model the bounded Research status calculation called at $23cf6 during
// $23ca8. This does not deliver a turn or call the completion services.
[[nodiscard]] inline DeuterosAmigaResearchTurnStatusEon
advance_deuteros_amiga_research_turn_status(std::uint64_t generation, std::uint64_t turn, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaResearchTurnStatusEon result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!generation || !turn || !matches(memory, 0x23cf2, 0xc, "822ee0ca3f13e84b54bcdaf80a713564f55854a5c30dd1e239b8dbdcd4da60b8")
        || !matches(memory, 0x2364a, 0x126, "1e691124021b340c7f41d246d82cd922a82e2fa8fc04e15f3d66e5d9b8ee2497"))
        return reject("Deuteros Research turn status lacks its owned caller or code");
    const auto project = read(memory, 0x19dff, 1);
    const auto technology = read(memory, 0x19dfc, 2);
    if (!project || !technology || *project > 170U || *technology > 170U)
        return reject("Deuteros Research turn status is outside the owned project range");
    std::uint32_t status = 0, progress = 0, fraction = 0, address = 0;
    bool write_fraction = false, write_progress = false;
    std::uint32_t stop = 0x23660;
    if (*project) {
        address = 0x19e54U + (*project - 1U) * 0x28U;
        const auto current = read(memory, address + 2U, 1);
        if (!current) return reject("Deuteros Research progress is unowned");
        progress = *current;
        if (progress >= 100U) { status = 1; stop = 0x2367e; }
        else if (!*technology) { status = 3; stop = 0x2368c; }
        else {
            const auto tech = 0x197c2U + (*technology - 1U) * 8U;
            const auto kind = read(memory, tech, 1), rate = read(memory, tech + 2U, 1);
            const auto required = read(memory, address + 3U, 1);
            const auto effort = read(memory, address + 0x24U, 1), remainder = read(memory, address + 0x25U, 1);
            if (!kind || !rate || !required || !effort || !remainder || *required > 7U)
                return reject("Deuteros Research effort or technology is unowned or unsupported");
            const auto shift = *kind & 7U;
            if (shift < *required) { status = 3; stop = 0x236b0; }
            else {
                const auto scaled = ((*rate << shift) & 0xffffU) * *effort;
                const auto increment = (scaled / 0x321U) & 0xffU;
                const auto sum = *remainder + increment;
                fraction = sum & 0xffU; write_fraction = true;
                if (sum > 0xffU) {
                    const auto advanced = (progress + 11U) & 0xffU;
                    if (advanced >= 100U) { stop = 0x236e6; }
                    else { progress = advanced; write_progress = true; status = 2; stop = 0x2376a; }
                } else { status = 2; stop = 0x236d6; }
            }
        }
    }
    NativeRuntimeEffectBatch effects{"deuteros-research-turn-status-" + std::to_string(generation)
        + "-" + std::to_string(turn), true, {}};
    const auto add = [&effects](std::uint32_t at, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, value});
    };
    if (write_fraction) add(address + 0x25U, fraction);
    if (stop != 0x236e6) {
        if (write_progress) add(address + 2U, progress);
        if (status == 2) add(0x19e00, progress);
        add(0x19dfe, status);
    }
    if (!effects.effects.empty()) {
        const auto applied = memory.apply(effects);
        if (!applied.accepted) { result.error = applied.error; return result; }
    }
    result.accepted = true; result.stop_before_address = stop; result.project_address = address;
    result.status = static_cast<std::uint8_t>(status); result.progress = static_cast<std::uint8_t>(progress);
    result.fraction = static_cast<std::uint8_t>(fraction); return result;
}

} // namespace eon
