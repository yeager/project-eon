#pragma once

#include "engine/deuteros_amiga_research_second_view_eon.hpp"

namespace eon {

struct DeuterosAmigaResearchThirdViewEon {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0;
    std::uint32_t source = 0, source_end = 0, destination = 0, output_bytes = 0;
    std::uint32_t stop_before_address = 0;
    std::array<std::uint32_t, 4> packet_families{};
    bool eon_decoded = false, original_execution_observed = false;
};

// $25262 selects command $3f. Its descriptor is in the high-height
// decoder branch; the following command is not executed here.
[[nodiscard]] inline DeuterosAmigaResearchThirdViewEon
advance_deuteros_amiga_research_third_view_eon(const DeuterosAmigaResearchSecondViewEon& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaResearchThirdViewEon result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!previous.accepted || !previous.eon_decoded || previous.original_execution_observed
        || !previous.selection_sequence || !graphics.generation || previous.generation != graphics.generation
        || previous.source != 0x52f08 || previous.source_end != 0x53851 || previous.output_bytes != 3192
        || previous.stop_before_address != 0x2525e || previous.destination != graphics.display_base + 0x3e2U
        || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || read(memory, 0x12fec, 4) != graphics.library_token
        || read(memory, 0x1f168, 4) != graphics.display_base
        || !matches(memory, 0x2525e, 10, "25369b00b79cf0bb8219752132a27920d53ebf564c3c3bcfe161b21cd6044d0a")
        || !matches(memory, 0x4160c, 14, "205c2ec34be15386075dbe781f372f32d25e0a712f222a1d14cf85bc5bdd4641")
        || !matches(memory, 0x422a6, 4, "1f3e384ef87e54010d377add1712ff851450d432b0b7ffc965be14513ee7463b")
        || !matches(memory, 0x41bb4, 0xbe, "178f8da539c39647891d5a3c6c102f208446872a4b3f363e3eb8e47267bc8e8f")
        || !matches(memory, 0x41d44, 0xfe, "2735ba17fe828ae742140ae0e56eb04f6888887780b181d23745e38a6ad39351"))
        return reject("Deuteros Research third view lacks its owned caller or descriptor");
    const auto source = memory.read_linear_range(0x76f3c, 355);
    if (!source || to_hex(sha256(*source)) != "76bfbc4aa89d0edaef7236e3b61ee6060de8949be1ea3cac738305eecc8a9b5a"
        || (*source)[0] != 0 || (*source)[1] != 12 || (*source)[2] != 0x80 || (*source)[3] != 16)
        return reject("Deuteros Research third view stream differs or is unowned");
    constexpr std::size_t output_size = 384;
    std::vector<std::uint8_t> output;
    output.reserve(output_size);
    std::array<std::uint32_t, 4> families{};
    std::size_t cursor = 4;
    while (output.size() < output_size) {
        if (cursor >= source->size()) return reject("Deuteros Research third view packet is truncated");
        const auto control = (*source)[cursor++];
        const auto family = static_cast<unsigned>(control) >> 6U;
        ++families[family];
        std::uint32_t count = control & 0x3fU;
        std::uint8_t first = 0, second = 0;
        if (family == 0) {
            count = control ? control : 256U;
            while (count-- && output.size() < output_size) {
                if (cursor + 2U > source->size()) return reject("Deuteros Research third view literal is truncated");
                output.push_back((*source)[cursor++]);
                output.push_back((*source)[cursor++]);
            }
            continue;
        }
        if (family == 1) {
            if (cursor >= source->size()) return reject("Deuteros Research third view fill is truncated");
            count = count ? count : 65536U;
            first = second = (*source)[cursor++];
        } else {
            if (family == 2) {
                if (cursor >= source->size()) return reject("Deuteros Research third view count is truncated");
                count = (count << 8U) | (*source)[cursor++];
            }
            count = count ? count : 65536U;
            if (cursor + 2U > source->size()) return reject("Deuteros Research third view pair is truncated");
            second = (*source)[cursor++];
            first = (*source)[cursor++];
        }
        while (count-- && output.size() < output_size) {
            output.push_back(first);
            output.push_back(second);
        }
    }
    if (cursor != source->size() || families != std::array<std::uint32_t, 4>{7, 5, 0, 0}
        || to_hex(sha256(output)) != "e101a620f3863bcde69afd680412d7e92b65a306bed82e176f48cb4ceee94ed9")
        return reject("Deuteros Research third view completion differs from the admitted stream");
    NativeRuntimeEffectBatch effects{"deuteros-research-third-view-" + std::to_string(previous.generation)
        + "-" + std::to_string(previous.selection_sequence), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x410c8, MemoryTransferElementWidth::word, 12);
    add(0x410ca, MemoryTransferElementWidth::word, 0x8010);
    add(0x410cc, MemoryTransferElementWidth::word, 3);
    add(0x410ce, MemoryTransferElementWidth::word, 16);
    // $41c40-$41c62 multiplies the $0099 word by the display's
    // $28-byte stride and adds twice the $0003 word.
    const auto destination = graphics.display_base + 0x17eeU;
    for (std::uint32_t word = 0; word < output_size / 2U; ++word) {
        const auto address = destination + (word / 12U) * 0x28U
            + ((word / 4U) % 3U) * 2U + (word % 4U) * 0x1f40U;
        add(address, MemoryTransferElementWidth::byte, output[word * 2U]);
        add(address + 1U, MemoryTransferElementWidth::byte, output[word * 2U + 1U]);
    }
    auto next = memory;
    const auto applied = next.apply(effects);
    if (!applied.accepted) return reject("Deuteros Research third view write was rejected");
    result.generation = previous.generation;
    result.selection_sequence = previous.selection_sequence;
    result.source = 0x76f3c;
    result.source_end = 0x7709f;
    result.destination = destination;
    result.output_bytes = output_size;
    result.stop_before_address = 0x25268;
    result.packet_families = families;
    result.eon_decoded = result.accepted = true;
    memory = std::move(next);
    return result;
}

} // namespace eon
