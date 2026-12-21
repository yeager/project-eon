#pragma once

#include "engine/deuteros_amiga_callback_third_field_eon.hpp"
#include "engine/deuteros_amiga_post_title_text_eon.hpp"

namespace eon {

struct DeuterosAmigaPostTitleNumericEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t selected_value = 0, cursor_after = 0, return_address = 0x20e9c, rts_address = 0x22c5c;
    std::array<std::uint8_t, 3> first_digits{};
    std::array<std::uint8_t, 2> second_digits{};
    std::array<std::uint8_t, 4> third_digits{};
    bool eon_returned = false, original_execution_observed = false;
};

struct DeuterosAmigaPostTitleNumericEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaPostTitleNumericEonCheckpoint checkpoint;
};

// Follow the nonzero $137f6 branch of the $22bca call. The inline positions,
// selected value, glyphs and masks are read from the active title image.
// The return reaches $20e9c after the RTS at $22c5c.
[[nodiscard]] inline DeuterosAmigaPostTitleNumericEonResult
advance_deuteros_amiga_post_title_numeric(
    const DeuterosAmigaCompressedTitleTextEonCheckpoint& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory,
    DeuterosAmigaInvocation invocation = DeuterosAmigaInvocation::initial) {
    DeuterosAmigaPostTitleNumericEonResult result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    const auto matches = [&memory](std::uint32_t address, std::size_t count, std::string_view hash) {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == hash;
    };
    const auto read = [&memory](std::uint32_t address, std::size_t count)
        -> std::optional<std::uint32_t> {
        const auto bytes = memory.read_linear_range(address, count);
        if (!bytes) return std::nullopt;
        std::uint32_t value = 0;
        for (const auto byte : *bytes) value = (value << 8U) | byte;
        return value;
    };
    const auto flag = read(0x137f6, 1);
    if (!previous.eon_rendered || previous.original_execution_observed || !previous.generation
        || previous.generation != graphics.generation || previous.stop_before_address != 0x20e80
        || !flag || *flag == 0 || read(0x13006, 2) != std::optional<std::uint32_t>{0}
        || read(0x1301a, 4) != std::optional<std::uint32_t>{0x13008}
        || read(0x1f168, 4) != std::optional{graphics.display_base}
        || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || read(0x1f98c, 1) != std::optional<std::uint32_t>{0}
        || read(0x1f98e, 1) != std::optional<std::uint32_t>{0}
        || read(0x1f99c, 4) != std::optional<std::uint32_t>{0x1f46e}
        || read(0x1f9a0, 4) != std::optional<std::uint32_t>{1})
        return reject("Deuteros post-title numeric path lacks its owned caller or state");
    if (!matches(0x20e80, 0x1c, "b1414e1c39536f947007fb67341cada29f1fa2a0c1faf998ae2f61592f557cc0")
        || !matches(0x22bca, 0x94, "3730263aded19d98692a1ad78226ef4fb6d2b740c8a226591ed0854542c84cdd")
        || !matches(0x1f9ae, 0x3e, "62eee901949d10608cfedf04687fd5bdc14a4ef5c6ae78e83446559331cba1f4")
        || !matches(0x1faee, 0x12, "5b8177fa6a2b28835708a19d80e208866faef6e9267491b40f5f623c047acee7")
        || !matches(0x1fb00, 0x3a, "617e05e145ee984b224a3e2c58bcc7dfaa0cf66b91dfff98ecda2d7aca94a660")
        || !matches(0x22bae, 2, "79d045c052a716dcab0ff53f372dba9557a741a2aed00ff94323a5f454d49732"))
        return reject("Deuteros post-title numeric path differs from its owned source");
    // $20e80 indexes live numeric state with $13006. The admitted
    // post-title caller uses entry zero, whose value changes during play.
    const auto index = read(0x13006, 2);
    if (index != std::optional<std::uint32_t>{0})
        return reject("Deuteros post-title numeric table is unowned");
    const auto selected = read(0x13792U + *index * 4U, 4);
    const auto position = read(0x22bae, 2);
    if (!selected || !position)
        return reject("Deuteros post-title numeric operands are unowned");
    const auto offset = std::min(*position & 0xffU, 0x30U) * 4U * 0x28U + (*position >> 8U);
    const auto cursor = (graphics.display_base & 0xffff0000U)
        | ((graphics.display_base + offset) & 0xffffU);
    if (offset >= 0x1f40U || cursor != graphics.display_base + offset)
        return reject("Deuteros post-title numeric cursor exceeds the owned display");
    auto next = memory;
    NativeRuntimeEffectBatch effects{"deuteros-post-title-numeric-entry-" + std::to_string(previous.generation)
        + deuteros_amiga_execution_suffix(invocation, previous.render_revision), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    using Width = MemoryTransferElementWidth;
    add(0x1378e, Width::longword, *selected);
    // $22bd4 supplies $0f00 to $1f9ae.
    add(0x1f970, Width::longword, 0x1f8ec);
    add(0x1f96c, Width::longword, 0x1f964);
    add(0x1faec, Width::word, *position);
    add(0x1f974, Width::longword, cursor);
    const auto applied = next.apply(effects);
    if (!applied.accepted) return reject(applied.error);
    const auto scope = std::string("-post-title") + deuteros_amiga_execution_suffix(invocation, memory.revision());
    DeuterosAmigaCallbackCursorEonCheckpoint positioned;
    positioned.generation = previous.generation;
    positioned.position_word = static_cast<std::uint16_t>(*position);
    positioned.display_offset = offset;
    positioned.cursor = cursor;
    positioned.eon_positioned = true;
    const auto numeric = advance_deuteros_amiga_callback_numeric(positioned, next, scope);
    if (!numeric.accepted) return reject(numeric.error);
    const auto first = advance_deuteros_amiga_callback_numeric_render(numeric.checkpoint, graphics, next, scope);
    if (!first.accepted) return reject(first.error);
    const auto separator = advance_deuteros_amiga_callback_separator(first.checkpoint, graphics, next, scope);
    if (!separator.accepted) return reject(separator.error);
    const auto second = advance_deuteros_amiga_callback_second_field(separator.checkpoint, numeric.checkpoint,
        graphics, next, scope);
    if (!second.accepted) return reject(second.error);
    const auto second_render = advance_deuteros_amiga_callback_second_render(second.checkpoint, graphics, next, scope);
    if (!second_render.accepted) return reject(second_render.error);
    const auto third = advance_deuteros_amiga_callback_third_field(second_render.checkpoint, numeric.checkpoint,
        graphics, next, scope);
    if (!third.accepted) return reject(third.error);
    result.checkpoint.generation = previous.generation;
    result.checkpoint.selected_value = *selected;
    result.checkpoint.cursor_after = third.checkpoint.cursor_after;
    result.checkpoint.first_digits = first.checkpoint.glyphs;
    result.checkpoint.second_digits = second_render.checkpoint.glyphs;
    result.checkpoint.third_digits = third.checkpoint.glyphs;
    result.checkpoint.eon_returned = true;
    memory = std::move(next);
    result.accepted = true;
    return result;
}

// Resume the caller after the numeric RTS at $22c5c. Both branches
// return directly to $20e9c and enter the same $20ba8 loop.
[[nodiscard]] inline DeuterosAmigaPostTitleTextEonResult
advance_deuteros_amiga_post_title_numeric_return(
    const DeuterosAmigaPostTitleNumericEonCheckpoint& previous, const NativeRuntimeMemory& memory) {
    DeuterosAmigaPostTitleTextEonResult result;
    const auto code = memory.read_linear_range(0x22c5c, 2);
    const auto caller = memory.read_linear_range(0x20e9c, 4);
    const auto flag = memory.read_linear_range(0x137f6, 1);
    const auto selected = memory.read_linear_range(0x1378e, 4);
    const auto cursor = memory.read_linear_range(0x1f974, 4);
    if (!previous.eon_returned || previous.original_execution_observed || !previous.generation
        || previous.return_address != 0x20e9c || previous.rts_address != 0x22c5c || !code || !caller
        || to_hex(sha256(*code)) != "1ceeabf0c6a5a30bad12cdac0e3ab015a7188a42e6aebb556aad00bb9cd693ad"
        || to_hex(sha256(*caller)) != "5aec06fe1806e2d28bb3133ed6642fdf25116c70dbdafb8ea13d2af57d0d757c"
        || !flag || (*flag)[0] == 0 || !selected || !cursor) {
        result.error = "Deuteros post-title numeric return lacks its owned caller or state";
        return result;
    }
    const auto word = [](const std::vector<std::uint8_t>& bytes) {
        std::uint32_t value = 0;
        for (const auto byte : bytes) value = (value << 8U) | byte;
        return value;
    };
    if (word(*selected) != previous.selected_value || word(*cursor) != previous.cursor_after) {
        result.error = "Deuteros post-title numeric return state changed";
        return result;
    }
    return prepare_deuteros_amiga_post_title_loop(previous.generation, memory);
}

} // namespace eon
