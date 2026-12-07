#pragma once

#include "data/millennium_dos_video_driver.hpp"

#include <cstdint>
#include <span>

namespace eon {

struct MillenniumDosVideoFunctionSixEgaAddressOutcome {
    std::uint16_t initial_ax = 0;
    std::uint16_t initial_di = 0;
    std::uint16_t final_ax = 0;
    std::uint16_t final_di = 0;
    std::uint8_t final_cl = 0;
    std::uint8_t final_ah = 0;
    constexpr bool operator==(const MillenniumDosVideoFunctionSixEgaAddressOutcome&) const = default;
};

// Replays only the hash-bound register arithmetic in EGA640 helper $027a.
// The inputs are an explicit register snapshot; no descriptor, memory, or VGA
// state is read or changed by this helper model.
class MillenniumDosVideoFunctionSixEgaAddressSession final {
public:
    explicit MillenniumDosVideoFunctionSixEgaAddressSession(
        std::span<const std::uint8_t> english_ega_driver);

    [[nodiscard]] MillenniumDosVideoFunctionSixEgaAddressOutcome evaluate(
        std::uint16_t ax, std::uint16_t di) const noexcept;

private:
    MillenniumDosVideoDriverProfile driver_;
};

} // namespace eon
