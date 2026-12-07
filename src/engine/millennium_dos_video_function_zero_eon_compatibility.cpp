#include "engine/millennium_dos_video_function_zero_eon_compatibility.hpp"

#include "data/millennium_dos_video_driver.hpp"

#include <stdexcept>

namespace eon {

MillenniumDosVideoFunctionZeroEonCompatibilityService::
MillenniumDosVideoFunctionZeroEonCompatibilityService(
    const std::span<const std::uint8_t> english_driver,
    const MillenniumDosVideoDriverEonProvenance provenance,
    const MillenniumDosVideoDriverKind kind, const std::uint64_t generation,
    const std::uint16_t driver_segment,
    const std::optional<MillenniumDosVideoFunctionZeroEonBackendResult> backend_result) {
    if (generation == 0 || driver_segment == 0) {
        throw std::runtime_error("Millennium Eon function-zero requires a live generation and driver segment");
    }
    if (provenance != MillenniumDosVideoDriverEonProvenance::eon_portable_default_mcga
        && provenance != MillenniumDosVideoDriverEonProvenance::eon_explicit_profile_preference) {
        throw std::runtime_error("Unsupported Millennium Eon function-zero provenance");
    }
    if (provenance == MillenniumDosVideoDriverEonProvenance::eon_portable_default_mcga
        && kind != MillenniumDosVideoDriverKind::mcga) {
        throw std::runtime_error("Only MCGA has default Millennium Eon function-zero provenance");
    }
    const auto profile = parse_millennium_dos_video_driver(english_driver, kind);
    if (profile.function_zero_address == 0
        || profile.function_zero_cached_mode_query_interrupt_site != profile.function_zero_address + 0x0e
        || profile.function_zero_set_mode_interrupt_site != profile.function_zero_address + 0x16
        || profile.function_zero_verify_mode_interrupt_site != profile.function_zero_address + 0x1a
        || profile.function_zero_cached_mode_store_instruction != profile.function_zero_address + 0x10
        || profile.function_zero_video_mode == 0) {
        throw std::runtime_error("Unsupported hash-bound Millennium function-zero call profile");
    }
    if (profile.function_zero_cached_mode_address >= english_driver.size()) {
        throw std::runtime_error("Millennium function-zero cache byte is outside the driver leaf");
    }
    const auto cached_mode = english_driver[profile.function_zero_cached_mode_address];
    const bool cached_mode_query_required =
        cached_mode == profile.function_zero_cached_mode_unknown_sentinel;

    checkpoint_.generation = generation;
    checkpoint_.provenance = provenance;
    checkpoint_.driver_kind = kind;
    checkpoint_.driver_segment = driver_segment;
    checkpoint_.requested_mode = profile.function_zero_video_mode;
    checkpoint_.initial_cached_mode_value = cached_mode;
    checkpoint_.cached_mode_query_required = cached_mode_query_required;
    checkpoint_.backend_result = backend_result;
    checkpoint_.completed_call_count = backend_result
        ? static_cast<std::size_t>(cached_mode_query_required ? 3 : 2) : 0;
    checkpoint_.mode_set_applied = backend_result && backend_result->set_mode_accepted;
    checkpoint_.display_backend_applied = backend_result && backend_result->sdl_renderer_applied;
    checkpoint_.original_bios_observed = false;
    if (backend_result) {
        if (backend_result->set_mode_accepted
            && backend_result->mode_after != profile.function_zero_video_mode) {
            throw std::runtime_error("Accepted Eon DOS video mode did not reach the requested mode");
        }
        checkpoint_.initial_mode = backend_result->mode_before;
        checkpoint_.effective_mode = backend_result->mode_after;
        if (cached_mode_query_required) {
            checkpoint_.cached_mode_write = MillenniumDosVideoFunctionZeroEonCacheWrite{
                driver_segment, profile.function_zero_cached_mode_address,
                backend_result->mode_before};
        }
    }
    checkpoint_.calls = {{
        {MillenniumDosVideoFunctionZeroEonCallKind::cached_mode_query,
            profile.function_zero_cached_mode_query_interrupt_site,
            0x0f00, 0xff00, cached_mode_query_required,
            backend_result && cached_mode_query_required
                ? std::optional<std::uint8_t>{backend_result->mode_before}
                : std::nullopt},
        {MillenniumDosVideoFunctionZeroEonCallKind::set_mode,
            profile.function_zero_set_mode_interrupt_site,
            profile.function_zero_video_mode, 0xffff, true,
            backend_result ? std::optional<std::uint8_t>{
                backend_result->set_mode_accepted
                    ? profile.function_zero_video_mode : backend_result->mode_before}
                : std::nullopt},
        {MillenniumDosVideoFunctionZeroEonCallKind::verify_mode_query,
            profile.function_zero_verify_mode_interrupt_site,
            backend_result
                ? static_cast<std::uint16_t>(0x0f00U | (backend_result->set_mode_accepted
                    ? profile.function_zero_video_mode : backend_result->mode_before))
                : static_cast<std::uint16_t>(0x0f00),
            backend_result ? static_cast<std::uint16_t>(0xffff)
                : static_cast<std::uint16_t>(0xff00),
            true,
            backend_result ? std::optional<std::uint8_t>{backend_result->mode_after}
                : std::nullopt},
    }};
    if (backend_result) {
        checkpoint_.outcome = checkpoint_.effective_mode == checkpoint_.requested_mode
            ? MillenniumDosVideoFunctionZeroEonOutcome::mode_match
            : MillenniumDosVideoFunctionZeroEonOutcome::mode_mismatch;
    }
}

} // namespace eon
