#pragma once

#include "engine/deuteros_amiga_boot_init_bitmap_eon.hpp"

namespace eon {

struct DeuterosAmigaBootViewLinksEonResult {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0;
    std::uint32_t view = 0, viewport = 0, raster_info = 0, bitmap = 0;
    std::uint32_t stop_before_address = 0;
    bool original_execution_observed = false;
    NativeRuntimeEffectBatch effects;
};

// First View only. The original caller performs these stores after InitBitMap
// and before MakeVPort. No MakeVPort/MakeScreen/LoadView effects are inferred.
[[nodiscard]] inline DeuterosAmigaBootViewLinksEonResult
initialize_deuteros_amiga_boot_view_links_eon(
    const DeuterosAmigaBootInitBitMapEonResult& bitmap, NativeRuntimeMemory& memory) {
    DeuterosAmigaBootViewLinksEonResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    const auto code = memory.read_linear_range(0x130a2, 0xa6);
    const auto ptr = memory.read_linear_range(0x12ff4, 4);
    const auto header = memory.read_linear_range(0x12e3a, 24);
    if (!bitmap.accepted || !bitmap.eon_initialized || bitmap.original_execution_observed
        || !bitmap.generation || bitmap.bitmap != 0x12e3a
        || bitmap.stop_before_address != 0x13148 || !code
        || to_hex(sha256(*code)) != "b61b125157075c9de084a8a42a23d1c8839b71c4c663bf9883e4895a0bb82b14"
        || !ptr || !header || (bitmap.plane_base != 0xab00 && bitmap.plane_base != 0x8ab00))
        return reject("Deuteros boot View lacks the owned bitmap or caller");
    const auto long_at = [](const std::vector<std::uint8_t>& bytes, std::size_t offset) {
        std::uint32_t value = 0;
        for (std::size_t i = 0; i < 4; ++i) value = (value << 8U) | bytes[offset + i];
        return value;
    };
    if (long_at(*ptr, 0) != bitmap.plane_base || (*header)[0] != 0 || (*header)[1] != 40
        || (*header)[2] != 0 || (*header)[3] != 200 || (*header)[5] != 4)
        return reject("Deuteros boot View bitmap geometry differs");
    for (std::uint32_t i = 0; i < 4; ++i)
        if (long_at(*header, 8U + i * 4U) != bitmap.plane_base + i * 8000U)
            return reject("Deuteros boot View bitmap plane differs");
    NativeRuntimeEffectBatch effects{"deuteros-boot-view-links-" + std::to_string(bitmap.generation), true, {}};
    using W = MemoryTransferElementWidth;
    const auto add = [&effects](std::uint32_t address, W width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x12e00, W::longword, 0x12e12);
    add(0x12e30, W::word, 12);
    add(0x12e3e, W::byte, 15);
    add(0x12e66, W::longword, 0x12e3a);
    add(0x12e6a, W::word, 0);
    add(0x12e6c, W::word, 0);
    add(0x12e62, W::longword, 0);
    add(0x12e2a, W::word, 320);
    add(0x12e2c, W::word, 200);
    add(0x12e36, W::longword, 0x12e62);
    add(0x12ec6, W::word, 20);
    add(0x12ec8, W::longword, 0x12ecc);
    for (std::uint32_t i = 0; i < 20; ++i) add(0x12eccU + 2U * i, W::word, 0);
    add(0x12e16, W::longword, 0x12ec4);
    add(0x12e32, W::word, 0x4000);
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.accepted = true;
    result.generation = bitmap.generation;
    result.view = 0x12e00;
    result.viewport = 0x12e12;
    result.raster_info = 0x12e62;
    result.bitmap = 0x12e3a;
    result.stop_before_address = 0x13154;
    result.effects = std::move(effects);
    return result;
}

} // namespace eon
