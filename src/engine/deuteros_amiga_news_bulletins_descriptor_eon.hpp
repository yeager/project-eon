#pragma once

#include "engine/deuteros_amiga_news_bulletins_selector_eon.hpp"
#include "engine/deuteros_amiga_post_planar_descriptor_eon.hpp"

namespace eon {

// $bd selects a different stream from $b0. The source header's high height
// bit takes $41d44, whose four-plane loop terminates within the first packet.
[[nodiscard]] inline DeuterosAmigaPostPlanarDescriptorEonResult
decode_deuteros_amiga_news_bulletins_descriptor(
    const DeuterosAmigaNewsBulletinsSelectorEonResult& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaPostPlanarDescriptorEonResult result;
    if (!previous.accepted || !previous.selection_sequence || !previous.selector.eon_selected
        || previous.selector.original_execution_observed || !graphics.generation
        || previous.selector.generation != graphics.generation || previous.selector.descriptor != 0xbd
        || previous.selector.d0_word != 0x5c || previous.selector.stop_before_address != 0x20c26
        || previous.selector.call_target != 0x41bb4 || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || read(memory, 0x417a2, 2) != 0xbd || read(memory, 0x417a4, 2) != 0
        || read(memory, 0x417a6, 2) != 0xb8 || read(memory, 0x417a8, 4) != 0
        || read(memory, 0x417ac, 2) != 0x1f3e || read(memory, 0x417ae, 2) != 0x28
        || read(memory, 0x4229e, 4) != 0x34b2a || read(memory, 0x1f168, 4) != graphics.display_base
        || !matches(memory, 0x41bb4, 0xbe, "178f8da539c39647891d5a3c6c102f208446872a4b3f363e3eb8e47267bc8e8f")
        || !matches(memory, 0x41c72, 0xd2, "02e41d3b42066c4e9f317683f7318420e2cd8f8e9f4ee070869bcd131edf58d1")
        || !matches(memory, 0x41d44, 0xfe, "2735ba17fe828ae742140ae0e56eb04f6888887780b181d23745e38a6ad39351")
        || !matches(memory, 0x76e24, 8, "7056103f4df9ff8ed478abed0dd9cffff8385cbd18377665e026c532e9d57d43")) {
        result.error = "Deuteros News Bulletins descriptor lacks its owned caller, geometry or source";
        return result;
    }
    const auto source = memory.read_linear_range(0x76e24, 8);
    if (!source || (*source)[0] != 0 || (*source)[1] != 12 || (*source)[2] != 0x80
        || (*source)[3] != 16 || ((*source)[4] >> 6U) != 2
        || (((std::uint32_t{(*source)[4] & 0x3fU} << 8U) | (*source)[5]) < 192U)) {
        result.error = "Deuteros News Bulletins descriptor packet is unsupported";
        return result;
    }
    // The pair is read in reverse byte order. The terminal packet does not
    // advance A4 over the pair before the return.
    std::vector<std::uint8_t> output;
    output.reserve(384);
    for (std::uint32_t i = 0; i < 192; ++i) {
        output.push_back((*source)[7]);
        output.push_back((*source)[6]);
    }
    if (to_hex(sha256(output)) != "a1a4f5721c1c4610af7f71078f3a68c330536d679803b0e0507ee8dc10c5dfca") {
        result.error = "Deuteros News Bulletins descriptor output differs";
        return result;
    }
    NativeRuntimeEffectBatch effects{"deuteros-news-bulletins-descriptor-"
        + std::to_string(graphics.generation) + "-" + std::to_string(previous.selection_sequence), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x410c8, MemoryTransferElementWidth::word, 12);
    add(0x410ca, MemoryTransferElementWidth::word, 0x8010);
    add(0x410cc, MemoryTransferElementWidth::word, 3);
    add(0x410ce, MemoryTransferElementWidth::word, 16);
    const auto destination = graphics.display_base + 0x1cc0U;
    for (std::uint32_t word = 0; word < 192; ++word) {
        const auto address = destination + (word / 12U) * 0x28U
            + ((word / 4U) % 3U) * 2U + (word % 4U) * 0x1f40U;
        if (!memory.read_linear_range(address, 2)) {
            result.error = "Deuteros News Bulletins descriptor destination is unowned"; return result;
        }
        add(address, MemoryTransferElementWidth::byte, output[word * 2U]);
        add(address + 1U, MemoryTransferElementWidth::byte, output[word * 2U + 1U]);
    }
    auto next = memory;
    const auto applied = next.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.checkpoint.generation = graphics.generation;
    result.checkpoint.source = 0x76e24;
    result.checkpoint.source_cursor = 0x76e2a;
    result.checkpoint.destination = destination;
    result.checkpoint.output_bytes = 384;
    result.checkpoint.packet_families = {0, 0, 1, 0};
    result.checkpoint.width = 12;
    result.checkpoint.height = 16;
    result.checkpoint.eon_decoded = true;
    result.accepted = true;
    memory = std::move(next);
    return result;
}

} // namespace eon
