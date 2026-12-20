#pragma once

#include "engine/deuteros_amiga_production_first_view_eon.hpp"

namespace eon {

struct DeuterosAmigaProductionSecondViewEon {
    bool accepted = false, eon_decoded = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0, host_event_count = 0;
    std::uint32_t source = 0, source_end = 0, destination = 0, output_bytes = 0;
    std::uint32_t stop_before_address = 0;
    std::array<std::uint32_t, 4> packet_families{};
};

// $24c74 selects command $1d, reusing the stream also selected by
// Research at a different position. The caller resumes at $24c7e.
[[nodiscard]] inline DeuterosAmigaProductionSecondViewEon
advance_deuteros_amiga_production_second_view(const DeuterosAmigaProductionFirstViewEon& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaProductionSecondViewEon result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!previous.accepted || !previous.eon_decoded || previous.original_execution_observed
        || !previous.selection_sequence || !previous.host_event_count || !graphics.generation
        || previous.generation != graphics.generation || previous.source != 0x5580c
        || previous.source_end != 0x572ef || previous.output_bytes != 21504
        || previous.stop_before_address != 0x24c74 || graphics.display_byte_count != 0x7d00
        || previous.destination != graphics.display_base + 0x286U
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || read(memory, 0x12fec, 4) != graphics.library_token || !graphics.library_token
        || read(memory, 0x1f168, 4) != graphics.display_base
        || !matches(memory, 0x24c74, 10, "ca242798c01583fc5ff8c8b6f3bf46ad2f7e641ee4729ceb4feaaedd14e72a6c")
        || !matches(memory, 0x41430, 14, "02d10b7e76a9d7e45ce259d20c126f19b4ea2af7683d3e83034d8bc833fe8e74")
        || !matches(memory, 0x41ffe, 4, "8e32769e2218f40428680ac911b277ea504e6490479d62cdc314f619d547f8e0")
        || !matches(memory, 0x41bb4, 0xbe, "178f8da539c39647891d5a3c6c102f208446872a4b3f363e3eb8e47267bc8e8f")
        || !matches(memory, 0x41c72, 0xd2, "02e41d3b42066c4e9f317683f7318420e2cd8f8e9f4ee070869bcd131edf58d1"))
        return reject("Deuteros Production second view lacks its owned caller, graphics or descriptor");
    const auto source = memory.read_linear_range(0x52f08, 2377);
    if (!source || to_hex(sha256(*source)) != "54a83198e9c88198e5de370da34a753cea39fb74fc8ba1a21056014ddb33ffd6"
        || (*source)[0] != 0 || (*source)[1] != 12 || (*source)[2] != 0x80 || (*source)[3] != 0x85)
        return reject("Deuteros Production second view stream differs or is unowned");
    constexpr std::size_t output_size = 3192;
    std::vector<std::uint8_t> output;
    output.reserve(output_size);
    std::array<std::uint32_t, 4> families{};
    std::size_t cursor = 4;
    while (output.size() < output_size) {
        if (cursor >= source->size()) return reject("Deuteros Production second view packet is truncated");
        const auto control = (*source)[cursor++];
        const auto family = static_cast<unsigned>(control) >> 6U;
        ++families[family];
        std::uint32_t count = control & 0x3fU;
        std::uint8_t first = 0, second = 0;
        if (family == 0) {
            count = control ? control : 256U;
            while (count-- && output.size() < output_size) {
                if (cursor + 2U > source->size()) return reject("Deuteros Production second view literal is truncated");
                output.push_back((*source)[cursor++]);
                output.push_back((*source)[cursor++]);
            }
            continue;
        }
        if (family == 1) {
            if (cursor >= source->size()) return reject("Deuteros Production second view fill is truncated");
            count = count ? count : 65536U;
            first = second = (*source)[cursor++];
        } else {
            if (family == 2) {
                if (cursor >= source->size()) return reject("Deuteros Production second view count is truncated");
                count = (count << 8U) | (*source)[cursor++];
            }
            count = count ? count : 65536U;
            if (cursor + 2U > source->size()) return reject("Deuteros Production second view pair is truncated");
            second = (*source)[cursor++];
            first = (*source)[cursor++];
        }
        while (count-- && output.size() < output_size) {
            output.push_back(first);
            output.push_back(second);
        }
    }
    if (cursor != source->size() || families != std::array<std::uint32_t, 4>{27, 13, 1, 0}
        || to_hex(sha256(output)) != "c39975578edb6c516b3ee476de9da05debcb6b05f128a0c47912422d49f498a0")
        return reject("Deuteros Production second view differs from the admitted stream");
    NativeRuntimeEffectBatch effects{"deuteros-production-second-view-" + std::to_string(previous.generation)
        + "-" + std::to_string(previous.host_event_count), true, {}};
    effects.effects.reserve(output_size + 4U);
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x410c8, MemoryTransferElementWidth::word, 12);
    add(0x410ca, MemoryTransferElementWidth::word, 0x8085);
    add(0x410cc, MemoryTransferElementWidth::word, 3);
    add(0x410ce, MemoryTransferElementWidth::word, 133);
    const auto destination = graphics.display_base + 0x2a2U;
    for (std::uint32_t word = 0; word < output_size / 2U; ++word) {
        const auto plane = word / (3U * 133U);
        const auto row = (word / 3U) % 133U;
        const auto column = word % 3U;
        const auto address = destination + plane * 0x1f40U + row * 0x28U + column * 2U;
        add(address, MemoryTransferElementWidth::byte, output[word * 2U]);
        add(address + 1U, MemoryTransferElementWidth::byte, output[word * 2U + 1U]);
    }
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = previous.generation;
    result.selection_sequence = previous.selection_sequence;
    result.host_event_count = previous.host_event_count;
    result.source = 0x52f08;
    result.source_end = 0x53851;
    result.destination = destination;
    result.output_bytes = output_size;
    result.stop_before_address = 0x24c7e;
    result.packet_families = families;
    result.eon_decoded = result.accepted = true;
    return result;
}

} // namespace eon
