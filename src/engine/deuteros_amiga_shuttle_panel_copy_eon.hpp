#pragma once

#include "engine/deuteros_amiga_shuttle_planet_text_eon.hpp"

namespace eon {

// $20b18 dispatches index 2, a single space, before the shuttle panel
// copies its display rectangle to the owned scratch buffer at $3027a.
[[nodiscard]] inline bool finish_shuttle_panel_copy_eon(
    const DeuterosShuttlePlanetTextEon& planet, std::uint32_t display_base,
    NativeRuntimeMemory& memory, const std::string& identity) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    if (identity.empty() || planet.stop_before != 0x20b18 || planet.index != 0
        || !display_base || display_base > 0x1000000U - 0x7d00U
        || (display_base < 0x2d3c0U && display_base + 0x7d00U > 0x256c0U)
        || read(memory, 0x1f168, 4) != display_base || read(memory, 0x1f97c, 4) != 0x1c482
        || read(memory, 0x1f974, 4) != planet.position + planet.glyph_count
        || read(memory, 0x1c486, 2) != 0x034f
        || !matches(memory, 0x20b18, 8, "ee6c73eb3c47b640ec1a3a07609d87f9be00392da778e8a0d4554ade34216b97")
        || !matches(memory, 0x1fb9a, 0x18, "173ecec3e880b6b6d9022567622548e25629dd23d671f6f8f9e46fe700edcbbb")
        || !matches(memory, 0x1fa00, 0x40, "d059ef11b33642b1552eea10313a2d80200339498892d9d90cfdaf0822cf998e")
        || !matches(memory, 0x1c486, 2, "d48f353d612281f41abaf52bd1e13a6d7273f188f519d167d4c0731e9039c207")
        || !matches(memory, 0x1c7d1, 2, "869f1dfb999a452f497a4cf7f44db2d6ee661f74a9e7e05251bc1420e50672d4")
        || !matches(memory, 0x1fc22, 0xe8, "462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548")
        || !matches(memory, 0x1f46e, 0x2f8, "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438")
        || !matches(memory, 0x3027a, 0x3e, "7e58bf04ec868296325d95de7fe49d67ce5be512fccf11addb7a587dd28be700")) return false;
    const auto bg = memory.read_linear_range(0x1f8ec, 8);
    const auto fg = memory.read_linear_range(0x1f964, 8);
    const auto font = memory.read_linear_range(0x1f46e, 0x2f8);
    if (!bg || !fg || !font || planet.position < display_base
        || planet.position - display_base >= 0x1f40U) return false;
    const auto cursor = planet.position + planet.glyph_count;
    if ((cursor - display_base) % 40U + 1U > 40U || (cursor - display_base) / 40U + 8U > 200U)
        return false;
    NativeRuntimeEffectBatch batch{identity, true, {}};
    const auto add = [&batch](std::uint32_t at, W width, std::uint32_t value) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    for (unsigned y = 0; y < 8; ++y)
        for (unsigned plane = 0; plane < 4; ++plane) {
            const auto at = cursor + y * 40U + plane * 8000U;
            if (!memory.read_linear_range(at, 1)) return false;
            const auto bits = (*font)[y]; // ASCII space
            add(at, W::byte, ((*bg)[plane * 2U + 1U] & static_cast<std::uint8_t>(~bits))
                | ((*fg)[plane * 2U + 1U] & bits));
        }
    add(0x1f974, W::longword, cursor + 1U);
    auto next = memory;
    if (!next.apply(batch).accepted) return false;
    const auto source = next.read_linear_range(display_base + 0x3a0U, 0x7d00U - 0x3a0U);
    if (!source || !next.read_linear_range(0x256c0, 0x7800)) return false;
    NativeRuntimeEffectBatch copy{identity + "-copy", true, {}};
    for (unsigned plane = 0; plane < 4; ++plane)
        for (unsigned y = 0; y < 120; ++y)
            for (unsigned x = 0; x < 30; ++x) {
                const auto at = plane * 8000U + y * 40U + x;
                const auto dest = 0x256e0U + plane * 7680U + y * 64U + x;
                copy.effects.push_back({copy.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::linear, std::nullopt, dest}, W::byte,
                    NativeRuntimeByteOrder::big_endian, (*source)[at]});
            }
    if (!next.apply(copy).accepted) return false;
    memory = std::move(next);
    return true;
}
} // namespace eon
