#pragma once

#include "data/millennium_dos_video_driver.hpp"

#include <cstdint>
#include <optional>
#include <span>

namespace eon {

struct MillenniumDosVideoFunctionSixEgaByteRead {
    std::uint64_t sequence = 0;
    std::uint16_t instruction_address = 0;
    std::uint16_t es = 0;
    std::uint16_t offset = 0;
    std::uint8_t value = 0;
    constexpr bool operator==(const MillenniumDosVideoFunctionSixEgaByteRead&) const = default;
};

struct MillenniumDosVideoFunctionSixEgaFlagsPush {
    std::uint64_t sequence = 0;
    std::uint16_t instruction_address = 0;
    std::uint16_t ss = 0;
    std::uint16_t offset = 0;
    std::uint16_t value = 0;
    constexpr bool operator==(const MillenniumDosVideoFunctionSixEgaFlagsPush&) const = default;
};

struct MillenniumDosVideoFunctionSixEgaRegisterSelectOutcome {
    MillenniumDosVideoFunctionSixEgaByteRead attribute_read;
    MillenniumDosVideoFunctionSixEgaFlagsPush flags_push;
    std::uint64_t port_write_sequence = 0;
    std::uint16_t port_write_instruction_address = 0;
    std::uint16_t port = 0x03ce;
    std::uint16_t port_value = 0;
    constexpr bool operator==(const MillenniumDosVideoFunctionSixEgaRegisterSelectOutcome&) const = default;
};

enum class MillenniumDosVideoFunctionSixEgaRegisterSelectState {
    awaiting_attribute_byte,
    awaiting_flags_push,
    port_write_boundary,
};

// Models EGA640 function-$06 instructions $08be..$08ce. Inputs are explicit
// runtime observations; the result retains the stack word and ordered VGA
// register-write intent without applying an EGA device effect.
class MillenniumDosVideoFunctionSixEgaRegisterSelectSession final {
public:
    MillenniumDosVideoFunctionSixEgaRegisterSelectSession(
        std::span<const std::uint8_t> english_ega_driver,
        std::uint16_t descriptor_es, std::uint16_t descriptor_bx,
        std::uint16_t stack_ss, std::uint16_t stack_sp);

    [[nodiscard]] MillenniumDosVideoFunctionSixEgaRegisterSelectState state() const noexcept {
        return state_;
    }
    [[nodiscard]] std::uint64_t next_sequence() const noexcept { return last_sequence_ + 1U; }
    [[nodiscard]] std::optional<MillenniumDosVideoFunctionSixEgaByteRead> byte_boundary() const;
    [[nodiscard]] std::optional<MillenniumDosVideoFunctionSixEgaFlagsPush> flags_boundary() const;
    [[nodiscard]] const std::optional<MillenniumDosVideoFunctionSixEgaRegisterSelectOutcome>&
    outcome() const noexcept { return outcome_; }

    void observe_attribute_byte(const MillenniumDosVideoFunctionSixEgaByteRead& read);
    void observe_flags_push(const MillenniumDosVideoFunctionSixEgaFlagsPush& push);

private:
    std::uint16_t descriptor_es_ = 0;
    std::uint16_t descriptor_bx_ = 0;
    std::uint16_t stack_ss_ = 0;
    std::uint16_t stack_sp_ = 0;
    MillenniumDosVideoFunctionSixEgaRegisterSelectState state_ =
        MillenniumDosVideoFunctionSixEgaRegisterSelectState::awaiting_attribute_byte;
    std::uint64_t last_sequence_ = 0;
    std::optional<MillenniumDosVideoFunctionSixEgaByteRead> attribute_read_;
    std::optional<MillenniumDosVideoFunctionSixEgaRegisterSelectOutcome> outcome_;
};

} // namespace eon
