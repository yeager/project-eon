#pragma once

#include "engine/deuteros_amiga_research_descriptor_service_eon.hpp"
#include "engine/deuteros_amiga_research_marker_suffix_text_eon.hpp"

namespace eon {

struct DeuterosResearchDescriptorStatusTailEon {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0;
    std::array<DeuterosResearchMarkerTextEon, 2> text;
    DeuterosResearchAfterNoneEon comparison;
};

// $252c6 replays the selected technology's name, skill and value before
// $2534e compares the status. Admit the unassigned packed name and the three
// plain English skill labels. Other names and languages remain boundaries.
[[nodiscard]] inline DeuterosResearchDescriptorStatusTailEon
advance_deuteros_research_descriptor_status_tail(
    const DeuterosResearchDescriptorServiceEon& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory,
    std::string_view selected_language, const Translator& translator) {
    using namespace deuteros_action_button_detail;
    DeuterosResearchDescriptorStatusTailEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    const auto technology = read(memory, 0x19dfc, 2);
    if (!previous.accepted || previous.original_execution_observed || !previous.generation
        || previous.generation != graphics.generation || !previous.selection_sequence
        || previous.stop_before_address != 0x252c6
        || (previous.record < 0x19e54U + 2U * 0x28U || previous.record > 0x19e54U + 5U * 0x28U || (previous.record - 0x19e54U) % 0x28U)
        || read(memory, 0x19d24, 4) != 0x19dfc
        || read(memory, 0x19dff, 1) != (previous.record - 0x19e54U) / 0x28U + 1U
        || read(memory, 0x1f974, 4) != previous.cursor_after
        || read(memory, 0x1f97c, 4) != 0x1c482 || read(memory, 0x1f98c, 1) != 1
        || read(memory, 0x1f98e, 1) != 0 || read(memory, 0x1fe54, 1) != 0
        || read(memory, 0x1c5da, 2) != 0x0c33
        || read(memory, 0x1f168, 4) != graphics.display_base || graphics.display_byte_count != 0x7d00
        || !technology || !*technology || *technology > 170
        || !matches(memory, 0x252c6, 0x44, "d82006bda6f5890da0c3ae64c53ae3c40e3a51b596d22e43d9abd4367d6db16e")
        || !matches(memory, 0x1fbce, 0x18, "2e3e72a406b9cc938d7429a29c7bdd70ab89e0683a6898df77226306d83269c9")
        || !matches(memory, 0x1f9ae, 0x24, "018a392989b7d394b882876f2083c87992cd352fbd5dcecf267cfda97bdd3c43")
        || !matches(memory, 0x1f9d2, 0x1a, "f488d16abd19300d49deeb62d7d4227c0bdbb1b0d40b7bc305383414f1d195d3")
        || !matches(memory, 0x1faee, 0x12, "5b8177fa6a2b28835708a19d80e208866faef6e9267491b40f5f623c047acee7")
        || !matches(memory, 0x1fefe, 0xc0, "a67798ac5afb172d0a3591514c8109b8bf3c190a684265aab322d90114c99a0e")
        || !matches(memory, 0x1fede, 16, "0c83d6d907159b6becdacff3091408f725e8c78da5b53672cb34a7edfb2ab35a")
        || !matches(memory, 0x1feee, 16, "8f393244625f11de8cb4a7d9c6da6fd905b8a72bc5322f5162c4618fae94ff82")
        || !matches(memory, 0x1fe7a, 0x2e, "c042a736b222231720e2e6f2fe1df22eb7e209c6c2a8618f0dae0c43c9f8ab32")
        || !matches(memory, 0x1fc22, 0xe8, "462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548"))
        return reject("Deuteros Research status tail lacks its owned caller or source");
    const auto tech = 0x197c2U + (*technology - 1U) * 8U;
    const auto skill = read(memory, tech, 1), name_index = read(memory, tech + 1U, 1);
    const auto value = read(memory, tech + 2U, 1);
    const auto foreground = memory.read_linear_range(0x1f964, 8);
    const auto background = memory.read_linear_range(0x1f8ec, 8);
    const auto font = memory.read_linear_range(0x1f46e, 0x2f8);
    if (!skill || (*skill & 7U) < 1 || (*skill & 7U) > 3 || !name_index || *name_index
        || !value || !foreground || !background || !font
        || !matches(memory, 0x40b66, 2, "748a746bbf056874e5059feb33ee569123880581b011657ff683935246a474ba")
        || !matches(memory, 0x40cbc, 3, "72af2710dcc618c4b12e8430d3e06693469892eade087dd8af04b160bb29d975"))
        return reject("Deuteros Research status tail technology is outside the admitted branch");
    const auto level = *skill & 7U;
    const std::uint32_t label_address = 0x1ce5eU + (level - 1U) * 11U;
    const auto label = memory.read_linear_range(label_address, 10);
    if (!label || read(memory, label_address + 10U, 1) != 0
        || read(memory, 0x1c482U + (0x7cU + level) * 2U, 2) != label_address - 0x1c482U)
        return reject("Deuteros Research status skill table differs");
    std::array<LocalizedGameText, 2> localized;
    try {
        localized[0] = localize_game_text(Game::deuteros, Platform::amiga,
            deuteros_research_marker_disk_hash, "None", selected_language, translator);
        localized[1] = localize_game_text(Game::deuteros, Platform::amiga,
            deuteros_research_marker_disk_hash, std::string(label->begin(), label->end()),
            selected_language, translator);
    } catch (const std::exception& error) { return reject(error.what()); }
    if (localized[0].id != "deuteros.amiga.research.status-unassigned-name"
        || localized[1].source_offset != label_address + 0x5b000U)
        return reject("Deuteros Research status text is not localized");
    auto next = memory;
    NativeRuntimeEffectBatch batch{"deuteros-research-descriptor-tail-" + std::to_string(previous.generation)
        + "-" + std::to_string(previous.selection_sequence), true, {}};
    const auto add = [&batch](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t v) {
        batch.effects.push_back({batch.effects.size() + 1U, {NativeRuntimeAddressSpace::linear, std::nullopt, address},
            width, NativeRuntimeByteOrder::big_endian, v});
    };
    // $1fbce enables text mode for the first control stream. $252d6
    // clears it, and $1f9ae sets the background and foreground masks.
    const auto draw = [&](std::uint32_t position, std::span<const std::uint8_t> glyphs) {
        for (std::size_t x = 0; x < glyphs.size(); ++x) {
            if (glyphs[x] < 0x20 || glyphs[x] > 0x7e) return false;
            for (std::uint32_t row = 0; row < 8; ++row) for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto address = position + x + row * 0x28U + plane * 0x1f40U;
                if (!next.read_linear_range(address, 1)) return false;
                const auto bits = (*font)[(glyphs[x] - 0x20U) * 8U + row];
                add(static_cast<std::uint32_t>(address), MemoryTransferElementWidth::byte,
                    static_cast<std::uint8_t>(((*background)[plane * 2U + 1U] & ~bits)
                        | ((*foreground)[plane * 2U + 1U] & bits)));
            }
        }
        return true;
    };
    const auto cursor = [&](std::uint32_t packed) {
        return (graphics.display_base & 0xffff0000U)
            | ((graphics.display_base + (packed & 0xffU) * 0xa0U + (packed >> 8U)) & 0xffffU);
    };
    const auto name_pos = cursor(0x0d27), label_pos = cursor(0x0b29), value_pos = cursor(0x0d2b);
    if (static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || name_pos != graphics.display_base + 0x186dU || label_pos != graphics.display_base + 0x19abU
        || value_pos != graphics.display_base + 0x1aedU
        || !draw(name_pos, std::array<std::uint8_t, 4>{'N','o','n','e'}) || !draw(label_pos, *label))
        return reject("Deuteros Research status text destination is unowned");
    const auto hundreds = *value / 100U, tens = (*value / 10U) % 10U;
    const std::array<std::uint8_t, 3> digits{
        static_cast<std::uint8_t>(hundreds ? '0' + hundreds : ' '),
        static_cast<std::uint8_t>(hundreds || tens ? '0' + tens : ' '),
        static_cast<std::uint8_t>('0' + *value % 10U)};
    if (!draw(value_pos, digits)) return reject("Deuteros Research status value is unowned");
    using Width = MemoryTransferElementWidth;
    add(0x1f970, Width::longword, 0x1f8ec); add(0x1f96c, Width::longword, 0x1f964);
    add(0x1f974, Width::longword, value_pos + 3U); add(0x1f98c, Width::byte, 0);
    add(0x1fe54, Width::byte, 0);
    const auto applied = next.apply(batch);
    if (!applied.accepted) return reject(applied.error);
    const auto progress = read(next, 0x19dfe, 1), displayed = read(next, 0x19e01, 1);
    if (!progress || !displayed || *progress != *displayed || *progress != 2)
        return reject("Deuteros Research status tail requires a different comparison path");
    for (std::size_t i = 0; i < result.text.size(); ++i) {
        auto& cell = result.text[i];
        cell.accepted = true; cell.generation = previous.generation;
        cell.selection_sequence = previous.selection_sequence; cell.position = i ? label_pos : name_pos;
        cell.cursor_after = cell.position + (i ? 10U : 4U); cell.foreground = 0x1f964;
        cell.localized = std::move(localized[i]);
    }
    result.generation = previous.generation; result.selection_sequence = previous.selection_sequence;
    result.comparison.accepted = true; result.comparison.generation = previous.generation;
    result.comparison.selection_sequence = previous.selection_sequence;
    result.comparison.status_pointer = 0x19dfc; result.comparison.path = DeuterosResearchAfterNonePath::status_marker;
    result.comparison.stop_before_address = 0x25374;
    result.accepted = true; memory = std::move(next);
    return result;
}

} // namespace eon
