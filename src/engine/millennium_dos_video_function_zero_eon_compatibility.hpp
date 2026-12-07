#pragma once

#include "engine/millennium_dos_video_driver_eon_compatibility.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

namespace eon {

enum class MillenniumDosVideoFunctionZeroEonCallKind : std::uint8_t {
    cached_mode_query,
    set_mode,
    verify_mode_query,
};

enum class MillenniumDosVideoFunctionZeroEonOutcome : std::uint8_t {
    mode_match,
    mode_mismatch,
};

struct MillenniumDosVideoFunctionZeroEonCall {
    MillenniumDosVideoFunctionZeroEonCallKind kind{};
    std::uint16_t instruction_address = 0;
    std::uint16_t input_ax = 0;
    std::uint16_t input_ax_known_mask = 0;
    bool will_execute = true;
    std::optional<std::uint8_t> result_al;
    constexpr bool operator==(const MillenniumDosVideoFunctionZeroEonCall&) const = default;
};

struct MillenniumDosVideoFunctionZeroEonCacheWrite {
    std::uint16_t segment = 0;
    std::uint16_t offset = 0;
    std::uint8_t value = 0;
    constexpr bool operator==(const MillenniumDosVideoFunctionZeroEonCacheWrite&) const = default;
};

// Created by a future SDL display-mode integration only after it has queried
// the current mode and attempted the requested target. The function-zero
// service may evaluate this value but cannot manufacture it from startup
// defaults or from original BIOS observations.
struct MillenniumDosVideoFunctionZeroEonBackendResult {
    std::uint8_t mode_before = 0;
    std::uint8_t mode_after = 0;
    bool set_mode_accepted = false;
    // This is true only when the mode request was applied to an SDL
    // presentation target. A virtual BIOS mode transition alone is false.
    bool sdl_renderer_applied = false;
    constexpr bool operator==(const MillenniumDosVideoFunctionZeroEonBackendResult&) const = default;
};

struct MillenniumDosVideoFunctionZeroEonCheckpoint {
    std::uint64_t generation = 0;
    MillenniumDosVideoDriverEonProvenance provenance =
        MillenniumDosVideoDriverEonProvenance::eon_portable_default_mcga;
    MillenniumDosVideoDriverKind driver_kind = MillenniumDosVideoDriverKind::mcga;
    std::uint16_t driver_segment = 0;
    std::optional<std::uint8_t> initial_mode;
    std::uint8_t requested_mode = 0;
    std::optional<std::uint8_t> effective_mode;
    std::uint8_t initial_cached_mode_value = 0;
    bool cached_mode_query_required = false;
    std::optional<MillenniumDosVideoFunctionZeroEonBackendResult> backend_result;
    std::size_t completed_call_count = 0;
    std::array<MillenniumDosVideoFunctionZeroEonCall, 3> calls{};
    std::optional<MillenniumDosVideoFunctionZeroEonOutcome> outcome;
    std::optional<MillenniumDosVideoFunctionZeroEonCacheWrite> cached_mode_write;
    bool mode_set_applied = false;
    bool display_backend_applied = false;
    bool original_bios_observed = false;
};

// Eon's own bounded INT 10h function-zero compatibility policy. The three
// records below describe Eon operations at call sites found in the selected
// exact English driver; they are not BIOS observations or hardware effects.
class MillenniumDosVideoFunctionZeroEonCompatibilityService {
public:
    MillenniumDosVideoFunctionZeroEonCompatibilityService(
        std::span<const std::uint8_t> english_driver,
        MillenniumDosVideoDriverEonProvenance provenance,
        MillenniumDosVideoDriverKind driver_kind, std::uint64_t generation,
        std::uint16_t driver_segment,
        std::optional<MillenniumDosVideoFunctionZeroEonBackendResult> backend_result = std::nullopt);

    [[nodiscard]] const MillenniumDosVideoFunctionZeroEonCheckpoint& checkpoint() const {
        return checkpoint_;
    }

private:
    MillenniumDosVideoFunctionZeroEonCheckpoint checkpoint_;
};

} // namespace eon
