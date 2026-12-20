#pragma once

#include "data/sha256.hpp"
#include "engine/native_runtime_memory.hpp"

namespace eon {

struct DeuterosAmigaBootInitBitMapEonResult {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0;
    std::uint32_t bitmap = 0, plane_base = 0, stop_before_address = 0;
    bool eon_initialized = false, original_execution_observed = false;
};

// Eon's bounded InitBitMap policy for the first boot View. InitBitMap
// establishes geometry; the following *caller* stores establish planes.
// The boot code at $13084 is overwritten by the subsequent title load, so
// this must run against the resident boot image before that load.
[[nodiscard]] inline DeuterosAmigaBootInitBitMapEonResult
initialize_deuteros_amiga_boot_bitmap_eon(
    const std::uint64_t generation, const std::uint32_t graphics_token,
    NativeRuntimeMemory& memory) {
    DeuterosAmigaBootInitBitMapEonResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    const auto matches = [&memory](std::uint32_t address, std::size_t count, std::string_view hash) {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == hash;
    };
    const auto read_long = [&memory](std::uint32_t address) -> std::optional<std::uint32_t> {
        const auto bytes = memory.read_linear_range(address, 4);
        if (!bytes) return std::nullopt;
        std::uint32_t value = 0;
        for (const auto byte : *bytes) value = (value << 8U) | byte;
        return value;
    };
    if (!generation || !graphics_token || read_long(0x12fec) != graphics_token
        || !matches(0x13084, 0x1e, "1ad6ac468f84ebd100fb560c06fbd0ee2de50332fddb5c992263cb3bea6a49a8")
        || !matches(0x130a2, 0xa6, "b61b125157075c9de084a8a42a23d1c8839b71c4c663bf9883e4895a0bb82b14")
        || !memory.read_linear_range(0x12e3a, 24))
        return reject("Deuteros boot InitBitMap lacks its resident caller or graphics token");
    const auto base = read_long(0x12ff4);
    // Both alternatives come from the preceding boot's explicit memory
    // budget branch. They are never substituted with the later title display.
    if (!base || (*base != 0xab00 && *base != 0x8ab00))
        return reject("Deuteros boot bitmap plane base is not owned");
    NativeRuntimeEffectBatch effects{"deuteros-boot-init-bitmap-eon-" + std::to_string(generation),
        true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width,
                                std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    // BytesPerRow is word aligned for width 320. Flags and pad are reserved
    // by the documented API, so retain their resident bytes.
    add(0x12e3a, MemoryTransferElementWidth::word, 40);
    add(0x12e3c, MemoryTransferElementWidth::word, 200);
    add(0x12e3f, MemoryTransferElementWidth::byte, 4);
    for (std::uint32_t plane = 0; plane < 4; ++plane)
        add(0x12e42U + plane * 4U, MemoryTransferElementWidth::longword, *base + plane * 0x1f40U);
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = generation;
    result.bitmap = 0x12e3a;
    result.plane_base = *base;
    result.stop_before_address = 0x13148;
    result.eon_initialized = true;
    result.accepted = true;
    return result;
}

} // namespace eon
