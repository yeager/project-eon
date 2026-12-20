#pragma once

#include "engine/millennium_dos_video_function_six_ega_alignment_session.hpp"
#include "engine/millennium_dos_video_function_six_ega_prepare_session.hpp"
#include "engine/native_runtime_memory.hpp"

#include <array>
#include <cstdint>
#include <span>

namespace eon {

struct MillenniumDosEgaUnalignedEntryOutcome {
    std::uint16_t entry_instruction_address = 0x0a5d;
    std::uint16_t next_instruction_address = 0x0aae;
    std::uint16_t entry_ax = 0;
    std::uint16_t entry_bx = 0;
    std::uint16_t entry_cx = 0;
    std::uint16_t entry_dx = 0;
    std::uint16_t entry_ds = 0;
    std::uint16_t entry_es = 0;
    std::uint16_t entry_si = 0;
    std::uint16_t entry_di = 0;
    std::uint16_t entry_bp = 0;
    std::uint16_t entry_sp = 0;
    std::uint16_t stack_segment = 0;
    std::uint16_t stack_pointer_before = 0;
    std::uint16_t stack_pointer_after_pops = 0;
    std::array<std::uint16_t, 4> consumed_stack_words{};
    std::uint16_t descriptor_segment = 0;
    std::uint16_t descriptor_offset = 0;
    std::uint16_t source_segment = 0;
    std::uint16_t source_width_groups = 0;
    std::uint16_t destination_segment = 0;
    std::uint16_t destination_offset = 0;
    std::uint16_t source_offset = 0;
    std::uint16_t height = 0;
    std::uint16_t grouped_width = 0;
    std::uint16_t destination_row_advance = 0;
    std::uint16_t source_row_advance_before_dec = 0;
    std::uint16_t source_row_advance_at_push = 0;
    std::uint16_t adjusted_ax = 0;
    std::uint16_t bx_at_plane_test = 0;
    std::uint16_t cx_at_plane_test = 0x0102;
    std::uint16_t dx_at_plane_test = 0;
    std::uint8_t x_phase = 0;
    std::uint8_t y_phase = 0;
    std::uint8_t shift_count = 0;
    std::uint8_t first_mask = 0;
    std::uint8_t second_mask = 0;
    std::uint8_t plane_bitmap = 0;
    std::uint8_t selected_plane_mask = 0x01;
    std::uint8_t interior_full_byte_count = 0;
    std::uint8_t destination_xchg_count = 0;
    bool mask_cleanup_taken = false;
    bool selected_plane = false;
    bool stopped_before_plane_body = true;
};

// Resolves the owned descriptor/stack state from the hash-bound unaligned
// entry through its first plane test at $0aae. It reports register and loop
// inputs only; no row or plane pixel effects are produced.
class MillenniumDosEgaUnalignedEntrySession final {
public:
    [[nodiscard]] static MillenniumDosEgaUnalignedEntryOutcome derive(
        std::span<const std::uint8_t> exact_ega_driver,
        const NativeRuntimeMemory& memory, std::uint16_t code_segment,
        std::uint16_t descriptor_segment, std::uint16_t descriptor_offset,
        std::uint16_t stack_segment, std::uint16_t stack_pointer,
        std::uint16_t destination_segment, std::uint16_t destination_offset,
        std::uint16_t lookup_final_ax, std::uint16_t expected_flags,
        const MillenniumDosVideoFunctionSixEgaPrepareOutcome& prepared,
        const MillenniumDosVideoFunctionSixEgaAlignmentOutcome& alignment,
        bool allow_offscreen_aperture = false, bool allow_source_wrap = false);
};

} // namespace eon
