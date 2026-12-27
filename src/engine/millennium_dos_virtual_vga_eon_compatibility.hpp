#pragma once

#include "engine/millennium_dos_video_function_zero_eon_compatibility.hpp"

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <utility>

namespace eon {

struct MillenniumDosInt93EgaPortWrite;

struct MillenniumDosPostGxEgaPortWrite;

// This explicit startup choice belongs to Eon's virtual DOS host. It is not
// evidence about the mode selected by an original DOS installation or BIOS.
enum class MillenniumDosVirtualVgaEonStartupContract : std::uint8_t {
    eon_host_initial_text_mode_03,
};

enum class MillenniumDosVirtualVgaEonProvenance : std::uint8_t {
    eon_virtual_vga_service,
};

enum class MillenniumDosVirtualVgaEonStartupFlagsContract : std::uint8_t {
    // Explicit Eon COM-host choice; not a claim about DOS process FLAGS.
    eon_com_entry_flags_0202,
};

enum class MillenniumDosVirtualVgaEonInt10RegisterContract : std::uint8_t {
    eon_preserve_cx_count_one,
};

enum class MillenniumDosVirtualVgaEonModeRegisterProfile : std::uint8_t {
    none,
    ega_mode_0e_reference_defaults,
};

enum class MillenniumDosPrivateInt91EonProvenance : std::uint8_t {
    eon_virtual_vga_count_one_path,
};

struct MillenniumDosVirtualVgaEonPrivateInt91Return {
    std::uint64_t generation = 0;
    MillenniumDosPrivateInt91EonProvenance provenance =
        MillenniumDosPrivateInt91EonProvenance::eon_virtual_vga_count_one_path;
    std::uint16_t driver_return_ax = 0;
    std::uint16_t driver_return_flags = 0;
    std::uint16_t startup_flags = 0;
    std::uint16_t wrapper_return_address = 0;
    std::uint16_t selected_mode_callee = 0;
    std::uint16_t next_request_ax = 0;
    std::uint16_t next_request_bx = 0;
    std::uint16_t next_interrupt_address = 0;
    std::uint16_t next_request_flags = 0;
    std::uint16_t next_wrapper_return_address = 0;
    std::uint16_t caller_word_1a9c = 0;
    std::uint8_t caller_byte_1aaa = 0;
    std::uint8_t caller_byte_0107 = 0;
    std::uint16_t caller_word_1aa0 = 0;
    std::uint16_t driver_store_offset = 0;
    std::uint8_t driver_store_value = 0;
    std::optional<std::pair<std::uint16_t, std::uint8_t>> second_driver_store;
    bool count_one_path_only = true;
    bool original_bios_observed = false;
    bool observer_api_advanced = false;
};

enum class MillenniumDosVirtualVgaEonInt10Operation : std::uint8_t {
    query_mode_0f,
    set_mode_00,
};

struct MillenniumDosVirtualVgaEonInt10Call {
    MillenniumDosVirtualVgaEonInt10Operation operation{};
    std::uint16_t driver_instruction_address = 0;
    std::uint8_t input_al = 0;
    std::uint16_t input_cx = 0;
    std::uint16_t result_cx = 0;
    bool cx_preserved_by_eon_contract = false;
    std::optional<std::uint8_t> result_al;
    std::optional<std::uint8_t> result_ah_columns;
    std::optional<std::uint8_t> result_bh_active_page;
};

struct MillenniumDosVirtualVgaEonCheckpoint {
    std::uint64_t generation = 0;
    MillenniumDosVirtualVgaEonProvenance provenance =
        MillenniumDosVirtualVgaEonProvenance::eon_virtual_vga_service;
    MillenniumDosVirtualVgaEonStartupContract startup_contract =
        MillenniumDosVirtualVgaEonStartupContract::eon_host_initial_text_mode_03;
    MillenniumDosVirtualVgaEonStartupFlagsContract startup_flags_contract =
        MillenniumDosVirtualVgaEonStartupFlagsContract::eon_com_entry_flags_0202;
    MillenniumDosVirtualVgaEonInt10RegisterContract int10_register_contract =
        MillenniumDosVirtualVgaEonInt10RegisterContract::eon_preserve_cx_count_one;
    std::uint8_t initial_mode = 0x03;
    std::uint8_t current_mode = 0x03;
    std::uint8_t active_display_page = 0;
    std::uint8_t active_text_columns = 80;
    std::uint8_t requested_mode = 0;
    bool mode_set_accepted = false;
    bool function_zero_complete = false;
    // This is an Eon-owned INT 10h mode-set effect, not an observed BIOS
    // memory write. EGA mode 0Eh with AL bit 7 clear clears all four 16 KiB
    // graphics planes before title drawing begins.
    bool ega_mode_memory_clear_completed = false;
    std::uint32_t ega_mode_memory_clear_byte_count = 0;
    // Mode 13h with AL bit 7 clear initializes the 64 KiB VGA aperture.
    bool mcga_mode_memory_clear_completed = false;
    std::uint32_t mcga_mode_memory_clear_byte_count = 0;
    // Explicit Eon compatibility state derived from the documented EGA
    // mode-$0e defaults. This is not a trace of BIOS port writes. Only
    // registers with source-backed defaults are marked known; register 8
    // (bit mask) remains unknown until the title writes it explicitly.
    MillenniumDosVirtualVgaEonModeRegisterProfile ega_mode_register_profile =
        MillenniumDosVirtualVgaEonModeRegisterProfile::none;
    std::array<std::uint8_t, 5> ega_sequencer_registers{};
    std::uint8_t ega_sequencer_known_mask = 0;
    std::array<std::uint8_t, 9> ega_mode_graphics_controller_registers{};
    std::uint16_t ega_mode_graphics_controller_known_mask = 0;
    bool original_bios_observed = false;
    bool sdl_renderer_attached = false;
    bool private_int91_return_created = false;
    std::uint8_t function_zero_request_count = 0;
    std::optional<MillenniumDosVirtualVgaEonPrivateInt91Return> private_int91_return;
    std::array<MillenniumDosVirtualVgaEonInt10Call, 3> calls{};
    std::size_t call_count = 0;
    std::array<std::uint8_t, 9> ega_graphics_controller_registers{};
    std::uint16_t ega_graphics_controller_known_mask = 0;
    std::uint64_t ega_graphics_controller_write_count = 0;
    std::uint16_t last_ega_graphics_controller_instruction = 0;
    std::uint16_t last_ega_graphics_controller_port = 0;
    std::uint16_t last_ega_graphics_controller_value = 0;
    bool ega_graphics_controller_write_is_eon_owned = false;
};

struct MillenniumDosVirtualVgaEonFunctionZeroResult {
    bool accepted = false;
    std::string error;
    MillenniumDosVirtualVgaEonCheckpoint checkpoint;
    std::optional<MillenniumDosVideoFunctionZeroEonBackendResult> backend_result;
};

struct MillenniumDosVirtualVgaEonGraphicsControllerWriteResult {
    bool accepted = false;
    std::string error;
    MillenniumDosVirtualVgaEonCheckpoint checkpoint;
};

// Executes only the admitted function-zero INT 10h sequence against an
// Eon-owned virtual VGA state. It models AH=0F's AL/AH/BH query outputs and
// AH=00's requested mode state change; it never creates guest INT 91h return
// registers, original BIOS observations, or an SDL presentation claim.
class MillenniumDosVirtualVgaEonCompatibilityService final {
public:
    [[nodiscard]] MillenniumDosVirtualVgaEonGraphicsControllerWriteResult
    execute_ega_f4_screen_save(std::span<const std::uint8_t> driver, std::uint64_t generation);
    [[nodiscard]] MillenniumDosVirtualVgaEonGraphicsControllerWriteResult
    execute_ega_f4_screen_restore(std::span<const std::uint8_t> driver, std::uint64_t generation);
    [[nodiscard]] MillenniumDosVirtualVgaEonGraphicsControllerWriteResult
    execute_ega_f4_selected_highlight(std::span<const std::uint8_t> driver, std::uint64_t generation);
    [[nodiscard]] MillenniumDosVirtualVgaEonGraphicsControllerWriteResult
    execute_ega_f4_selected_text_ports(std::span<const std::uint8_t> driver,
        std::span<const MillenniumDosInt93EgaPortWrite> ports, std::uint64_t generation);
    [[nodiscard]] MillenniumDosVirtualVgaEonGraphicsControllerWriteResult
    execute_ega_opaque_text_ports(std::span<const std::uint8_t> driver,
        std::span<const MillenniumDosInt93EgaPortWrite> ports, std::uint64_t generation);
    [[nodiscard]] MillenniumDosVirtualVgaEonGraphicsControllerWriteResult
    execute_ega_f4_rectangle(std::span<const std::uint8_t> driver, std::uint64_t generation);
    [[nodiscard]] MillenniumDosVirtualVgaEonGraphicsControllerWriteResult
    execute_ega_file_panel_rectangle(std::span<const std::uint8_t> driver, std::uint64_t generation);
    [[nodiscard]] MillenniumDosVirtualVgaEonGraphicsControllerWriteResult
    execute_ega_colony_heading_rectangle(std::span<const std::uint8_t> driver, std::uint64_t generation);
    [[nodiscard]] MillenniumDosVirtualVgaEonGraphicsControllerWriteResult
    execute_ega_command_queue_rectangle(std::span<const std::uint8_t> driver,
        std::uint64_t generation, bool body);
    [[nodiscard]] MillenniumDosVirtualVgaEonGraphicsControllerWriteResult
    execute_ega_colony_body_rectangle(std::span<const std::uint8_t> driver, std::uint64_t generation);
    [[nodiscard]] MillenniumDosVirtualVgaEonGraphicsControllerWriteResult
    execute_ega_file_panel_init_rectangle(std::span<const std::uint8_t> driver, std::uint64_t generation);
    [[nodiscard]] MillenniumDosVirtualVgaEonGraphicsControllerWriteResult
    execute_ega_completed_outline_rectangle(std::span<const std::uint8_t> driver, std::uint64_t generation);
    [[nodiscard]] MillenniumDosVirtualVgaEonGraphicsControllerWriteResult
    execute_ega_f5_rectangle(std::span<const std::uint8_t> driver, std::uint64_t generation);
    [[nodiscard]] MillenniumDosVirtualVgaEonGraphicsControllerWriteResult
    execute_ega_secondary_special_rectangle(std::span<const std::uint8_t> driver, std::uint64_t generation);
    [[nodiscard]] MillenniumDosVirtualVgaEonGraphicsControllerWriteResult
    execute_ega_research_panel_rectangle(std::span<const std::uint8_t> driver,
        std::uint64_t generation, bool screen);
    [[nodiscard]] MillenniumDosVirtualVgaEonGraphicsControllerWriteResult
    execute_ega_research_panel_outline_ports(std::span<const std::uint8_t> driver,
        std::span<const MillenniumDosInt93EgaPortWrite> ports, std::uint64_t generation);
    [[nodiscard]] MillenniumDosVirtualVgaEonGraphicsControllerWriteResult
    execute_ega_status_cursor_ports(std::span<const std::uint8_t> game, std::uint64_t generation);
    MillenniumDosVirtualVgaEonCompatibilityService(
        std::uint64_t generation,
        MillenniumDosVirtualVgaEonStartupContract startup_contract);

