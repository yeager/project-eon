#pragma once

#include "engine/deuteros_amiga_training_view_eon.hpp"

namespace eon {

struct DeuterosAmigaTrainingOffscreenEonResult {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0;
    std::uint32_t source = 0, source_read_end = 0, source_cursor = 0;
    std::uint32_t destination = 0, output_bytes = 0, stop_before_address = 0;
    std::array<std::uint32_t, 4> packet_families{};
    bool eon_decoded = false, original_execution_observed = false;
};

// $2e51c selects command $13. Its record points to a separate four-plane
// buffer with a 56-byte stride and $1a40-byte plane spacing.
[[nodiscard]] inline DeuterosAmigaTrainingOffscreenEonResult
advance_deuteros_amiga_training_offscreen(const DeuterosAmigaTrainingViewEonResult& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaTrainingOffscreenEonResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!previous.accepted || !previous.eon_decoded || previous.original_execution_observed
        || !previous.selection_sequence || !graphics.generation || previous.generation != graphics.generation
        || previous.source != 0x468ea || previous.source_end != 0x4915e
        || previous.destination != graphics.display_base + 0x286U || previous.output_bytes != 22848
        || previous.stop_before_address != 0x24236 || graphics.display_byte_count != 0x7d00
        || read(memory, 0x410c8, 2) != 0x44 || read(memory, 0x410ca, 2) != 0x80a8
        || read(memory, 0x1f168, 4) != graphics.display_base
        || !matches(memory, 0x24236, 6, "9b256083312bbd2958826c70a29a78d6be43f0c02844b2e6ab8001ed374d74dd")
        || !matches(memory, 0x2e51c, 10, "ebdade4073ba9d5700801a108b6ad58de6e1578cf5da5aa5e1a4fc25896bbc3b")
        || !matches(memory, 0x413a4, 14, "a7fa4535f40c0ac47fba9d867d882967e190cd2bc67ff4bbc8017112a7719f9c")
        || !matches(memory, 0x41fd6, 4, "7e9633bab7d4be14b4b969df362af6178e29d96d2f97d8cd630dd7188e35511e")
        || !matches(memory, 0x41bb4, 0xbe, "178f8da539c39647891d5a3c6c102f208446872a4b3f363e3eb8e47267bc8e8f")
        || !matches(memory, 0x41c72, 0xd2, "02e41d3b42066c4e9f317683f7318420e2cd8f8e9f4ee070869bcd131edf58d1")
        || !matches(memory, 0x41d44, 0xfe, "2735ba17fe828ae742140ae0e56eb04f6888887780b181d23745e38a6ad39351"))
        return reject("Deuteros Training offscreen view lacks its owned caller, record or decoder");
    const auto source = memory.read_linear_range(0x4915e, 5525);
    if (!source || to_hex(sha256(*source)) != "1beed10a47bfd7903f4c86acac839957ea5e32bcecd1c4dba16bf1959627a7a1"
        || (*source)[0] != 0 || (*source)[1] != 0x2c || (*source)[2] != 0x80 || (*source)[3] != 0x4e)
        return reject("Deuteros Training offscreen stream differs or is unowned");

    constexpr std::size_t output_size = 6864;
    std::vector<std::uint8_t> output;
    output.reserve(output_size);
    std::array<std::uint32_t, 4> families{};
    std::size_t cursor = 4;
    bool terminal_pair = false;
    while (output.size() < output_size) {
        if (cursor >= source->size()) return reject("Deuteros Training offscreen packet is truncated");
        const auto control = (*source)[cursor++];
        const auto family = static_cast<unsigned>(control) >> 6U;
        ++families[family];
        std::uint32_t count = control & 0x3fU;
        std::uint8_t first = 0, second = 0;
        if (family == 0) {
            count = control ? control : 256U;
            while (count-- && output.size() < output_size) {
                if (cursor + 2U > source->size()) return reject("Deuteros Training offscreen literal is truncated");
                output.push_back((*source)[cursor++]);
                output.push_back((*source)[cursor++]);
            }
            continue;
        }
        if (family == 1) {
            if (cursor >= source->size()) return reject("Deuteros Training offscreen fill is truncated");
            count = count ? count : 65536U;
            first = second = (*source)[cursor++];
        } else {
            if (family == 2) {
                if (cursor >= source->size()) return reject("Deuteros Training offscreen count is truncated");
                count = (count << 8U) | (*source)[cursor++];
            }
            count = count ? count : 65536U;
            if (cursor + 2U > source->size()) return reject("Deuteros Training offscreen pair is truncated");
            second = (*source)[cursor++];
            first = (*source)[cursor++];
            terminal_pair = true;
        }
        while (count-- && output.size() < output_size) {
            output.push_back(first);
            output.push_back(second);
        }
        if (output.size() < output_size) terminal_pair = false;
    }
    if (!terminal_pair || cursor != source->size() || families != std::array<std::uint32_t, 4>{73, 28, 2, 6}
        || to_hex(sha256(output)) != "aeef15824609e36e62b3f82c7eb7addc1afb43e17a47c18fa835ca78e3ad6c3a")
        return reject("Deuteros Training offscreen completion differs from the admitted stream");
    NativeRuntimeEffectBatch effects{"deuteros-training-offscreen-" + std::to_string(graphics.generation)
        + "-" + std::to_string(previous.selection_sequence), true, {}};
    effects.effects.reserve(output_size + 4U);
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x410c8, MemoryTransferElementWidth::word, 0x2c);
    add(0x410ca, MemoryTransferElementWidth::word, 0x804e);
    add(0x410cc, MemoryTransferElementWidth::word, 11);
    add(0x410ce, MemoryTransferElementWidth::word, 78);
    for (std::uint32_t word = 0; word < output_size / 2U; ++word) {
        const auto plane = word / (11U * 78U);
        const auto row = (word / 11U) % 78U;
        const auto column = word % 11U;
        const auto address = 0x256c0U + plane * 0x1a40U + row * 0x38U + column * 2U;
        add(address, MemoryTransferElementWidth::byte, output[word * 2U]);
        add(address + 1U, MemoryTransferElementWidth::byte, output[word * 2U + 1U]);
    }
    auto next = memory;
    const auto applied = next.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = graphics.generation;
    result.selection_sequence = previous.selection_sequence;
    result.source = 0x4915e;
    result.source_read_end = 0x4a6f3;
    // The terminal pair is read without advancing A4 before the RTS.
    result.source_cursor = result.source_read_end - 2U;
    result.destination = 0x256c0;
    result.output_bytes = output_size;
    result.stop_before_address = 0x2e526;
    result.packet_families = families;
    result.eon_decoded = result.accepted = true;
    memory = std::move(next);
    return result;
}

} // namespace eon
