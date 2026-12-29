#pragma once

#include "engine/deuteros_amiga_callback_action_wait_eon.hpp"

namespace eon {

// $3064c selects $d0 for the admitted type-zero shuttle. The following
// text-mode call and packed record name remain separate operations.
[[nodiscard]] inline bool advance_deuteros_shuttle_ground_eon(
    NativeRuntimeMemory& memory, std::uint32_t record, const std::string& identity) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    const auto language = read(memory, 0x1c5da, 2);
    const bool en = language == 0x0c33, fr = language == 0x0d0c, de = language == 0x0d22;
    const auto stream = en ? 0x1d46bU : fr ? 0x1d565U : 0x1d5b3U;
    const auto displacement = en ? 0xfe9U : fr ? 0x10e3U : 0x1131U;
    if (identity.empty() || record < 0x1a376 || record >= 0x1a376 + 16 * 0x18
        || !(en || fr || de) || read(memory, 0x1c622, 2) != displacement
        || (record - 0x1a376) % 0x18 || read(memory, 0x19d30, 4) != record
        || read(memory, record + 2, 2) != 1 || read(memory, 0x1f97c, 4) != 0x1c482
        || read(memory, 0x1f98c, 1) != 1 || read(memory, 0x1f98e, 1) != 1
        || read(memory, 0x1f99c, 4) != 0x1f46e || read(memory, 0x1f9a0, 4) != 1
        || read(memory, 0x1f96c, 4) != 0x1f964 || read(memory, 0x1f970, 4) != 0x1f8ec)
        return false;
    const auto display = read(memory, 0x1f168, 4);
    if (!display || *display < 0x70000U || *display > 0x1000000U - 0x7d00U
        || read(memory, 0x1f974, 4) != *display + 0x282U
        || !memory.read_linear_range(*display, 0x7d00)) return false;
    for (const auto& [at, size, hash] : {
        std::tuple<std::uint32_t, std::size_t, std::string_view>{0x3064c, 0x24, "230036b05d763773035147fd86563d4aa6765d6fd7c09d3422dba5a01c4836b1"},
        {stream, 15, en ? "6e337e1050d67d5fa4d70ead3d0c4e425374e6d3ffb916c04fb82a19811e79ab"
            : fr ? "f2132c69e06525f2ae8a5000b9011d406242a5a1eca10373666f3fa1a9aa35fa"
                 : "6a97f16c8b00523e0183c207e111b08374462a6d8e3bb20021bde30b8f299fc6"},
        {0x1fbce, 0x18, "2e3e72a406b9cc938d7429a29c7bdd70ab89e0683a6898df77226306d83269c9"},
        {0x1fc22, 0xe8, "462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548"},
        {0x1f46e, 0x2f8, "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438"}})
        if (!matches(memory, at, size, hash)) return false;
    const auto name = memory.read_linear_range(stream, 15);
    const auto font = memory.read_linear_range(0x1f46e, 0x2f8);
    const auto fg = memory.read_linear_range(0x1f964, 8);
    if (!name || !font || !fg || (*name)[14] != 0) return false;
    auto next = memory;
    NativeRuntimeEffectBatch batch{identity, true, {}};
    const auto add = [&batch](std::uint32_t at, W width, std::uint32_t value) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x1f98c, W::byte, 1);
    for (unsigned x = 0; x < 14; ++x) {
        const auto ch = (*name)[x];
        if (ch < 0x20 || ch > 0x7e) return false;
        for (unsigned y = 0; y < 8; ++y) for (unsigned p = 0; p < 4; ++p) {
            const auto at = *display + 0x282U + x + y * 40U + p * 0x1f40U;
            const auto old = read(memory, at, 1);
            if (!old) return false;
            const auto bits = (*font)[(ch - 0x20U) * 8U + y];
            add(at, W::byte, (*old & static_cast<std::uint8_t>(~bits)) | ((*fg)[p * 2U + 1U] & bits));
        }
    }
    add(0x1f974, W::longword, *display + 0x290U);
    if (!next.apply(batch).accepted) return false;
    NativeRuntimeEffectBatch enable{identity + "-enable", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f98c}, W::byte,
        NativeRuntimeByteOrder::big_endian, 1}}};
    if (!next.apply(enable).accepted) return false;
    memory = std::move(next);
    return true;
}

} // namespace eon
