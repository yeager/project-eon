#pragma once

#include "engine/deuteros_amiga_boot_view_links_eon.hpp"

namespace eon {

// Explicit Eon void-service receipts. No Copper, hardware or library memory
// effects are implied by these returns. The caller must own the policy.
struct DeuterosAmigaBootGraphicsReturn {
    std::uint32_t call = 0, return_address = 0, library = 0;
    std::int16_t vector = 0;
};

struct DeuterosAmigaBootSecondViewEonResult {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0;
    std::uint32_t stop_before_address = 0;
    bool original_execution_observed = false;
    NativeRuntimeEffectBatch effects;
};

// Complete only the second caller's stores, after the first View's ordered
// InitRastPort/MakeVPort/MrgCop/LoadView, second InitView/InitVPort/InitBitMap returns.
// The return list is explicit policy input, never a captured observation.
[[nodiscard]] inline DeuterosAmigaBootSecondViewEonResult
prepare_deuteros_amiga_boot_second_view_eon(const DeuterosAmigaBootViewLinksEonResult& first,
    std::uint32_t library, std::span<const DeuterosAmigaBootGraphicsReturn> returns,
    const NativeRuntimeMemory& memory) {
    DeuterosAmigaBootSecondViewEonResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    const auto read = [&memory](std::uint32_t address, std::size_t width) -> std::optional<std::uint32_t> {
        const auto bytes = memory.read_linear_range(address, width);
        if (!bytes) return std::nullopt;
        std::uint32_t value = 0;
        for (const auto byte : *bytes) value = (value << 8U) | byte;
        return value;
    };
    constexpr std::array<std::uint32_t, 7> calls{0x13154, 0x13188, 0x1319a, 0x131a6, 0x131bc, 0x131cc, 0x13202};
    constexpr std::array<std::int16_t, 7> vectors{-0xc6, -0xd8, -0xd2, -0xde, -0x168, -0xcc, -0x186};
    const auto code = memory.read_linear_range(0x13148, 0x68);
    const auto second_code = memory.read_linear_range(0x131b0, 0x116);
    if (!first.accepted || first.original_execution_observed || !first.generation
        || first.view != 0x12e00 || first.viewport != 0x12e12 || first.bitmap != 0x12e3a
        || first.stop_before_address != 0x13154 || !library || read(0x12fec, 4) != library
        || !code || to_hex(sha256(*code)) != "74a8f4b9101270d7d320be7af217968eaf750ec0c2bf6f7a6f9796989b902490"
        || !second_code || to_hex(sha256(*second_code)) != "b5e0362f277445895c590225f52c6e653fc239450efb0d81814287ec1e101d14"
        || returns.size() != calls.size())
        return reject("Deuteros second boot View lacks its caller or graphics capability");
    for (std::size_t i = 0; i < calls.size(); ++i)
        if (returns[i].call != calls[i] || returns[i].return_address != calls[i] + 4
            || returns[i].vector != vectors[i] || returns[i].library != library)
            return reject("Deuteros second boot View graphics returns are unordered or detached");
    if (read(0x12e00, 4) != 0x12e12 || read(0x12e36, 4) != 0x12e62
        || read(0x12e66, 4) != 0x12e3a || read(0x12e3a, 2) != 40
        || read(0x12e3c, 2) != 200 || read(0x12e3f, 1) != 4
        || read(0x12f00, 4) != 0 || read(0x12ff0, 4) != 0)
        return reject("Deuteros second boot View requires the first View and untouched second View");
    NativeRuntimeEffectBatch effects{"deuteros-boot-second-view-" + std::to_string(first.generation), true, {}};
    using W = MemoryTransferElementWidth;
    const auto add = [&effects](std::uint32_t address, W width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    // $13206..$132b0. InitBitMap is the documented geometry policy;
    // all subsequent fields are explicit caller stores.
    add(0x12f00, W::longword, 0x12f12);
    add(0x12f30, W::word, 12);
    add(0x12f3a, W::word, 40);
    add(0x12f3c, W::word, 200);
    add(0x12f3f, W::byte, 4);
    add(0x12f3e, W::byte, 15);
    add(0x12f66, W::longword, 0x12f3a);
    add(0x12f6a, W::word, 0);
    add(0x12f6c, W::word, 0);
    add(0x12f62, W::longword, 0);
    add(0x12f2a, W::word, 320);
    add(0x12f2c, W::word, 200);
    add(0x12f36, W::longword, 0x12f62);
    add(0x12ec6, W::word, 20);
    add(0x12ec8, W::longword, 0x12ecc);
    for (std::uint32_t i = 0; i < 20; ++i) add(0x12ecc + 2U * i, W::word, 0);
    add(0x12f16, W::longword, 0x12ec4);
    add(0x12f32, W::word, 0x4000);
    add(0x12ff0, W::longword, 0x14000);
    for (std::uint32_t i = 0; i < 4; ++i) add(0x12f42 + 4U * i, W::longword, 0x14000 + 8000U * i);
    result.accepted = true;
    result.generation = first.generation;
    result.stop_before_address = 0x132b4;
    result.effects = std::move(effects);
    return result;
}

} // namespace eon