    [[nodiscard]] MillenniumDosVirtualVgaEonFunctionZeroResult execute_function_zero(
        std::span<const std::uint8_t> exact_driver_bytes,
        std::span<const std::uint8_t> exact_title_bytes,
        const MillenniumDosVideoDriverEonCheckpoint& driver,
        const MillenniumDosVideoFunctionZeroEonCheckpoint& function_zero);

    [[nodiscard]] MillenniumDosVirtualVgaEonGraphicsControllerWriteResult
    execute_ega_graphics_controller_write(std::span<const std::uint8_t> exact_driver_bytes,
        std::uint64_t generation, std::uint16_t instruction_address,
        std::uint16_t port, std::uint16_t value);
    [[nodiscard]] MillenniumDosVirtualVgaEonGraphicsControllerWriteResult
    execute_ega_unaligned_map_mask_write(std::span<const std::uint8_t> exact_driver_bytes,
        std::uint64_t generation, std::uint8_t plane_mask);
    [[nodiscard]] MillenniumDosVirtualVgaEonGraphicsControllerWriteResult
    execute_ega_unaligned_bit_mask_write(std::span<const std::uint8_t> exact_driver_bytes,
        std::uint64_t generation, std::uint16_t instruction_address,
        std::uint8_t bit_mask);
    [[nodiscard]] MillenniumDosVirtualVgaEonGraphicsControllerWriteResult
    execute_ega_unaligned_restore_writes(std::span<const std::uint8_t> exact_driver_bytes,
        std::uint64_t generation);
    [[nodiscard]] MillenniumDosVirtualVgaEonGraphicsControllerWriteResult
    execute_ega_post_gx_clear_map_mask(std::span<const std::uint8_t> exact_driver_bytes,
        std::uint64_t generation);
    [[nodiscard]] MillenniumDosVirtualVgaEonGraphicsControllerWriteResult
    execute_ega_status_map_mask(std::span<const std::uint8_t> exact_game_bytes,
        std::uint64_t generation);
    [[nodiscard]] MillenniumDosVirtualVgaEonGraphicsControllerWriteResult
    execute_ega_panel_rectangle(std::span<const std::uint8_t> exact_driver_bytes,
        std::uint64_t generation);
    [[nodiscard]] MillenniumDosVirtualVgaEonGraphicsControllerWriteResult
    execute_ega_map_clear(std::span<const std::uint8_t> exact_driver_bytes,
        std::uint64_t generation);
    [[nodiscard]] MillenniumDosVirtualVgaEonGraphicsControllerWriteResult
    execute_ega_map_points(std::span<const std::uint8_t> exact_driver_bytes,
        std::uint64_t generation, std::uint8_t color, std::uint16_t points);
    [[nodiscard]] MillenniumDosVirtualVgaEonGraphicsControllerWriteResult
    execute_ega_post_gx_aligned_copy(std::span<const std::uint8_t> exact_driver_bytes,
        std::uint64_t generation, std::span<const MillenniumDosPostGxEgaPortWrite> writes);

    [[nodiscard]] const MillenniumDosVirtualVgaEonCheckpoint& checkpoint() const noexcept {
        return checkpoint_;
    }

private:
    [[nodiscard]] static bool query_mode(
        MillenniumDosVirtualVgaEonCheckpoint& state,
        std::uint16_t instruction_address, MillenniumDosVirtualVgaEonInt10Call& call);
    [[nodiscard]] static bool set_mode(
        MillenniumDosVirtualVgaEonCheckpoint& state,
        std::uint16_t instruction_address, std::uint8_t mode,
        MillenniumDosVirtualVgaEonInt10Call& call);

    MillenniumDosVirtualVgaEonCheckpoint checkpoint_;
};

} // namespace eon
