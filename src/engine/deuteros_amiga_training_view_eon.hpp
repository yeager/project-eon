#pragma once

#include "engine/deuteros_amiga_training_palette_eon.hpp"

namespace eon {

struct DeuterosAmigaTrainingViewEonResult {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0;
    std::uint32_t source = 0, source_end = 0, destination = 0, output_bytes = 0;
    std::uint32_t stop_before_address = 0;
    std::array<std::uint32_t, 4> packet_families{};
    bool eon_decoded = false, original_execution_observed = false;
};

// $2422c calls $41bb4 with command $12. Only the verified direct
// high-height stream is admitted; $2e51c is the next caller boundary.
[[nodiscard]] inline DeuterosAmigaTrainingViewEonResult
advance_deuteros_amiga_training_view(const DeuterosAmigaTrainingPaletteEonResult& palette,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaTrainingViewEonResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!palette.accepted || !palette.eon_load_rgb4 || palette.original_execution_observed
        || !palette.selection_sequence || !graphics.generation || palette.generation != graphics.generation
        || !graphics.library_token || palette.library_token != graphics.library_token
        || palette.stop_before_address != 0x2422c || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || read(memory, 0x12fec, 4) != graphics.library_token
        || read(memory, 0x1f168, 4) != graphics.display_base
        || !matches(memory, 0x2422c, 10, "b8207990054adc27cd9ea4a6a8aec2cc526d556d240adad088ed02e2f01059c3")
        || !matches(memory, 0x41396, 14, "26a47a689bc7cb09a62e7f427398ee0aea90b5722238368f76189de82e36d0b4")
        || !matches(memory, 0x41fd2, 4, "347c70339e7dc37e2b5d6679d5d7290261486ab21dd42a079b5c93be5b2c1ae5")
        || !matches(memory, 0x41bb4, 0xbe, "178f8da539c39647891d5a3c6c102f208446872a4b3f363e3eb8e47267bc8e8f")
        || !matches(memory, 0x41c72, 0xd2, "02e41d3b42066c4e9f317683f7318420e2cd8f8e9f4ee070869bcd131edf58d1")
        || !matches(memory, 0x2e51c, 0x42, "f46e792f399e0ae5f6e9b410670ca4bea7dede55b06f3ccd81aae1647bf0af2d"))
        return reject("Deuteros Training view lacks its owned caller, graphics or descriptor");
    const auto source = memory.read_linear_range(0x468ea, 10356);
    if (!source || to_hex(sha256(*source)) != "5242c409d198dced9196d94e37de16df4351d2bf0a6ff8e9ef13825c9d9da1e5"
        || (*source)[0] != 0 || (*source)[1] != 0x44 || (*source)[2] != 0x80 || (*source)[3] != 0xa8)
        return reject("Deuteros Training view stream differs or is unowned");

    constexpr std::size_t output_size = 22848;
    std::vector<std::uint8_t> output;
    output.reserve(output_size);
    std::array<std::uint32_t, 4> families{};
    std::size_t cursor = 4;
    while (output.size() < output_size) {
        if (cursor >= source->size()) return reject("Deuteros Training view packet is truncated");
        const auto control = (*source)[cursor++];
        const auto family = static_cast<unsigned>(control) >> 6U;
        ++families[family];
        std::uint32_t count = control & 0x3fU;
        std::uint8_t first = 0, second = 0;
        if (family == 0) {
            count = control ? control : 256U;
            while (count-- && output.size() < output_size) {
                if (cursor + 2U > source->size()) return reject("Deuteros Training view literal is truncated");
                output.push_back((*source)[cursor++]);
                output.push_back((*source)[cursor++]);
            }
            continue;
        }
        if (family == 1) {
            if (cursor >= source->size()) return reject("Deuteros Training view fill is truncated");
            count = count ? count : 65536U;
            first = second = (*source)[cursor++];
        } else {
            if (family == 2) {
                if (cursor >= source->size()) return reject("Deuteros Training view count is truncated");
                count = (count << 8U) | (*source)[cursor++];
            }
            count = count ? count : 65536U;
            if (cursor + 2U > source->size()) return reject("Deuteros Training view pair is truncated");
            second = (*source)[cursor++];
            first = (*source)[cursor++];
        }
        while (count-- && output.size() < output_size) {
            output.push_back(first);
            output.push_back(second);
        }
    }
    if (cursor != source->size() || families != std::array<std::uint32_t, 4>{704, 692, 6, 2}
        || to_hex(sha256(output)) != "b61d2ecd59a809c2285e594c2b633dc169d0b3151acebbb954ac5bd01f2d3616")
        return reject("Deuteros Training view completion differs from the admitted stream");

    NativeRuntimeEffectBatch effects{"deuteros-training-view-" + std::to_string(graphics.generation)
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
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = graphics.generation;
    result.selection_sequence = palette.selection_sequence;
    result.source = 0x468ea;
    result.source_end = 0x4915e;
    result.destination = destination;
    result.output_bytes = output_size;
    result.stop_before_address = 0x24236;
    result.packet_families = families;
    result.eon_decoded = result.accepted = true;
    return result;
}

} // namespace eon
