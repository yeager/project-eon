#pragma once

#include "engine/millennium_dos_research_completion.hpp"

namespace eon {

// $8a9b increments the current base's byte at +$7e up to 200.
// $890f restores progress 99 and suspends the event on saturation.
// The successful path sets the kind bit before the $8908 sound call.
[[nodiscard]] inline MillenniumDosResearchCompletion plan_millennium_dos_research_kind_seven(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    std::uint64_t generation, std::uint16_t cs, bool scaled_clock_completion = false) {
    MillenniumDosResearchCompletion out;
    out.error = "Kind-seven Research requires the owned second-event carry and base counter";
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
             {0x88a5U, 0x77U}, {0x891cU, 0x10U}, {0x8a9bU, 0x11U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    const auto active = byte(0x1300), mode = byte(0x1301);
    const auto workers = word(0x12dc), project = word(0x1302), base = word(0xda22);
    if (!active || !mode || (*active && *mode < 3) || !workers || *workers < 7
        || !project || !*project || (*project - 1U) % 0x1cU || (*project - 1U) / 0x1cU >= 23
        || !base || *base != 0x12cc || word(0x86b4) != (scaled_clock_completion ? 24 : 1)
        || word(0x891cU + 14U) != 0x8a9b || byte(0x1306) != (scaled_clock_completion ? 100 : 99)) return out;
    const unsigned record = 0x281bU + *project;
    const auto rate = byte(record + 0x18U), fraction = byte(record + 0x19U);
    const auto counter = byte(*base + 0x7eU);
    if (byte(record) != 7 || byte(record + 6U) != (scaled_clock_completion ? 100 : 99)
        || !rate || !fraction || !counter)
        return out;
    const unsigned sum = static_cast<unsigned>(*rate) + *fraction;
    if (!scaled_clock_completion && sum <= 255) return out;
    std::array<std::uint8_t, 3> flags{};
    unsigned count = 0;
    for (unsigned i = 0; i < flags.size(); ++i) {
        const auto v = byte(0xdb19U + i);
        if (!v) return out;
        flags[i] = *v;
    }
    out.effects = {"millennium-research-kind-seven-" + std::to_string(generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](unsigned at, MemoryTransferElementWidth width, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    using W = MemoryTransferElementWidth;
    // At $88a5 the scaled clock has already written the fraction and 100%.
    if (!scaled_clock_completion) put(record + 0x19U, W::byte, static_cast<std::uint8_t>(sum));
    if (*counter >= 200) {
        put(record + 6U, W::byte, 99); put(0x1306, W::byte, 99); put(0x1300, W::word, 0x0606);
        out.next_instruction = 0x86e2;
    } else {
        put(record + 6U, W::byte, 100); put(0x1306, W::byte, 100);
        put(*base + 0x7eU, W::byte, static_cast<std::uint8_t>(*counter + 1U));
        flags[0] |= 0x80U;
        for (const auto v : flags) count += static_cast<unsigned>(std::popcount(static_cast<unsigned>(v)));
        put(0xdb19, W::byte, flags[0]); put(0xda29, W::byte, static_cast<std::uint8_t>(count));
        out.next_instruction = 0x890b; out.next_target = 0xbcf4;
    }
    out.generation = generation; out.segment = cs; out.project = *project;
    out.accepted = true; out.error.clear(); return out;
}

} // namespace eon
