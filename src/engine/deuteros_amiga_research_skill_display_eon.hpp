#pragma once

#include "engine/deuteros_amiga_research_team_skill_eon.hpp"

namespace eon {

struct DeuterosResearchSkillDisplayEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, pulse = 0;
    std::uint32_t stop_before_address = 0;
};

// $22e7c calls the local $393a0 display preparation routine. Its
// caller restores A0 and returns through $2341e to $23602.
[[nodiscard]] inline DeuterosResearchSkillDisplayEon advance_deuteros_research_skill_display(
    const DeuterosResearchTeamSkillEon& skill, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosResearchSkillDisplayEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    const auto header = memory.read_linear_range(0x39398, 6);
    const auto sprite = memory.read_linear_range(0x1c2e2, 88);
    const auto aggregate = read(memory, 0x1378e, 4), category = read(memory, 0x3939c, 2);
    if (!skill.accepted || skill.original_execution_observed || !skill.generation || !skill.pulse
        || skill.stop_before_address != 0x22e7c || read(memory, 0x39396, 2) != 1
        || !category || *category < 0xa0 || *category > 0xa3 || !aggregate || *aggregate > 655359999U
        || !header || !sprite
        || !matches(memory, 0x22e7c, 0xa, "aaac71cc9910c7db7fac904264d1899d99618c0a904139f912cab0a7f335b85e")
        || !matches(memory, 0x393a0, 0x60, "469c88edc6e726b41433ddeaa37a796ccc067cb2927af3f5c33a1501d9836dcc"))
        return reject("Deuteros Research skill display lacks its owned caller or local source");
    const auto formatted = ((*aggregate / 10000U) % 10U) * 100U + (*aggregate % 10000U) / 100U;
    NativeRuntimeEffectBatch batch{"deuteros-research-skill-display-" + std::to_string(skill.generation)
        + "-" + std::to_string(skill.pulse), true, {}};
    const auto add = [&batch](std::uint32_t at, std::uint32_t value) {
        batch.effects.push_back({batch.effects.size() + 1U, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, value});
    };
    auto output = *sprite;
    output[0] = 0; output[1] = 1;
    for (unsigned i = 0; i < header->size(); ++i) output[2U + i] = (*header)[i];
    output[4] = static_cast<std::uint8_t>(formatted >> 8U);
    output[5] = static_cast<std::uint8_t>(formatted & 0xffU);
    for (unsigned i = 0; i < output.size(); ++i) add(0x1c2daU + i, output[i]);
    add(0x3939e, 1);
    const auto applied = memory.apply(batch);
    if (!applied.accepted) return reject(applied.error);
    result.generation = skill.generation; result.pulse = skill.pulse;
    result.stop_before_address = 0x23602; result.accepted = true;
    return result;
}

} // namespace eon
