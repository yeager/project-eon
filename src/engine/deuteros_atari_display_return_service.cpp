#include "engine/deuteros_atari_display_return_service.hpp"

#include "data/sha256.hpp"

namespace eon {

std::optional<DeuterosAtariDisplayReturnEffects>
deuteros_atari_display_return_effects(const std::span<const std::uint8_t> bytes,
    const DeuterosAtariRawRangeLoadPlan& state1, const DeuterosAtariDisplayReturnInputs& input,
    const std::uint64_t generation, const std::uint64_t previous_sequence) {
    constexpr std::size_t offset = 0x489d8, size = 0x24;
    constexpr auto hash = "be50ad712693b0a3b85a5ed09200bf118302fb26113c41d2b2bb551faa1c9879";
    if (!generation || input.generation != generation || input.sequence <= previous_sequence
        || !input.setscreen_returned || state1.source_offset != 0x55800
        || state1.destination != 0xb000 || state1.byte_count != 0x5e400
        || bytes.size() != state1.byte_count || offset > bytes.size()
        || size > bytes.size() - offset || to_hex(sha256(bytes.subspan(offset, size))) != hash)
        return std::nullopt;
    using Space = DeuterosAtariDisplayWriteSpace;
    // MOVE.B to $484, save the two palette words to PC-relative
    // storage, set the two palette registers, then save $44e.
    // Short absolute hardware addresses are sign-extended on the 68000.
    return DeuterosAtariDisplayReturnEffects{generation, input.sequence, {{
        {Space::absolute, 0x484, 1, 2},
        {Space::state1_relative, 0x48a56, 2, input.palette_first},
        {Space::state1_relative, 0x48a58, 2, input.palette_last},
        {Space::absolute, 0xffff8240U, 2, 0x0777},
        {Space::absolute, 0xffff825eU, 2, 0},
        {Space::state1_relative, 0x4854c, 4, input.screen_pointer},
    }}, 0x489fc};
}

} // namespace eon
