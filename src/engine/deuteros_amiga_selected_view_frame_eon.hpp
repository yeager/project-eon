#pragma once

#include "engine/deuteros_amiga_load_view_links_eon.hpp"
#include "engine/deuteros_amiga_main_stage_frame.hpp"
#include "engine/deuteros_amiga_scheduler_view_prefix_eon.hpp"

namespace eon {

// Capture the inputs to an admitted LoadRGB4 service while its source is
// current. Its source may subsequently change. The owner retains one receipt
// per viewport and replaces it on each accepted call for that viewport.
struct DeuterosAmigaViewportPaletteEon {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, sequence = 0;
    std::uint32_t call = 0, viewport = 0, source = 0, library = 0;
    std::array<std::uint16_t, 16> colors{};
    bool original_execution_observed = false;
};

struct DeuterosAmigaLoadRgb4InputsEon {
    std::uint64_t generation = 0, sequence = 0;
    std::uint32_t call = 0, viewport = 0, source = 0, library = 0;
    std::uint16_t count = 0;
    std::int16_t vector = 0;
};

// Retain a receipt only after the corresponding Eon service is accepted.
[[nodiscard]] inline DeuterosAmigaViewportPaletteEon
capture_deuteros_amiga_viewport_palette_eon(const DeuterosAmigaLoadRgb4InputsEon& input,
    const NativeRuntimeMemory& memory) {
    DeuterosAmigaViewportPaletteEon result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    const bool initial = input.call == 0x21310 || input.call == 0x2132a;
    const bool command = input.call == 0x21514 || input.call == 0x2152a;
    const bool fade = input.call == 0x222fc || input.call == 0x22312;
    const auto code = initial ? memory.read_linear_range(0x21300, 0x34)
        : command ? memory.read_linear_range(0x214ee, 0x44)
                  : memory.read_linear_range(0x222e4, 0x38);
    const auto hash = initial ? "903a05dd58300ba4c99c1aa688e046584330fadcb63ea1a90ffd9ad21a42d077"
        : command ? "0d82030ea83934bd3a55f90d01b90d51ea8bbb22081a6301b55ebcc7eb629741"
                  : "a74d754ac058ed8cb9c491ed739a19cffd65094aa831dcd7654516c5934dd46d";
    const auto library = memory.read_linear_range(0x12fec, 4);
    std::uint32_t owned_library = 0;
    if (library) for (auto byte : *library) owned_library = (owned_library << 8U) | byte;
    if (!input.generation || !input.sequence || !input.library || input.library != owned_library
        || input.vector != -0xc0 || input.count != 16
        || !((input.call == 0x21310 && input.viewport == 0x12e12)
            || (input.call == 0x2132a && input.viewport == 0x12f12)
            || (input.call == 0x21514 && input.viewport == 0x12e12)
            || (input.call == 0x2152a && input.viewport == 0x12f12)
            || (input.call == 0x222fc && input.viewport == 0x12e12 && input.source == 0x12ecc)
            || (input.call == 0x22312 && input.viewport == 0x12f12 && input.source == 0x12ecc))
        || (!initial && !command && !fade) || !code || to_hex(sha256(*code)) != hash)
        return reject("Deuteros viewport palette lacks its owned LoadRGB4 caller");
    if (!input.source || (input.source & 1U) || input.source > 0x1000000U - 32U)
        return reject("Deuteros viewport palette source is outside memory");
    const auto source_cell = memory.read_linear_range(0x21266, 4);
    std::uint32_t owned_source = 0;
    if (source_cell) for (auto byte : *source_cell) owned_source = (owned_source << 8U) | byte;
    if (initial && owned_source != input.source)
        return reject("Deuteros viewport palette source differs from the caller");
    const auto bytes = memory.read_linear_range(input.source, 32);
    if (!bytes) return reject("Deuteros viewport palette source is unowned");
    for (std::size_t i = 0; i < result.colors.size(); ++i) {
        const auto color = static_cast<std::uint16_t>((std::uint16_t((*bytes)[i * 2]) << 8U)
            | (*bytes)[i * 2 + 1]);
        if (color & 0xf000U) return reject("Deuteros viewport palette contains a non-RGB4 word");
        result.colors[i] = color;
    }
    result.generation = input.generation;
    result.sequence = input.sequence;
    result.call = input.call;
    result.viewport = input.viewport;
    result.source = input.source;
    result.library = input.library;
    result.accepted = true;
    return result;
}

struct DeuterosAmigaSelectedViewFrameEon {
    bool accepted = false;
    std::string error;
    DeuterosAmigaLoadViewLinksEonResult links;
    std::optional<DeuterosAmigaMainStageFrameSnapshot> frame;
    bool original_execution_observed = false;
};

// An explicit Eon display policy. The owner supplies a receipt only after
// admitting its LoadView return and host beam sample, and the most recent
// accepted palette receipt for the selected viewport. Decode the bitmap
// linked from the View, never the independent drawing-buffer pointer.
[[nodiscard]] inline DeuterosAmigaSelectedViewFrameEon
prepare_deuteros_amiga_selected_view_frame_eon(const DeuterosAmigaSchedulerViewPrefixEon& prefix,
    const DeuterosAmigaLoadViewReceipt& receipt, const DeuterosAmigaViewportPaletteEon& palette,
    std::uint64_t generation, const NativeRuntimeMemory& memory) {
    DeuterosAmigaSelectedViewFrameEon result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!prefix.accepted || prefix.original_execution_observed || prefix.generation != generation
        || receipt.generation != generation || receipt.view != prefix.view
        || receipt.library != prefix.library || receipt.call != prefix.call
        || receipt.return_address != prefix.return_address || receipt.vector != prefix.vector)
        return reject("Deuteros selected View receipt differs from scheduler prefix");
    if (!palette.accepted || palette.original_execution_observed || palette.generation != generation
        || palette.library != prefix.library || palette.viewport != prefix.view + 0x12U
        || !palette.sequence || palette.sequence >= receipt.call_sequence)
        return reject("Deuteros selected View has no preceding viewport palette");
    result.links = validate_deuteros_amiga_load_view_links_eon(receipt, generation, prefix.library, memory);
    if (!result.links.accepted) return reject("Deuteros selected View links were not validated");
    const auto counter = memory.read_linear_range(0x21696, 2);
    if (!counter || ((std::uint16_t((*counter)[0]) << 8U) | (*counter)[1]) != prefix.counter)
        return reject("Deuteros selected View counter changed");
    result.frame = decode_deuteros_amiga_main_stage_frame(memory, result.links.planes[0],
        prefix.counter, palette.colors, receipt.wait_sequence);
    if (!result.frame) return reject("Deuteros selected View bitmap is incomplete");
    result.accepted = true;
    return result;
}

} // namespace eon
