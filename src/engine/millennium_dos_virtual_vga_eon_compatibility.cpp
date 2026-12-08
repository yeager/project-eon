#include "engine/millennium_dos_virtual_vga_eon_compatibility.hpp"

#include "data/millennium_dos_video_driver.hpp"
#include "data/sha256.hpp"

#include <limits>
#include <stdexcept>

namespace eon {
namespace {

bool span_has_hash(const std::span<const std::uint8_t> bytes,
    const std::size_t offset, const std::size_t length,
    const std::string_view expected_hash) {
    if (offset > bytes.size() || length > bytes.size() - offset) return false;
    return to_hex(sha256(bytes.subspan(offset, length))) == expected_hash;
}

std::uint8_t text_columns_for_mode(const std::uint8_t mode) {
    switch (mode) {
    case 0x03: return 80;
    case 0x0e: return 80;
    case 0x13: return 40;
    default:
        throw std::runtime_error("Unsupported Eon virtual VGA mode query");
    }
}

} // namespace

MillenniumDosVirtualVgaEonCompatibilityService::
MillenniumDosVirtualVgaEonCompatibilityService(
    const std::uint64_t generation,
    const MillenniumDosVirtualVgaEonStartupContract startup_contract) {
    if (generation == 0
        || startup_contract
            != MillenniumDosVirtualVgaEonStartupContract::eon_host_initial_text_mode_03) {
        throw std::invalid_argument("Unsupported Eon virtual VGA startup contract");
    }
    checkpoint_.generation = generation;
    checkpoint_.startup_contract = startup_contract;
    checkpoint_.initial_mode = 0x03;
    checkpoint_.current_mode = 0x03;
    checkpoint_.active_display_page = 0;
    checkpoint_.active_text_columns = 80;
}

bool MillenniumDosVirtualVgaEonCompatibilityService::query_mode(
    MillenniumDosVirtualVgaEonCheckpoint& state,
    const std::uint16_t instruction_address,
    MillenniumDosVirtualVgaEonInt10Call& call) {
    if (call.operation != MillenniumDosVirtualVgaEonInt10Operation::query_mode_0f
        || instruction_address == 0) return false;
    call.driver_instruction_address = instruction_address;
    call.input_al = 0x0f;
    call.input_cx = state.function_zero_request_count;
    call.result_cx = state.function_zero_request_count;
    call.cx_preserved_by_eon_contract = true;
    call.result_al = state.current_mode;
    call.result_ah_columns = state.active_text_columns;
    call.result_bh_active_page = state.active_display_page;
    return true;
}

bool MillenniumDosVirtualVgaEonCompatibilityService::set_mode(
    MillenniumDosVirtualVgaEonCheckpoint& state,
    const std::uint16_t instruction_address, const std::uint8_t mode,
    MillenniumDosVirtualVgaEonInt10Call& call) {
    if (call.operation != MillenniumDosVirtualVgaEonInt10Operation::set_mode_00
        || instruction_address == 0 || (mode != 0x0e && mode != 0x13)) return false;
    call.driver_instruction_address = instruction_address;
    call.input_al = mode;
    call.input_cx = state.function_zero_request_count;
    call.result_cx = state.function_zero_request_count;
    call.cx_preserved_by_eon_contract = true;
    state.current_mode = mode;
    state.active_display_page = 0;
    state.active_text_columns = text_columns_for_mode(mode);
    state.requested_mode = mode;
    state.mode_set_accepted = true;
    state.ega_mode_register_profile = MillenniumDosVirtualVgaEonModeRegisterProfile::none;
    state.ega_sequencer_registers = {};
    state.ega_sequencer_known_mask = 0;
    state.ega_mode_graphics_controller_registers = {};
    state.ega_mode_graphics_controller_known_mask = 0;
    if (mode == 0x0e) {
        // Eon compatibility defaults from the documented EGA mode-$0e
        // register profile. These are modeled state, not BIOS port-write
        // observations. GC7 is only used for read-mode-one color compare;
        // GC8 is written by the title before each masked operation.
        state.ega_mode_register_profile =
            MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults;
        state.ega_sequencer_registers[2] = 0x0f;
        state.ega_sequencer_registers[4] = 0x06;
        state.ega_sequencer_known_mask = (1U << 2U) | (1U << 4U);
        // BIOS defaults for GC0..GC5 are zero in mode $0e. GC6's
        // graphics/map selection is derived from the mode definition.
        state.ega_mode_graphics_controller_known_mask = 0x007f;
        state.ega_mode_graphics_controller_registers[6] = 0x05;
    }
    return true;
}

MillenniumDosVirtualVgaEonGraphicsControllerWriteResult
MillenniumDosVirtualVgaEonCompatibilityService::execute_ega_graphics_controller_write(
    const std::span<const std::uint8_t> exact_driver_bytes,
    const std::uint64_t generation, const std::uint16_t instruction_address,
    const std::uint16_t port, const std::uint16_t value) {
    MillenniumDosVirtualVgaEonGraphicsControllerWriteResult result;
    result.checkpoint = checkpoint_;
    const auto fail = [&](const char* message) {
        result.error = message;
        result.checkpoint = checkpoint_;
        return result;
    };
    if (generation == 0 || generation != checkpoint_.generation
        || !checkpoint_.function_zero_complete || checkpoint_.original_bios_observed
        || checkpoint_.current_mode != 0x0e || instruction_address != 0x08ce
        || port != 0x03ce || static_cast<std::uint8_t>(value) != 0x03U
        || checkpoint_.ega_graphics_controller_write_count
            == std::numeric_limits<std::uint64_t>::max()) {
        return fail("Eon EGA graphics-controller write is outside the active function-six contract");
    }
    try {
        const auto driver = parse_millennium_dos_video_driver(
            exact_driver_bytes, MillenniumDosVideoDriverKind::ega640);
        if (driver.function_six_address != 0x08a6
            || exact_driver_bytes.size() <= instruction_address
            || exact_driver_bytes[instruction_address] != 0xefU) {
            return fail("Eon EGA graphics-controller OUT is not in the admitted driver");
        }
    } catch (const std::exception&) {
        return fail("Eon EGA graphics-controller driver bytes are not hash-admitted");
    }

    auto next = checkpoint_;
    constexpr std::uint8_t graphics_controller_index = 0x03;
    const auto data = static_cast<std::uint8_t>(value >> 8U);
    next.ega_graphics_controller_registers[graphics_controller_index] = data;
    next.ega_graphics_controller_known_mask = static_cast<std::uint16_t>(
        next.ega_graphics_controller_known_mask
            | static_cast<std::uint16_t>(1U << graphics_controller_index));
    next.ega_mode_graphics_controller_registers[graphics_controller_index] = data;
    next.ega_mode_graphics_controller_known_mask = static_cast<std::uint16_t>(
        next.ega_mode_graphics_controller_known_mask
            | static_cast<std::uint16_t>(1U << graphics_controller_index));
    ++next.ega_graphics_controller_write_count;
    next.last_ega_graphics_controller_instruction = instruction_address;
    next.last_ega_graphics_controller_port = port;
    next.last_ega_graphics_controller_value = value;
    next.ega_graphics_controller_write_is_eon_owned = true;
    checkpoint_ = next;
    result.accepted = true;
    result.checkpoint = checkpoint_;
    return result;
}

MillenniumDosVirtualVgaEonGraphicsControllerWriteResult
MillenniumDosVirtualVgaEonCompatibilityService::execute_ega_unaligned_map_mask_write(
    const std::span<const std::uint8_t> exact_driver_bytes,
    const std::uint64_t generation, const std::uint8_t plane_mask) {
    MillenniumDosVirtualVgaEonGraphicsControllerWriteResult result;
    result.checkpoint = checkpoint_;
    const auto fail = [&](const char* message) {
        result.error = message;
        result.checkpoint = checkpoint_;
        return result;
    };
    constexpr std::size_t routine_offset = 0x0a5d;
    constexpr std::size_t routine_size = 0x00d1;
    constexpr std::string_view routine_hash =
        "eebda597796fd3b5528fe6f1700589ca28f7cfb91c3d06ae7690c82df6fa5e7e";
    if (generation == 0 || generation != checkpoint_.generation
        || !checkpoint_.function_zero_complete || checkpoint_.original_bios_observed
        || checkpoint_.current_mode != 0x0e
        || checkpoint_.ega_mode_register_profile
            != MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults
        || (plane_mask != 0x01U && plane_mask != 0x02U
            && plane_mask != 0x04U && plane_mask != 0x08U)
        || exact_driver_bytes.size() != 4'632
        || exact_driver_bytes.size() - routine_offset < routine_size
        || !span_has_hash(exact_driver_bytes,routine_offset,routine_size,routine_hash)
        || exact_driver_bytes[0x0abe] != 0xefU) {
        return fail("Eon EGA unaligned map-mask write is outside the hash-bound route");
    }
    auto next = checkpoint_;
    next.ega_sequencer_registers[2] = plane_mask;
    next.ega_sequencer_known_mask = static_cast<std::uint8_t>(
        next.ega_sequencer_known_mask | (1U << 2U));
    checkpoint_ = next;
    result.accepted = true;
    result.checkpoint = checkpoint_;
    return result;
}

MillenniumDosVirtualVgaEonGraphicsControllerWriteResult
MillenniumDosVirtualVgaEonCompatibilityService::execute_ega_unaligned_bit_mask_write(
    const std::span<const std::uint8_t> exact_driver_bytes,
    const std::uint64_t generation, const std::uint16_t instruction_address,
    const std::uint8_t bit_mask) {
    MillenniumDosVirtualVgaEonGraphicsControllerWriteResult result;
    result.checkpoint = checkpoint_;
    const auto fail = [&](const char* message) {
        result.error = message;
        result.checkpoint = checkpoint_;
        return result;
    };
    constexpr std::size_t routine_offset = 0x0a5d;
    constexpr std::size_t routine_size = 0x00d1;
    constexpr std::string_view routine_hash =
        "eebda597796fd3b5528fe6f1700589ca28f7cfb91c3d06ae7690c82df6fa5e7e";
    if (generation == 0 || generation != checkpoint_.generation
        || !checkpoint_.function_zero_complete || checkpoint_.original_bios_observed
        || checkpoint_.current_mode != 0x0e
        || checkpoint_.ega_mode_register_profile
            != MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults
        || (instruction_address != 0x0adc && instruction_address != 0x0af0
            && instruction_address != 0x0b0a)
        || exact_driver_bytes.size() != 4'632
        || exact_driver_bytes.size() - routine_offset < routine_size
        || !span_has_hash(exact_driver_bytes,routine_offset,routine_size,routine_hash)
        || exact_driver_bytes[instruction_address] != 0xefU
        || checkpoint_.ega_graphics_controller_write_count
            == std::numeric_limits<std::uint64_t>::max()) {
        return fail("Eon EGA unaligned bit-mask write is outside the hash-bound route");
    }
    auto next = checkpoint_;
    next.ega_graphics_controller_registers[8] = bit_mask;
    next.ega_graphics_controller_known_mask = static_cast<std::uint16_t>(
        next.ega_graphics_controller_known_mask | (1U << 8U));
    next.ega_mode_graphics_controller_registers[8] = bit_mask;
    next.ega_mode_graphics_controller_known_mask = static_cast<std::uint16_t>(
        next.ega_mode_graphics_controller_known_mask | (1U << 8U));
    ++next.ega_graphics_controller_write_count;
    next.last_ega_graphics_controller_instruction = instruction_address;
    next.last_ega_graphics_controller_port = 0x03ce;
    next.last_ega_graphics_controller_value = static_cast<std::uint16_t>(
        (static_cast<std::uint16_t>(bit_mask) << 8U) | 0x08U);
    next.ega_graphics_controller_write_is_eon_owned = true;
    checkpoint_ = next;
    result.accepted = true;
    result.checkpoint = checkpoint_;
    return result;
}

MillenniumDosVirtualVgaEonGraphicsControllerWriteResult
MillenniumDosVirtualVgaEonCompatibilityService::execute_ega_unaligned_restore_writes(
    const std::span<const std::uint8_t> exact_driver_bytes,
    const std::uint64_t generation) {
    MillenniumDosVirtualVgaEonGraphicsControllerWriteResult result;
    result.checkpoint = checkpoint_;
    const auto fail = [&](const char* message) {
        result.error = message;
        result.checkpoint = checkpoint_;
        return result;
    };
    constexpr std::size_t restore_offset = 0x09ec;
    constexpr std::size_t restore_size = 0x0011;
    constexpr std::string_view restore_hash =
        "db39761947b81d8f6d85b90fd861d2c0895ffd77282513ff2a18f922759c5f76";
    if (generation == 0 || generation != checkpoint_.generation
        || !checkpoint_.function_zero_complete || checkpoint_.original_bios_observed
        || checkpoint_.current_mode != 0x0e
        || checkpoint_.ega_mode_register_profile
            != MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults
        || (checkpoint_.ega_sequencer_known_mask & (1U << 2U)) == 0
        || checkpoint_.ega_sequencer_registers[2] == 0
        || exact_driver_bytes.size() != 4'632
        || exact_driver_bytes.size() - restore_offset < restore_size
        || !span_has_hash(exact_driver_bytes,restore_offset,restore_size,restore_hash)
        || checkpoint_.ega_graphics_controller_write_count
            > std::numeric_limits<std::uint64_t>::max() - 3U) {
        return fail("Eon EGA unaligned register restore is outside the hash-bound route");
    }
    auto next = checkpoint_;
    next.ega_mode_graphics_controller_registers[3] = 0;
    next.ega_mode_graphics_controller_registers[8] = 0xff;
    next.ega_mode_graphics_controller_known_mask = static_cast<std::uint16_t>(
        next.ega_mode_graphics_controller_known_mask | (1U << 3U) | (1U << 8U));
    next.ega_graphics_controller_registers[3] = 0;
    next.ega_graphics_controller_registers[8] = 0xff;
    next.ega_graphics_controller_known_mask = static_cast<std::uint16_t>(
        next.ega_graphics_controller_known_mask | (1U << 3U) | (1U << 8U));
    next.ega_sequencer_registers[2] = 0x0f;
    next.ega_sequencer_known_mask = static_cast<std::uint8_t>(
        next.ega_sequencer_known_mask | (1U << 2U));
    next.ega_graphics_controller_write_count += 3U;
    next.last_ega_graphics_controller_instruction = 0x09f7;
    next.last_ega_graphics_controller_port = 0x03c4;
    next.last_ega_graphics_controller_value = 0x0f02;
    next.ega_graphics_controller_write_is_eon_owned = true;
    checkpoint_ = next;
    result.accepted = true;
    result.checkpoint = checkpoint_;
    return result;
}


MillenniumDosVirtualVgaEonFunctionZeroResult
MillenniumDosVirtualVgaEonCompatibilityService::execute_function_zero(
    const std::span<const std::uint8_t> exact_driver_bytes,
    const std::span<const std::uint8_t> exact_title_bytes,
    const MillenniumDosVideoDriverEonCheckpoint& driver,
    const MillenniumDosVideoFunctionZeroEonCheckpoint& function_zero) {
    MillenniumDosVirtualVgaEonFunctionZeroResult result;
    result.checkpoint = checkpoint_;
    const auto fail = [&](const char* message) {
        result.error = message;
        result.checkpoint = checkpoint_;
        return result;
    };

    constexpr std::string_view expected_title_hash =
        "3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6";
    constexpr std::size_t title_request_count_offset = 0x19c4;
    if (checkpoint_.function_zero_complete || function_zero.generation == 0
        || function_zero.generation != checkpoint_.generation
        || driver.driver_kind != function_zero.driver_kind
        || driver.provenance != function_zero.provenance
        || !driver.exact_leaf_hash_admitted || !driver.driver_bytes_loaded
        || !driver.eon_owned_vector_installed || function_zero.outcome
        || function_zero.completed_call_count != 0 || function_zero.backend_result
        || function_zero.initial_mode || function_zero.effective_mode
        || function_zero.original_bios_observed
        || exact_title_bytes.size() != 7022
        || to_hex(sha256(exact_title_bytes)) != expected_title_hash
        || exact_title_bytes[title_request_count_offset] != 1) {
        return fail("Eon virtual VGA requires the matching pending function-zero profile");
    }

    MillenniumDosVideoDriverProfile profile;
    try {
        profile = parse_millennium_dos_video_driver(exact_driver_bytes, driver.driver_kind);
    } catch (const std::exception&) {
        return fail("Eon virtual VGA driver bytes are not hash-admitted");
    }
    if (driver.admitted_byte_count != exact_driver_bytes.size()
        || driver.load_segment == 0 || driver.vector_segment != driver.load_segment
        || function_zero.driver_segment != driver.load_segment
        || !driver.video_mode_request.eon_provenance
        || driver.video_mode_request.sdl_applied
        || driver.video_mode_request.mode != profile.function_zero_video_mode) {
        return fail("Eon virtual VGA driver checkpoint does not match its exact leaf");
    }

    const auto profile_kind = profile.kind;
    const auto expected_mode = profile_kind == MillenniumDosVideoDriverKind::mcga
        ? std::uint8_t{0x13} : std::uint8_t{0x0e};
    if (function_zero.requested_mode != expected_mode
        || function_zero.calls[1].kind
            != MillenniumDosVideoFunctionZeroEonCallKind::set_mode
        || function_zero.calls[1].input_ax != expected_mode
        || function_zero.calls[1].input_ax_known_mask != 0xffff
        || function_zero.calls[1].instruction_address == 0
        || function_zero.calls[2].kind
            != MillenniumDosVideoFunctionZeroEonCallKind::verify_mode_query
        || function_zero.calls[2].instruction_address == 0
        || !function_zero.calls[2].will_execute
        || (function_zero.cached_mode_query_required
            && (function_zero.calls[0].kind
                    != MillenniumDosVideoFunctionZeroEonCallKind::cached_mode_query
                || !function_zero.calls[0].will_execute
                || function_zero.calls[0].instruction_address == 0))) {
        return fail("Eon virtual VGA function-zero call profile is not admitted");
    }

    auto next = checkpoint_;
    // The Eon COM image maps file +$19c4 to CS:$1ac4. Both admitted driver
    // leaves begin function zero by loading that byte into CX. This Eon BIOS
    // contract explicitly preserves CX across AH=$0f and AH=$00 calls.
    next.function_zero_request_count = exact_title_bytes[title_request_count_offset];
    if (function_zero.cached_mode_query_required) {
        auto& query = next.calls[next.call_count++];
        query.operation = MillenniumDosVirtualVgaEonInt10Operation::query_mode_0f;
        if (!query_mode(next, function_zero.calls[0].instruction_address, query))
            return fail("Eon virtual VGA rejected the cached-mode AH=0F call");
    }

    auto& set = next.calls[next.call_count++];
    set.operation = MillenniumDosVirtualVgaEonInt10Operation::set_mode_00;
    if (!set_mode(next, function_zero.calls[1].instruction_address, expected_mode, set))
        return fail("Eon virtual VGA rejected the hash-bound AH=00 mode request");

    auto& verify = next.calls[next.call_count++];
    verify.operation = MillenniumDosVirtualVgaEonInt10Operation::query_mode_0f;
    if (!query_mode(next, function_zero.calls[2].instruction_address, verify)
        || verify.result_al != expected_mode) {
        checkpoint_ = next;
        return fail("Eon virtual VGA failed the hash-bound AH=0F mode verification");
    }

    next.function_zero_complete = true;
    if (next.function_zero_request_count != 1
        || next.calls[next.call_count - 1].result_cx != 1) {
        checkpoint_ = next;
        return fail("Eon virtual VGA only implements the hash-bound count-one path");
    }
    if (profile_kind == MillenniumDosVideoDriverKind::ega640
        && (expected_mode & 0x80U) == 0) {
        // The Eon INT 10h contract implements the documented mode-$0e
        // clear as owned planar-memory effects in the runtime coordinator.
        next.ega_mode_memory_clear_completed = true;
        next.ega_mode_memory_clear_byte_count = 4U * 16'000U;
    }

    MillenniumDosVirtualVgaEonPrivateInt91Return private_return;
    private_return.generation = next.generation;
    private_return.startup_flags = 0x0202;
    private_return.driver_return_flags = 0x0202;
    private_return.wrapper_return_address = 0x1b98;
    private_return.next_request_ax = 0x0004;
    private_return.next_request_bx = 0x1ac5;
    private_return.next_interrupt_address = 0x0127;
    private_return.caller_word_1a9c = profile_kind == MillenniumDosVideoDriverKind::mcga
        ? 0x0101 : 0x0401;
    private_return.driver_return_ax = private_return.caller_word_1a9c;
    private_return.caller_byte_1aaa = static_cast<std::uint8_t>(private_return.driver_return_ax >> 8U);
    private_return.caller_byte_0107 = private_return.caller_byte_1aaa;
    private_return.caller_word_1aa0 = 0xda00;
    private_return.selected_mode_callee =
        (private_return.driver_return_ax & 0x00ffU) == 1 ? 0x1ac6 : 0x1ada;
    // The title's CMP AL,1 yields ZF=PF=1 for AL=1; all subsequent branch,
    // MOV, PUSH, and CALL instructions through the next INT preserve FLAGS.
    private_return.next_request_flags = 0x0246;
    private_return.next_wrapper_return_address =
        private_return.selected_mode_callee == 0x1ac6 ? 0x1ad1 : 0x1ae5;
    if (profile_kind == MillenniumDosVideoDriverKind::mcga) {
        if (!span_has_hash(exact_driver_bytes, 0x0209, 0x10,
                "9784a01ef81f2c8a28c358ee45be3152583cecf09597eed05c8b4fa2ef9922e8")
            || !span_has_hash(exact_driver_bytes, 0x023d, 0x0f,
                "ae64033de75339c4fba83f0663e0b84776ed8c1dfc54b190c772cfb9982ce23d")) {
            return fail("MCGA count-one function-zero continuation hash mismatch");
        }
        private_return.driver_store_offset = 0x00ac;
        private_return.driver_store_value = 1;
    } else {
        if (!span_has_hash(exact_driver_bytes, 0x01eb, 0x1c,
                "ed81c48dd6c1c2746d24ba17712787f679c3e0ecad7c7bfff5517f729e2fd71f")
            || !span_has_hash(exact_driver_bytes, 0x022e, 0x07,
                "95351aea2a6e098b77833519af453ff759b1ceb9d68f14ebf225dc1f623110ef")) {
            return fail("EGA640 count-one function-zero continuation hash mismatch");
        }
        private_return.driver_store_offset = 0x008a;
        private_return.driver_store_value = 1;
        private_return.second_driver_store = std::pair<std::uint16_t, std::uint8_t>{0x0192, 0};
    }
    next.private_int91_return = private_return;
    next.private_int91_return_created = true;
    checkpoint_ = next;
    result.accepted = true;
    result.checkpoint = checkpoint_;
    result.backend_result = MillenniumDosVideoFunctionZeroEonBackendResult{
        checkpoint_.initial_mode, checkpoint_.current_mode, checkpoint_.mode_set_accepted};
    return result;
}

} // namespace eon
