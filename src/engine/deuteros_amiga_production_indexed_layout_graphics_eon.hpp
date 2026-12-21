#pragma once

#include "engine/deuteros_amiga_production_status_progress_layout_graphics_eon.hpp"

namespace eon {
[[nodiscard]] constexpr std::uint32_t deuteros_amiga_production_indexed_layout_word_offset(
    std::uint32_t word) {
    return 0x6e8U + (word % 4U) * 0x1f40U + (word / 16U) * 0x28U + ((word / 4U) % 4U) * 2U;
}

// $24d76 enters $41c44 with the indexed workspace stream in a4.
[[nodiscard]] inline DeuterosAmigaProductionStatusLayoutGraphicsEon
advance_deuteros_amiga_production_indexed_layout_graphics(
    const DeuterosAmigaProductionStatusLayoutEon& layout,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaProductionStatusLayoutGraphicsEon result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    const auto table = read(memory, 0x12fe0, 4);
    if (!layout.accepted || !layout.eon_applied || layout.original_execution_observed
        || !layout.generation || layout.generation != graphics.generation || !layout.selection_sequence
        || !layout.host_event_count || layout.stop_before_address != 0x24d76
        || !table || !*table || (layout.progress < 1 || layout.progress > 3)
        || layout.descriptor != *table + (layout.progress == 1 ? 0x15eU : layout.progress == 2 ? 0x646U : 0x1350U)
        || layout.a4 != layout.descriptor || layout.d0 != 0x44 || layout.d1 != 4
        || read(memory, 0x41658, 4) != 0 || read(memory, 0x4165c, 2) != 0x1f3e
        || read(memory, 0x4165e, 2) != 0x28 || graphics.display_byte_count != 0x7d00
        || read(memory, 0x1f168, 4) != graphics.display_base
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U)
        return reject("Deuteros Production indexed graphics lacks its owned descriptor");
    const bool second = layout.progress == 2, third = layout.progress == 3;
    const auto source = memory.read_linear_range(layout.descriptor, third ? 565U : second ? 976U : 8U);
    if (!source || to_hex(sha256(*source)) != (third
            ? "76ef968c4074d0310b72de6d88ac3548175bb106acc9b28eec0b0e1b76a332c3"
            : second ? "cf2147e765232630e5bd8cf1a0262d215f3b4dcfc010b69e07f71b69cc028d48"
            : "b379ac1546f9d47303fded11e88410ccc8072f382c57fa532eaffc3e7625cfa0")
        || (*source)[0] || (*source)[1] != 16 || (*source)[2] != ((second || third) ? 0x80 : 0) || (*source)[3] != 48)
        return reject("Deuteros Production indexed graphics stream differs");
    constexpr std::size_t size = 1536;
    std::vector<std::uint8_t> output;
    output.reserve(size);
    std::array<std::uint32_t, 4> families{};
    std::size_t cursor = 4;
    while (output.size() < size) {
        if (cursor >= source->size()) return reject("Deuteros indexed graphics packet is truncated");
        const auto control = (*source)[cursor++];
        const auto family = static_cast<unsigned>(control) >> 6U;
        ++families[family];
        std::uint32_t count = control & 0x3fU;
        std::uint8_t first = 0, second = 0;
        if (family == 0) {
            count = control ? control : 256U;
            while (count-- && output.size() < size) {
                if (cursor + 2U > source->size()) return reject("Deuteros indexed graphics literal is truncated");
                output.push_back((*source)[cursor++]); output.push_back((*source)[cursor++]);
            }
            continue;
        }
        if (family == 1) {
            if (cursor >= source->size()) return reject("Deuteros indexed graphics fill is truncated");
            count = count ? count : 65536U;
            first = second = (*source)[cursor++];
        } else {
            if (family == 2) {
                if (cursor >= source->size()) return reject("Deuteros indexed graphics count is truncated");
                count = (count << 8U) | (*source)[cursor++];
            }
            count = count ? count : 65536U;
            if (cursor + 2U > source->size()) return reject("Deuteros indexed graphics pair is truncated");
            second = (*source)[cursor++]; first = (*source)[cursor++];
        }
        while (count-- && output.size() < size) {
            output.push_back(first); output.push_back(second);
        }
    }
    const auto expected_families = third ? std::array<std::uint32_t, 4>{31, 28, 4, 0}
        : second ? std::array<std::uint32_t, 4>{50, 50, 1, 0}
                                          : std::array<std::uint32_t, 4>{0, 0, 1, 0};
    if (cursor != source->size() || families != expected_families
        || to_hex(sha256(output)) != (third
            ? "8013da116ebc2860ac65fb4bc2882c937356defde81340d4bfe09db56278ef05"
            : second ? "667d736020c6af6be43d301488067641e19f2ce6606f186aaeae04579b85c55c"
            : "80422bc3d307b4a25bdafcc84ac7fb01cb55a09810e8b0f37bb12e0edb5c48ca"))
        return reject("Deuteros Production indexed graphics output differs");
    NativeRuntimeEffectBatch effects{"deuteros-production-indexed-graphics-" + std::to_string(layout.generation)
        + "-" + std::to_string(layout.host_event_count), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    using Width = MemoryTransferElementWidth;
    add(0x410c8, Width::word, 16); add(0x410ca, Width::word, (second || third) ? 0x8030U : 48U);
    if (second || third) { add(0x410cc, Width::word, 4); add(0x410ce, Width::word, 48); }
    const auto destination = graphics.display_base + 0x6e8U;
    for (std::uint32_t word = 0; word < size / 2U; ++word) {
        const auto address = graphics.display_base + deuteros_amiga_production_indexed_layout_word_offset(word);
        if (!memory.read_linear_range(address, 2))
            return reject("Deuteros indexed graphics destination is unowned");
        add(address, Width::byte, output[word * 2U]); add(address + 1U, Width::byte, output[word * 2U + 1U]);
    }
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = layout.generation; result.selection_sequence = layout.selection_sequence;
    result.host_event_count = layout.host_event_count; result.source = layout.descriptor;
    result.source_end = layout.descriptor + (third ? 565U : second ? 976U : 8U);
    result.destination = destination; result.copied_bytes = size;
    result.stop_before_address = 0x24d9e; result.packet_families = families;
    result.eon_rendered = result.accepted = true;
    return result;
}
} // namespace eon
