#pragma once

#include "engine/deuteros_amiga_production_status_known_text_eon.hpp"

namespace eon {

struct DeuterosAmigaProductionStatusGraphicsEon {
    bool accepted = false, eon_rendered = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0, host_event_count = 0;
    std::uint32_t source = 0, source_end = 0, scratch = 0, destination = 0;
    std::uint32_t copied_bytes = 0, stop_before_address = 0;
    std::array<std::uint32_t, 4> packet_families{};
};

// $41966 first calls $41bb4 with $3c. The zero-status path skips the
// additional $3d call and copies the decoded planar scratch to the display.
// The nonzero path remains at the separate $3d service boundary.
[[nodiscard]] inline DeuterosAmigaProductionStatusGraphicsEon
advance_deuteros_amiga_production_status_graphics(const DeuterosAmigaProductionStatusKnownTextEon& text,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaProductionStatusGraphicsEon result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!text.accepted || !text.eon_rendered || text.original_execution_observed
        || !text.generation || text.generation != graphics.generation || !text.selection_sequence
        || !text.host_event_count || text.stop_before_address != 0x24d06 || text.call_target != 0x41966
        || text.d0 != 0 || text.d1 != 0x0881 || read(memory, 0x1f974, 4) != text.cursor_after
        || graphics.display_byte_count != 0x7d00 || read(memory, 0x410d8, 4) != graphics.display_base
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || !matches(memory, 0x24d06, 6, "ffdb1b64237a01c8a3b3897eb15fe56ea4b61e85311ae7727f854ca4c9cd2092")
        || !matches(memory, 0x41966, 0x88, "5769ecdfb10d9a32e40423c6f4ba68036075dd8f4cb484d1af51f08f73687634")
        || !matches(memory, 0x41bb4, 0xbe, "178f8da539c39647891d5a3c6c102f208446872a4b3f363e3eb8e47267bc8e8f")
        || !matches(memory, 0x41c32, 0x40, "f76fe78f37f56f027a6e532b0122dbc50ad44002ac9fc8d1d6e26922add37e29")
        || !matches(memory, 0x41c72, 0x1d0, "2da98198508e0b825a55dc08377507d59100485f90849a6042b69b04d430952b")
        || !matches(memory, 0x415e2, 14, "2c6ddfaa3f74cca3c3fc2b13d81f26b3409c68f0ece53965b9163837922d5756")
        || read(memory, 0x420de, 4) != 0x2a468)
        return reject("Deuteros Production status graphics lacks its owned zero caller or descriptor");
    const auto source = memory.read_linear_range(0x6c762, 743);
    if (!source || to_hex(sha256(*source)) != "7196d081d404ecc75c09aaf1637325f62f4f8ecdfd9d7bb10f28870c6b8ba315"
        || (*source)[0] != 0 || (*source)[1] != 12 || (*source)[2] != 0x80 || (*source)[3] != 46)
        return reject("Deuteros Production status graphics stream differs");
    constexpr std::size_t output_size = 1104;
    std::vector<std::uint8_t> output;
    output.reserve(output_size);
    std::array<std::uint32_t, 4> families{};
    std::size_t cursor = 4;
    while (output.size() < output_size) {
        if (cursor >= source->size()) return reject("Deuteros Production status graphics packet is truncated");
        const auto control = (*source)[cursor++];
        const auto family = static_cast<unsigned>(control) >> 6U;
        ++families[family];
        std::uint32_t count = control & 0x3fU;
        std::uint8_t first = 0, second = 0;
        if (family == 0) {
            count = control ? control : 256U;
            while (count-- && output.size() < output_size) {
                if (cursor + 2U > source->size()) return reject("Deuteros Production status graphics literal is truncated");
                output.push_back((*source)[cursor++]); output.push_back((*source)[cursor++]);
            }
            continue;
        }
        if (family == 1) {
            if (cursor >= source->size()) return reject("Deuteros Production status graphics fill is truncated");
            count = count ? count : 65536U;
            first = second = (*source)[cursor++];
        } else {
            if (family == 2) {
                if (cursor >= source->size()) return reject("Deuteros Production status graphics count is truncated");
                count = (count << 8U) | (*source)[cursor++];
            }
            count = count ? count : 65536U;
            if (cursor + 2U > source->size()) return reject("Deuteros Production status graphics pair is truncated");
            second = (*source)[cursor++]; first = (*source)[cursor++];
        }
        while (count-- && output.size() < output_size) {
            output.push_back(first); output.push_back(second);
        }
    }
    if (cursor != source->size() || families != std::array<std::uint32_t, 4>{54, 54, 0, 1}
        || to_hex(sha256(output)) != "2ca0365fd1410fcbec3543424786dd93e91eed56332bb47247f24ddd0094f7f6")
        return reject("Deuteros Production status graphics output differs");
    NativeRuntimeEffectBatch effects{"deuteros-production-status-graphics-" + std::to_string(text.generation)
        + "-" + std::to_string(text.host_event_count), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    using Width = MemoryTransferElementWidth;
    add(0x410c8, Width::word, 12); add(0x410ca, Width::word, 0x802e);
    add(0x410cc, Width::word, 3); add(0x410ce, Width::word, 46);
    const auto destination = graphics.display_base + 0x881U;
    for (std::uint32_t word = 0; word < output_size / 2U; ++word) {
        const auto plane = word / (3U * 46U), row = (word / 3U) % 46U, column = (word % 3U) * 2U;
        const auto scratch = 0x256c0U + plane * 0x1a40U + row * 0x38U + column;
        const auto display = destination + plane * 0x1f40U + row * 0x28U + column;
        if (!memory.read_linear_range(display, 2))
            return reject("Deuteros Production status graphics destination is unowned");
        for (std::uint32_t byte = 0; byte < 2; ++byte) {
            add(scratch + byte, Width::byte, output[word * 2U + byte]);
            add(display + byte, Width::byte, output[word * 2U + byte]);
        }
    }
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = text.generation;
    result.selection_sequence = text.selection_sequence;
    result.host_event_count = text.host_event_count;
    result.source = 0x6c762; result.source_end = 0x6c762 + 743;
    result.scratch = 0x256c0; result.destination = destination; result.copied_bytes = output_size;
    result.stop_before_address = 0x24d0c; result.packet_families = families;
    result.eon_rendered = result.accepted = true;
    return result;
}

} // namespace eon
