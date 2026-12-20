#pragma once

#include "data/sha256.hpp"
#include "engine/native_runtime_memory.hpp"

#include <cstdint>
#include <optional>

namespace eon {

struct DeuterosAmigaTitlePromptDispatch {
    std::uint32_t stream_address = 0;
    std::uint8_t opcode = 0;
    std::uint32_t stop_before = 0;
    std::optional<std::uint32_t> glyph_address;
    std::optional<std::uint8_t> glyph;
    std::optional<std::uint8_t> second_glyph;
};

// Resolve the prompt command through the live table. Stop before the first
// helper call. The selected-copy and pre-copy tables are intentionally distinct.
[[nodiscard]] inline std::optional<DeuterosAmigaTitlePromptDispatch>
evaluate_deuteros_amiga_title_prompt_dispatch(const NativeRuntimeMemory& memory) {
    const auto matches = [&](std::uint32_t address, std::size_t count, const char* hash) {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == hash;
    };
    const auto word = [&](std::uint32_t address) -> std::optional<std::uint16_t> {
        const auto bytes = memory.read_linear_range(address, 2);
        if (!bytes) return std::nullopt;
        return static_cast<std::uint16_t>((std::uint16_t{(*bytes)[0]} << 8U) | (*bytes)[1]);
    };
    if (!matches(0x389a6, 0x3c, "6444e5bb6191a9050f24dbb807bed67bb1952fcca1300b59aaefab8cab5d81b4")
        || !matches(0x1fb9a, 24, "173ecec3e880b6b6d9022567622548e25629dd23d671f6f8f9e46fe700edcbbb")
        || !matches(0x1fa00, 236, "9f3ee558ee309d4f8b5f73ee11ac085fa9d11510c7536180ee515f40b01546ef"))
        return std::nullopt;
    const auto base = memory.read_linear_range(0x1f97c, 4);
    if (!base || (*base)[0] != 0 || (*base)[1] != 1
        || (*base)[2] != 0xc4 || (*base)[3] != 0x82) return std::nullopt;
    const auto offset = word(0x1c7be); // base + 2 * $19e
    if (!offset) return std::nullopt;
    const auto address = static_cast<std::int64_t>(0x1c482) + static_cast<std::int16_t>(*offset);
    if (address < 0 || address > 0xffffff) return std::nullopt;
    DeuterosAmigaTitlePromptDispatch result;
    result.stream_address = static_cast<std::uint32_t>(address);
    if (result.stream_address == 0x1e4a1
        && matches(result.stream_address, 16, "fab5046c6b22ce875ece28f62101376d7f50e9905627a1c147beb01184b3c27b")) {
        result.opcode = 0x16;
        result.stop_before = 0x1fb00;
        return result;
    }
    if (result.stream_address != 0x229e8
        || !matches(result.stream_address, 16, "c8d6494ffb3cbd1a8a2754a710aeaebe39faff925026f0a85ca395d10c7d271f"))
        return std::nullopt;
    // $1faca indexes two literal bytes, not a signed word displacement.
    constexpr std::uint32_t glyph_address = 0x1c47a + 2U * (0xe3U & 0x0fU);
    if (!matches(glyph_address, 2,
            "ab5b62081b1d305e78d0daadb2cd23470b3faeb65af7370627798b7219ea2061"))
        return std::nullopt;
    const auto glyph = memory.read_linear_range(glyph_address, 2);
    if (!glyph || (*glyph)[0] != 0x61 || (*glyph)[1] != 0x72) return std::nullopt;
    result.opcode = 0xe3;
    result.stop_before = 0x1fadc;
    result.glyph_address = glyph_address;
    result.glyph = (*glyph)[0];
    result.second_glyph = (*glyph)[1];
    return result;
}

// The prompt accepts ASCII 1..3 and subtracts $30 before storing the word.
// Host key mapping is an Eon policy. This does not claim an original input
// observation or execute the subsequent command dispatcher.
[[nodiscard]] inline std::optional<std::uint16_t> evaluate_deuteros_amiga_title_selector_digit(
    const NativeRuntimeMemory& memory, const std::uint8_t ascii) {
    if (ascii < '1' || ascii > '3') return std::nullopt;
    const auto code = memory.read_linear_range(0x389ba, 0x28);
    if (!code || to_hex(sha256(*code)) !=
        "6d6cf530b4165d1c8e438324696617fd67478c26e390c78d6e773e4c77928772")
        return std::nullopt;
    return static_cast<std::uint16_t>(ascii - '0');
}

} // namespace eon
