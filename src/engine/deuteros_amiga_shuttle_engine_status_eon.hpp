#pragma once

#include "engine/deuteros_amiga_shuttle_crew_value_eon.hpp"

namespace eon {

// $30700 tests bit 7 before bit 6. The zero byte chooses $cd.
[[nodiscard]] inline unsigned deuteros_shuttle_engine_status_index(unsigned flags) {
    return !flags ? 0xcdU : (flags & 0x80U) ? 0x30U : (flags & 0x40U) ? 0xcfU : 0xceU;
}

// The new-shuttle route owns a zero status byte. Other states stop before
// the caller until their preceding state transitions are admitted.
[[nodiscard]] inline bool advance_deuteros_shuttle_engine_status_eon(
    NativeRuntimeMemory& memory, std::uint32_t record, const DeuterosShuttleFuelEon& fuel,
    const std::string& identity) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    const auto language = read(memory, 0x1c5da, 2);
    const bool en = language == 0xc33, fr = language == 0xd0c, de = language == 0xd22;
    const auto display = read(memory, 0x1f168, 4);
    const auto prefix = en ? 0x1d39fU : fr ? 0x1d490U : 0x1d4dfU;
    const auto status = en ? 0x1d43fU : fr ? 0x1d53cU : 0x1d586U;
    const auto prefix_size = en ? 19U : fr ? 21U : 20U;
    const auto status_size = en ? 16U : fr ? 15U : 17U;
    if (identity.empty() || !(en || fr || de) || fuel.stop_before != 0x306ee
        || record < 0x1a376 || record >= 0x1a376 + 16 * 0x18 || (record - 0x1a376) % 0x18
        || read(memory, 0x19d30, 4) != record || read(memory, record, 2) != 0
        || read(memory, record + 2, 2) != 1 || read(memory, record + 7, 1) != 0
        || !display || *display < 0x70000U || *display > 0x1000000U - 0x7d00U
        || read(memory, 0x1f974, 4) != fuel.crew_value_position + 2U
        || fuel.crew_position != *display + 16U * 160U + 2U
        || read(memory, 0x1f98c, 1) != 1 || read(memory, 0x1f98e, 1) != 1
        || read(memory, 0x1f99c, 4) != 0x1f46e || read(memory, 0x1f9a0, 4) != 1
        || read(memory, 0x1f96c, 4) != 0x1f8f4 || read(memory, 0x1f970, 4) != 0x1f8ec
        || read(memory, 0x1f97c, 4) != 0x1c482
        || read(memory, 0x1c482 + 2U * 0xcd, 2) != status - 0x1c482U)
        return false;
    for (const auto& [at, size, hash] : {
        std::tuple<std::uint32_t, std::size_t, std::string_view>{0x306ee, 0x30, "080dadd7cae43360bf5c33c64b32934c5c37ca581eb440017a0ef0ceae741040"},
        {0x1fbce, 0x18, "2e3e72a406b9cc938d7429a29c7bdd70ab89e0683a6898df77226306d83269c9"},
        {0x1fbe6, 8, "bf29f469ea5c1961f937bbf8e9004a581799f25a6ee64742304bf3f499de263e"},
        {0x1fc22, 0xe8, "462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548"},
        {0x1f46e, 0x2f8, "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438"}})
        if (!matches(memory, at, size, hash)) return false;
    const auto stream = memory.read_linear_range(prefix, prefix_size);
    const auto state = memory.read_linear_range(status, status_size);
    const auto font = memory.read_linear_range(0x1f46e, 0x2f8);
    const auto prefix_fg = memory.read_linear_range(0x1f93c, 8);
    const auto status_fg = memory.read_linear_range(0x1f95c, 8);
    if (!stream || !state || !font || !prefix_fg || !status_fg
        || to_hex(sha256(*stream)) != (en ? "4b21d9e6b09ec463e13980d46f9479e277015f9077745d4d4d7eaa7510ae6dfb"
            : fr ? "ccf8022356bd3eac5529c430f7dd91d4a86e8646a941cc604132c6b0e0e633f7"
                 : "449fd7700e8d95ec1d619eb31bc2e850c0a631a8bf80582029aab2de6a79a783")
        || to_hex(sha256(*state)) != (en ? "d25c0b36e2ae7e8190200f4bfa5850be8cc8dbe8c507a9f10bc4f2af42d871a0"
            : fr ? "fb1afe522fe0bdb2adbead463dfbcd508cec302e5f62f1b70ed0105c0db352aa"
                 : "2808e7fb530f8ee6acd0475cac1a4ee6d173b36a7b2426afda7bb26c1ac04338"))
        return false;
    NativeRuntimeEffectBatch batch{identity, true, {}};
    const auto add = [&batch](std::uint32_t at, W width, std::uint32_t value) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    const auto draw = [&](std::uint32_t position, std::span<const std::uint8_t> glyphs,
                          std::span<const std::uint8_t> foreground) {
        for (unsigned x = 0; x < glyphs.size(); ++x) for (unsigned y = 0; y < 8; ++y)
            for (unsigned p = 0; p < 4; ++p) {
                const auto at = position + x + y * 40U + p * 0x1f40U;
                const auto old = read(memory, at, 1);
                if (!old || glyphs[x] < 0x20 || glyphs[x] > 0x7e) return false;
                const auto bits = (*font)[(glyphs[x] - 0x20U) * 8U + y];
                add(at, W::byte, (*old & static_cast<std::uint8_t>(~bits)) | (foreground[p*2U+1U] & bits));
            }
        return true;
    };
    const auto prefix_position = *display + 19U * 160U + 2U;
    const auto status_position = *display + 21U * 160U + 2U;
    if (!draw(prefix_position, std::span(*stream).subspan(5, prefix_size - 9U), *prefix_fg)
        || !draw(status_position, std::span(*state).subspan(2, status_size - 3U), *status_fg))
        return false;
    add(0x1f96c, W::longword, 0x1f95c);
    add(0x1f974, W::longword, status_position + status_size - 3U);
    return memory.apply(batch).accepted;
}

} // namespace eon
