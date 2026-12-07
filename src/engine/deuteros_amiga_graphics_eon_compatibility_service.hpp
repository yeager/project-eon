#pragma once

#include "data/deuteros_amiga_title_stage.hpp"
#include "engine/native_runtime_memory.hpp"

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace eon {

enum class DeuterosAmigaGraphicsEonProvenance : std::uint8_t {
    eon_native_graphics_library_subset,
};

enum class DeuterosAmigaGraphicsEonState : std::uint8_t {
    stopped_before_custom_chip_boundary,
};

struct DeuterosAmigaGraphicsEonCheckpoint {
    std::uint64_t generation = 0;
    DeuterosAmigaGraphicsEonProvenance provenance =
        DeuterosAmigaGraphicsEonProvenance::eon_native_graphics_library_subset;
    DeuterosAmigaGraphicsEonState state =
        DeuterosAmigaGraphicsEonState::stopped_before_custom_chip_boundary;
    std::uint32_t library_token = 0;
    std::uint32_t display_base = 0;
    std::uint32_t display_byte_count = 0x7d00;
    std::uint32_t allocation_base = 0;
    std::uint32_t allocation_byte_count = 0x8000;
    std::uint32_t stop_before_address = 0x40498;
    bool title_plane_layout_established = false;
    bool observation_api_mutated = false;
};

// Eon's explicitly owned semantic subset for this title's first
// graphics.library request. It prepares an opaque library token and a
// bounded 24-bit display range, then applies only the hash-locked title
// result store, local palette copy and clear. It does not execute 68k code,
// create observed OpenLibrary records, interpret custom-chip registers, or
// claim a display-plane format.
class DeuterosAmigaGraphicsEonCompatibilityService {
public:
    static constexpr std::string_view open_library_caller_sha256 =
        "42c96aa502e36711ed274b9ddf4d2d1de53abfebb4ebdf88fa99346d2b03e30b";
    static constexpr std::string_view local_setup_caller_sha256 =
        "d6b37bc6431a1fe9145ae9403a5165028ccfd856a6529d1752f824b166807223";
    static constexpr std::string_view palette_source_sha256 =
        "5903a1c83619d7667c04ac1f3c923dfaa3a1ce0d090d6fd95109616a9b506a55";
    static constexpr std::string_view clear_loop_sha256 =
        "9b02afb723e201cacb93d18d87613dee0f56369707867989209a41d9430ec5f3";

    DeuterosAmigaGraphicsEonCompatibilityService(
        std::uint64_t generation,
        const DeuterosAmigaTitleGraphicsSetupProfile& setup,
        const DeuterosAmigaTitleDisplayClearProfile& clear,
        const NativeRuntimeMemory& memory);

    [[nodiscard]] const DeuterosAmigaGraphicsEonCheckpoint& checkpoint() const noexcept {
        return checkpoint_;
    }
    [[nodiscard]] const NativeRuntimeEffectBatch& effects() const noexcept {
        return effects_;
    }

private:
    DeuterosAmigaGraphicsEonCheckpoint checkpoint_;
    NativeRuntimeEffectBatch effects_;
};

} // namespace eon
