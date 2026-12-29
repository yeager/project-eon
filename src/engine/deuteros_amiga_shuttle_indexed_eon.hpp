#pragma once

#include "engine/deuteros_amiga_callback_action_wait_eon.hpp"

namespace eon {

// $1fbce($c9) selects a control-only stream. Its terminator precedes
// the adjacent labels. The following caller selects the shuttle name.
[[nodiscard]] inline bool advance_deuteros_shuttle_indexed_eon(
    NativeRuntimeMemory& memory, std::uint32_t record, const std::string& identity) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    const auto language = read(memory, 0x1c5da, 2);
    const auto stream = language == 0x0c33 ? 0x1d36aU
        : language == 0x0d0c ? 0x1d456U : language == 0x0d22 ? 0x1d4a7U : 0U;
    const auto displacement = language == 0x0c33 ? 0xee8U
        : language == 0x0d0c ? 0xfd4U : 0x1025U;
    if (identity.empty() || record < 0x1a376 || record >= 0x1a376 + 16 * 0x18
        || (record - 0x1a376) % 0x18 || read(memory, 0x19d30, 4) != record
        || read(memory, record + 2, 2) != 1 || read(memory, record + 0xf, 1) != 0
        || read(memory, 0x1f97c, 4) != 0x1c482 || read(memory, 0x1f98e, 1) != 0
        || read(memory, 0x1f98c, 1) != 0 || read(memory, 0x1f99c, 4) != 0x1f46e
        || read(memory, 0x1f9a0, 4) != 1 || !stream) return false;
    const auto display = read(memory, 0x1f168, 4);
    if (!display || *display < 0x70000 || *display > 0x1000000U - 0x7d00U
        || !memory.read_linear_range(*display, 0x7d00)
        || !read(memory, 0x1f974, 4) || !read(memory, 0x1f978, 4)
        || !read(memory, 0x1f96c, 4) || !read(memory, 0x1f970, 4)) return false;
    for (const auto& [at, size, hash] : {
        std::tuple<std::uint32_t, std::size_t, std::string_view>{0x305d8, 0x44, "bc21de90de82ff17553c20162f057ebccc1647d9c9d10f6bfe5b960e32076e72"},
        {0x1fbce, 0x18, "2e3e72a406b9cc938d7429a29c7bdd70ab89e0683a6898df77226306d83269c9"},
        {stream, 8, "22246318966600a6643e399e492919d38947303d65b057c47492085db5dcc06d"},
        {0x1f9b8, 0x1a, "d15a4fe158160fd3aee3a439755fa108a403d09bd0d92c72ce0fea3505c1f3e5"},
        {0x1f9d2, 0x1a, "f488d16abd19300d49deeb62d7d4227c0bdbb1b0d40b7bc305383414f1d195d3"},
        {0x1fa00, 0x40, "d059ef11b33642b1552eea10313a2d80200339498892d9d90cfdaf0822cf998e"},
        {0x1fb00, 0x3a, "617e05e145ee984b224a3e2c58bcc7dfaa0cf66b91dfff98ecda2d7aca94a660"}})
        if (!matches(memory, at, size, hash)) return false;
    if (read(memory, 0x1c614, 2) != displacement) return false;
    const auto font = memory.read_linear_range(0x1f46e, 0x2f8);
    const auto fg = memory.read_linear_range(0x1f94c, 8);
    const auto bg = memory.read_linear_range(0x1f8ec, 8);
    const auto name = memory.read_linear_range(0x1c46c, 14);
    const auto geometry = read(memory, 0x1c2c6, 2);
    if (!font || !fg || !bg || !name || !geometry
        || !matches(memory, 0x1f46e, 0x2f8, "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438")
        || !matches(memory, 0x1c46c, 14, "bfa27de0fd87ce2ac91a1fa9c3f238e38fbe756a34133e153f9de2839679e018")
        || (*name)[13] != 0) return false;
    NativeRuntimeEffectBatch batch{identity, true, {}};
    const auto add = [&batch](std::uint32_t at, W width, std::uint32_t value) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x1f98c, W::byte, 1);
    add(0x1f970, W::longword, 0x1f8ec);
    // $305ea saves the geometry word to the self-modifying instruction.
    // $3063e/$1f9f6 draw the zero-terminated resident shuttle name.
    add(0x305ba, W::word, *geometry);
    for (unsigned x = 0; x < 13; ++x) {
        const auto ch = (*name)[x];
        if (ch < 0x20 || ch > 0x7e) return false;
        for (unsigned y = 0; y < 8; ++y)
            for (unsigned plane = 0; plane < 4; ++plane) {
                const auto bits = (*font)[(ch - 0x20U) * 8U + y];
                const auto old = read(memory, *display + 0x142U + x + y * 40U + plane * 0x1f40U, 1);
                if (!old) return false;
                const auto pixel = (*old & static_cast<std::uint8_t>(~bits))
                    | ((*fg)[plane * 2U + 1U] & bits);
                add(*display + 0x142U + x + y * 40U + plane * 0x1f40U,
                    W::byte, static_cast<std::uint32_t>(pixel));
            }
    }
    add(0x1f974, W::longword, *display + 0x282U);
    add(0x1f96c, W::longword, 0x1f964);
    // Both calls at $3063e and $30646 enable text mode.
    return memory.apply(batch).accepted;
}

} // namespace eon
