#pragma once

#include "engine/deuteros_amiga_callback_action_wait_eon.hpp"
#include "engine/deuteros_amiga_production_status_layout_graphics_eon.hpp"

namespace eon {

// The progress descriptor selects one of three independently verified
// wide status streams. Decode into the same scratch layout as $72.
[[nodiscard]] inline DeuterosAmigaProductionStatusLayoutGraphicsEon
advance_deuteros_amiga_production_status_progress_layout_graphics(const DeuterosAmigaProductionStatusLayoutEon& layout,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaProductionStatusLayoutGraphicsEon result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!layout.accepted || !layout.eon_applied || layout.original_execution_observed
        || !layout.generation || layout.generation != graphics.generation || !layout.selection_sequence
        || !layout.host_event_count || layout.stop_before_address != 0x24d98
        || layout.descriptor != 0x41652 || layout.d0 != 0x44 || layout.d1 != 4 || layout.a4 != 0x41654
        || layout.progress < 1 || layout.progress > 3
        || read(memory, 0x41652, 2) != 0x6eU + layout.progress || read(memory, 0x41654, 4) != 0x0004002c
        || read(memory, 0x41658, 4) != 0 || read(memory, 0x4165c, 2) != 0x1f3e
        || read(memory, 0x4165e, 2) != 0x28
        || graphics.display_byte_count != 0x7d00 || read(memory, 0x1f168, 4) != graphics.display_base
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U)
        return reject("Deuteros Production layout graphics lacks its owned descriptor or display");
    if (!matches(memory, 0x24d98, 6, "d24863f099c973ddfd0f1567378d2a5e15b9753567fb3e6f71f75f19b10471c6")
        || !matches(memory, 0x41bb4, 0xbe, "178f8da539c39647891d5a3c6c102f208446872a4b3f363e3eb8e47267bc8e8f")
        || !matches(memory, 0x41c32, 0x40, "f76fe78f37f56f027a6e532b0122dbc50ad44002ac9fc8d1d6e26922add37e29")
        || !matches(memory, 0x41c72, 0x1d0, "2da98198508e0b825a55dc08377507d59100485f90849a6042b69b04d430952b")
        || !matches(memory, 0x41d44, 0xfe, "2735ba17fe828ae742140ae0e56eb04f6888887780b181d23745e38a6ad39351"))
        return reject("Deuteros Production layout graphics code differs or is unowned");
    constexpr std::array<std::uint32_t, 3> addresses{0x6f534, 0x6f6b0, 0x6fa02};
    constexpr std::array<std::size_t, 3> sizes{380, 849, 1036};
    constexpr std::array<std::string_view, 3> source_hashes{
        "c7250d1993ed82b6b2332d9555e89e6b42be4bbb019bf0bcf5d11ba4f6194294",
        "8d01980041e467d710d47e967d0ff774c1d5b2d716b620997a8329db5a9b47c6",
        "d70889a698ca63d6faa5da3a9068049d9bf55a058fa6efd6dccfc82d42e831a6"};
    const auto variant = layout.progress - 1U;
    const auto address = addresses[variant];
    if (read(memory, 0x41faaU + (0x6eU + layout.progress) * 4U, 4) != address - 0x422faU)
        return reject("Deuteros Production progress graphics table differs");
    const auto source = memory.read_linear_range(address, sizes[variant]);
    if (!source || to_hex(sha256(*source)) != source_hashes[variant]
        || (*source)[0] != 0 || (*source)[1] != 16 || (*source)[2] != 0x80 || (*source)[3] != 48)
        return reject("Deuteros Production layout graphics stream differs or is unowned");
    constexpr std::size_t output_size = 1536;
    std::vector<std::uint8_t> output;
    output.reserve(output_size);
    std::array<std::uint32_t, 4> families{};
    std::size_t cursor = 4;
    while (output.size() < output_size) {
        if (cursor >= source->size()) return reject("Deuteros Production layout graphics packet is truncated");
        const auto control = (*source)[cursor++];
        const auto family = static_cast<unsigned>(control) >> 6U;
        ++families[family];
        std::uint32_t count = control & 0x3fU;
        std::uint8_t first = 0, second = 0;
        if (family == 0) {
            count = control ? control : 256U;
            while (count-- && output.size() < output_size) {
                if (cursor + 2U > source->size()) return reject("Deuteros Production layout graphics literal is truncated");
                output.push_back((*source)[cursor++]); output.push_back((*source)[cursor++]);
            }
            continue;
        }
        if (family == 1) {
            if (cursor >= source->size()) return reject("Deuteros Production layout graphics fill is truncated");
            count = count ? count : 65536U;
            first = second = (*source)[cursor++];
        } else {
            if (family == 2) {
                if (cursor >= source->size()) return reject("Deuteros Production layout graphics count is truncated");
                count = (count << 8U) | (*source)[cursor++];
            }
            count = count ? count : 65536U;
            if (cursor + 2U > source->size()) return reject("Deuteros Production layout graphics pair is truncated");
            second = (*source)[cursor++]; first = (*source)[cursor++];
        }
        while (count-- && output.size() < output_size) {
            output.push_back(first); output.push_back(second);
        }
    }
    if (cursor != source->size() || families != std::array<std::array<std::uint32_t, 4>, 3>{{{19, 1, 4, 27}, {41, 22, 1, 38}, {57, 3, 1, 75}}}[variant]
        || to_hex(sha256(output)) != std::array<std::string_view, 3>{"ce983dd44149f534b07bc9a152bae90fc06cda7c753fed355e363476e5b89aac",
            "fca9f1baeaf751d4c1cf75e255536e0dd7608cb2008f3a690f09e8499561882d",
            "5820faf07fd662c6d1a5fbc0ab343533d148fe30356e13997bbdf6015a7ee232"}[variant])
        return reject("Deuteros Production layout graphics output differs");
    NativeRuntimeEffectBatch effects{"deuteros-production-progress-layout-graphics-" + std::to_string(layout.generation)
        + "-" + std::to_string(layout.host_event_count), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    using Width = MemoryTransferElementWidth;
    add(0x410c8, Width::word, 16); add(0x410ca, Width::word, 0x8030);
    add(0x410cc, Width::word, 4); add(0x410ce, Width::word, 48);
    const auto destination = graphics.display_base + 0x6e8U;
    for (std::uint32_t byte = 0; byte < output_size; ++byte) {
        const auto plane = byte / (48U * 8U), row = (byte / 8U) % 48U, column = byte % 8U;
        const auto address = destination + plane * 0x1f40U + row * 0x28U + column;
        if (!memory.read_linear_range(address, 1))
            return reject("Deuteros Production layout graphics destination is unowned");
        add(address, Width::byte, output[byte]);
    }
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = layout.generation; result.selection_sequence = layout.selection_sequence;
    result.host_event_count = layout.host_event_count; result.source = address; result.source_end = address + static_cast<std::uint32_t>(sizes[variant]);
    result.destination = destination; result.copied_bytes = output_size; result.packet_families = families;
    result.stop_before_address = 0x24d9e;
    result.eon_rendered = result.accepted = true;
    return result;
}

} // namespace eon
