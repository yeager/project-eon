#pragma once

#include "engine/deuteros_amiga_callback_palette_generate_eon.hpp"

namespace eon {

struct DeuterosAmigaCallbackRecordInitEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t records = 0, stop_before_address = 0x37344;
    bool eon_applied = false, original_execution_observed = false;
};

struct DeuterosAmigaCallbackRecordInitEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaCallbackRecordInitEonCheckpoint checkpoint;
};

// $37460 initializes six records. An existing $09 marker calls a separate
// cleanup routine, so this bounded path rejects that case before any writes.
[[nodiscard]] inline DeuterosAmigaCallbackRecordInitEonResult
advance_deuteros_amiga_callback_record_init(
    const DeuterosAmigaCallbackPaletteGenerateEonCheckpoint& previous, NativeRuntimeMemory& memory) {
    DeuterosAmigaCallbackRecordInitEonResult result;
    const auto matches = [&memory](std::uint32_t address, std::size_t count,
                                std::string_view expected) {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == expected;
    };
    if (!previous.eon_applied || !previous.generation || previous.stop_before_address != 0x3733e
        || !matches(0x3733e, 6, "84db5ebdb178136dd3228e8622cc30b91f5fb42c14cef76ad4badfe14812683d")
        || !matches(0x37460, 0x5e, "c3e7de0c65f61bcf8952df4f9b7cfb17c7dee8014af6e3a119029883ff57c841")
        || !matches(0x2fd74, 0x120, "f580ccc41650d9a8e779adbb67c3d29de3e57e35c6580d8f1b32264452cb6a38")
        || !matches(0x37454, 12, "0042d4677d988cca58a2da113a98541d320bd6c74bdca4a9022083cb95dcc725")) {
        result.error = "Deuteros title record initialization lacks its owned caller or code";
        return result;
    }
    const auto ids = memory.read_linear_range(0x37454, 12);
    auto active_bits = memory.read_linear_range(0x1970c, 5);
    if (!ids || !active_bits) { result.error = "Deuteros title record table is unowned"; return result; }
    NativeRuntimeEffectBatch batch{"deuteros-callback-record-init-"
        + std::to_string(previous.generation), true, {}};
    const auto add = [&batch](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    for (std::uint32_t i = 0; i < 6; ++i) {
        const auto id = (static_cast<std::uint32_t>((*ids)[2 * i]) << 8U) | (*ids)[2 * i + 1U];
        const auto slot = 10U + i;
        const auto address = 0x13810U + slot * 0xf6U;
        const auto record = memory.read_linear_range(address, 0xf6);
        const auto colour = memory.read_linear_range(0x1bf38U + id * 2U, 2);
        if (id >= 40 || !record || !colour || !memory.read_linear_range(0x19722U + id, 1)
            || !memory.read_linear_range(0x1965aU + id, 1)
            || !memory.read_linear_range(0x1305eU + slot * 2U, 2)) {
            result.error = "Deuteros title record state is unowned";
            return result;
        }
        if ((*record)[0xee] == 9) {
            result.error = "Deuteros title record requires the separate cleanup path";
            return result;
        }
        std::array<std::uint8_t, 0xf6> initialized{};
        initialized[0] = initialized[1] = 0xff;
        initialized[0x7b] = initialized[0x81] = 1;
        initialized[0x7d] = initialized[0x83] = initialized[0xab] = static_cast<std::uint8_t>(slot);
        initialized[0x8c] = initialized[0x8d] = 0xff;
        initialized[0x90] = (*colour)[0];
        initialized[0x91] = (*colour)[1];
        initialized[0xee] = 9;
        initialized[0xef] = static_cast<std::uint8_t>(id);
        initialized[0xf0] = 5;
        for (std::uint32_t j = 0; j < initialized.size(); ++j)
            add(address + j, MemoryTransferElementWidth::byte, initialized[j]);
        add(0x19722U + id, MemoryTransferElementWidth::byte, 5);
        add(0x1965aU + id, MemoryTransferElementWidth::byte, slot + 1U);
        add(0x1305eU + slot * 2U, MemoryTransferElementWidth::word, 0x20);
        (*active_bits)[id / 8U] |= static_cast<std::uint8_t>(1U << (id % 8U));
    }
    for (std::uint32_t i = 0; i < active_bits->size(); ++i)
        add(0x1970cU + i, MemoryTransferElementWidth::byte, (*active_bits)[i]);
    const auto applied = memory.apply(batch);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.checkpoint.generation = previous.generation;
    result.checkpoint.records = 6;
    result.checkpoint.eon_applied = true;
    result.accepted = true;
    return result;
}

} // namespace eon
