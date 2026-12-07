#pragma once

#include "data/millennium_dos_video_driver.hpp"
#include "launcher.hpp"

#include <cstdint>
#include <span>
#include <vector>

namespace eon {

enum class MillenniumDosVideoDriverEonProvenance : std::uint8_t {
    eon_portable_default_mcga,
    eon_explicit_profile_preference,
};

struct MillenniumDosVideoDriverEonMemoryEffect {
    std::uint16_t segment = 0;
    std::uint16_t offset = 0;
    std::uint8_t value = 0;
};

// Eon's renderer target policy derived from the exact selected driver leaf.
// This is an Eon request, not an observation of an INT 10h call or BIOS result.
struct MillenniumDosVideoDriverEonVideoModeRequest {
    std::uint8_t mode = 0;
    std::uint16_t width = 0;
    std::uint16_t height = 0;
    bool eon_provenance = true;
    bool sdl_applied = false;
};

struct MillenniumDosVideoDriverEonCheckpoint {
    MillenniumDosVideoDriverEonProvenance provenance =
        MillenniumDosVideoDriverEonProvenance::eon_portable_default_mcga;
    MillenniumDosVideoDriverKind driver_kind = MillenniumDosVideoDriverKind::mcga;
    std::uint16_t load_segment = 0;
    std::size_t admitted_byte_count = 0;
    std::uint8_t interrupt_number = 0x91;
    std::uint16_t vector_offset = 0;
    std::uint16_t vector_segment = 0;
    bool exact_leaf_hash_admitted = false;
    bool driver_bytes_loaded = false;
    bool eon_owned_vector_installed = false;
    bool mill_com_selector_observed = false;
    bool dos_setvect_observed = false;
    MillenniumDosVideoDriverEonVideoModeRequest video_mode_request{};
};

// Eon-owned, hash-bound driver residency and IVT setup. It does not represent
// MILL.COM selector execution, DOS file services, or an observed SetVect.
class MillenniumDosVideoDriverEonCompatibilityService {
public:
    MillenniumDosVideoDriverEonCompatibilityService(
        std::span<const std::uint8_t> driver_bytes,
        MillenniumDosVideoProfilePreference preference, bool explicit_preference,
        std::uint16_t load_segment);

    [[nodiscard]] const MillenniumDosVideoDriverEonCheckpoint& checkpoint() const {
        return checkpoint_;
    }
    [[nodiscard]] const std::vector<MillenniumDosVideoDriverEonMemoryEffect>& effects() const {
        return effects_;
    }

private:
    MillenniumDosVideoDriverEonCheckpoint checkpoint_;
    std::vector<MillenniumDosVideoDriverEonMemoryEffect> effects_;
};

} // namespace eon
