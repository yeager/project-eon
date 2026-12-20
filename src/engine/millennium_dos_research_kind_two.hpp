#pragma once

#include "engine/millennium_dos_research_completion.hpp"

namespace eon {

// $8846's second event reaches $88a5 on a fractional carry at 99.
// Kind two increments the base's $22 word below 100 ($897c).
// The common $88c5 path sets the type bit and counts all 24 bits.
// Stop at the $8908 sound request. Saturation is a separate branch.
[[nodiscard]] inline MillenniumDosResearchCompletion plan_millennium_dos_research_kind_two(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    std::uint64_t generation, std::uint16_t cs) {
    MillenniumDosResearchCompletion out;
    out.error = "Kind-two Research requires the owned second-event carry and unsaturated counter";
    if (!generation || !cs || game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0x8846U, 0x7fU}, {0x86b6U, 0x11U},
             {0x88a5U, 0x77U}, {0x891cU, 0x0cU}, {0x897cU, 0x13U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    const auto active = byte(0x1300), mode = byte(0x1301);
    const auto workers = word(0x12dc);
    const auto project = word(0x1302), counter = word(0x12ee);
    if (!active || !mode || (*active && *mode < 3) || !workers || *workers < 7
        || !project || !*project || (*project - 1U) % 0x1cU
        || (*project - 1U) / 0x1cU >= 23 || !counter || *counter >= 100
        || word(0x86b4) != 1 || word(0xda22) != 0x12cc || word(0x8920) != 0x897c)
        return out;
    const unsigned record = 0x281bU + *project;
    const auto rate = byte(record + 0x18U), fraction = byte(record + 0x19U);
    if (byte(record) != 2 || byte(record + 6U) != 99 || !rate || !fraction) return out;
    const unsigned sum = static_cast<unsigned>(*rate) + *fraction;
    if (sum <= 255) return out;
    std::array<std::uint8_t, 24> flags{};
    unsigned count = 0;
    for (unsigned i = 0; i < flags.size(); ++i) {
        const auto v = byte(0xdb19U + i);
        if (!v) return out;
        flags[i] = *v;
    }
    flags[0] |= 4U;
    for (const auto v : flags) count += static_cast<unsigned>(std::popcount(static_cast<unsigned>(v)));
    out.effects = {"millennium-research-kind-two-" + std::to_string(generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](unsigned at, MemoryTransferElementWidth width, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    using W = MemoryTransferElementWidth;
    put(record + 0x19U, W::byte, static_cast<std::uint8_t>(sum));
    put(record + 6U, W::byte, 100); put(0x1306, W::byte, 100);
    put(0x12ee, W::word, static_cast<std::uint16_t>(*counter + 1U));
    put(0xdb19, W::byte, flags[0]); put(0xda29, W::byte, static_cast<std::uint16_t>(count));
    out.generation = generation; out.segment = cs; out.project = *project;
    out.next_instruction = 0x890b; out.next_target = 0xbcf4;
    out.accepted = true; out.error.clear(); return out;
}

// $897c returns AL=6 when the base counter is already at least 100.
// $890f restores the two progress bytes to 99 and writes $0606 to the
// second-event state. It skips the type bit, sound and $8636 dispatch.
[[nodiscard]] inline MillenniumDosResearchCompletion finish_millennium_dos_research_kind_two_saturated(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    std::uint64_t generation, std::uint16_t cs) {
    MillenniumDosResearchCompletion out;
    out.error = "Kind-two saturation requires the owned second-event carry and full base counter";
    if (!generation || !cs || game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") return out;
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(cs, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0x8846U, 0x7fU}, {0x86b6U, 0x11U},
             {0x88a5U, 0x77U}, {0x891cU, 0x0cU}, {0x897cU, 0x13U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    const auto active = byte(0x1300), mode = byte(0x1301);
    const auto workers = word(0x12dc), project = word(0x1302), counter = word(0x12ee);
    if (!active || !mode || (*active && *mode < 3) || !workers || *workers < 7
        || !project || !*project || (*project - 1U) % 0x1cU || (*project - 1U) / 0x1cU >= 23
        || !counter || *counter < 100 || word(0x86b4) != 1 || word(0xda22) != 0x12cc
        || word(0x8920) != 0x897c) return out;
    const unsigned record = 0x281bU + *project;
    const auto rate = byte(record + 0x18U), fraction = byte(record + 0x19U);
    if (byte(record) != 2 || byte(record + 6U) != 99 || !rate || !fraction) return out;
    const unsigned sum = static_cast<unsigned>(*rate) + *fraction;
    if (sum <= 255) return out;
    out.effects = {"millennium-kind-two-saturated-" + std::to_string(generation)
        + "-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::dos_segmented, cs, record + 0x19U},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, static_cast<std::uint8_t>(sum)},
        {2, {NativeRuntimeAddressSpace::dos_segmented, cs, record + 6U},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 99},
        {3, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x1306},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 99},
        {4, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x1300},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, 0x0606}}};
    out.generation = generation; out.segment = cs; out.project = *project;
    out.next_instruction = 0x86e2; out.accepted = true; out.error.clear(); return out;
}

} // namespace eon
