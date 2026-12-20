#pragma once

#include "data/millennium_dos_text_driver.hpp"

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace eon {

struct MillenniumDosInt93InstallationObservation {
    std::string loaded_driver_sha256;
    std::uint16_t loaded_driver_segment = 0;
    std::uint16_t vector_segment = 0;
    std::uint16_t vector_offset = 0;
};

struct MillenniumDosInt93CallObservation {
    std::uint64_t sequence = 0;
    std::uint16_t handler_segment = 0;
    std::uint16_t handler_offset = 0;
    std::uint8_t ah = 0;
    std::uint8_t al = 0;
    std::uint16_t dx = 0;
    // AH=7 reads CS:[0020]; AH=8/9 read CS:[0022].
    std::uint16_t current_cursor_word = 0;
    std::uint16_t saved_page_word = 0;
};

struct MillenniumDosInt93TextWrite {
    std::uint16_t segment = 0;
    std::uint16_t offset = 0;
    std::uint8_t width_bytes = 0;
    std::uint16_t value = 0;
    constexpr bool operator==(const MillenniumDosInt93TextWrite&) const = default;
};

struct MillenniumDosInt93TextOutcome {
    std::uint64_t sequence = 0;
    std::uint16_t handler_offset = 0;
    // The handler's near RET reaches the dispatcher's cleanup at this offset.
    std::uint16_t dispatcher_cleanup_offset = 0x001b;
    std::vector<MillenniumDosInt93TextWrite> writes;
};

struct MillenniumDosInt93EgaDrawObservation {
    std::uint64_t sequence = 0;
    std::uint16_t handler_segment = 0;
    std::uint16_t handler_offset = 0;
    std::uint8_t ah = 0;
    std::uint8_t al = 0;
    std::uint16_t cursor_word = 0;
    std::array<std::uint16_t, 4> foreground_plane_words{};
    std::array<std::uint16_t, 4> background_plane_words{};
    // AH=2 reads A000 through the EGA read-map selection forced to plane 0.
    std::array<std::uint16_t, 8> read_plane0_words{};
    std::uint8_t graphics_controller_mode = 0;
    std::uint8_t graphics_controller_enable_set_reset = 0;
    std::uint8_t graphics_controller_data_rotate = 0;
    std::uint8_t graphics_controller_bit_mask = 0xff;
    // Optional rows read from owned DOS memory when the glyph extends
    // beyond the loaded driver image.
    std::optional<std::array<std::uint16_t, 8>> owned_glyph_words;
};

struct MillenniumDosInt93EgaPlaneWrite {
    std::uint8_t plane = 0;
    std::uint16_t offset = 0;
    std::uint16_t value = 0;
    constexpr bool operator==(const MillenniumDosInt93EgaPlaneWrite&) const = default;
};

struct MillenniumDosInt93EgaPortWrite {
    std::uint16_t port = 0;
    std::uint8_t value = 0;
    constexpr bool operator==(const MillenniumDosInt93EgaPortWrite&) const = default;
};

struct MillenniumDosInt93EgaDrawOutcome {
    std::uint64_t sequence = 0;
    std::uint16_t glyph_offset = 0;
    std::uint16_t cursor_before = 0;
    std::uint16_t cursor_after = 0;
    bool control_character_skipped = false;
    bool eon_typed_device_inputs = true;
    bool original_dos_observed = false;
    bool rendered_output_claimed = false;
    std::vector<MillenniumDosInt93TextWrite> driver_writes;
    std::vector<MillenniumDosInt93EgaPlaneWrite> plane_writes;
    std::vector<MillenniumDosInt93EgaPortWrite> port_writes;
};

// Standalone execution model for hash-identified AH=0/3/4/5/6/7/8/9 handler bodies.
// The constructor requires an observed loaded identity and INT 93h vector;
// it does not infer that the game reached or installed either one.
class MillenniumDosInt93TextSession {
public:
    MillenniumDosInt93TextSession(
        std::span<const std::uint8_t> driver,
        MillenniumDosTextDriverKind kind,
        MillenniumDosInt93InstallationObservation installation);

    [[nodiscard]] const MillenniumDosTextDriverProfile& profile() const { return profile_; }
    [[nodiscard]] MillenniumDosInt93TextOutcome observe_call(
        const MillenniumDosInt93CallObservation& observation);
    [[nodiscard]] MillenniumDosInt93EgaDrawOutcome observe_ega_draw(
        const MillenniumDosInt93EgaDrawObservation& observation);

private:
    MillenniumDosTextDriverProfile profile_;
    std::vector<std::uint8_t> driver_bytes_;
    std::uint16_t driver_segment_ = 0;
    std::uint64_t last_sequence_ = 0;
};

} // namespace eon
