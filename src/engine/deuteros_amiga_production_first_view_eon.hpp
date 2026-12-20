#pragma once

#include "engine/deuteros_amiga_production_palette_eon.hpp"

namespace eon {

struct DeuterosAmigaProductionFirstViewEon {
    bool accepted = false, eon_decoded = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0, host_event_count = 0;
    std::uint32_t source = 0, source_end = 0, destination = 0, output_bytes = 0;
    std::uint32_t stop_before_address = 0;
    std::array<std::uint32_t, 4> packet_families{};
};

// $24c6a selects command $1c. Its descriptor selects stream $5580c,
// 16 words by 168 rows on four planes. Stop at the next caller instruction.
[[nodiscard]] inline DeuterosAmigaProductionFirstViewEon
advance_deuteros_amiga_production_first_view(const DeuterosAmigaProductionPaletteEonResult& palette,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaProductionFirstViewEon result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!palette.accepted || !palette.eon_load_rgb4 || palette.original_execution_observed
        || !palette.selection_sequence || !palette.host_event_count || !graphics.generation
        || palette.generation != graphics.generation || !graphics.library_token
        || palette.library_token != graphics.library_token || palette.stop_before_address != 0x24c6a
        || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || read(memory, 0x12fec, 4) != graphics.library_token || read(memory, 0x1f168, 4) != graphics.display_base
        || !matches(memory, 0x24c6a, 10, "9837cb461d5fa593c8bcc0404e46f87d0a24cabe4fdf79556719db72c0e39a1d")
        || !matches(memory, 0x41422, 14, "4601c6d622b37e17e0cf9cb79a739977a3d8469940c23f914e70ea2bdb1a4d4a")
        || !matches(memory, 0x42006, 4, "1ea701a0af0901a818e95398d7e4dfed22f3331692657cde1bc67e9ef93c9144")
        || !matches(memory, 0x41bb4, 0xbe, "178f8da539c39647891d5a3c6c102f208446872a4b3f363e3eb8e47267bc8e8f")
        || !matches(memory, 0x41c72, 0xd2, "02e41d3b42066c4e9f317683f7318420e2cd8f8e9f4ee070869bcd131edf58d1"))
        return reject("Deuteros Production view lacks its owned caller, graphics or descriptor");
    for (std::size_t i = 0; i < palette.rgb4.size(); ++i)
        if (read(memory, 0x1ed24U + static_cast<std::uint32_t>(i * 2U), 2) != palette.rgb4[i])
            return reject("Deuteros Production view palette is no longer owned");
    const auto source = memory.read_linear_range(0x5580c, 6883);
    if (!source || to_hex(sha256(*source)) != "dcc8892bc82df134c630258c7bfc10e9ca61482165bfc7f9602860dee2b44e35"
        || (*source)[0] != 0 || (*source)[1] != 0x40 || (*source)[2] != 0 || (*source)[3] != 0xa8)
        return reject("Deuteros Production view stream differs or is unowned");
    constexpr std::size_t output_size = 21504;
    std::vector<std::uint8_t> output;
    output.reserve(output_size);
    std::array<std::uint32_t, 4> families{};
    std::size_t cursor = 4;
    while (output.size() < output_size) {
        if (cursor >= source->size()) return reject("Deuteros Production view packet is truncated");
        const auto control = (*source)[cursor++];
        const auto family = static_cast<unsigned>(control) >> 6U;
        ++families[family];
        std::uint32_t count = control & 0x3fU;
        std::uint8_t first = 0, second = 0;
        if (family == 0) {
            count = control ? control : 256U;
            while (count-- && output.size() < output_size) {
                if (cursor + 2U > source->size()) return reject("Deuteros Production literal is truncated");
                output.push_back((*source)[cursor++]);
                output.push_back((*source)[cursor++]);
            }
            continue;
        }
        if (family == 1) {
            if (cursor >= source->size()) return reject("Deuteros Production fill is truncated");
            count = count ? count : 65536U;
            first = second = (*source)[cursor++];
        } else {
            if (family == 2) {
                if (cursor >= source->size()) return reject("Deuteros Production count is truncated");
                count = (count << 8U) | (*source)[cursor++];
            }
            count = count ? count : 65536U;
            if (cursor + 2U > source->size()) return reject("Deuteros Production pair is truncated");
            second = (*source)[cursor++];
            first = (*source)[cursor++];
        }
        while (count-- && output.size() < output_size) {
            output.push_back(first);
            output.push_back(second);
        }
    }
    if (cursor != source->size() || families != std::array<std::uint32_t, 4>{638, 479, 1, 265}
        || to_hex(sha256(output)) != "b3085f68281f37095dc08b2f18e69644b2b7b86c803830b2bba5de47e3d487e4")
        return reject("Deuteros Production view completion differs from the admitted stream");
    NativeRuntimeEffectBatch effects{"deuteros-production-first-view-" + std::to_string(palette.generation)
        + "-" + std::to_string(palette.host_event_count), true, {}};
    effects.effects.reserve(output_size + 4U);
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x410c8, MemoryTransferElementWidth::word, 0x40);
    add(0x410ca, MemoryTransferElementWidth::word, 0xa8);
    add(0x410cc, MemoryTransferElementWidth::word, 16);
    add(0x410ce, MemoryTransferElementWidth::word, 168);
    const auto destination = graphics.display_base + 0x286U;
    for (std::uint32_t word = 0; word < output_size / 2U; ++word) {
        const auto plane = word / (16U * 168U);
        const auto row = (word / 16U) % 168U;
        const auto column = word % 16U;
        const auto address = destination + plane * 0x1f40U + row * 0x28U + column * 2U;
        add(address, MemoryTransferElementWidth::byte, output[word * 2U]);
        add(address + 1U, MemoryTransferElementWidth::byte, output[word * 2U + 1U]);
    }
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = palette.generation;
    result.selection_sequence = palette.selection_sequence;
    result.host_event_count = palette.host_event_count;
    result.source = 0x5580c;
    result.source_end = 0x572ef;
    result.destination = destination;
    result.output_bytes = output_size;
    result.stop_before_address = 0x24c74;
    result.packet_families = families;
    result.eon_decoded = result.accepted = true;
    return result;
}

} // namespace eon
