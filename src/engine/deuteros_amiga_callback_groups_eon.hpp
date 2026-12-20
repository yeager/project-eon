#pragma once

#include "engine/deuteros_amiga_callback_record_init_eon.hpp"

#include <bit>

namespace eon {

struct DeuterosAmigaCallbackGroupsEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t groups = 0, selections = 0, stop_before_address = 0x37386;
    bool eon_applied = false, original_execution_observed = false;
};

struct DeuterosAmigaCallbackGroupsEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaCallbackGroupsEonCheckpoint checkpoint;
};

// $37344 processes eight groups. Writes are evaluated in source order in a
// private image because the record and table ranges can overlap. A $09
// record marker requires the separate cleanup path and rejects the batch.
[[nodiscard]] inline DeuterosAmigaCallbackGroupsEonResult
advance_deuteros_amiga_callback_groups(
    const DeuterosAmigaCallbackRecordInitEonCheckpoint& previous, NativeRuntimeMemory& memory) {
    DeuterosAmigaCallbackGroupsEonResult result;
    const auto matches = [&memory](std::uint32_t address, std::size_t count,
                                std::string_view expected) {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == expected;
    };
    if (!previous.eon_applied || !previous.generation || previous.records != 6
        || previous.stop_before_address != 0x37344
        || !matches(0x37344, 0x110, "e8820ad759cee09ccbd96d069df24904148d3a0171fc4bf96539f0929c1f28ae")
        || !matches(0x372c6, 0x60, "74920db2262291ea1f791975acdf7330d4f760bc8c3c31b1dc1eefb67d3b970f")
        || !matches(0x37162, 0x1c, "0904188f6f060e57a36783a542eefd62e413dfeeff906c7977187fbe706ff8e4")
        || !matches(0x2fd74, 0x120, "f580ccc41650d9a8e779adbb67c3d29de3e57e35c6580d8f1b32264452cb6a38")
        || !matches(0x37326, 0x18, "4434a3489bf13f3111af286c7108de053e3d36386deb97324508ae88caf198b4")
        || !matches(0x1c3b9, 8, "ae1ea699e7cccb1ff2fc77f49d2ce6692be4c57bee410155cedc760d8a20b90d")) {
        result.error = "Deuteros title groups lack their owned caller or code";
        return result;
    }
    constexpr std::uint32_t base = 0x13000, size = 0x126e4;
    const auto original = memory.read_linear_range(base, size);
    const auto parameters = memory.read_linear_range(0x37326, 0x18);
    if (!original || !parameters) { result.error = "Deuteros title group workspace is unowned"; return result; }
    auto image = *original;
    const auto byte = [&image](std::uint32_t address) -> std::uint8_t { return image.at(address - base); };
    const auto word = [&byte](std::uint32_t address) -> std::uint16_t {
        return static_cast<std::uint16_t>((std::uint16_t{byte(address)} << 8U) | byte(address + 1U));
    };
    const auto put = [&image](std::uint32_t address, std::uint32_t value) {
        image.at(address - base) = static_cast<std::uint8_t>(value);
    };
    const auto put_word = [&put](std::uint32_t address, std::uint16_t value) {
        put(address, value >> 8U); put(address + 1U, value);
    };
    std::uint32_t selections = 0, start = 42;
    std::string selection_error;
    const auto select = [&](std::uint32_t index, std::uint32_t quota, std::uint32_t slot_base) {
        if (index > 255 || quota < 1 || quota > 255 || slot_base + quota < 2) {
            selection_error = "invalid index or quota"; return false;
        }
        const auto slot = slot_base + quota - 2U;
        if (slot > 97 || index < start || index - start > 34) {
            selection_error = "index or slot exceeds group bounds"; return false;
        }
        put(0x256c0U + index - start, 0);
        put(0x19722U + index, 5);
        put(0x1965aU + index, slot + 1U);
        const auto record = 0x13810U + slot * 0xf6U;
        if (byte(record + 0xeeU) == 9) {
            selection_error = "cleanup required for slot " + std::to_string(slot);
            return false;
        }
        for (std::uint32_t j = 0; j < 0xf6; ++j) put(record + j, 0);
        put(record, 0xff); put(record + 1U, 0xff);
        put(record + 0x7bU, 1); put(record + 0x81U, 1);
        put(record + 0x7dU, slot); put(record + 0x83U, slot); put(record + 0xabU, slot);
        put_word(record + 0x8cU, 0xffff);
        put_word(record + 0x90U, word(0x1bf38U + 2U * index));
        put(record + 0xeeU, 9); put(record + 0xefU, index); put(record + 0xf0U, 5);
        put_word(0x1305eU + 2U * slot, 0x20);
        const auto bits = 0x1970cU + index / 8U;
        put(bits, byte(bits) | (1U << (index % 8U)));
        ++selections;
        return true;
    };
    for (std::uint32_t group = 0; group < 8; ++group) {
        const auto count = std::uint32_t{byte(0x1c3b9U + group)};
        auto quota = std::uint32_t{(*parameters)[group]};
        const auto slot_base = (std::uint32_t{(*parameters)[8U + 2U * group]} << 8U)
            | (*parameters)[9U + 2U * group];
        if (!count || count > 34 || quota < 2 || quota > count || start + count > 160) {
            result.error = "Deuteros title group exceeds the owned bounds"; return result;
        }
        for (std::uint32_t i = 0; i < count; ++i)
            put(0x256c0U + i, static_cast<std::uint32_t>(std::popcount(
                static_cast<unsigned>(word(0x1bf8cU + 2U * (start - 42U + i)) & 0x3fffU))));
        bool first_found = false;
        for (const auto mask : {0xaU, 0x8U, 0x2U}) {
            std::uint32_t i = 0;
            while (i < count && (byte(0x1c0a2U + start - 42U + i) & mask) != mask) ++i;
            // The final scan falls through to $37414 even when no byte matches.
            const bool found = i < count;
            if (found || mask == 0x2U) {
                if (!select(start + i, quota, slot_base)) {
                    result.error = "Deuteros title group: " + selection_error; return result;
                }
                --quota;
                if (mask == 0xaU) first_found = true;
            }
            if (first_found) break;
        }
        while (quota) {
            std::uint32_t best = 0;
            for (std::uint32_t i = 1; i < count; ++i)
                if (byte(0x256c0U + i) >= byte(0x256c0U + best)) best = i;
            if (!select(start + best, quota, slot_base)) {
                result.error = "Deuteros title group: " + selection_error; return result;
            }
            --quota;
        }
        start += count;
    }
    if (start != 160 || selections != 75) {
        result.error = "Deuteros title group totals changed"; return result;
    }
    NativeRuntimeEffectBatch batch{"deuteros-callback-groups-" + std::to_string(previous.generation), true, {}};
    for (std::uint32_t i = 0; i < size; ++i) if (image[i] != (*original)[i])
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, base + i},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, image[i]});
    const auto applied = memory.apply(batch);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.checkpoint.generation = previous.generation;
    result.checkpoint.groups = 8; result.checkpoint.selections = selections;
    result.checkpoint.eon_applied = true; result.accepted = true;
    return result;
}

} // namespace eon
