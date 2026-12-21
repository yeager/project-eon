#pragma once

#include "engine/deuteros_amiga_research_special_selector_eon.hpp"
#include "engine/deuteros_amiga_post_planar_descriptor_eon.hpp"

namespace eon {

// The clear saved word selects $bd. Decode its high-height stream through
// the return to $20c2c. Other saved-word paths remain explicit boundaries.
[[nodiscard]] inline DeuterosAmigaPostPlanarDescriptorEonResult
decode_deuteros_research_special_descriptor(
    const DeuterosResearchSpecialSelectorEon& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    DeuterosAmigaPostPlanarDescriptorEonResult result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    const auto& selector = previous.selector;
    if (!previous.accepted || previous.original_execution_observed || (previous.project != 13 && previous.project != 25)
        || !selector.eon_selected || selector.original_execution_observed || selector.saved_word != 0
        || selector.descriptor != 0xbd || selector.d0_word != 0x5c || selector.stop_before_address != 0x20c26
        || selector.call_target != 0x41bb4 || selector.pointer_address != 0x21522 || selector.word_address != 0x1305c
        || !graphics.generation || selector.generation != graphics.generation || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || read(memory, 0x1305c, 2) != 0 || read(memory, 0x13122, 4) != 0x1305c
        || read(memory, 0x222ae, 4) != 0x21522 || read(memory, 0x417a2, 2) != 0xbd
        || read(memory, 0x417a4, 2) != 0 || read(memory, 0x417a6, 2) != 0xb8
        || read(memory, 0x417a8, 4) != 0 || read(memory, 0x417ac, 2) != 0x1f3e
        || read(memory, 0x417ae, 2) != 0x28 || read(memory, 0x4229e, 4) != 0x34b2a
        || read(memory, 0x1f168, 4) != graphics.display_base
        || !matches(memory, 0x20c26, 6, "d24863f099c973ddfd0f1567378d2a5e15b9753567fb3e6f71f75f19b10471c6")
        || !matches(memory, 0x41bb4, 0xbe, "178f8da539c39647891d5a3c6c102f208446872a4b3f363e3eb8e47267bc8e8f")
        || !matches(memory, 0x41c72, 0xd2, "02e41d3b42066c4e9f317683f7318420e2cd8f8e9f4ee070869bcd131edf58d1")
        || !matches(memory, 0x41d44, 0xfe, "2735ba17fe828ae742140ae0e56eb04f6888887780b181d23745e38a6ad39351")
        || !matches(memory, 0x76e24, 8, "7056103f4df9ff8ed478abed0dd9cffff8385cbd18377665e026c532e9d57d43"))
        return reject("Deuteros special Research descriptor lacks its owned clear-word caller or source");
    const auto source = memory.read_linear_range(0x76e24, 8);
    if (!source || (*source)[0] != 0 || (*source)[1] != 12 || (*source)[2] != 0x80 || (*source)[3] != 16
        || ((*source)[4] >> 6U) != 2 || (((std::uint32_t{(*source)[4] & 0x3fU} << 8U) | (*source)[5]) < 192U))
        return reject("Deuteros special Research descriptor packet is unsupported");
    std::vector<std::uint8_t> output;
    output.reserve(384);
    for (unsigned i = 0; i < 192; ++i) {
        output.push_back((*source)[7]); output.push_back((*source)[6]);
    }
    if (to_hex(sha256(output)) != "a1a4f5721c1c4610af7f71078f3a68c330536d679803b0e0507ee8dc10c5dfca")
        return reject("Deuteros special Research descriptor output differs");
    NativeRuntimeEffectBatch effects{"deuteros-research-special-descriptor-"
        + std::to_string(graphics.generation) + "-" + std::to_string(memory.revision()), true, {}};
    const auto add = [&effects](std::uint32_t at, Width width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x410c8, Width::word, 12); add(0x410ca, Width::word, 0x8010);
    add(0x410cc, Width::word, 3); add(0x410ce, Width::word, 16);
    const auto destination = graphics.display_base + 0x1cc0U;
    for (std::uint32_t word = 0; word < 192; ++word) {
        const auto address = destination + (word / 12U) * 0x28U
            + ((word / 4U) % 3U) * 2U + (word % 4U) * 0x1f40U;
        if (!memory.read_linear_range(address, 2)) return reject("Deuteros special Research descriptor destination is unowned");
        add(address, Width::byte, output[word * 2U]); add(address + 1U, Width::byte, output[word * 2U + 1U]);
    }
    auto next = memory;
    const auto applied = next.apply(effects);
    if (!applied.accepted) return reject(applied.error);
    result.checkpoint.generation = graphics.generation;
    result.checkpoint.source = 0x76e24; result.checkpoint.source_cursor = 0x76e2a;
    result.checkpoint.destination = destination; result.checkpoint.output_bytes = 384;
    result.checkpoint.packet_families = {0, 0, 1, 0};
    result.checkpoint.width = 12; result.checkpoint.height = 16;
    result.checkpoint.eon_decoded = true; result.accepted = true;
    memory = std::move(next);
    return result;
}

} // namespace eon
