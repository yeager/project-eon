#pragma once

#include "engine/deuteros_amiga_mode_six_view_eon.hpp"

namespace eon {

struct DeuterosAmigaModeSixNumericEon {
    bool accepted = false, eon_rendered = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0, host_event_count = 0;
    std::uint32_t stop_before_address = 0, planet_number = 0;
};

// The empty planetary branch ($365d0=-1, $19d30=0) draws a blank
// three-cell heading, the five-cell planet number and a three-cell zero.
// The following panel redraw at $31b74 remains separate.
[[nodiscard]] inline DeuterosAmigaModeSixNumericEon
advance_deuteros_amiga_mode_six_empty_numeric(const DeuterosAmigaModeSixViewPrefixEon& prefix,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    DeuterosAmigaModeSixNumericEon out;
    const bool german = read(memory, 0x1c5da, 2) == 0x0d22;
    const auto fail = [&out](std::string error) { out.error = std::move(error); return out; };
    if (!prefix.accepted || prefix.stop_before_address != 0x31b46 || !prefix.generation
        || prefix.generation != graphics.generation || !prefix.selection_sequence || !prefix.host_event_count
        || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || read(memory, 0x1f168, 4) != graphics.display_base || read(memory, 0x19d16, 4) != 0x19d84
        || read(memory, 0x19d30, 4) != 0 || read(memory, 0x365d0, 1) != 0xff
        || read(memory, 0x1f98e, 1) != 0 || read(memory, 0x1f99c, 4) != 0x1f46e
        || read(memory, 0x1f9a0, 4) != 1 || read(memory, 0x1fe54, 1) != 0
        || !matches(memory, 0x31b46, 0x2e, "98ced30093042ffdf0e596507511bdef3ab4c526f8f7be37d71b35b34668823e")
        || !matches(memory, 0x365e2, 0x8c, "eb957b49935385263372e9ce7b85f1dec2d02e402bca0d61fd82b0b26cba3c2c")
        || !matches(memory, 0x36670, 0x78, "53d68c8b425b158a8206ee94b5e5a7c2b2f952acdcef36a724ef57de08162b5a")
        || !matches(memory, 0x1fe5e, 0x80, "4fdec7a8f6262e9bd8752eb984990bce1bdceeebc49331ada2b7960d01a7e52b")
        || !matches(memory, 0x1faee, 0x12, "5b8177fa6a2b28835708a19d80e208866faef6e9267491b40f5f623c047acee7")
        || !matches(memory, 0x1fb00, 0x3a, "617e05e145ee984b224a3e2c58bcc7dfaa0cf66b91dfff98ecda2d7aca94a660")
        || !matches(memory, 0x1f9ae, 0x24, "018a392989b7d394b882876f2083c87992cd352fbd5dcecf267cfda97bdd3c43")
        || !matches(memory, 0x1f46e, 0x2f8, "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438")
        || (!german && read(memory, 0x1c5da, 2) != 0x0c33)
        || !matches(memory, german ? 0x1dbd5 : 0x1da48, 11, "37c6a6d33c25a254df00c7f971b33f4d18bc48a9db588581f25ecf243f10ae3a")
        || read(memory, 0x1c6ea, 2) != (german ? 0x1753 : 0x15c6))
        return fail("Mode-6 numeric display lacks its owned empty-planet caller or source");
    const auto number = read(memory, 0x19d84U + 0x1eU, 2);
    const auto font = memory.read_linear_range(0x1f46e, 0x2f8);
    const auto bg = memory.read_linear_range(0x1f8ec, 8);
    const auto white = memory.read_linear_range(0x1f8ecU + 15U * 8U, 8);
    const auto value_color = memory.read_linear_range(0x1f8ecU + 13U * 8U, 8);
    if (!number || !font || !bg || !white || !value_color) return fail("Mode-6 numeric data is unowned");
    std::array<std::uint8_t, 5> digits{' ', ' ', ' ', ' ', '0'};
    auto value = *number;
    for (unsigned i = 5; i > 0; --i) {
        digits[i - 1U] = static_cast<std::uint8_t>('0' + value % 10U);
        value /= 10U;
        if (!value) break;
    }
    NativeRuntimeEffectBatch effects{"deuteros-mode-six-empty-numeric-" + std::to_string(prefix.generation)
        + "-" + std::to_string(prefix.host_event_count), true, {}};
    const auto add = [&effects](std::uint32_t at, W width, std::uint32_t v) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width, NativeRuntimeByteOrder::big_endian, v});
    };
    const auto draw = [&](unsigned x, std::span<const std::uint8_t> glyphs,
                          const std::vector<std::uint8_t>& fg) {
        for (std::size_t col = 0; col < glyphs.size(); ++col) {
            if (glyphs[col] < 32 || glyphs[col] > 126) return false;
            for (unsigned row = 0; row < 8; ++row) for (unsigned plane = 0; plane < 4; ++plane) {
                const auto at = graphics.display_base + plane * 0x1f40U + (43U * 4U + row) * 40U
                    + x + static_cast<unsigned>(col);
                if (!memory.read_linear_range(at, 1)) return false;
                const auto bits = (*font)[(glyphs[col] - 32U) * 8U + row];
                add(at, W::byte, ((*bg)[plane * 2U + 1U] & static_cast<std::uint8_t>(~bits))
                    | (fg[plane * 2U + 1U] & bits));
            }
        }
        return true;
    };
    constexpr std::array<std::uint8_t, 3> blank{' ', ' ', ' '}, zero{' ', ' ', '0'};
    if (!draw(11, blank, *white) || !draw(15, digits, *white) || !draw(32, zero, *value_color))
        return fail("Mode-6 numeric display exceeds its owned pixels");
    add(0x1faec, W::word, 0x202b); add(0x365d4, W::word, 0x162b);
    add(0x1f98c, W::byte, 0); add(0x1fe54, W::byte, 0);
    add(0x1f99c, W::longword, 0x1f46e); add(0x1f96c, W::longword, 0x1f8ecU + 13U * 8U);
    add(0x1f970, W::longword, 0x1f8ec); add(0x1f974, W::longword, graphics.display_base + 43U * 160U + 35U);
    const auto applied = memory.apply(effects);
    if (!applied.accepted) return fail(applied.error);
    out.generation = prefix.generation; out.selection_sequence = prefix.selection_sequence;
    out.host_event_count = prefix.host_event_count; out.planet_number = *number;
    out.stop_before_address = 0x31b74; out.eon_rendered = out.accepted = true;
    return out;
}

} // namespace eon
