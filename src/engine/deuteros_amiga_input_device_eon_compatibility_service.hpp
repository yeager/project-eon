#pragma once

#include "data/deuteros_amiga_title_stage.hpp"
#include "engine/deuteros_amiga_title_hit_selection_eon_compatibility_service.hpp"
#include "engine/deuteros_amiga_title_initializer_eon_compatibility_service.hpp"
#include "engine/native_runtime_memory.hpp"

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace eon {

enum class DeuterosAmigaInputDeviceEonState : std::uint8_t {
    awaiting_open_device,
    awaiting_add_handler,
    handler_registered,
};

enum class DeuterosAmigaInputDeviceEonProvenance : std::uint8_t {
    eon_native_input_device_compatibility,
};

struct DeuterosAmigaInputDeviceEonOpenDeviceCall {
    std::uint32_t call_address = 0;
    std::int16_t exec_vector = 0;
    std::uint32_t name_address = 0;
    std::uint32_t request_address = 0;
    std::uint32_t d0 = 0;
    std::uint32_t d1 = 0;
    std::uint32_t return_address = 0;
};

struct DeuterosAmigaInputDeviceEonAddHandlerCall {
    std::uint32_t call_address = 0;
    std::int16_t exec_vector = 0;
    std::uint32_t request_address = 0;
    std::uint16_t command = 0;
    std::uint32_t descriptor_address = 0;
    std::uint32_t callback_address = 0;
    std::uint32_t callback_data_address = 0;
    std::uint8_t priority = 0;
    std::uint32_t return_address = 0;
};

struct DeuterosAmigaInputDeviceEonCheckpoint {
    std::uint64_t generation = 0;
    DeuterosAmigaInputDeviceEonProvenance provenance =
        DeuterosAmigaInputDeviceEonProvenance::eon_native_input_device_compatibility;
    DeuterosAmigaInputDeviceEonState state =
        DeuterosAmigaInputDeviceEonState::awaiting_open_device;
    std::uint32_t open_device_call_address = 0x1efb0;
    std::uint32_t open_device_return_address = 0x1efb4;
    bool eon_open_device_succeeded = false;
    bool original_open_device_result_observed = false;
    std::uint32_t add_handler_call_address = 0x1f04e;
    std::uint32_t add_handler_return_address = 0x1f052;
    std::uint16_t add_handler_command = 9;
    std::uint32_t descriptor_address = 0x1ef48;
    std::uint32_t callback_data_address = 0x1ef40;
    std::uint32_t callback_address = 0x1f056;
    std::uint8_t priority = 127;
    bool eon_handler_registered = false;
    bool original_send_io_result_observed = false;
    std::uint32_t stop_before_address = 0x1efb0;
    bool sdl_event_mapping_installed = false;
    std::uint64_t host_event_count = 0;
    std::uint64_t rawkey_queue_write_count = 0;
    std::uint64_t rawmouse_state_write_count = 0;
    std::uint64_t unknown_service_stop_count = 0;
    std::optional<std::uint8_t> last_event_class;
    std::optional<std::uint16_t> last_event_code;
    std::optional<std::uint16_t> last_event_qualifier;
    std::optional<std::uint16_t> last_mouse_x;
    std::optional<std::uint16_t> last_mouse_y;
    // Queue count observed when the most recent SDL producer event ran; the
    // explicit response-queue consumer can later change owned memory.
    std::optional<std::uint16_t> pending_rawkey_count;
};

enum class DeuterosAmigaInputDeviceEonHostEventKind : std::uint8_t {
    physical_key_down,
    physical_key_up,
    mouse_button_down,
    mouse_button_up,
    mouse_motion,
};

struct DeuterosAmigaInputDeviceEonInputEvent {
    std::uint8_t event_class = 0;
    std::uint16_t code = 0;
    std::uint16_t qualifier = 0;
    std::uint16_t mouse_x = 0;
    std::uint16_t mouse_y = 0;
};

struct DeuterosAmigaInputDeviceEonHostEvent {
    DeuterosAmigaInputDeviceEonHostEventKind kind =
        DeuterosAmigaInputDeviceEonHostEventKind::physical_key_down;
    std::uint16_t physical_scancode = 0;
    std::uint8_t mouse_button = 0;
    // Eon host policy uses standard Amiga qualifier positions: rawkey table
    // selection consumes bits 0..2, while rawmouse transform uses bits 13..14.
    // The host-to-game control policy is not an original behavior claim.
    std::uint16_t eon_qualifier = 0;
    std::uint16_t mouse_x = 0;
    std::uint16_t mouse_y = 0;
    bool repeated = false;
};

enum class DeuterosAmigaInputDeviceEonHostEventDisposition : std::uint8_t {
    queued_rawkey,
    wrote_rawmouse_state,
    stopped_before_unknown_service,
    callback_returned_without_queue,
    ignored_by_eon_mapping,
};

struct DeuterosAmigaInputSelectionEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint64_t selection_count = 0;
    std::uint64_t last_host_event_count = 0;
    std::uint32_t routine_address = 0x20118;
    std::string routine_sha256;
    std::array<std::uint32_t, 8> source_addresses{};
    std::array<std::uint16_t, 8> source_words{};
    std::array<std::uint32_t, 2> destination_addresses{{0x1ffc8, 0x1ffce}};
    std::array<std::uint16_t, 2> selected_words{};
    std::uint16_t graphics_d0 = 0;
    std::uint16_t graphics_d1 = 0;
    // Two-bit pixel codes decoded from the admitted title's hash-locked
    // SimpleSprite image window. These are presentation input for the
    // explicitly Eon-owned Modern cursor only; no graphics.library result
    // or Original-mode pixel is produced here.
    std::array<std::uint32_t, 12> modern_sprite_pixel_rows{};
    std::uint32_t graphics_a0 = 0x12e12;
    std::uint32_t graphics_a1 = 0x1ffda;
    std::uint32_t graphics_library_base_source = 0x12fec;
    std::int16_t graphics_vector = -0x1aa;
    std::uint32_t graphics_call_address = 0x201b6;
    std::uint32_t graphics_return_address = 0x201ba;
    std::uint32_t stop_before_address = 0x201b6;
    bool graphics_vector_called = false;
};

struct DeuterosAmigaInputDeviceEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaInputDeviceEonCheckpoint checkpoint;
    DeuterosAmigaInputDeviceEonHostEventDisposition disposition =
        DeuterosAmigaInputDeviceEonHostEventDisposition::ignored_by_eon_mapping;
    std::uint32_t callback_stop_address = 0;
    std::optional<std::uint8_t> queued_byte;
    std::optional<DeuterosAmigaTitleZeroResponseLoopStep> title_response_loop_step;
    std::optional<DeuterosAmigaInputSelectionEonCheckpoint> selection_checkpoint;
    std::optional<DeuterosAmigaTitleHitSelectionOutcome> title_hit_selection;
    std::optional<std::string> title_hit_selection_boundary;
    std::optional<DeuterosAmigaTitlePreDispatchOutcome> title_pre_dispatch;
    std::optional<DeuterosAmigaTitleInitializerEonCheckpoint>
        title_initializer_eon_candidate = std::nullopt;
};

struct DeuterosAmigaInputSelectionEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaInputSelectionEonCheckpoint checkpoint;
};

// Applies only the hash-locked local selector arithmetic reached by the
// registered mouse-motion callback. The following MoveSprite vector remains
// an explicit boundary; this service does not emulate its display effect.
class DeuterosAmigaInputSelectionEonCompatibilityService {
public:
    static constexpr std::string_view title_stage_sha256 =
        "48d65260e9b5f5cbf8d8b3675a178c81b8764810b61a6a2539a56dcb40a8de03";
    static constexpr std::string_view routine_sha256 =
        "9b16e7cdc97495a1b52656d49c7a3612e7e1617ce88996e2c5e7138e3f183ec3";

    explicit DeuterosAmigaInputSelectionEonCompatibilityService(std::uint64_t generation);
    [[nodiscard]] DeuterosAmigaInputSelectionEonResult advance_mouse_motion(
        const DeuterosAmigaInputDeviceEonResult& input,
        std::span<const std::uint8_t> original_stage_bytes,
        std::uint32_t stage_destination,
        NativeRuntimeMemory& memory);
    [[nodiscard]] const DeuterosAmigaInputSelectionEonCheckpoint& checkpoint() const noexcept {
        return checkpoint_;
    }

private:
    DeuterosAmigaInputSelectionEonCheckpoint checkpoint_;
};

// Models the hash-identified input.device startup calls and the explicitly
// Eon-owned SDL event policy. It does not create observed Exec returns or run
// the original 68k callback.
class DeuterosAmigaInputDeviceEonCompatibilityService {
public:
    static constexpr std::string_view registration_sha256 =
        "f571a8e5e48c29fe3d6f493e503e2a3a0b3328ac4cafb425808eff48804c4f27";

    DeuterosAmigaInputDeviceEonCompatibilityService(
        std::uint64_t generation,
        const DeuterosAmigaTitleCallbackRegistrationProfile& profile);

    [[nodiscard]] DeuterosAmigaInputDeviceEonResult open_device(
        const DeuterosAmigaInputDeviceEonOpenDeviceCall& call);
    [[nodiscard]] DeuterosAmigaInputDeviceEonResult add_handler(
        const DeuterosAmigaInputDeviceEonAddHandlerCall& call);
    [[nodiscard]] DeuterosAmigaInputDeviceEonResult submit_host_event(
        const DeuterosAmigaInputDeviceEonHostEvent& event,
        std::span<const std::uint8_t> original_source_table,
        NativeRuntimeMemory& memory);
    [[nodiscard]] const DeuterosAmigaInputDeviceEonCheckpoint& checkpoint() const noexcept {
        return checkpoint_;
    }
    void record_pending_queue_count(std::uint16_t count) noexcept {
        checkpoint_.pending_rawkey_count = count;
    }

private:
    [[nodiscard]] DeuterosAmigaInputDeviceEonResult reject(std::string message) const;
    DeuterosAmigaInputDeviceEonCheckpoint checkpoint_;
    DeuterosAmigaTitleCallbackRegistrationProfile profile_;
    std::uint64_t next_host_event_sequence_ = 1;
};

} // namespace eon
