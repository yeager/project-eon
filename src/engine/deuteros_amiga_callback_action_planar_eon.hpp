#pragma once

#include "engine/deuteros_amiga_callback_action_entry_eon.hpp"
#include "engine/deuteros_amiga_graphics_eon_compatibility_service.hpp"

namespace eon {

struct DeuterosAmigaCallbackActionPlanarEonCheckpoint {
    std::uint64_t generation = 0, host_event_count = 0;
    std::uint32_t source = 0, destination = 0, copied_bytes = 0, stop_before_address = 0;
    std::uint16_t prior_word = 0, next_word = 0;
    bool eon_applied = false, original_execution_observed = false;
};

struct DeuterosAmigaCallbackActionPlanarEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaCallbackActionPlanarEonCheckpoint checkpoint;
};

enum class DeuterosAmigaActionPlanarCaller { initial, restore, earth_city };

// The same $20cba routine is called at $23f72, $23fc0 and $20d50.
// The caller-specific wrappers establish the state leading to each call.
[[nodiscard]] inline DeuterosAmigaCallbackActionPlanarEonResult
advance_deuteros_amiga_callback_action_planar_owned(
    std::uint64_t generation, std::uint64_t host_event_count, std::uint16_t d0_word,
    std::uint16_t expected_word, DeuterosAmigaActionPlanarCaller caller,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    DeuterosAmigaCallbackActionPlanarEonResult result;
    const auto matches = [&memory](std::uint32_t address, std::size_t count, std::string_view hash) {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == hash;
    };
    const auto read = [&memory](std::uint32_t address, std::size_t count) -> std::optional<std::uint32_t> {
        const auto bytes = memory.read_linear_range(address, count);
        if (!bytes) return std::nullopt;
        std::uint32_t value = 0;
        for (const auto byte : *bytes) value = (value << 8U) | byte;
        return value;
    };
    const auto word = read(0x202bc, 2);
    const bool earth_city = caller == DeuterosAmigaActionPlanarCaller::earth_city;
    const bool caller_matches = earth_city
        ? matches(0x20d4e, 6, "8955f29dc74b72eceb7ee7174e8ee57fa15129028612010ee1f786b03e0837af")
        : caller == DeuterosAmigaActionPlanarCaller::initial
            ? matches(0x23f72, 6, "2d2243897b3efd6287cf683c766bd5026e7ae104b70390573acdab6cc5ea4185")
            : matches(0x23fba, 0x26, "295c4724e3d184dfcebe47f1cf217af598482dfc5c6fa04950ff00fb86191b5d");
    if (!generation || (!earth_city && !host_event_count) || generation != graphics.generation) {
        result.error = "Deuteros action planar generation is detached";
        return result;
    }
    if (!caller_matches || !matches(0x20cba, 0x34,
            "ca35799468d0c3d9063c6a62af1fff7ef7ed162bbdce71ef0d2c8c2167e0125a")) {
        result.error = "Deuteros action planar caller or routine hash differs";
        return result;
    }
    if (word != expected_word || !word || *word > 8U || d0_word > 8U
        || (earth_city && (d0_word != 7 || (expected_word != 0 && expected_word != 7)
            || host_event_count != 0))) {
        result.error = "Deuteros action planar word is unsupported: live="
            + (word ? std::to_string(*word) : std::string("unowned"))
            + " expected=" + std::to_string(expected_word) + " d0=" + std::to_string(d0_word);
        return result;
    }
    auto& out = result.checkpoint;
    out.generation = generation; out.host_event_count = host_event_count;
    out.prior_word = static_cast<std::uint16_t>(*word); out.next_word = d0_word;
    out.stop_before_address = earth_city ? 0x20d54
        : caller == DeuterosAmigaActionPlanarCaller::initial ? 0x23f78 : 0x23fc6;
    NativeRuntimeEffectBatch effects{"deuteros-callback-action-planar-"
        + std::to_string(generation) + "-" + std::to_string(host_event_count)
        + (earth_city ? "-earth-city" : caller == DeuterosAmigaActionPlanarCaller::initial
            ? "-initial" : "-restore"), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    if (*word) {
        if (graphics.display_byte_count != 0x7d00 || !matches(0x20a14, 32,
            "972b54c64d95b17049337ffb96e7a5c98b32f332e4b8e29d59ef6f83578591bb")
            || !matches(0x41a68, 0x56, "4a5f97b6de4b66f79ed2cbb2d74d052c215813b5cf4ffb9c9119d4e29d9052d8")
            || !matches(0x41b24, 0x2a, "617f61c21c0657b6b8bccc2df9bbeee455f12a049831624f42e69c5cfbe722ec")
            || read(0x410d8, 4) != std::optional{graphics.display_base}
            || read(0x42086, 4) != std::optional<std::uint32_t>{0x22748}) {
            result.error = "Deuteros action planar source or display is unowned: display="
                + (read(0x410d8, 4) ? std::to_string(*read(0x410d8, 4)) : std::string("unowned"))
                + " expected=" + std::to_string(graphics.display_base)
                + " source_offset=" + (read(0x42086, 4)
                    ? std::to_string(*read(0x42086, 4)) : std::string("unowned"))
                + " table=" + std::to_string(matches(0x20a14, 32, "972b54c64d95b17049337ffb96e7a5c98b32f332e4b8e29d59ef6f83578591bb"))
                + " blit=" + std::to_string(matches(0x41a68, 0x56, "4a5f97b6de4b66f79ed2cbb2d74d052c215813b5cf4ffb9c9119d4e29d9052d8"))
                + " copy=" + std::to_string(matches(0x41b24, 0x2a, "617f61c21c0657b6b8bccc2df9bbeee455f12a049831624f42e69c5cfbe722ec"));
            return result;
        }
        const auto pair = read(0x20a14 + (*word - 1U) * 4U, 4);
        if (!pair) { result.error = "Deuteros action planar table entry is unowned"; return result; }
        const auto d0 = *pair >> 16U, d1 = *pair & 0xffffU;
        const auto offset = (d1 >> 8U) + (d1 & 0xffU) * 0x28U;
        if (d0 > 0xffU || offset + 15U * 0x28U + 3U > 0x1f40U
            || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U) {
            result.error = "Deuteros action planar geometry is unsupported"; return result;
        }
        constexpr std::array<std::string_view, 8> hashes{{
            "a5d3c8ce976f25a2eb4d4324a28963d6b59c5490959b3f0ceea6dd6f861c364f",
            "1585a75d32f0f17b4009e8442d50e909dfe1e2b53cd6874a219c6ef37c6e6890",
            "d178161b3bb6a7c4979c61429726db56b2ee1417df622f6018de8e9989bf51c1",
            "295179e7620d34e289c6f5ea8a84bf1701c57aacd77cea83c138e80be33e5755",
            "96636601029b2a25c73dce21faad6e9987a6d5d4ef7aa2b67d4ad85408324efc",
            "7789d8047de2a8aa36d670c81460e25ad0ff50ba2adb0f7cc003235abf5a216a",
            "80671d880e162559c3c05515c1a24ade7b75808ad4c808a68242799f3dbef967",
            "a68d984b7092cbbe65d1dc0248987494f3d62428098628d79130a07affc4ed15"}};
        out.source = 0x422faU + 0x22748U + 4U + (d0 / 9U) * 0x700U + (d0 % 9U) * 12U;
        out.destination = graphics.display_base + offset;
        std::vector<std::uint8_t> pixels;
        for (std::uint32_t row = 0; row < 16; ++row) {
            const auto bytes = memory.read_linear_range(out.source + row * 0x70U, 12);
            if (!bytes) { result.error = "Deuteros action planar pixels are unowned"; return result; }
            pixels.insert(pixels.end(), bytes->begin(), bytes->end());
        }
        if (to_hex(sha256(pixels)) != hashes[*word - 1U]) {
            result.error = "Deuteros action planar source changed"; return result;
        }
        add(0x202bc, MemoryTransferElementWidth::word, 0);
        for (std::uint32_t row = 0; row < 16; ++row)
            for (std::uint32_t column = 0; column < 3; ++column)
                for (std::uint32_t plane = 0; plane < 4; ++plane) {
                    const auto address = out.destination + row * 0x28U + column + plane * 0x1f40U;
                    if (!memory.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, address})) {
                        result.error = "Deuteros action planar destination is unowned"; return result;
                    }
                    add(address, MemoryTransferElementWidth::byte, pixels[row * 12U + column * 4U + plane]);
                }
        out.copied_bytes = 192;
    }
    auto next = memory;
    // The local routine clears the word before drawing and restores it
    // afterward. Distinct batches preserve both ordered writes atomically.
    if (!effects.effects.empty()) {
        const auto applied = next.apply(effects);
        if (!applied.accepted) { result.error = applied.error; return result; }
    }
    const auto restored = next.apply({effects.id + "-word", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x202bc},
        MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, d0_word}}});
    if (!restored.accepted) { result.error = restored.error; return result; }
    memory = std::move(next);
    out.eon_applied = true; result.accepted = true;
    return result;
}

[[nodiscard]] inline DeuterosAmigaCallbackActionPlanarEonResult
advance_deuteros_amiga_callback_action_planar(
    const DeuterosAmigaCallbackActionEntryEonCheckpoint& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    if (!previous.eon_applied || previous.stop_before_address != 0x23f72
        || previous.d0_word != 1) {
        return {false, "Deuteros action planar entry is detached", {}};
    }
    return advance_deuteros_amiga_callback_action_planar_owned(previous.generation,
        previous.host_event_count, previous.d0_word, previous.copied_y,
        DeuterosAmigaActionPlanarCaller::initial, graphics, memory);
}

} // namespace eon
