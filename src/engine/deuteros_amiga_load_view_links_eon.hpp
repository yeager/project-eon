#pragma once

#include "data/sha256.hpp"
#include "engine/native_runtime_memory.hpp"

namespace eon {

// A caller-provided, already admitted LoadView return and following beam wait.
// This receipt is not a hardware capture. The owner must supply it only after
// accepting the corresponding session transition.
struct DeuterosAmigaLoadViewReceipt {
    std::uint64_t generation = 0, call_sequence = 0, wait_sequence = 0;
    std::uint32_t call = 0, return_address = 0, view = 0, library = 0;
    std::int16_t vector = 0;
    std::uint32_t wait_instruction = 0, wait_register = 0;
    std::uint8_t wait_value = 0;
};

struct DeuterosAmigaLoadViewLinksEonResult {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, wait_sequence = 0;
    std::uint32_t view = 0, viewport = 0, raster_info = 0, bitmap = 0;
    std::array<std::uint32_t, 4> planes{};
    bool original_execution_observed = false;
};

// Validate the owned link graph selected by the real caller. A View contains
// its ViewPort inline at +$12; the VP points to RasInfo, which points to the
// BitMap. No pixels are copied or published, and no library is emulated.
[[nodiscard]] inline DeuterosAmigaLoadViewLinksEonResult
validate_deuteros_amiga_load_view_links_eon(const DeuterosAmigaLoadViewReceipt& receipt,
    std::uint64_t generation, std::uint32_t library, const NativeRuntimeMemory& memory) {
    DeuterosAmigaLoadViewLinksEonResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    const auto read = [&memory](std::uint32_t address, std::size_t width) -> std::optional<std::uint32_t> {
        const auto bytes = memory.read_linear_range(address, width);
        if (!bytes) return std::nullopt;
        std::uint32_t value = 0;
        for (const auto byte : *bytes) value = (value << 8U) | byte;
        return value;
    };
    const auto matches = [&memory](std::uint32_t address, std::size_t size, std::string_view hash) {
        const auto bytes = memory.read_linear_range(address, size);
        return bytes && to_hex(sha256(*bytes)) == hash;
    };
    if (!generation || receipt.generation != generation || !library || receipt.library != library
        || read(0x12fec, 4) != library || !receipt.call_sequence
        || receipt.wait_sequence <= receipt.call_sequence || receipt.call != 0x216ee
        || receipt.return_address != 0x216f2 || receipt.vector != -0xde
        || receipt.wait_instruction != 0x216f2 || receipt.wait_register != 0xdff01f
        || !(receipt.wait_value & 0x20U)
        || (receipt.view != 0x12e00 && receipt.view != 0x12f00)
        || !matches(0x216d0, 34, "7c319ba8ad1cc091e22888583653e0edb3657dd007626b4590ca3f000b550585")
        || !matches(0x216f2, 12, "3ee8aeaeb214bfb7cf210c7575043595d87340370ea8f85eda94eb51d53961a7"))
        return reject("Deuteros LoadView receipt or caller is detached");
    const auto viewport = receipt.view + 0x12U;
    const auto counter = read(0x21696, 2);
    if (!counter || receipt.view != ((*counter & 1U) ? 0x12f00U : 0x12e00U)
        || read(receipt.view, 4) != viewport
        || read(viewport + 0x18U, 2) != 320 || read(viewport + 0x1aU, 2) != 200)
        return reject("Deuteros LoadView viewport geometry is unowned");
    const auto raster = read(viewport + 0x24U, 4);
    if (!raster || *raster != receipt.view + 0x62U)
        return reject("Deuteros LoadView raster link is unowned");
    const auto bitmap = read(*raster + 4U, 4);
    if (!bitmap || *bitmap != receipt.view + 0x3aU
        || read(*bitmap, 2) != 40 || read(*bitmap + 2U, 2) != 200
        || read(*bitmap + 5U, 1) != 4)
        return reject("Deuteros LoadView bitmap link or geometry is unowned");
    // The bitmap's plane pointers are stores made by the boot caller. The
    // title can subsequently replace $12ff4; that cell is not a live alias
    // for the previously stored pointer in the bitmap header.
    const auto base = read(*bitmap + 8U, 4);
    if (!base || !*base || (*base & 1U) || *base > 0x1000000U - 32000U)
        return reject("Deuteros LoadView plane base is unowned");
    for (std::uint32_t i = 0; i < 4; ++i) {
        const auto plane = read(*bitmap + 8U + i * 4U, 4);
        if (!plane || *plane != *base + i * 8000U)
            return reject("Deuteros LoadView plane link differs from its owned buffer");
        result.planes[i] = *plane;
    }
    result.generation = generation;
    result.wait_sequence = receipt.wait_sequence;
    result.view = receipt.view;
    result.viewport = viewport;
    result.raster_info = *raster;
    result.bitmap = *bitmap;
    result.accepted = true;
    return result;
}

} // namespace eon
