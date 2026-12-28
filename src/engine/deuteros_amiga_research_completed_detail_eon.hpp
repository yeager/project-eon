#pragma once

#include "engine/deuteros_amiga_research_descriptor_service_eon.hpp"
#include "engine/deuteros_amiga_descriptor_stream_eon.hpp"

namespace eon {
struct DeuterosResearchCompletedDetailEon : DeuterosResearchCompletedTextProjectionEon {
    std::string error;
    std::uint32_t stop_before_address = 0;
};

// $25410 draws the completed project's mass, chart and sprite. Admit the
// observed factory branch and bounded chart records only.
[[nodiscard]] inline DeuterosResearchCompletedDetailEon advance_deuteros_research_completed_detail(
    const DeuterosResearchDescriptorServiceEon& service, const DeuterosAmigaGraphicsEonCheckpoint& graphics,
    NativeRuntimeMemory& memory, std::string_view language, const Translator& translator, std::string_view scope = {}) {
    using namespace deuteros_action_button_detail;
    DeuterosResearchCompletedDetailEon out;
    const auto reject = [&out](std::string error) { out.error = std::move(error); return out; };
    const auto item = read(memory, service.record, 1);
    const auto progress = read(memory, service.record + 2U, 1);
    const auto state = read(memory, service.record + 1U, 1);
    const auto mass = read(memory, service.record + 0x26U, 2);
    const bool german = read(memory, 0x1c5da, 2) == 0x0d22;
    if (!service.accepted || service.original_execution_observed || !service.generation
        || service.generation != graphics.generation || !service.selection_sequence
        || service.stop_before_address != 0x25410 || !item || (*item < 3 || *item > 6)
        || service.record != 0x19e54U + (*item - 1U) * 0x28U || !progress || *progress < 100
        || state != 0 || !mass || read(memory, 0x1f974, 4) != service.cursor_after
        || read(memory, 0x1f98c, 1) != 1 || read(memory, 0x1fe54, 1) != 0
        || read(memory, 0x1f96c, 4) != 0x1f964 || read(memory, 0x1f168, 4) != graphics.display_base
        || graphics.display_byte_count != 0x7d00
        || !matches(memory, 0x25410, 0xe8, "427e6961ce9b209f7f3c2313fb72ae6c1dd5dd03b3db87ff7977c02f0b5e682d")
        || !matches(memory, 0x25168, 0x10, "c5410dbf1de22471ec2f8b04d2f8492fd256f5a20a52d336b22f301ff75a4489")
        || !matches(memory, 0x1fe56, 0x86, "7bb5994917e4e991e714202fa5d1edb516925fbf8be0397b0d2d9dd8356d2d19")
        || !matches(memory, 0x4192c, 0x2c, "9d1c0ae0e323912f28944b3a44efd62f50b498d43fee4d40583c0ac6c19e6fe1")
        || !matches(memory, 0x4190a, 0x20, "e853be68089afc95eda0c68bfc5117e5dbe8963b789cd3fdd87f2340b05707ff"))
        return reject("Completed Research detail lacks its owned state or source");
    const auto font = memory.read_linear_range(0x1f46e, 0x2f8);
    const auto masks = memory.read_linear_range(0x1f964, 8);
    if (!font || !masks) return reject("Completed Research glyphs are unowned");
    auto next = memory;
    const auto draw = [&](std::uint32_t cursor, std::string_view glyphs) {
        if (cursor < graphics.display_base
            || static_cast<std::uint64_t>(cursor - graphics.display_base) + glyphs.size() + 7U * 0x28U > 0x1f40U)
            return false;
        NativeRuntimeEffectBatch batch{"deuteros-completed-chart-" + std::to_string(next.revision()), true, {}};
        for (std::size_t x = 0; x < glyphs.size(); ++x) {
            const auto ch = static_cast<unsigned char>(glyphs[x]);
            if (ch < 0x20 || ch > 0x7e) return false;
            for (std::uint32_t row = 0; row < 8; ++row) for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto at = cursor + x + row * 0x28U + plane * 0x1f40U;
                const auto old = next.read_linear_range(at, 1);
                if (!old) return false;
                const auto bits = (*font)[(ch - 0x20U) * 8U + row];
                batch.effects.push_back({batch.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::linear, std::nullopt, at}, MemoryTransferElementWidth::byte,
                    NativeRuntimeByteOrder::big_endian,
                    static_cast<std::uint8_t>(((*old)[0] & ~bits) | ((*masks)[plane * 2U + 1U] & bits))});
            }
        }
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f974}, MemoryTransferElementWidth::longword,
            NativeRuntimeByteOrder::big_endian, cursor + static_cast<std::uint32_t>(glyphs.size())});
        return next.apply(batch).accepted;
    };
    const auto number = [](std::uint32_t value) {
        auto text = std::to_string(value);
        return std::string(5U - text.size(), ' ') + text;
    };
    const auto local_text = [&](std::uint32_t index, std::uint32_t address, std::size_t length,
                                LocalizedGameText& localized) {
        if (read(next, 0x1c482U + index * 2U, 2) != address - 0x1c482U
            || read(next, address + static_cast<std::uint32_t>(length), 1) != 0) return false;
        const auto bytes = next.read_linear_range(address, length);
        if (!bytes) return false;
        const auto offset = german ? address - 0x6802U : address + 0x5b000U;
        const auto definitions = game_text_definitions();
        const auto definition = std::ranges::find_if(definitions, [&](const auto& d) {
            return d.game == Game::deuteros && d.platform == Platform::amiga
                && d.source_sha256 == deuteros_research_marker_disk_hash && d.source_offset == offset
                && d.source_size == length && d.original_text == std::string(bytes->begin(), bytes->end());
        });
        if (definition == definitions.end()) return false;
        const AdmittedGameText token{std::string(definition->id), std::string(definition->original_text),
            std::string(definition->canonical_english), std::string(definition->source_leaf),
            std::string(definition->source_sha256), definition->source_offset, definition->source_size,
            std::string(definition->source_language)};
        try { localized = localize_admitted_game_text(Game::deuteros, Platform::amiga, token, language, translator); }
        catch (const std::exception&) { return false; }
        return true;
    };
    const auto factory_address = german ? 0x1cefeU : 0x1ce39U;
    if (!local_text(0x7a, factory_address, german ? 16U : 14U, out.labels[0]))
        return reject("Completed Research factory label is not localized");
    out.positions[0] = service.cursor_after + 5U;
    if (!draw(service.cursor_after, number(*mass))
        || !draw(service.cursor_after + 5U, out.labels[0].original_text))
        return reject("Completed Research mass display exceeds the owned row");
    unsigned point = 0;
    for (unsigned index = 0; index < 16; ++index) {
        const auto value = read(next, service.record + 4U + index * 2U, 2);
        if (!value) return reject("Completed Research chart point is unowned");
        if (!*value) continue;
        const std::array<unsigned, 8> values = *item == 3 ? std::array<unsigned, 8>{20, 50, 35, 10, 15, 0, 0, 0}
            : *item == 4 ? std::array<unsigned, 8>{6, 10, 0, 0, 4, 0, 0, 0}
            : *item == 5 ? std::array<unsigned, 8>{0, 0, 0, 0, 0, 2, 0, 2}
            : std::array<unsigned, 8>{55, 80, 50, 25, 40, 0, 0, 0};
        if (index >= values.size() || *value != values[index] || point >= (*item == 5 ? 2U : *item == 4 ? 3U : 5U))
            return reject("Completed Research chart point is outside the admitted route");
        const auto coord = read(next, 0x25168U + point * 2U, 2);
        if (!coord) return reject("Completed Research chart position is unowned");
        const auto position = [&](std::uint32_t packed) {
            return graphics.display_base + (packed & 0xffU) * 0xa0U + (packed >> 8U);
        };
        const auto label_index = 0x32U + index;
        const std::array<std::uint32_t, 8> addresses = german
            ? std::array<std::uint32_t, 8>{0x1ca11, 0x1ca17, 0x1ca1d, 0x1ca27, 0x1ca31, 0x1ca38, 0x1ca42, 0x1ca4c}
            : std::array<std::uint32_t, 8>{0x1c9dd, 0x1c9e2, 0x1c9eb, 0x1c9f5, 0x1c9fc, 0x1ca03, 0x1ca0c, 0x1ca16};
        const std::array<unsigned, 8> sizes = german
            ? std::array<unsigned, 8>{5, 5, 9, 9, 6, 9, 9, 6}
            : std::array<unsigned, 8>{4, 8, 9, 6, 6, 8, 9, 7};
        const auto label_address = addresses[index];
        const auto label_size = sizes[index];
        LocalizedGameText temporary;
        auto& label = point < 2 ? out.labels[1U + point] : temporary;
        if (point < 2) out.positions[1U + point] = position(*coord + 0x400U);
        if (!local_text(label_index, label_address, label_size, label)
            || !draw(position(*coord - 0x200U), number(*value))
            || !draw(position(*coord + 0x400U), label.original_text))
            return reject("Completed Research chart text is unowned or unlocalized");
        ++point;
    }
    if (point != (*item == 5 ? 2U : *item == 4 ? 3U : 5U) || read(next, 0x4190aU + *item, 1) != *item
        || read(next, 0x420eaU + (*item - 3U) * 4U, 4) != (*item == 3 ? 0x2a92aU : *item == 4 ? 0x2aa68U : *item == 5 ? 0x2ac04U : 0x2ac90U)
        || read(next, 0x416ee, 2) != 13 || read(next, 0x416f0, 2) != 68
        || read(next, 0x416f2, 4) != 0 || read(next, 0x416f6, 2) != 0x1f3e
        || read(next, 0x416f8, 2) != 0x28)
        return reject("Completed Research sprite descriptor differs");
    using Width = MemoryTransferElementWidth;
    const auto command = 0x4dU + *item;
    const auto selected = next.apply({"deuteros-completed-sprite-" + std::to_string(next.revision()), true, {{
        1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x416ec}, Width::word,
        NativeRuntimeByteOrder::big_endian, command}}});
    if (!selected.accepted) return reject(selected.error);
    const auto sprite = decode_deuteros_amiga_descriptor_stream({
        service.generation, *item == 3 ? 0x6cc24U : *item == 4 ? 0x6cd62U : *item == 5 ? 0x6cefeU : 0x6cf8aU,
        graphics.display_base + 0xabaU, graphics.display_base + 0x7d00U, 0x7cfeU, 0x28U},
        graphics, next, "-completed-research-" + std::to_string(service.selection_sequence) + std::string(scope));
    if (!sprite.accepted) return reject(sprite.error);
    out.stop_before_address = 0x252c6;
    out.generation = service.generation;
    out.accepted = true;
    memory = std::move(next);
    return out;
}
} // namespace eon
