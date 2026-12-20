#pragma once

#include "engine/deuteros_amiga_research_palette_eon.hpp"

namespace eon {

struct DeuterosAmigaResearchFirstViewEon {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0;
    std::uint32_t source = 0, source_end = 0, destination = 0, output_bytes = 0;
    std::uint32_t stop_before_address = 0;
    std::array<std::uint32_t, 4> packet_families{};
    bool eon_decoded = false, original_execution_observed = false;
};

// $2524e invokes the direct four-plane decoder for command $1a.
// The following command and the remainder of $25240 are not executed here.
[[nodiscard]] inline DeuterosAmigaResearchFirstViewEon
advance_deuteros_amiga_research_first_view_eon(const DeuterosAmigaResearchPaletteEon& palette,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaResearchFirstViewEon result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!palette.accepted || !palette.eon_load_rgb4 || palette.original_execution_observed
        || !palette.selection_sequence || !graphics.generation || palette.generation != graphics.generation
        || !graphics.library_token || palette.library_token != graphics.library_token
        || palette.stop_before_address != 0x2524e || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || read(memory, 0x12fec, 4) != graphics.library_token
        || read(memory, 0x1f168, 4) != graphics.display_base
        || !matches(memory, 0x2524e, 6, "d24863f099c973ddfd0f1567378d2a5e15b9753567fb3e6f71f75f19b10471c6")
        || !matches(memory, 0x41406, 14, "f7a786866fa1cf060bd7a5c2ed40b8d4a08ebb6ed41bd955fab136dbfc6181f4")
        || !matches(memory, 0x42002, 4, "697fc5fdbe23f66d450e15f8f91c51deca3f1cd03e2d36d68b0b5896bf486d5c")
        || !matches(memory, 0x41bb4, 0xbe, "178f8da539c39647891d5a3c6c102f208446872a4b3f363e3eb8e47267bc8e8f")
        || !matches(memory, 0x41c72, 0xd2, "02e41d3b42066c4e9f317683f7318420e2cd8f8e9f4ee070869bcd131edf58d1"))
        return reject("Deuteros Research view lacks its owned caller, graphics or descriptor");
    const auto source = memory.read_linear_range(0x53852, 8122);
    if (!source || to_hex(sha256(*source)) != "eec93e2fa5a190cd4b4a9e3404dda8db4439987e1620c74a01bf94c725955866"
        || (*source)[0] != 0 || (*source)[1] != 0x44 || (*source)[2] != 0x80 || (*source)[3] != 0xa8)
        return reject("Deuteros Research view stream differs or is unowned");
    constexpr std::size_t output_size = 22848;
    std::vector<std::uint8_t> output;
    output.reserve(output_size);
    std::array<std::uint32_t, 4> families{};
    std::size_t cursor = 4;
    while (output.size() < output_size) {
        if (cursor >= source->size()) return reject("Deuteros Research view packet is truncated");
        const auto control = (*source)[cursor++];
        const auto family = static_cast<unsigned>(control) >> 6U;
        ++families[family];
        std::uint32_t count = control & 0x3fU;
        std::uint8_t first = 0, second = 0;
        if (family == 0) {
            count = control ? control : 256U;
            while (count-- && output.size() < output_size) {
                if (cursor + 2U > source->size()) return reject("Deuteros Research literal is truncated");
                output.push_back((*source)[cursor++]);
                output.push_back((*source)[cursor++]);
            }
            continue;
        }
        if (family == 1) {
            if (cursor >= source->size()) return reject("Deuteros Research fill is truncated");
            count = count ? count : 65536U;
            first = second = (*source)[cursor++];
        } else {
            if (family == 2) {
                if (cursor >= source->size()) return reject("Deuteros Research count is truncated");
                count = (count << 8U) | (*source)[cursor++];
            }
            count = count ? count : 65536U;
            if (cursor + 2U > source->size()) return reject("Deuteros Research pair is truncated");
            second = (*source)[cursor++];
            first = (*source)[cursor++];
        }
        while (count-- && output.size() < output_size) {
            output.push_back(first);
            output.push_back(second);
        }
    }
    if (cursor != source->size() || families != std::array<std::uint32_t, 4>{609, 618, 4, 9}
        || to_hex(sha256(output)) != "a958be65ec7c2d0a501846a874da9ff804e11ed21a1d35ecde9156f7a2eb1259")
        return reject("Deuteros Research view completion differs from the admitted stream");
    NativeRuntimeEffectBatch effects{"deuteros-research-first-view-" + std::to_string(palette.generation)
        + "-" + std::to_string(palette.selection_sequence), true, {}};
    effects.effects.reserve(output_size + 4U);
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x410c8, MemoryTransferElementWidth::word, 0x44);
    add(0x410ca, MemoryTransferElementWidth::word, 0x80a8);
    add(0x410cc, MemoryTransferElementWidth::word, 17);
    add(0x410ce, MemoryTransferElementWidth::word, 168);
    const auto destination = graphics.display_base + 0x286U;
    for (std::uint32_t word = 0; word < output_size / 2U; ++word) {
        const auto plane = word / (17U * 168U);
        const auto row = (word / 17U) % 168U;
        const auto column = word % 17U;
        const auto address = destination + plane * 0x1f40U + row * 0x28U + column * 2U;
        add(address, MemoryTransferElementWidth::byte, output[word * 2U]);
        add(address + 1U, MemoryTransferElementWidth::byte, output[word * 2U + 1U]);
    }
    const auto applied = memory.apply(effects);
    if (!applied.accepted) return reject("Deuteros Research view write was rejected");
    result.generation = palette.generation;
    result.selection_sequence = palette.selection_sequence;
    result.source = 0x53852;
    result.source_end = 0x53852 + static_cast<std::uint32_t>(cursor);
    result.destination = destination;
    result.output_bytes = output_size;
    result.stop_before_address = 0x25254;
    result.packet_families = families;
    result.eon_decoded = result.accepted = true;
    return result;
}

} // namespace eon
