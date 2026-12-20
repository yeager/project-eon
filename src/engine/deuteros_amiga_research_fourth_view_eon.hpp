#pragma once

#include "engine/deuteros_amiga_research_third_view_eon.hpp"

namespace eon {

struct DeuterosAmigaResearchFourthViewEon {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0;
    std::uint32_t source = 0, source_end = 0, destination = 0, output_bytes = 0;
    std::uint32_t stop_before_address = 0;
    std::array<std::uint32_t, 4> packet_families{};
    bool eon_decoded = false, original_execution_observed = false;
};

// $25268 selects command $50. The low-height branch writes plane-major
// words with a $28-byte display stride.
[[nodiscard]] inline DeuterosAmigaResearchFourthViewEon
advance_deuteros_amiga_research_fourth_view_eon(const DeuterosAmigaResearchThirdViewEon& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaResearchFourthViewEon result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!previous.accepted || !previous.eon_decoded || previous.original_execution_observed
        || !previous.selection_sequence || !graphics.generation || previous.generation != graphics.generation
        || previous.source != 0x76f3c || previous.source_end != 0x7709f || previous.output_bytes != 384
        || previous.stop_before_address != 0x25268 || previous.destination != graphics.display_base + 0x17eeU
        || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || read(memory, 0x12fec, 4) != graphics.library_token
        || read(memory, 0x1f168, 4) != graphics.display_base
        || !matches(memory, 0x25268, 10, "5af3900b7d8c644618fc9fa312944e15a5664dc22f3b241b4fc15e1b4baf1f7f")
        || !matches(memory, 0x416fa, 14, "2580d8c2bf8bd5b0a436daef1c48d1bfd5c8d6048274202e0e863a4fa6010623")
        || !matches(memory, 0x422b6, 4, "29b0952e98d1a16454aecc3e1e5b6778c49e6626336173692572f93bf86c306e")
        || !matches(memory, 0x41bb4, 0xbe, "178f8da539c39647891d5a3c6c102f208446872a4b3f363e3eb8e47267bc8e8f")
        || !matches(memory, 0x41c72, 0xd2, "02e41d3b42066c4e9f317683f7318420e2cd8f8e9f4ee070869bcd131edf58d1"))
        return reject("Deuteros Research fourth view lacks its owned caller or descriptor");
    const auto source = memory.read_linear_range(0x78d5c, 1297);
    if (!source || to_hex(sha256(*source)) != "1b387288aa6c1e319262c1d8cc3a9f62a3ced0283a45adcf022f6f8242f63cda"
        || (*source)[0] != 0 || (*source)[1] != 20 || (*source)[2] != 0 || (*source)[3] != 48)
        return reject("Deuteros Research fourth view stream differs or is unowned");
    constexpr std::size_t output_size = 7680;
    std::vector<std::uint8_t> output;
    output.reserve(output_size);
    std::array<std::uint32_t, 4> families{};
    std::size_t cursor = 4;
    while (output.size() < output_size) {
        if (cursor >= source->size()) return reject("Deuteros Research fourth view packet is truncated");
        const auto control = (*source)[cursor++];
        const auto family = static_cast<unsigned>(control) >> 6U;
        ++families[family];
        std::uint32_t count = control & 0x3fU;
        std::uint8_t first = 0, second = 0;
        if (family == 0) {
            count = control ? control : 256U;
            while (count-- && output.size() < output_size) {
                if (cursor + 2U > source->size()) return reject("Deuteros Research fourth view literal is truncated");
                output.push_back((*source)[cursor++]);
                output.push_back((*source)[cursor++]);
            }
            continue;
        }
        if (family == 1) {
            if (cursor >= source->size()) return reject("Deuteros Research fourth view fill is truncated");
            count = count ? count : 65536U;
            first = second = (*source)[cursor++];
        } else {
            if (family == 2) {
                if (cursor >= source->size()) return reject("Deuteros Research fourth view count is truncated");
                count = (count << 8U) | (*source)[cursor++];
            }
            count = count ? count : 65536U;
            if (cursor + 2U > source->size()) return reject("Deuteros Research fourth view pair is truncated");
            second = (*source)[cursor++];
            first = (*source)[cursor++];
        }
        while (count-- && output.size() < output_size) {
            output.push_back(first);
            output.push_back(second);
        }
    }
    if (cursor != source->size() || families != std::array<std::uint32_t, 4>{72, 75, 1, 95}
        || to_hex(sha256(output)) != "3af48cb119a0d00558a3d12fa7f3794f278214293e59caba025d0b8408526881")
        return reject("Deuteros Research fourth view completion differs from the admitted stream");
    NativeRuntimeEffectBatch effects{"deuteros-research-fourth-view-" + std::to_string(previous.generation)
        + "-" + std::to_string(previous.selection_sequence), true, {}};
    effects.effects.reserve(output_size + 4U);
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x410c8, MemoryTransferElementWidth::word, 20);
    add(0x410ca, MemoryTransferElementWidth::word, 48);
    add(0x410cc, MemoryTransferElementWidth::word, 10);
    add(0x410ce, MemoryTransferElementWidth::word, 48);
    const auto destination = graphics.display_base + 0xa90U;
    for (std::uint32_t word = 0; word < output_size / 2U; ++word) {
        const auto plane = word / (10U * 48U);
        const auto row = (word / 10U) % 48U;
        const auto column = word % 10U;
        const auto address = destination + plane * 0x1f40U + row * 0x28U + column * 2U;
        add(address, MemoryTransferElementWidth::byte, output[word * 2U]);
        add(address + 1U, MemoryTransferElementWidth::byte, output[word * 2U + 1U]);
    }
    auto next = memory;
    if (!next.apply(effects).accepted) return reject("Deuteros Research fourth view write was rejected");
    result.generation = previous.generation;
    result.selection_sequence = previous.selection_sequence;
    result.source = 0x78d5c;
    result.source_end = 0x7926d;
    result.destination = destination;
    result.output_bytes = output_size;
    result.stop_before_address = 0x25272;
    result.packet_families = families;
    result.eon_decoded = result.accepted = true;
    memory = std::move(next);
    return result;
}

} // namespace eon
