#include "engine/millennium_dos_video_function_six_ega_address_session.hpp"

#include "data/sha256.hpp"

#include <stdexcept>

namespace eon {

MillenniumDosVideoFunctionSixEgaAddressSession::
MillenniumDosVideoFunctionSixEgaAddressSession(
    const std::span<const std::uint8_t> english_ega_driver)
    : driver_(parse_millennium_dos_video_driver(
        english_ega_driver, MillenniumDosVideoDriverKind::ega640)) {
    constexpr std::size_t helper_offset = 0x027a;
    constexpr std::size_t helper_size = 0x21;
    if (driver_.function_six_address != 0x08a6
        || helper_offset > english_ega_driver.size()
        || english_ega_driver.size() - helper_offset < helper_size
        || to_hex(sha256(english_ega_driver.subspan(helper_offset, helper_size)))
            != "cceae5cb879902fae6770a871673219767fafc8a97294f6119a80c70a7f01756") {
        throw std::runtime_error("Unsupported English EGA640 function-six address helper");
    }
}

MillenniumDosVideoFunctionSixEgaAddressOutcome
MillenniumDosVideoFunctionSixEgaAddressSession::evaluate(
    const std::uint16_t ax, const std::uint16_t di) const noexcept {
    // Instruction order from $027a through RET $029a. All shifts/adds wrap
    // at 16 bits, as on the original 8086.
    auto final_ax = di;
    auto final_di = ax;
    auto final_cl = static_cast<std::uint8_t>(ax);
    final_ax = static_cast<std::uint16_t>(final_ax >> 1U);
    final_ax = static_cast<std::uint16_t>(final_ax >> 1U);
    final_di = static_cast<std::uint16_t>(final_di << 1U);
    final_di = static_cast<std::uint16_t>(final_di << 1U);
    final_di = static_cast<std::uint16_t>(final_di << 1U);
    final_di = static_cast<std::uint16_t>(final_di << 1U);
    final_ax = static_cast<std::uint16_t>(final_ax + final_di);
    final_di = static_cast<std::uint16_t>(final_di << 1U);
    final_di = static_cast<std::uint16_t>(final_di << 1U);
    final_di = static_cast<std::uint16_t>(final_di + final_ax);
    final_cl = static_cast<std::uint8_t>(~final_cl);
    final_cl = static_cast<std::uint8_t>(final_cl & 0x03U);
    final_cl = static_cast<std::uint8_t>(final_cl << 1U);
    final_ax = static_cast<std::uint16_t>((final_ax & 0x00ffU) | 0x0300U);
    return {ax, di, final_ax, final_di, final_cl, 0x03};
}

} // namespace eon
