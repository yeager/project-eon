#pragma once

#include "engine/millennium_dos_video_driver_eon_compatibility.hpp"
#include "engine/native_runtime_memory.hpp"

#include <cstdint>
#include <span>
#include <string>

namespace eon {

struct MillenniumDosPostGxVideoDispatchEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint16_t game_segment = 0;
    std::uint16_t driver_segment = 0;
    std::uint16_t record_offset = 0xd1a0;
    std::uint16_t handler_address = 0;
    std::uint16_t helper_call_address = 0;
    std::uint16_t helper_address = 0;
    std::uint8_t record_byte = 0;
    bool eon_owned_dispatch = true;
    bool original_interrupt_observed = false;
};

struct MillenniumDosPostGxVideoDispatchEonResult {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxVideoDispatchEonCheckpoint checkpoint;
};

struct MillenniumDosPostGxVideoHelperEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint16_t driver_segment = 0;
    std::uint16_t next_address = 0;
    std::uint8_t limit = 0;
    bool carry = false;
    std::optional<std::uint16_t> returned_ax;
    std::optional<std::uint16_t> returned_dx;
    bool eon_owned = true;
    bool display_effects_applied = false;
};

struct MillenniumDosPostGxVideoHelperEonResult {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxVideoHelperEonCheckpoint checkpoint;
};

struct MillenniumDosPostGxSelectorEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint16_t game_segment = 0;
    std::uint16_t private_return_ax = 0;
    std::uint8_t mode = 0;
    std::uint16_t selected_ax = 0;
    std::uint16_t selected_dx = 0;
    std::uint16_t next_call = 0xd373;
    std::uint16_t next_target = 0x6c52;
    bool eon_owned_return = true;
    bool original_interrupt_observed = false;
};

struct MillenniumDosPostGxSelectorEonResult {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxSelectorEonCheckpoint checkpoint;
};

struct MillenniumDosPostGxDisplayClearEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint16_t driver_segment = 0, target_segment = 0, target_offset = 0;
    std::uint32_t byte_count = 0;
    bool ega = false, eon_owned = true;
};

struct MillenniumDosPostGxDisplayClearEonResult {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxDisplayClearEonCheckpoint checkpoint;
    NativeRuntimeEffectBatch effects;
};

struct MillenniumDosPostGxOverlayEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint16_t overlay_segment = 0;
    std::uint16_t selected_ax = 0;
    std::size_t write_count = 0;
    std::uint16_t next_call = 0xd376;
    std::uint16_t next_target = 0xd152;
    bool eon_owned = true;
    bool original_adapter_return_observed = false;
};

struct MillenniumDosPostGxGameInitEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint16_t game_segment = 0;
    std::uint16_t prior_zero_offset = 0, prior_zero_segment = 0;
    std::uint16_t prior_four_offset = 0, prior_four_segment = 0;
    std::uint8_t preserved_mode = 0;
    std::uint16_t next_call = 0xd17c, next_target = 0x942c;
    bool eon_owned_vectors = true;
    bool original_dos_observed = false;
};

struct MillenniumDosPostGxGameInitEonResult {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxGameInitEonCheckpoint checkpoint;
    NativeRuntimeEffectBatch effects;
};

struct MillenniumDosPostGxBufferEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint16_t game_segment = 0, buffer_segment = 0, buffer_offset = 0;
    std::uint16_t cleared_bytes = 0, copied_bytes = 0;
    std::uint16_t next_interrupt = 0xd193, request_ax = 0x011b, request_bx = 0xda46;
    bool eon_owned = true, original_bios_observed = false;
};

struct MillenniumDosPostGxBufferEonResult {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxBufferEonCheckpoint checkpoint;
    NativeRuntimeEffectBatch effects;
};

struct MillenniumDosPostGxCassetteEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint16_t game_segment = 0;
    std::uint16_t first_request_ax = 0x011b, second_request_ax = 0x011c;
    std::uint16_t request_bx = 0xda46;
    std::uint8_t result_ah = 0x86;
    bool carry = true, al_known = false, original_bios_observed = false;
    std::uint16_t next_call = 0xd379, next_target = 0x4f08;
};

struct MillenniumDosPostGxLocalStateEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint16_t game_segment = 0;
    std::uint16_t next_call = 0xd37c, next_target = 0x4111;
    std::uint8_t copied_bytes = 6;
    bool eon_owned = true;
};

struct MillenniumDosPostGxLocalStateEonResult {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxLocalStateEonCheckpoint checkpoint;
    NativeRuntimeEffectBatch effects;
};

struct MillenniumDosPostGxLocalRecordEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint16_t game_segment = 0, selected_word = 0;
    std::uint16_t next_call = 0xd37f;
    std::uint8_t copied_bytes = 4;
    bool eon_owned = true;
};

struct MillenniumDosPostGxLocalRecordEonResult {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxLocalRecordEonCheckpoint checkpoint;
    NativeRuntimeEffectBatch effects;
};

struct MillenniumDosPostGxTimerHookEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint16_t game_segment = 0, prior_offset = 0, prior_segment = 0;
    std::uint16_t next_call = 0xd382, next_target = 0x42b2;
    bool prior_vector_initialized = false;
    bool eon_owned = true, original_bios_observed = false;
};

struct MillenniumDosPostGxTimerHookEonResult {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxTimerHookEonCheckpoint checkpoint;
    NativeRuntimeEffectBatch effects;
};

struct MillenniumDosPostGxKeyboardHookEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint16_t game_segment = 0, prior_offset = 0, prior_segment = 0;
    std::uint16_t next_call = 0xd385, next_target = 0x107a;
    bool prior_vector_initialized = false;
    bool eon_owned = true, original_interrupt_observed = false;
};

struct MillenniumDosPostGxKeyboardHookEonResult {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxKeyboardHookEonCheckpoint checkpoint;
    NativeRuntimeEffectBatch effects;
};

struct MillenniumDosPostGxDirectoryEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint16_t game_segment = 0, buffer_segment = 0, entry_count = 0;
    std::uint32_t directory_offset = 0, directory_bytes = 0;
    std::uint16_t next_address = 0x10d3;
    std::uint8_t eon_file_operations = 5;
    bool eon_owned = true, original_dos_observed = false;
};

struct MillenniumDosPostGxDirectoryEonResult {
    bool accepted = false;
    std::string error;
    MillenniumDosPostGxDirectoryEonCheckpoint checkpoint;
    NativeRuntimeEffectBatch effects;
};

struct MillenniumDosGameKeyboardEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint16_t game_segment = 0, state_address = 0;
    std::uint8_t scan_code = 0;
    bool key_down = false, original_interrupt_observed = false;
};

struct MillenniumDosGameKeyboardEonResult {
    bool accepted = false;
    std::string error;
    MillenniumDosGameKeyboardEonCheckpoint checkpoint;
    NativeRuntimeEffectBatch effects;
};

// Resolves only the admitted AX=$22 dispatch and the handler's first read.
// The helper and all hardware effects remain pending.
class MillenniumDosPostGxVideoDispatchEon final {
public:
    [[nodiscard]] static MillenniumDosPostGxVideoDispatchEonResult execute(
        std::span<const std::uint8_t> game, std::span<const std::uint8_t> driver_bytes,
        const MillenniumDosVideoDriverEonCheckpoint& driver, std::uint64_t generation,
        std::uint16_t game_segment, std::uint8_t record_byte);
    [[nodiscard]] static MillenniumDosPostGxVideoHelperEonResult resolve_helper(
        const MillenniumDosPostGxVideoDispatchEonCheckpoint& dispatch,
        const NativeRuntimeMemory& memory);
    [[nodiscard]] static MillenniumDosPostGxDisplayClearEonResult clear_display(
        const MillenniumDosPostGxVideoDispatchEonCheckpoint& dispatch,
        const MillenniumDosPostGxVideoHelperEonCheckpoint& helper);
    // A successful lookup requires the separately committed display clear.
    [[nodiscard]] static MillenniumDosPostGxSelectorEonResult complete_video_return(
        std::span<const std::uint8_t> game,
        const MillenniumDosPostGxVideoDispatchEonCheckpoint& dispatch,
        const MillenniumDosPostGxVideoHelperEonCheckpoint& helper,
        const NativeRuntimeMemory& memory,
        const MillenniumDosPostGxDisplayClearEonCheckpoint* clear = nullptr);
    [[nodiscard]] static MillenniumDosPostGxGameInitEonResult initialize_game_vectors(
        std::span<const std::uint8_t> game,
        const MillenniumDosPostGxOverlayEonCheckpoint& overlay,
        std::uint16_t game_segment, const NativeRuntimeMemory& memory);
    [[nodiscard]] static MillenniumDosPostGxBufferEonResult initialize_game_buffer(
        std::span<const std::uint8_t> game,
        const MillenniumDosPostGxGameInitEonCheckpoint& previous,
        std::uint16_t allocation_segment, std::uint16_t allocation_paragraphs,
        const NativeRuntimeMemory& memory);
    [[nodiscard]] static std::optional<MillenniumDosPostGxCassetteEonCheckpoint>
    complete_no_cassette(std::span<const std::uint8_t> game,
        const MillenniumDosPostGxBufferEonCheckpoint& previous, const NativeRuntimeMemory& memory);
    [[nodiscard]] static MillenniumDosPostGxLocalStateEonResult initialize_local_state(
        std::span<const std::uint8_t> game,
        const MillenniumDosPostGxCassetteEonCheckpoint& previous, const NativeRuntimeMemory& memory);
    [[nodiscard]] static MillenniumDosPostGxLocalRecordEonResult initialize_local_record(
        std::span<const std::uint8_t> game,
        const MillenniumDosPostGxLocalStateEonCheckpoint& previous, const NativeRuntimeMemory& memory);
    [[nodiscard]] static MillenniumDosPostGxTimerHookEonResult install_timer_hook(
        std::span<const std::uint8_t> game,
        const MillenniumDosPostGxLocalRecordEonCheckpoint& previous, const NativeRuntimeMemory& memory);
    [[nodiscard]] static MillenniumDosPostGxKeyboardHookEonResult install_keyboard_hook(
        std::span<const std::uint8_t> game,
        const MillenniumDosPostGxTimerHookEonCheckpoint& previous, const NativeRuntimeMemory& memory);
    [[nodiscard]] static MillenniumDosPostGxDirectoryEonResult load_directory(
        std::span<const std::uint8_t> game, std::span<const std::uint8_t> gx_library,
        const MillenniumDosPostGxKeyboardHookEonCheckpoint& previous,
        std::uint16_t allocation_segment, std::uint16_t allocation_paragraphs,
        const NativeRuntimeMemory& memory);
    [[nodiscard]] static MillenniumDosGameKeyboardEonResult apply_keyboard_event(
        const MillenniumDosPostGxKeyboardHookEonCheckpoint& hook, std::uint8_t scan_code,
        bool key_down, const NativeRuntimeMemory& memory);
};

} // namespace eon
