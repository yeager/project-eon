#pragma once

#include "engine/native_runtime_memory.hpp"
#include "data/sha256.hpp"

namespace eon {

struct MillenniumDosResearchResourceDebit {
    bool accepted = false;
    std::string error;
    NativeRuntimeEffectBatch effects;
    std::uint16_t next_instruction = 0, next_target = 0;
};

// $8055's successful check resolves the selected project with $7c20,
// sets both progress bytes to ten, then $7d12 subtracts the masked quantities. $807f calls the separate
// screen animation at $7f9b. Admit only the bounded six-entry record.
[[nodiscard]] inline MillenniumDosResearchResourceDebit debit_millennium_dos_research_resources(
    std::span<const std::uint8_t> game, const NativeRuntimeMemory& memory,
    std::uint64_t generation, std::uint16_t cs, std::uint16_t returned_target,
    std::uint16_t instruction, std::uint16_t argument) {
    MillenniumDosResearchResourceDebit out;
    out.error = "Research debit requires the owned successful $8055 resource check";
    if (!generation || !cs || returned_target != 0x7c68 || instruction != 0x8055
        || argument != 0x0b17 || game.size() != 54391 || to_hex(sha256(game))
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
    for (const auto& [start, count] : {std::pair{0x8055U, 0x2aU}, {0x7c20U, 0x0cU}, {0x7d12U, 0x4eU}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    const auto project = word(0x1302);
    if (word(0xda20) != 0x12cc || byte(0xda13) != 0 || byte(0x7c65) != 0
        || byte(0x1306) != 0 || !project || !*project || (*project - 1U) % 0x1cU
        || (*project - 1U) / 0x1cU >= 23) return out;
    const unsigned record = 0x281bU + *project;
    const auto kind = byte(record);
    // $8056 tests progress, and $806d debits without a kind dispatch.
    // Admit the kinds established by the completed-list and primary selectors.
    if (!kind || (*kind != 0 && *kind != 1 && *kind != 3 && *kind != 5)
        || byte(record + 6U) != 0) return out;
    const unsigned source = record + 8U;
    const auto mask = word(source);
    if (!mask) return out;
    out.effects = {"millennium-research-debit-" + std::to_string(generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    using W = MemoryTransferElementWidth;
    const auto put = [&](unsigned at, W width, std::uint16_t value) {
        out.effects.effects.push_back({out.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    put(record + 6U, W::byte, 10);
    put(0x1306, W::byte, 10);
    put(0x7c65, W::byte, 0);
    unsigned value_at = source + 2U, remaining = 6;
    for (unsigned bit = 0; bit < 16 && remaining; ++bit) {
        const auto value = word(value_at);
        if (!value) return {};
        if (!*value) break;
        const auto bits = byte(source + bit / 8U);
        if (!bits) return {};
        if (!(*bits & (0x80U >> (bit % 8U)))) continue;
        const unsigned total_at = 0x130aU + bit * 2U;
        const auto total = word(total_at);
        if (!total) return {};
        put(total_at, W::word, static_cast<std::uint16_t>(*total - *value));
        value_at += 2U;
        --remaining;
    }
    // $7d23 reads another word after the mask byte has been exhausted.
    // A nonzero word here would extend into unproven mask data.
    if (remaining && word(value_at) != 0) return {};
    put(0x7c64, W::byte, static_cast<std::uint16_t>(remaining));
    out.next_instruction = 0x807f;
    out.next_target = 0x7f9b;
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon
