#pragma once

#include "engine/deuteros_amiga_callback_action_wait_eon.hpp"

namespace eon {

struct ShuttlePostBlitEon {
    std::uint32_t stop_before = 0;
    std::uint8_t status = 0;
    bool changed = false;
};

// $30586 calls $309be. For the admitted new-shuttle record the
// type byte indexes $30962, selecting status 5. On a change, $30ace
// shifts each 64-byte scratch row left by 32 bytes. Stop before
// $309fa's separate descriptor/service dispatch.
[[nodiscard]] inline std::optional<ShuttlePostBlitEon>
advance_shuttle_post_blit_eon(NativeRuntimeMemory& memory, std::uint32_t record,
    std::uint32_t previous_stop, const std::string& identity) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    if (identity.empty() || previous_stop != 0x30586 || record < 0x1a376
        || record >= 0x1a376 + 16 * 0x18 || (record - 0x1a376) % 0x18
        || read(memory, 0x19d30, 4) != record || read(memory, record + 2, 2) != 1
        || read(memory, 0x309bd, 1) != 0 || !read(memory, 0x309bc, 1)
        || read(memory, 0x30962, 1) != 5)
        return std::nullopt;
    for (const auto& [at, size, hash] : {
        std::tuple<std::uint32_t, std::size_t, std::string_view>{0x30586, 0x24, "69b21fa2a87da2cc38b69286efa2d012714ce22ecdc34d5d6d277db784d51e60"},
        {0x30962, 0x18, "76ec1a07242ff3b35ac21b9ecfb3cee932b8ef89c21da18a5998fc783fc855c6"},
        {0x309be, 0x4c, "8fc075ddd9259859342d198539e32f341013fa66f38e84c447a2999daa00d416"},
        {0x30ace, 0x3a, "9c7b12755c268079837e472451bcfdbcd1150f4413cd1deedd52c1f231a6066e"}})
        if (!matches(memory, at, size, hash)) return std::nullopt;
    NativeRuntimeEffectBatch batch{identity, true, {}};
    const auto add = [&batch](std::uint32_t at, W width, std::uint32_t value) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x309bd, W::byte, 5);
    add(0x309bc, W::byte, 1);
    for (unsigned plane = 0; plane < 4; ++plane) for (unsigned row = 0; row < 120; ++row) {
        const auto dest = 0x256c0U + plane * 0x1e00U + row * 64U;
        for (unsigned col = 0; col < 32; ++col) {
            const auto value = memory.read_byte({NativeRuntimeAddressSpace::linear,
                std::nullopt, dest + 32U + col});
            if (value) add(dest + col, W::byte, *value);
            else batch.invalidate_linear_ranges.push_back({dest + col, 1});
        }
    }
    if (!memory.apply(batch).accepted) return std::nullopt;
    return ShuttlePostBlitEon{0x309fa, 5, true};
}

} // namespace eon
