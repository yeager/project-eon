#pragma once

#include "engine/deuteros_amiga_shuttle_fuel_value_eon.hpp"

namespace eon {

// The saved $30664 stream pointer follows the fuel terminator. For the
// admitted empty shuttle, $306c8 reads a zero word and skips $24074.
[[nodiscard]] inline bool
advance_deuteros_shuttle_crew_value_eon(NativeRuntimeMemory& memory, std::uint32_t record,
    const DeuterosShuttleFuelEon& fuel, const std::string& identity) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    const auto language = read(memory, 0x1c5da, 2);
    const bool en = language == 0xc33, fr = language == 0xd0c, de = language == 0xd22;
    const auto display = read(memory, 0x1f168, 4), cursor = read(memory, 0x1f974, 4);
    const auto start = en ? 0x1d37cU : fr ? 0x1d468U : 0x1d4b9U;
    const auto terminator = start + (en ? 18U : fr ? 19U : 21U);
    const auto fuel_last = en ? 7U : fr ? 8U : 11U;
    const auto size = fr ? 20U : 16U;
    if (identity.empty() || !(en || fr || de) || fuel.stop_before != 0x306be
        || record < 0x1a376 || record >= 0x1a376 + 16 * 0x18 || (record - 0x1a376) % 0x18
        || read(memory, 0x19d30, 4) != record || read(memory, record, 2) != 0
        || read(memory, record + 2, 2) != 1 || read(memory, record + 6, 1).value_or(50) >= 50
        || !display || *display < 0x70000U || *display > 0x1000000U - 0x7d00U
        || fuel.position != *display + 9U * 160U + 2U
        || !cursor || *cursor != *display + 9U * 160U + fuel_last + 3U
        || read(memory, 0x1f98c, 1) != 1 || read(memory, 0x1f98e, 1) != 0
        || read(memory, 0x1f99c, 4) != 0x1f46e || read(memory, 0x1f9a0, 4) != 1
        || read(memory, 0x1f96c, 4) != 0x1f95c || read(memory, 0x1f970, 4) != 0x1f8ec
        || read(memory, 0x1fe54, 1) != 0 || read(memory, terminator, 1) != 0)
        return false;
    for (const auto& [at, size, hash] : {
        std::tuple<std::uint32_t, std::size_t, std::string_view>{0x306be, 0x30, "3da93966d866a36fb39b88e64b180fa729467d79783b640f06c8f7a2005c32c2"},
        {0x1f9f6, 0xa, "09f064934c7b1f243d1889420eddf16bc8fde118f901333d0febf6ab57f3c948"},
        {0x1fe88, 0x20, "e2030ef525ebbe263034714963770e7ee9a74cb849f0b5df532c69f579c3d4c0"},
        {0x1fbe6, 8, "bf29f469ea5c1961f937bbf8e9004a581799f25a6ee64742304bf3f499de263e"},
        {0x1fc22, 0xe8, "462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548"},
        {0x1f46e, 0x2f8, "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438"}})
        if (!matches(memory, at, size, hash)) return false;
    const auto stream = memory.read_linear_range(terminator + 1U, size);
    if (!stream || to_hex(sha256(*stream)) != (fr
            ? "04fb4224472528df96124b5d5d3e7bebda8db6b653f504c61099237e7c69715e"
            : "47d3dfc3e21b80c89f0db47051c464fa1bd9ca6a0cf0ef5ef1726cee54dc2812"))
        return false;
    const auto font = memory.read_linear_range(0x1f46e, 0x2f8);
    const auto fg = memory.read_linear_range(0x1f8f4, 8);
    const auto bg = memory.read_linear_range(0x1f8ec, 8);
    if (!font || !fg || !bg) return false;
    NativeRuntimeEffectBatch batch{identity, true, {}};
    const auto add = [&batch](std::uint32_t at, W width, std::uint32_t value) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    // The position and colour commands precede the label. $1fe88
    // formats the zero record word as space, zero.
    const auto label_size = fr ? 10U : 6U;
    const auto position = *display + 16U * 160U + 2U;
    for (unsigned x = 0; x < label_size + 2U; ++x) for (unsigned y = 0; y < 8; ++y)
        for (unsigned p = 0; p < 4; ++p) {
            const auto at = position + x + y * 40U + p * 0x1f40U;
            const auto old = read(memory, at, 1);
            if (!old) return false;
            const auto ch = x < label_size ? (*stream)[9U + x] : x == label_size ? ' ' : '0';
            const auto bits = (*font)[(ch - 0x20U) * 8U + y];
            add(at, W::byte, ((*old) & static_cast<std::uint8_t>(~bits))
                | ((*fg)[p * 2U + 1U] & bits));
        }
    add(0x1f98c, W::byte, 1);
    add(0x1f96c, W::longword, 0x1f8f4);
    add(0x1fe54, W::byte, 0);
    add(0x1f974, W::longword, position + label_size + 2U);
    return memory.apply(batch).accepted;
}

} // namespace eon
