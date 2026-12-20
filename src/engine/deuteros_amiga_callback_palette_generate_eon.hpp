#pragma once

#include "engine/deuteros_amiga_callback_palette_prefix_eon.hpp"

#include <bit>

namespace eon {

struct DeuterosAmigaCallbackPaletteGenerateEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t words = 0, random_calls = 0, stop_before_address = 0x3733e;
    std::uint16_t seed_after = 0;
    bool eon_applied = false, original_execution_observed = false;
};

struct DeuterosAmigaCallbackPaletteGenerateEonResult {
    bool accepted = false, retry_on_vblank = false;
    std::string error;
    DeuterosAmigaCallbackPaletteGenerateEonCheckpoint checkpoint;
};

// Bounded translation of the local palette generator. All changes remain in
// private arrays until the complete eight-group path has been admitted.
[[nodiscard]] inline DeuterosAmigaCallbackPaletteGenerateEonResult
advance_deuteros_amiga_callback_palette_generate(
    const DeuterosAmigaCallbackPalettePrefixEonCheckpoint& previous, NativeRuntimeMemory& memory) {
    DeuterosAmigaCallbackPaletteGenerateEonResult result;
    const auto code = memory.read_linear_range(0x371c0, 0x17e);
    const auto helpers = memory.read_linear_range(0x3714e, 0x30);
    const auto random_code = memory.read_linear_range(0x1f42c, 0x26);
    const auto counts = memory.read_linear_range(0x1c3b9, 8);
    const auto source = memory.read_linear_range(0x1bf38, 0x54);
    const auto workspace = memory.read_linear_range(0x1bf8c, 118 * 2);
    const auto table = memory.read_linear_range(0x20aa6, 0x4000);
    const auto seed_bytes = memory.read_linear_range(0x1f42a, 2);
    const auto counter_bytes = memory.read_linear_range(0x20284, 4);
    if (!previous.eon_applied || !previous.generation || previous.stop_before_address != 0x371c0
        || !code || to_hex(sha256(*code)) !=
            "48d37cafb6e1c2f580d4c45bc7ea025ec500dc792214d4be7cf2c223de062dd8"
        || !helpers || to_hex(sha256(*helpers)) !=
            "f48f065d5a65ca1ed625ab0774f1dd1c78b063680767cdefdd81b34c44ff02fb"
        || !random_code || to_hex(sha256(*random_code)) !=
            "0087503a20d2178e56d9407fe18b999e5cfeb26bab0ab87b48d9ef1a075a5050"
        || !counts || !source || !workspace || !table || !seed_bytes || !counter_bytes) {
        result.error = "Deuteros palette generator lacks its owned code or inputs";
        return result;
    }
    constexpr std::array<std::uint8_t, 8> expected_counts{{4, 12, 28, 6, 2, 34, 10, 22}};
    if (!std::equal(counts->begin(), counts->end(), expected_counts.begin())) {
        result.error = "Deuteros palette generator group counts changed";
        return result;
    }
    const auto word_at = [](const auto& bytes, std::size_t offset) {
        return static_cast<std::uint16_t>((std::uint16_t{bytes[offset]} << 8U) | bytes[offset + 1U]);
    };
    std::array<std::uint16_t, 118> words{};
    std::array<std::uint8_t, 118> components{};
    for (std::size_t i = 0; i < words.size(); ++i) words[i] = word_at(*workspace, i * 2U);
    std::uint32_t counter = 0;
    for (const auto byte : *counter_bytes) counter = (counter << 8U) | byte;
    auto seed = word_at(*seed_bytes, 0);
    std::uint32_t random_calls = 0;
    // A finite budget also bounds loops over pathological live table values.
    const auto random = [&]() -> std::optional<std::uint16_t> {
        if (random_calls >= 200000U) return std::nullopt;
        ++random_calls;
        const auto value = static_cast<std::uint16_t>(word_at(*table, seed & 0x3ffeU) + counter);
        seed = static_cast<std::uint16_t>(seed + value);
        return value;
    };
    const auto index = [&](std::uint32_t count) -> std::optional<std::size_t> {
        const auto value = random();
        if (!value) return std::nullopt;
        return (*value & 0xffU) % count;
    };
    const auto nibble = [&]() -> std::optional<std::uint32_t> {
        const auto value = random();
        if (!value) return std::nullopt;
        auto n = *value & 0x0fU;
        if (n >= 14U) n -= 14U;
        return n;
    };
    const auto population = [](std::uint16_t value) {
        return std::popcount(static_cast<unsigned>(value & 0x3fffU));
    };
    const auto base_word = word_at(*source, 0);
    std::size_t offset = 0;
    const auto defer = [&result](const char* reason) {
        result.error = reason;
        result.retry_on_vblank = true;
        return result;
    };
    for (const auto count : *counts) {
        if (!count || offset + count > words.size()) {
            result.error = "Deuteros palette generator exceeds its owned workspace";
            return result;
        }
        const auto first = index(count);
        if (!first) return defer("Deuteros palette random budget exhausted");
        words[offset + *first] = base_word;
        for (int bit = 13; bit >= 0; --bit) {
            // $3723e branches to $3720e. The initial base store at
            // $3720c occurs once per group, before the bit loop.
            if (base_word & (1U << bit)) continue;
            const auto selected = index(count);
            if (!selected) return defer("Deuteros palette random budget exhausted");
            auto slot = *selected;
            std::size_t attempts = 0;
            while (population(words[offset + slot]) >= 8) {
                if (++attempts >= count) {
                    return defer("Deuteros palette has no eligible word");
                }
                slot = (slot + 1U) % count;
            }
            words[offset + slot] |= static_cast<std::uint16_t>(1U << bit);
        }
        for (std::uint32_t i = 0; i <= 7U * count; ++i) {
            const auto bit = nibble();
            const auto slot = index(count);
            if (!bit || !slot) return defer("Deuteros palette random budget exhausted");
            auto& word = words[offset + *slot];
            // $37162 returns D1=0 for fewer than eight set bits and
            // D1=1 otherwise. $37270 branches on those returned flags.
            if (population(word) < 8) word |= static_cast<std::uint16_t>(1U << *bit);
        }
        for (std::size_t slot = 0; slot < count; ++slot) {
            auto& word = words[offset + slot];
            std::uint32_t attempts = 0;
            while (population(word) < 4) {
                if (++attempts > 200000U) return defer("Deuteros palette random budget exhausted");
                const auto bit = nibble();
                if (!bit) return defer("Deuteros palette random budget exhausted");
                word |= static_cast<std::uint16_t>(1U << *bit);
            }
            components[offset + slot] = static_cast<std::uint8_t>((word >> 5U) & 0x0fU);
        }
        offset += count;
    }
    if (offset != words.size()) { result.error = "Deuteros palette group size mismatch"; return result; }
    NativeRuntimeEffectBatch batch{"deuteros-callback-palette-generate-"
        + std::to_string(previous.generation), true, {}};
    const auto add = [&batch](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    for (std::uint32_t i = 0; i < words.size(); ++i) {
        add(0x1bf8cU + i * 2U, MemoryTransferElementWidth::word, words[i]);
        add(0x1c0a2U + i, MemoryTransferElementWidth::byte, components[i]);
    }
    add(0x1f42a, MemoryTransferElementWidth::word, seed);
    const auto applied = memory.apply(batch);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.checkpoint.generation = previous.generation;
    result.checkpoint.words = static_cast<std::uint32_t>(offset);
    result.checkpoint.random_calls = random_calls;
    result.checkpoint.seed_after = seed;
    result.checkpoint.eon_applied = true;
    result.accepted = true;
    return result;
}

} // namespace eon
