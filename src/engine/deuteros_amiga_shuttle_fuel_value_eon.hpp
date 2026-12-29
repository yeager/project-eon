#pragma once

#include "engine/deuteros_amiga_shuttle_fuel_eon.hpp"

namespace eon {

struct DeuterosShuttleFuelValueEon {
    std::uint32_t position = 0, value = 0, stop_before = 0;
};

// $306ac selects colour $e for values below the threshold, then $1fe7a
// prints three right-aligned decimal positions. Stop before the caller
// restores its saved stream pointer at $306be.
[[nodiscard]] inline std::optional<DeuterosShuttleFuelValueEon>
advance_deuteros_shuttle_fuel_value_eon(NativeRuntimeMemory& memory, std::uint32_t record,
    const DeuterosShuttleFuelEon& fuel, const std::string& identity) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    const auto display = read(memory, 0x1f168, 4);
    if (identity.empty() || fuel.stop_before != 0x306ac || !display || *display < 0x70000U
        || *display > 0x1000000U - 0x7d00U || record < 0x1a376 || record >= 0x1a376 + 16 * 0x18
        || (record - 0x1a376) % 0x18 || read(memory, 0x19d30, 4) != record
        || read(memory, record + 2, 2) != 1 || read(memory, record + 0xc, 1) != 0
        || read(memory, 0x305ba, 2) != 50
        || read(memory, 0x1f98c, 1) != 1 || read(memory, 0x1f98e, 1) != 1
        || read(memory, 0x1f99c, 4) != 0x1f46e || read(memory, 0x1f9a0, 4) != 1
        || read(memory, 0x1f96c, 4) != 0x1f94c || read(memory, 0x1f970, 4) != 0x1f8ec
        || read(memory, 0x1fe54, 1) != 0)
        return std::nullopt;
    const auto value = read(memory, record + 6, 1);
    const auto cursor = read(memory, 0x1f974, 4);
    if (!value || *value >= 50 || !cursor || *cursor < *display) return std::nullopt;
    const auto offset = *cursor - *display;
    if (offset >= 0x1f40U || offset % 40U + 3U > 40U || offset / 40U + 8U > 200U)
        return std::nullopt;
    for (const auto& [at, size, hash] : {
        std::tuple<std::uint32_t, std::size_t, std::string_view>{0x306ac, 0x12, "ab600c3534044ba8da98f01590cff2513ae572c8ee7ecf5f3f47719be4c4ede5"},
        {0x1f9b8, 0x1a, "d15a4fe158160fd3aee3a439755fa108a403d09bd0d92c72ce0fea3505c1f3e5"},
        {0x1fe7a, 0x64, "e8f8207bac8209ddc01e09238cac0d026007fc83135dc914b9319a44edf35e57"},
        {0x1fbe6, 8, "bf29f469ea5c1961f937bbf8e9004a581799f25a6ee64742304bf3f499de263e"},
        {0x1fc22, 0xe8, "462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548"},
        {0x1f46e, 0x2f8, "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438"}})
        if (!matches(memory, at, size, hash)) return std::nullopt;
    const auto font = memory.read_linear_range(0x1f46e, 0x2f8);
    const auto fg = memory.read_linear_range(0x1f95c, 8);
    if (!font || !fg) return std::nullopt;
    const std::array<unsigned, 3> glyphs{
        ' ', *value < 10 ? unsigned(' ') : unsigned('0' + *value / 10U),
        unsigned('0' + *value % 10U)};
    NativeRuntimeEffectBatch batch{identity, true, {}};
    const auto add = [&batch](std::uint32_t at, W width, std::uint32_t data) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
            NativeRuntimeByteOrder::big_endian, data});
    };
    for (unsigned x = 0; x < 3; ++x) for (unsigned y = 0; y < 8; ++y)
        for (unsigned p = 0; p < 4; ++p) {
            const auto at = *cursor + x + y * 40U + p * 0x1f40U;
            const auto old = read(memory, at, 1);
            if (!old) return std::nullopt;
            const auto bits = (*font)[(glyphs[x] - 0x20U) * 8U + y];
            add(at, W::byte, (*old & static_cast<std::uint8_t>(~bits))
                | ((*fg)[p * 2U + 1U] & bits));
        }
    add(0x1f96c, W::longword, 0x1f95c);
    add(0x1fe54, W::byte, 0);
    add(0x1f974, W::longword, *cursor + 3U);
    if (!memory.apply(batch).accepted) return std::nullopt;
    return DeuterosShuttleFuelValueEon{*cursor, *value, 0x306be};
}

} // namespace eon
