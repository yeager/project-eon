#pragma once

#include "engine/millennium_dos_video_function_six_ega_register_select_session.hpp"

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace eon {

enum class MillenniumDosVideoFunctionSixEgaReadWidth : std::uint8_t { word = 2, far_pointer = 4 };

struct MillenniumDosVideoFunctionSixEgaMemoryRead {
    std::uint64_t sequence = 0;
    std::uint16_t instruction_address = 0;
    std::uint16_t segment = 0;
    std::uint16_t offset = 0;
    MillenniumDosVideoFunctionSixEgaReadWidth width = MillenniumDosVideoFunctionSixEgaReadWidth::word;
    std::uint16_t value = 0;
    std::uint16_t far_segment = 0;
    constexpr bool operator==(const MillenniumDosVideoFunctionSixEgaMemoryRead&) const = default;
};

struct MillenniumDosVideoFunctionSixEgaStackWrite {
    std::uint16_t instruction_address = 0;
    std::uint16_t segment = 0;
    std::uint16_t offset = 0;
    std::uint16_t value = 0;
    constexpr bool operator==(const MillenniumDosVideoFunctionSixEgaStackWrite&) const = default;
};

struct MillenniumDosVideoFunctionSixEgaWordWrite {
    std::uint16_t instruction_address = 0;
    std::uint16_t segment = 0;
    std::uint16_t offset = 0;
    std::uint16_t value = 0;
    constexpr bool operator==(const MillenniumDosVideoFunctionSixEgaWordWrite&) const = default;
};

struct MillenniumDosVideoFunctionSixEgaPrepareOutcome {
    std::uint16_t call_instruction_address = 0x0908;
    std::uint16_t cs = 0;
    std::uint16_t ds_restored = 0;
    std::uint16_t bp_source_row_offset = 0;
    std::uint16_t si_source_row_offset = 0;
    std::uint16_t source_buffer_offset = 0;
    std::uint16_t source_segment = 0;
    std::uint16_t source_height = 0;
    std::uint16_t source_width = 0;
    std::uint16_t width_groups = 0;
    std::uint16_t image_byte_count_low = 0;
    std::uint16_t source_stride = 0;
    std::uint16_t multiply_stride_high = 0;
    std::array<MillenniumDosVideoFunctionSixEgaStackWrite, 2> stack_writes{};
    MillenniumDosVideoFunctionSixEgaWordWrite cs_byte_count_write;
    std::uint16_t address_helper_ax_input = 0;
    std::uint16_t address_helper_di_input = 0;
    std::vector<MillenniumDosVideoFunctionSixEgaMemoryRead> reads;
};

// Replays the hash-bound EGA640 setup from $08cf up to CALL $027a at $0908.
// Descriptor/source reads remain explicit; memory and VGA effects are reported
// as typed writes/intents and are not applied by this session.
class MillenniumDosVideoFunctionSixEgaPrepareSession final {
public:
    MillenniumDosVideoFunctionSixEgaPrepareSession(
        std::span<const std::uint8_t> english_ega_driver,
        const MillenniumDosVideoFunctionSixEgaRegisterSelectOutcome& register_select,
        std::uint16_t descriptor_es, std::uint16_t descriptor_bx,
        std::uint16_t cs, std::uint16_t ds, std::uint16_t ss, std::uint16_t initial_sp);

    [[nodiscard]] std::uint64_t next_sequence() const noexcept { return last_sequence_ + 1U; }
    [[nodiscard]] std::optional<MillenniumDosVideoFunctionSixEgaMemoryRead> boundary() const;
    [[nodiscard]] const std::optional<MillenniumDosVideoFunctionSixEgaPrepareOutcome>&
    outcome() const noexcept { return outcome_; }
    void observe_read(const MillenniumDosVideoFunctionSixEgaMemoryRead& read);

private:
    [[nodiscard]] MillenniumDosVideoFunctionSixEgaMemoryRead expected_read() const;
    void finish();

    std::uint16_t descriptor_es_ = 0;
    std::uint16_t descriptor_bx_ = 0;
    std::uint16_t cs_ = 0;
    std::uint16_t ds_ = 0;
    std::uint16_t ss_ = 0;
    std::uint16_t initial_sp_ = 0;
    std::uint64_t last_sequence_ = 0;
    std::vector<MillenniumDosVideoFunctionSixEgaMemoryRead> reads_;
    std::optional<MillenniumDosVideoFunctionSixEgaPrepareOutcome> outcome_;
};

} // namespace eon
