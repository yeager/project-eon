#pragma once

#include "engine/deuteros_amiga_post_planar_selector_eon.hpp"

namespace eon {

struct DeuterosAmigaPostPlanarDescriptorEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t source = 0, source_cursor = 0, destination = 0, output_bytes = 0;
    std::array<std::uint32_t, 4> packet_families{};
    std::uint32_t stop_before_address = 0x20c2c;
    std::uint16_t width = 0, height = 0;
    bool eon_decoded = false, original_execution_observed = false;
};

struct DeuterosAmigaPostPlanarDescriptorEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaPostPlanarDescriptorEonCheckpoint checkpoint;
};

// Decode the low-height branch of $41bb4. The width counts words across
// all four planes, and the final literal packet ends at the row boundary
// before its declared count is exhausted.
[[nodiscard]] inline DeuterosAmigaPostPlanarDescriptorEonResult
decode_deuteros_amiga_post_planar_descriptor(
    const DeuterosAmigaPostPlanarSelectorEonCheckpoint& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory,
    DeuterosAmigaInvocation invocation = DeuterosAmigaInvocation::initial) {
    DeuterosAmigaPostPlanarDescriptorEonResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    const auto matches = [&memory](std::uint32_t address, std::size_t count,
                                std::string_view expected) {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == expected;
    };
    const auto read = [&memory](std::uint32_t address, std::size_t count)
        -> std::optional<std::uint32_t> {
        const auto bytes = memory.read_linear_range(address, count);
        if (!bytes) return std::nullopt;
        std::uint32_t value = 0;
        for (const auto byte : *bytes) value = (value << 8U) | byte;
        return value;
    };
    if (!previous.eon_selected || !previous.generation || previous.generation != graphics.generation
        || previous.descriptor != 0xb0 || previous.d0_word != 0x5c
        || previous.stop_before_address != 0x20c26 || previous.call_target != 0x41bb4
        || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || !matches(0x41bb4, 0xbe, "178f8da539c39647891d5a3c6c102f208446872a4b3f363e3eb8e47267bc8e8f")
        || !matches(0x41c72, 0xd2, "02e41d3b42066c4e9f317683f7318420e2cd8f8e9f4ee070869bcd131edf58d1")
        || read(0x417a2, 2) != std::optional<std::uint32_t>{0xb0}
        || read(0x417a4, 2) != std::optional<std::uint32_t>{0}
        || read(0x417a6, 2) != std::optional<std::uint32_t>{0xb8}
        || read(0x417a8, 4) != std::optional<std::uint32_t>{0}
        || read(0x417ac, 2) != std::optional<std::uint32_t>{0x1f3e}
        || read(0x417ae, 2) != std::optional<std::uint32_t>{0x28}
        || read(0x4226a, 4) != std::optional<std::uint32_t>{0x3227c}
        || read(0x1f168, 4) != std::optional{graphics.display_base}
        || !matches(0x74576, 1324, "d2e6e45ab4f8fbd53d59304c7f0a6ddc79a2d9001ca914348d53b24eeffeb3eb"))
        return reject("Deuteros post-planar descriptor lacks its owned code, geometry or source");
    const auto source = memory.read_linear_range(0x7457a, 1320);
    if (!source) return reject("Deuteros post-planar descriptor source is unowned");
    std::size_t cursor = 0;
    std::vector<std::uint8_t> output;
    output.reserve(384);
    std::array<std::uint32_t, 4> families{};
    const auto emit = [&output](std::uint8_t first, std::uint8_t second) {
        output.push_back(first);
        output.push_back(second);
    };
    while (output.size() < 384) {
        if (cursor >= source->size()) return reject("Deuteros post-planar descriptor packet is truncated");
        const auto control = (*source)[cursor++];
        const auto family = static_cast<unsigned>(control) >> 6U;
        ++families[family];
        std::uint32_t count = control & 0x3fU;
        if (family == 0) {
            count = control ? control : 65536U;
            while (count-- && output.size() < 384) {
                if (cursor + 2U > source->size()) return reject("Deuteros post-planar literal is truncated");
                emit((*source)[cursor], (*source)[cursor + 1U]);
                cursor += 2U;
            }
        } else if (family == 1) {
            count = count ? count : 65536U;
            if (cursor >= source->size()) return reject("Deuteros post-planar fill is truncated");
            const auto value = (*source)[cursor++];
            while (count-- && output.size() < 384) emit(value, value);
        } else {
            if (family == 2) {
                if (cursor >= source->size()) return reject("Deuteros post-planar count is truncated");
                count = (count << 8U) | (*source)[cursor++];
            }
            count = count ? count : 65536U;
            if (cursor + 2U > source->size()) return reject("Deuteros post-planar pair is truncated");
            const auto second = (*source)[cursor], first = (*source)[cursor + 1U];
            // The original advances A4 past this pair only if the packet
            // finishes before the rectangle. A terminal repeat leaves A4 here.
            while (count-- && output.size() < 384) emit(first, second);
            if (output.size() < 384) cursor += 2U;
        }
    }
    if (cursor != 351 || families != std::array<std::uint32_t, 4>{22, 9, 0, 13}
        || to_hex(sha256(output)) != "6bd7ce7df9a32e9d711ae89571937d261a446b30eb97c8b25f0c49fa5bd24c17")
        return reject("Deuteros post-planar descriptor completion differs from the admitted route");
    NativeRuntimeEffectBatch effects{"deuteros-post-planar-descriptor-"
        + std::to_string(previous.generation) + deuteros_amiga_execution_suffix(invocation, memory.revision()), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width,
                                std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x410c8, MemoryTransferElementWidth::word, 12);
    add(0x410ca, MemoryTransferElementWidth::word, 16);
    const auto destination = graphics.display_base + 0x1cc0U;
    for (std::uint32_t word = 0; word < 192; ++word) {
        const auto row = word / 12U, column = (word / 4U) % 3U, plane = word % 4U;
        const auto address = destination + row * 0x28U + column * 2U + plane * 0x1f40U;
        if (!memory.read_linear_range(address, 2))
            return reject("Deuteros post-planar descriptor destination is unowned");
        add(address, MemoryTransferElementWidth::byte, output[word * 2U]);
        add(address + 1U, MemoryTransferElementWidth::byte, output[word * 2U + 1U]);
    }
    auto next = memory;
    const auto applied = next.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.checkpoint.generation = previous.generation;
    result.checkpoint.source = 0x74576;
    result.checkpoint.source_cursor = 0x7457aU + static_cast<std::uint32_t>(cursor);
    result.checkpoint.destination = destination;
    result.checkpoint.output_bytes = 384;
    result.checkpoint.packet_families = families;
    result.checkpoint.width = 12;
    result.checkpoint.height = 16;
    result.checkpoint.eon_decoded = true;
    memory = std::move(next);
    result.accepted = true;
    return result;
}

} // namespace eon
