#include "engine/millennium_dos_video_driver_eon_compatibility.hpp"

#include <stdexcept>

namespace eon {

MillenniumDosVideoDriverEonCompatibilityService::
MillenniumDosVideoDriverEonCompatibilityService(
    const std::span<const std::uint8_t> driver_bytes,
    const MillenniumDosVideoProfilePreference preference,
    const bool explicit_preference, const std::uint16_t load_segment) {
    const auto kind = preference == MillenniumDosVideoProfilePreference::ega640
        ? MillenniumDosVideoDriverKind::ega640 : MillenniumDosVideoDriverKind::mcga;
    if (!explicit_preference && preference != MillenniumDosVideoProfilePreference::mcga)
        throw std::runtime_error("Only MCGA may use the Eon portable default provenance");
    const auto profile = parse_millennium_dos_video_driver(driver_bytes, kind);
    if (load_segment == 0 || profile.kind != kind || profile.byte_size != driver_bytes.size())
        throw std::runtime_error("Eon video profile does not match the admitted driver leaf");

    checkpoint_.provenance = explicit_preference
        ? MillenniumDosVideoDriverEonProvenance::eon_explicit_profile_preference
        : MillenniumDosVideoDriverEonProvenance::eon_portable_default_mcga;
    checkpoint_.driver_kind = kind;
    checkpoint_.load_segment = load_segment;
    checkpoint_.admitted_byte_count = driver_bytes.size();
    checkpoint_.vector_segment = load_segment;
    checkpoint_.exact_leaf_hash_admitted = true;
    checkpoint_.driver_bytes_loaded = true;
    checkpoint_.eon_owned_vector_installed = true;
    checkpoint_.mill_com_selector_observed = false;
    checkpoint_.dos_setvect_observed = false;
    // The verified function-zero profile identifies which legacy mode its
    // leaf targets. Keep that as an Eon renderer request; the guest has not
    // reached this handler and no BIOS register result is inferred here.
    checkpoint_.video_mode_request.mode = profile.function_zero_video_mode;
    switch (profile.function_zero_video_mode) {
    case 0x13:
        checkpoint_.video_mode_request.width = 320;
        checkpoint_.video_mode_request.height = 200;
        break;
    case 0x0e:
        checkpoint_.video_mode_request.width = 640;
        checkpoint_.video_mode_request.height = 200;
        break;
    default:
        throw std::runtime_error("Unsupported Eon Millennium DOS video mode profile");
    }
    checkpoint_.video_mode_request.eon_provenance = true;
    checkpoint_.video_mode_request.sdl_applied = false;

    effects_.reserve(driver_bytes.size() + 4U);
    for (std::size_t i = 0; i < driver_bytes.size(); ++i) {
        effects_.push_back({load_segment, static_cast<std::uint16_t>(i), driver_bytes[i]});
    }
    // Eon installs only the pointer to this admitted leaf. The driver has not
    // been invoked and its INT 91h service results remain an explicit boundary.
    constexpr std::uint16_t ivt_entry = 0x91U * 4U;
    effects_.push_back({0, ivt_entry, 0});
    effects_.push_back({0, static_cast<std::uint16_t>(ivt_entry + 1U), 0});
    effects_.push_back({0, static_cast<std::uint16_t>(ivt_entry + 2U),
        static_cast<std::uint8_t>(load_segment & 0xffU)});
    effects_.push_back({0, static_cast<std::uint16_t>(ivt_entry + 3U),
        static_cast<std::uint8_t>(load_segment >> 8U)});
}

} // namespace eon
