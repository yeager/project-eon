#pragma once

#include "engine/deuteros_amiga_production_status_layout_return_eon.hpp"

namespace eon {

struct ProductionNamedTeamProjection {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0, host_event_count = 0;
    std::uint32_t name_cursor = 0, skill_cursor = 0, number_cursor = 0, stop_before_address = 0;
    std::uint32_t team = 0;
};

// The first two allocated Production teams use the indexed $24dd0 branch.
// Follow the packed name, the separately indexed skill label and the
// three-column decimal formatter before returning to the entry service.
[[nodiscard]] inline ProductionNamedTeamProjection project_production_named_team(
    const DeuterosAmigaProductionStatusLayoutReturnEon& layout,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    ProductionNamedTeamProjection result;
    const auto fail = [&result](const char* error) { result.error = error; return result; };
    const auto language = read(memory, 0x1c5da, 2);
    const bool german = language == 0x0d22;
    const auto label_address = german ? 0x1cb2eU : 0x1caebU;
    const auto label_size = german ? 8U : 10U;
    const auto team = layout.status_word;
    const bool second = team == 2;
    const auto record = second ? 0x197caU : 0x197c2U;
    const auto name_address = second ? 0x40cccU : 0x40cc5U;
    const auto productivity = read(memory, record + 2U, 1);
    if (!layout.accepted || !layout.eon_applied || layout.original_execution_observed
        || !layout.generation || layout.generation != graphics.generation || !layout.selection_sequence
        || !layout.host_event_count || layout.branch != DeuterosAmigaProductionStatusLayoutBranchEon::indexed
        || (team != 1 && team != 2) || layout.descriptor != record || layout.stop_before_address != 0x24dd0
        || read(memory, 0x19d1e, 4) != 0x19dc6 || read(memory, 0x19dc6, 2) != team
        || read(memory, record, 2) != (second ? 0x4103U : 0x4102U) || !productivity || *productivity > 200U
        || (language != 0x0c33 && !german) || read(memory, 0x1f974, 4) != layout.cursor
        || read(memory, 0x1f168, 4) != graphics.display_base || graphics.display_byte_count != 0x7d00
        || read(memory, 0x1f97c, 4) != 0x1c482 || read(memory, 0x1f96c, 4) != 0x1f964
        || read(memory, 0x1f970, 4) != 0x1f8ec || read(memory, 0x1f98e, 1) != 0
        || !matches(memory, 0x24dd0, 0x44, "d201bd15ec3cde47ab110cac74c69eaa6653cb03df4642b3a668441049e79a3f")
        || !matches(memory, 0x240ce, 14, "dc95b1e696ac8eeeede405afafd66bf19f6546464e5a466ce98b0a512197b0f1")
        || read(memory, 0x40b66U + (second ? 6U : 4U), 2) != name_address - 0x40b66U
        || !matches(memory, name_address, 7, second
            ? "6083842237a80f78b09e0f744d96585c671fd4fd6d0aff2273309090e1bb86f8"
            : "ea18dc118bf0a337edf7875eacb0b132366adade87c2daea245d5234698e997e")
        || read(memory, 0x40b6a, 2) != 0x15f || read(memory, 0x1c51c, 2) != (german ? 0x6acU : 0x669U)
        || !matches(memory, label_address, label_size + 1U, german
            ? "8d74a29a60b3d6a954a2f54a679db4589fa527d08e3dd0e6b9012a1c02bd5baa"
            : "6948498fc0ad4af91343ef727daa3c7bcb3d0cb700c4a19257db81b9dc04dd29")
        || !matches(memory, 0x1fede, 16, "0c83d6d907159b6becdacff3091408f725e8c78da5b53672cb34a7edfb2ab35a")
        || !matches(memory, 0x1feee, 16, "8f393244625f11de8cb4a7d9c6da6fd905b8a72bc5322f5162c4618fae94ff82")
        || !matches(memory, 0x1f46e, 0x2f8, "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438")
        || !matches(memory, 0x1fe7a, 0x64, "e8f8207bac8209ddc01e09238cac0d026007fc83135dc914b9319a44edf35e57"))
        return fail("Production named team lacks its admitted caller and record");
    const auto packed = memory.read_linear_range(name_address, 7);
    const auto lower = memory.read_linear_range(0x1fede, 16);
    const auto upper = memory.read_linear_range(0x1feee, 16);
    const auto label = memory.read_linear_range(label_address, label_size);
    const auto font = memory.read_linear_range(0x1f46e, 0x2f8);
    const auto fg = memory.read_linear_range(0x1f964, 8), bg = memory.read_linear_range(0x1f8ec, 8);
    if (!packed || !lower || !upper || !label || !font || !fg || !bg)
        return fail("Production named team text or palette is unowned");
    std::string name;
    bool alternate = false, terminated = false;
    for (const auto byte : *packed) {
        for (const auto nibble : {unsigned(byte >> 4U), unsigned(byte & 15U)}) {
            if (!nibble) { terminated = true; break; }
            if (nibble == 1) { alternate = !alternate; continue; }
            const auto glyph = (alternate ? *upper : *lower)[nibble] - (name.empty() ? 32 : 0);
            if (glyph < 32 || glyph > 126 || name.size() >= 16) return fail("Production name glyph differs");
            name.push_back(static_cast<char>(glyph));
        }
        if (terminated) break;
    }
    if (!terminated || name != (second ? "Straker " : "Jackson ")) return fail("Production name differs");
    const auto position = [&graphics](unsigned x, unsigned y) -> std::optional<std::uint32_t> {
        const auto offset = y * 0xa0U + x;
        const auto address = graphics.display_base + offset;
        if (offset >= 0x1f40U || (address >> 16U) != (graphics.display_base >> 16U)) return std::nullopt;
        return address;
    };
    const auto skill_pos = position(0x1d, 0x29), number_pos = position(0x1e, 0x2b);
    if (!skill_pos || !number_pos) return fail("Production named team positions are unowned");
    NativeRuntimeEffectBatch effects{"deuteros-production-named-team-" + std::to_string(layout.generation)
        + "-" + std::to_string(layout.host_event_count), true, {}};
    const auto add = [&effects](std::uint32_t at, W width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    const auto draw = [&](std::uint32_t at, std::span<const std::uint8_t> glyphs) {
        if (at < graphics.display_base || at - graphics.display_base >= 0x1f40U
            || (at - graphics.display_base) % 40U + glyphs.size() > 40U
            || (at - graphics.display_base) / 40U + 8U > 200U) return false;
        for (std::size_t col = 0; col < glyphs.size(); ++col) {
            if (glyphs[col] < 32 || glyphs[col] > 126) return false;
            for (unsigned row = 0; row < 8; ++row) for (unsigned plane = 0; plane < 4; ++plane) {
                const auto dest = at + static_cast<std::uint32_t>(col) + row * 40U + plane * 0x1f40U;
                if (!memory.read_linear_range(dest, 1)) return false;
                const auto bits = (*font)[(glyphs[col] - 32U) * 8U + row];
                add(dest, W::byte, ((*bg)[plane * 2U + 1U] & static_cast<std::uint8_t>(~bits))
                    | ((*fg)[plane * 2U + 1U] & bits));
            }
        }
        return true;
    };
    // $24e0a passes the record's productivity byte to $1fe7a.
    // $1fea8 suppresses leading zeroes, with a final zero at $1fe96.
    auto value = *productivity;
    std::array<std::uint8_t, 3> digits{' ', ' ', '0'};
    for (unsigned index = 3; index > 0; --index) {
        digits[index - 1U] = static_cast<std::uint8_t>('0' + value % 10U);
        value /= 10U;
        if (!value) break;
    }
    if (!draw(layout.cursor, {reinterpret_cast<const std::uint8_t*>(name.data()), name.size()})
        || !draw(*skill_pos, *label) || !draw(*number_pos, digits))
        return fail("Production named team display is unowned");
    add(0x1faec, W::word, 0x1e2b);
    add(0x1f974, W::longword, *number_pos + 3U);
    add(0x1f98c, W::byte, 0);
    add(0x1fe54, W::byte, 0);
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = layout.generation; result.selection_sequence = layout.selection_sequence;
    result.host_event_count = layout.host_event_count; result.team = team;
    result.name_cursor = layout.cursor; result.skill_cursor = *skill_pos; result.number_cursor = *number_pos;
    result.stop_before_address = 0x24e14; result.accepted = true;
    return result;
}

} // namespace eon
