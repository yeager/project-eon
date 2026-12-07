#pragma once

#include <cstdint>
#include <span>
#include <string>

namespace eon {

enum class MillenniumDosTitleInt15EonProvenance : std::uint8_t {
    eon_absent_cassette_policy,
};

struct MillenniumDosTitleInt15EonNoCassetteResult {
    MillenniumDosTitleInt15EonProvenance provenance =
        MillenniumDosTitleInt15EonProvenance::eon_absent_cassette_policy;
    bool accepted = false;
    std::string error;
    std::uint16_t first_request_ax = 0x011b;
    std::uint16_t first_request_bx = 0;
    std::uint16_t first_result_ax = 0;
    std::uint16_t first_result_ax_known_mask = 0;
    std::uint16_t first_result_flags_value = 0;
    std::uint16_t first_result_flags_known_mask = 0;
    std::uint16_t second_request_ax = 0x011c;
    std::uint16_t second_request_bx = 0;
    std::uint16_t second_result_ax = 0;
    std::uint16_t second_result_ax_known_mask = 0;
    std::uint16_t second_result_flags_value = 0;
    std::uint16_t second_result_flags_known_mask = 0;
    std::uint16_t eon_result_bx = 0;
    std::uint16_t eon_result_bx_known_mask = 0;
    std::uint16_t returned_ip = 0;
    std::uint16_t stop_before_call = 0;
    bool first_carry = false;
    bool second_carry = false;
    bool bx_preserved_by_eon_policy = false;
    bool other_bios_outputs_unknown = true;
};

// Eon's explicit no-cassette compatibility choice for the two exact title
// requests. This does not claim that a historical BIOS returned these values.
class MillenniumDosTitleInt15EonNoCassetteService final {
public:
    [[nodiscard]] MillenniumDosTitleInt15EonNoCassetteResult execute(
        std::span<const std::uint8_t> exact_title) const;
};

} // namespace eon
