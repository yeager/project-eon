#include "engine/millennium_dos_virtual_vga_eon_compatibility.hpp"
#include "engine/millennium_dos_int93_text_session.hpp"
#include "engine/millennium_dos_post_gx_ega_copy_eon.hpp"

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

MillenniumDosVirtualVgaEonGraphicsControllerWriteResult
MillenniumDosVirtualVgaEonCompatibilityService::execute_ega_status_cursor_ports(
    const std::span<const std::uint8_t> game, const std::uint64_t generation) {
    MillenniumDosVirtualVgaEonGraphicsControllerWriteResult result;
    result.error = "Status cursor requires the admitted EGA mode and game port sites";
    if (!generation || checkpoint_.generation != generation || checkpoint_.current_mode != 0x0e
        || checkpoint_.original_bios_observed || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || checkpoint_.ega_graphics_controller_write_count > std::numeric_limits<std::uint64_t>::max() - 8U)
        return result;
    const auto& gc = checkpoint_.ega_mode_graphics_controller_registers;
    constexpr unsigned required = (1U << 1U) | (1U << 3U) | (1U << 5U) | (1U << 8U);
    if ((checkpoint_.ega_mode_graphics_controller_known_mask & required) != required
        || gc[1] || gc[3] || (gc[5] & 3U) || gc[8] != 0xff) return result;
    // The cursor selects each read plane and write mask in order.
    for (unsigned plane = 0; plane < 4; ++plane) {
        checkpoint_.ega_mode_graphics_controller_registers[4] = static_cast<std::uint8_t>(plane);
        checkpoint_.ega_graphics_controller_registers[4] = static_cast<std::uint8_t>(plane);
        checkpoint_.ega_sequencer_registers[2] = static_cast<std::uint8_t>(1U << plane);
    }
    checkpoint_.ega_mode_graphics_controller_known_mask |= 1U << 4U;
    checkpoint_.ega_graphics_controller_known_mask |= 1U << 4U;
    checkpoint_.ega_sequencer_known_mask |= 1U << 2U;
    checkpoint_.ega_graphics_controller_write_count += 8U;
    checkpoint_.last_ega_graphics_controller_instruction = 0x0dc1;
    checkpoint_.last_ega_graphics_controller_port = 0x03cf;
    checkpoint_.last_ega_graphics_controller_value = 3;
    checkpoint_.ega_graphics_controller_write_is_eon_owned = true;
    result.accepted = true;
    result.error.clear();
    result.checkpoint = checkpoint_;
    return result;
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
        (static_cast<unsigned>(bit_mask) << 8U) | 0x08U);
    next.ega_graphics_controller_write_is_eon_owned = true;
    checkpoint_ = next;
    result.accepted = true;
    result.checkpoint = checkpoint_;
    return result;
}

MillenniumDosVirtualVgaEonGraphicsControllerWriteResult
MillenniumDosVirtualVgaEonCompatibilityService::execute_ega_post_gx_aligned_copy(
    const std::span<const std::uint8_t> driver, const std::uint64_t generation,
    const std::span<const MillenniumDosPostGxEgaPortWrite> writes) {
    MillenniumDosVirtualVgaEonGraphicsControllerWriteResult result;
    result.checkpoint = checkpoint_;
    const auto& state = checkpoint_;
    const auto& gc = state.ega_mode_graphics_controller_registers;
    constexpr std::uint16_t required = (1U << 1U) | (1U << 5U) | (1U << 8U);
    if (!generation || generation != state.generation || !state.function_zero_complete
        || state.original_bios_observed || state.current_mode != 0x0e
        || state.ega_mode_register_profile != MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults
        || (state.ega_mode_graphics_controller_known_mask & required) != required
        || gc[1] != 0 || (gc[5] & 3U) != 0 || gc[8] != 0xff || writes.size() < 10
        || writes.size() > 8U + 12U * 65535U
        || state.ega_graphics_controller_write_count > std::numeric_limits<std::uint64_t>::max() - writes.size()) {
        result.error = "Eon EGA aligned copy requires known write-mode-zero device state";
        return result;
    }
    try {
        const auto profile = parse_millennium_dos_video_driver(driver, MillenniumDosVideoDriverKind::ega640);
        if (profile.function_six_address != 0x08a6 || driver[0x08ce] != 0xef
            || driver[0x09a3] != 0xef || driver[0x09c2] != 0xef
            || driver[0x09f2] != 0xef || driver[0x09f6] != 0xef || driver[0x09fc] != 0xef) {
            result.error = "Eon EGA aligned copy port sites differ from the admitted driver";
            return result;
        }
    } catch (const std::exception&) {
        result.error = "Eon EGA aligned copy driver is not admitted";
        return result;
    }
    const auto matches = [&](const std::size_t i, const std::uint16_t instruction,
        const std::uint16_t port, const std::uint16_t value) {
        return writes[i].instruction == instruction && writes[i].port == port && writes[i].value == value;
    };
    if (matches(0, 0x108c, 0x03c4, 0x0f02)) {
        if (writes.size() != 11 || driver[0x108c] != 0xef || driver[0x1092] != 0xef
            || driver[0x10fe] != 0xef || driver[0x1102] != 0xef || driver[0x1120] != 0xef
            || driver[0x1028] != 0xef || driver[0x102c] != 0xef || driver[0x1032] != 0xef
            || !matches(1, 0x1092, 0x03ce, 0x0803) || !matches(2, 0x10fe, 0x03ce, 0x1003)
            || !matches(3, 0x1102, 0x03ce, 0xff08) || !matches(8, 0x1028, 0x03ce, 0)
            || !matches(9, 0x102c, 0x03ce, 0xff08) || !matches(10, 0x1032, 0x03c4, 0x0f02)) {
            result.error = "Eon EGA shifted masked sprite port sequence differs"; return result;
        }
        for (unsigned plane = 0; plane < 4; ++plane)
            if (!matches(4U + plane, 0x1120, 0x03c4, static_cast<std::uint16_t>(((1U << plane) << 8U) | 2U))) {
                result.error = "Eon EGA shifted masked sprite plane differs"; return result;
            }
    } else if (matches(0, 0x0f72, 0x03c4, 0x0f02)) {
        // $0e9b full-byte masked sprite. The mask pass is followed by
        // four plane passes, each with a bit-mask write for every row.
        if (writes.size() < 14 || (writes.size() - 10U) % 4U || (writes.size() - 10U) / 4U > 200U
            || driver[0x0f72] != 0xef || driver[0x0f78] != 0xef || driver[0x0fba] != 0xef
            || driver[0x0fd4] != 0xef || driver[0x0fe4] != 0xef || driver[0x1028] != 0xef
            || driver[0x102c] != 0xef || driver[0x1032] != 0xef
            || !matches(1, 0x0f78, 0x03ce, 0x0803) || !matches(2, 0x0fba, 0x03ce, 0x1003)) {
            result.error = "Eon EGA masked sprite port prefix differs from the admitted route";
            return result;
        }
        const auto rows = (writes.size() - 10U) / 4U;
        std::size_t cursor = 3;
        for (unsigned plane = 0; plane < 4; ++plane) {
            if (!matches(cursor++, 0x0fd4, 0x03c4, static_cast<std::uint16_t>(((1U << plane) << 8U) | 2U))) {
                result.error = "Eon EGA masked sprite plane selection differs"; return result;
            }
            for (std::size_t row = 0; row < rows; ++row)
                if (!matches(cursor++, 0x0fe4, 0x03ce, 0xff08)) {
                    result.error = "Eon EGA masked sprite row differs"; return result;
                }
        }
        if (!matches(cursor++, 0x1028, 0x03ce, 0x0003) || !matches(cursor++, 0x102c, 0x03ce, 0xff08)
            || !matches(cursor++, 0x1032, 0x03c4, 0x0f02) || cursor != writes.size()) {
            result.error = "Eon EGA masked sprite cleanup differs"; return result;
        }
    } else {
    const bool sprite_xor = matches(0, 0x08ce, 0x03ce, 0x1803);
    std::size_t row_writes = 1;
    if (sprite_xor) {
        std::size_t cursor = 2;
        if (cursor < writes.size() && writes[cursor].instruction == 0x0a21) ++cursor;
        if (cursor >= writes.size() || writes[cursor++].instruction != 0x0a29) {
            result.error = "Eon EGA sprite row is missing its full mask";
            return result;
        }
        if (cursor < writes.size() && writes[cursor].instruction == 0x0a3c) ++cursor;
        row_writes = cursor - 2U;
    } else {
        std::size_t cursor = 2;
        if (cursor < writes.size() && writes[cursor].instruction == 0x09b8) ++cursor;
        if (cursor >= writes.size() || writes[cursor++].instruction != 0x09c2) {
            result.error = "Eon EGA aligned row is missing its full mask";
            return result;
        }
        if (cursor < writes.size() && writes[cursor].instruction == 0x09ce) ++cursor;
        row_writes = cursor - 2U;
    }
    // Both aligned paths select each of four planes once and issue the
    // bit-mask write for each row. The XOR path may add edge masks.
    const bool valid_size = (writes.size() - 8U) % (4U * row_writes) == 0;
    if (!valid_size) {
        result.error = "Eon EGA aligned copy port count differs from the admitted route";
        return result;
    }
    const auto rows = (writes.size() - 8U) / (4U * row_writes);
    if (!rows || rows > 65535U) {
        result.error = "Eon EGA sprite row count exceeds the admitted range";
        return result;
    }
    const auto cleanup = writes.size() - 3U;
    if (sprite_xor && ((state.ega_mode_graphics_controller_known_mask & (1U << 3U)) == 0
        || gc[3] != 0x18 || driver[0x0a0d] != 0xef || driver[0x0a29] != 0xef)) {
        result.error = "Eon EGA sprite XOR port sites or register state differ";
        return result;
    }
    if ((!sprite_xor && !matches(0, 0x08ce, 0x03ce, 0x0003))
        || !matches(cleanup, 0x09f2, 0x03ce, 0x0003) || !matches(cleanup + 1U, 0x09f6, 0x03ce, 0xff08)
        || !matches(cleanup + 2U, 0x09fc, 0x03c4, 0x0f02)) {
        result.error = "Eon EGA aligned copy port sequence differs from the admitted route";
        return result;
    }
    for (std::size_t plane = 0; plane < 4; ++plane) {
        const auto start = 1U + plane * (1U + rows * row_writes);
        if (!matches(start, sprite_xor ? 0x0a0d : 0x09a3, 0x03c4,
                static_cast<std::uint16_t>(((1U << plane) << 8U) | 2U))) {
            result.error = "Eon EGA aligned copy plane sequence differs from the admitted route";
            return result;
        }
        for (std::size_t row = 0; row < rows; ++row) {
            auto cursor = start + 1U + row * row_writes;
            if (!sprite_xor && writes[2].instruction == 0x09b8) {
                if (!matches(cursor++, 0x09b8, 0x03ce, writes[2].value)
                    || (writes[2].value & 0xffU) != 8U || (writes[2].value >> 8U) == 0xffU) {
                    result.error = "Eon EGA aligned first mask differs from the admitted route";
                    return result;
                }
            }
            if (sprite_xor && writes[2].instruction == 0x0a21) {
                if (!matches(cursor++, 0x0a21, 0x03ce, writes[2].value)
                    || (writes[2].value & 0xffU) != 8U || (writes[2].value >> 8U) == 0xffU) {
                    result.error = "Eon EGA sprite first mask differs from the admitted route";
                    return result;
                }
            }
            if (!matches(cursor++, sprite_xor ? 0x0a29 : 0x09c2, 0x03ce, 0xff08)
                || (!sprite_xor && cursor < start + 1U + (row + 1U) * row_writes
                    && (!matches(cursor++, 0x09ce, 0x03ce, writes[writes[2].instruction == 0x09b8 ? 4U : 3U].value)
                        || (writes[writes[2].instruction == 0x09b8 ? 4U : 3U].value & 0xffU) != 8U
                        || (writes[writes[2].instruction == 0x09b8 ? 4U : 3U].value >> 8U) == 0
                        || (writes[writes[2].instruction == 0x09b8 ? 4U : 3U].value >> 8U) == 0xffU))
                || (sprite_xor && cursor < start + 1U + (row + 1U) * row_writes
                    && (!matches(cursor++, 0x0a3c, 0x03ce, writes[2U + row_writes - 1U].value)
                        || (writes[2U + row_writes - 1U].value & 0xffU) != 8U
                        || (writes[2U + row_writes - 1U].value >> 8U) == 0))
                || cursor != start + 1U + (row + 1U) * row_writes) {
                result.error = "Eon EGA aligned copy row sequence differs from the admitted route";
                return result;
            }
        }
    }
    }
    auto next = state;
    for (const auto& write : writes) {
        const auto index = static_cast<std::uint8_t>(write.value & 0xffU);
        const auto value = static_cast<std::uint8_t>(write.value >> 8U);
        if (write.port == 0x03ce) {
            next.ega_mode_graphics_controller_registers[index] = value;
            next.ega_graphics_controller_registers[index] = value;
            next.ega_mode_graphics_controller_known_mask = static_cast<std::uint16_t>(
                next.ega_mode_graphics_controller_known_mask | (1U << index));
            next.ega_graphics_controller_known_mask = static_cast<std::uint16_t>(
                next.ega_graphics_controller_known_mask | (1U << index));
        } else {
            next.ega_sequencer_registers[index] = value;
            next.ega_sequencer_known_mask = static_cast<std::uint8_t>(
                next.ega_sequencer_known_mask | (1U << index));
        }
        ++next.ega_graphics_controller_write_count;
        next.last_ega_graphics_controller_instruction = write.instruction;
        next.last_ega_graphics_controller_port = write.port;
        next.last_ega_graphics_controller_value = write.value;
    }
    next.ega_graphics_controller_write_is_eon_owned = true;
    checkpoint_ = next;
    result.checkpoint = next;
    result.accepted = true;
    return result;
}

MillenniumDosVirtualVgaEonGraphicsControllerWriteResult
MillenniumDosVirtualVgaEonCompatibilityService::execute_ega_f4_screen_save(
    const std::span<const std::uint8_t> driver, const std::uint64_t generation) {
    MillenniumDosVirtualVgaEonGraphicsControllerWriteResult result;
    result.checkpoint = checkpoint_;
    const auto& state = checkpoint_;
    result.error = "F4 screen save requires owned EGA read mode";
    if (!generation || generation != state.generation || !state.function_zero_complete
        || state.original_bios_observed || state.current_mode != 0x0e
        || !(state.ega_mode_graphics_controller_known_mask & (1U << 5U))
        || (state.ega_mode_graphics_controller_registers[5] & 8U)
        || state.ega_graphics_controller_write_count > UINT64_MAX - 5U) return result;
    try { static_cast<void>(parse_millennium_dos_video_driver(driver, MillenniumDosVideoDriverKind::ega640)); }
    catch (const std::exception&) { return result; }
    auto next = state;
    next.ega_mode_graphics_controller_registers[4] = 3;
    next.ega_graphics_controller_registers[4] = 3;
    next.ega_mode_graphics_controller_known_mask |= 1U << 4U;
    next.ega_graphics_controller_known_mask |= 1U << 4U;
    next.ega_graphics_controller_write_count += 5U;
    next.last_ega_graphics_controller_instruction = 0x4bcb;
    next.last_ega_graphics_controller_port = 0x03cf;
    next.last_ega_graphics_controller_value = 3;
    next.ega_graphics_controller_write_is_eon_owned = true;
    checkpoint_ = next;
    result.checkpoint = next; result.accepted = true; result.error.clear();
    return result;
}

MillenniumDosVirtualVgaEonGraphicsControllerWriteResult
MillenniumDosVirtualVgaEonCompatibilityService::execute_ega_f4_selected_text_ports(
    const std::span<const std::uint8_t> driver, const std::span<const MillenniumDosInt93EgaPortWrite> ports,
    const std::uint64_t generation) {
    MillenniumDosVirtualVgaEonGraphicsControllerWriteResult result;
    result.checkpoint = checkpoint_;
    result.error = "F4 glyph ports require the admitted EG6 driver sequence";
    constexpr std::array<MillenniumDosInt93EgaPortWrite, 12> expected{{
        {0x3ce, 4}, {0x3c4, 2}, {0x3c5, 1}, {0x3cf, 0}, {0x3c5, 2}, {0x3cf, 0},
        {0x3c5, 4}, {0x3cf, 0}, {0x3c5, 8}, {0x3cf, 0}, {0x3c4, 2}, {0x3c5, 15}}};
    if (!generation || checkpoint_.generation != generation || checkpoint_.current_mode != 0x0e
        || !checkpoint_.function_zero_complete || checkpoint_.original_bios_observed || ports.size() != expected.size()
        || checkpoint_.ega_graphics_controller_write_count > UINT64_MAX - 5U || driver.size() != 2040
        || to_hex(sha256(driver)) != "063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20") return result;
    for (std::size_t i = 0; i < ports.size(); ++i)
        if (ports[i].port != expected[i].port || ports[i].value != expected[i].value) return result;
    checkpoint_.ega_mode_graphics_controller_registers[4] = 0;
    checkpoint_.ega_graphics_controller_registers[4] = 0;
    checkpoint_.ega_mode_graphics_controller_known_mask |= 1U << 4U;
    checkpoint_.ega_graphics_controller_known_mask |= 1U << 4U;
    checkpoint_.ega_sequencer_registers[2] = 15; checkpoint_.ega_sequencer_known_mask |= 1U << 2U;
    checkpoint_.ega_graphics_controller_write_count += 5U;
    checkpoint_.last_ega_graphics_controller_instruction = 0x0771;
    checkpoint_.last_ega_graphics_controller_port = 0x03cf; checkpoint_.last_ega_graphics_controller_value = 0;
    checkpoint_.ega_graphics_controller_write_is_eon_owned = true;
    result.checkpoint = checkpoint_; result.accepted = true; result.error.clear(); return result;
}

MillenniumDosVirtualVgaEonGraphicsControllerWriteResult
MillenniumDosVirtualVgaEonCompatibilityService::execute_ega_opaque_text_ports(
    const std::span<const std::uint8_t> driver, const std::span<const MillenniumDosInt93EgaPortWrite> ports,
    const std::uint64_t generation) {
    MillenniumDosVirtualVgaEonGraphicsControllerWriteResult result;
    result.checkpoint = checkpoint_;
    result.error = "Opaque glyph ports require the admitted EG6 AH=1 sequence";
    // AH=1 selects each plane for each of eight glyph rows, then restores
    // the sequencer map mask. It makes no graphics-controller writes.
    if (!generation || checkpoint_.generation != generation || checkpoint_.current_mode != 0x0e
        || !checkpoint_.function_zero_complete || checkpoint_.original_bios_observed
        || checkpoint_.ega_mode_register_profile != MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults
        || ports.size() != 66 || driver.size() != 2040 || to_hex(sha256(driver))
            != "063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20") return result;
    std::size_t n = 0;
    for (unsigned row = 0; row < 8; ++row) for (unsigned plane = 0; plane < 4; ++plane) {
        if (ports[n++] != MillenniumDosInt93EgaPortWrite{0x03c4, 2}
            || ports[n++] != MillenniumDosInt93EgaPortWrite{0x03c5, static_cast<std::uint8_t>(1U << plane)}) return result;
    }
    if (ports[n++] != MillenniumDosInt93EgaPortWrite{0x03c4, 2}
        || ports[n] != MillenniumDosInt93EgaPortWrite{0x03c5, 15}) return result;
    checkpoint_.ega_sequencer_registers[2] = 15;
    checkpoint_.ega_sequencer_known_mask |= 1U << 2U;
    result.checkpoint = checkpoint_; result.accepted = true; result.error.clear(); return result;
}

MillenniumDosVirtualVgaEonGraphicsControllerWriteResult
MillenniumDosVirtualVgaEonCompatibilityService::execute_ega_f4_selected_highlight(
    const std::span<const std::uint8_t> driver, const std::uint64_t generation) {
    MillenniumDosVirtualVgaEonGraphicsControllerWriteResult result;
    result.checkpoint = checkpoint_;
    result.error = "F4 selected highlight port count exceeds owned state";
    constexpr std::uint64_t extra = (152U - 34U) * 6U;
    if (checkpoint_.ega_graphics_controller_write_count > UINT64_MAX - (221U + extra)) return result;
    result = execute_ega_panel_rectangle(driver, generation);
    if (!result.accepted) return result;
    checkpoint_.ega_graphics_controller_write_count += extra;
    result.checkpoint = checkpoint_; return result;
}

MillenniumDosVirtualVgaEonGraphicsControllerWriteResult
MillenniumDosVirtualVgaEonCompatibilityService::execute_ega_f4_screen_restore(
    const std::span<const std::uint8_t> driver, const std::uint64_t generation) {
    MillenniumDosVirtualVgaEonGraphicsControllerWriteResult result;
    result.checkpoint = checkpoint_;
    result.error = "F4 restore requires owned EGA sequencer state";
    const auto& state = checkpoint_;
    if (!generation || generation != state.generation || !state.function_zero_complete
        || state.original_bios_observed || state.current_mode != 0x0e) return result;
    try { static_cast<void>(parse_millennium_dos_video_driver(driver, MillenniumDosVideoDriverKind::ega640)); }
    catch (const std::exception&) { return result; }
    checkpoint_.ega_sequencer_registers[2] = 8;
    checkpoint_.ega_sequencer_known_mask |= 1U << 2U;
    result.checkpoint = checkpoint_;
    result.accepted = true; result.error.clear(); return result;
}

MillenniumDosVirtualVgaEonGraphicsControllerWriteResult
MillenniumDosVirtualVgaEonCompatibilityService::execute_ega_completed_outline_rectangle(
    const std::span<const std::uint8_t> driver, const std::uint64_t generation) {
    MillenniumDosVirtualVgaEonGraphicsControllerWriteResult result;
    constexpr std::uint64_t count = 17U + 6U * 120U;
    if (checkpoint_.ega_graphics_controller_write_count > UINT64_MAX - count) return result;
    result = execute_ega_panel_rectangle(driver, generation);
    if (!result.accepted) return result;
    checkpoint_.ega_graphics_controller_write_count += count - 221U;
    result.checkpoint = checkpoint_;
    return result;
}

MillenniumDosVirtualVgaEonGraphicsControllerWriteResult
MillenniumDosVirtualVgaEonCompatibilityService::execute_ega_file_panel_init_rectangle(
    const std::span<const std::uint8_t> driver, const std::uint64_t generation) {
    MillenniumDosVirtualVgaEonGraphicsControllerWriteResult result;
    constexpr std::uint64_t count = 17U + 6U * 48U;
    if (checkpoint_.ega_graphics_controller_write_count > UINT64_MAX - count) return result;
    result = execute_ega_panel_rectangle(driver, generation);
    if (!result.accepted) return result;
    checkpoint_.ega_graphics_controller_write_count += count - 221U;
    result.checkpoint = checkpoint_;
    return result;
}

MillenniumDosVirtualVgaEonGraphicsControllerWriteResult
MillenniumDosVirtualVgaEonCompatibilityService::execute_ega_command_queue_rectangle(
    const std::span<const std::uint8_t> driver, const std::uint64_t generation, const bool body) {
    MillenniumDosVirtualVgaEonGraphicsControllerWriteResult result;
    result.checkpoint = checkpoint_;
    result.error = "Command queue rectangle exceeds the owned port count";
    const std::uint64_t count = 17U + 6U * (body ? 114U : 24U);
    if (checkpoint_.ega_graphics_controller_write_count > UINT64_MAX - 221U - count) return result;
    result = execute_ega_panel_rectangle(driver, generation);
    if (!result.accepted) return result;
    checkpoint_.ega_graphics_controller_write_count -= 221U;
    checkpoint_.ega_graphics_controller_write_count += count;
    result.checkpoint = checkpoint_;
    return result;
}

MillenniumDosVirtualVgaEonGraphicsControllerWriteResult
MillenniumDosVirtualVgaEonCompatibilityService::execute_ega_colony_heading_rectangle(
    const std::span<const std::uint8_t> driver, const std::uint64_t generation) {
    MillenniumDosVirtualVgaEonGraphicsControllerWriteResult result;
    constexpr std::uint64_t count = 17U + 6U * 16U;
    if (checkpoint_.ega_graphics_controller_write_count > UINT64_MAX - count) return result;
    result = execute_ega_panel_rectangle(driver, generation);
    if (!result.accepted) return result;
    checkpoint_.ega_graphics_controller_write_count -= 221U - count;
    result.checkpoint = checkpoint_;
    return result;
}

MillenniumDosVirtualVgaEonGraphicsControllerWriteResult
MillenniumDosVirtualVgaEonCompatibilityService::execute_ega_colony_body_rectangle(
    const std::span<const std::uint8_t> driver, const std::uint64_t generation) {
    MillenniumDosVirtualVgaEonGraphicsControllerWriteResult result;
    constexpr std::uint64_t count = 17U + 6U * 90U;
    if (checkpoint_.ega_graphics_controller_write_count > UINT64_MAX - count) return result;
    result = execute_ega_panel_rectangle(driver, generation);
    if (!result.accepted) return result;
    checkpoint_.ega_graphics_controller_write_count += count - 221U;
    result.checkpoint = checkpoint_;
    return result;
}

MillenniumDosVirtualVgaEonGraphicsControllerWriteResult
MillenniumDosVirtualVgaEonCompatibilityService::execute_ega_file_panel_rectangle(
    const std::span<const std::uint8_t> driver, const std::uint64_t generation) {
    MillenniumDosVirtualVgaEonGraphicsControllerWriteResult result;
    constexpr std::uint64_t count = 17U + 6U * 76U;
    if (checkpoint_.ega_graphics_controller_write_count > UINT64_MAX - count) return result;
    result = execute_ega_panel_rectangle(driver, generation);
    if (!result.accepted) return result;
    checkpoint_.ega_graphics_controller_write_count += count - 221U;
    result.checkpoint = checkpoint_;
    return result;
}

MillenniumDosVirtualVgaEonGraphicsControllerWriteResult
MillenniumDosVirtualVgaEonCompatibilityService::execute_ega_f4_rectangle(
    const std::span<const std::uint8_t> driver, const std::uint64_t generation) {
    MillenniumDosVirtualVgaEonGraphicsControllerWriteResult result;
    result.checkpoint = checkpoint_;
    result.error = "F4 rectangle port count exceeds the owned state";
    // The aligned $0c/$07 passes use the same setup and six GC writes per
    // row as the panel rectangle. F4 expands to 128 rows.
    constexpr std::uint64_t extra = (128U - 34U) * 6U;
    if (checkpoint_.ega_graphics_controller_write_count > UINT64_MAX - (221U + extra)) return result;
    result = execute_ega_panel_rectangle(driver, generation);
    if (!result.accepted) return result;
    checkpoint_.ega_graphics_controller_write_count += extra;
    result.checkpoint = checkpoint_;
    return result;
}

MillenniumDosVirtualVgaEonGraphicsControllerWriteResult
MillenniumDosVirtualVgaEonCompatibilityService::execute_ega_research_panel_outline_ports(
    const std::span<const std::uint8_t> driver, const std::span<const MillenniumDosInt93EgaPortWrite> ports,
    const std::uint64_t generation) {
    MillenniumDosVirtualVgaEonGraphicsControllerWriteResult result;
    result.checkpoint = checkpoint_;
    const auto& state = checkpoint_;
    result.error = "Research outline requires the owned EGA function-seven port sequence";
    if (!generation || generation != state.generation || !state.function_zero_complete
        || state.original_bios_observed || state.current_mode != 0x0e
        || state.ega_mode_register_profile != MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults
        || (state.ega_mode_graphics_controller_known_mask & 0x60U) != 0x60U
        || state.ega_mode_graphics_controller_registers[5] != 0
        || state.ega_mode_graphics_controller_registers[6] != 5
        || !(state.ega_sequencer_known_mask & 4U) || state.ega_sequencer_registers[2] > 15
        || ports.size() != 386 || state.ega_graphics_controller_write_count > UINT64_MAX - 193U)
        return result;
    try {
        static_cast<void>(parse_millennium_dos_video_driver(driver, MillenniumDosVideoDriverKind::ega640));
        for (const auto offset : {0x5e5U, 0x5e9U, 0x5f0U, 0x64bU, 0x653U, 0x66dU, 0x66fU, 0x672U, 0x676U})
            if (driver[offset] != 0xef) return result;
    } catch (const std::exception&) { return result; }
    std::size_t n = 0;
    const auto match = [&](std::uint8_t index, std::uint8_t value) {
        return ports[n++] == MillenniumDosInt93EgaPortWrite{0x3ce, index}
            && ports[n++] == MillenniumDosInt93EgaPortWrite{0x3cf, value};
    };
    if (!match(0, 0) || !match(1, 15) || !match(3, 0)) return result;
    for (unsigned row = 0; row < 93; ++row)
        if (!match(8, 0xff) || !match(8, 0xff)) return result;
    if (!match(0, 0) || !match(1, 0) || !match(3, 0) || !match(8, 0xff) || n != ports.size())
        return result;
    auto next = state;
    // The game calls $4d8, which tail-jumps to $498 with AL=$0f.
    // The cursor may have left only plane 3 selected before this call.
    next.ega_sequencer_registers[2] = 15;
    next.ega_sequencer_known_mask |= 1U << 2U;
    for (const auto& [index, value] : {std::pair{0U, 0U}, {1U, 0U}, {3U, 0U}, {8U, 255U}}) {
        next.ega_mode_graphics_controller_registers[index] = static_cast<std::uint8_t>(value);
        next.ega_graphics_controller_registers[index] = static_cast<std::uint8_t>(value);
        next.ega_mode_graphics_controller_known_mask |= static_cast<std::uint16_t>(1U << index);
        next.ega_graphics_controller_known_mask |= static_cast<std::uint16_t>(1U << index);
    }
    next.ega_graphics_controller_write_count += 193U;
    next.last_ega_graphics_controller_instruction = 0x676;
    next.last_ega_graphics_controller_port = 0x3ce;
    next.last_ega_graphics_controller_value = 0xff08;
    next.ega_graphics_controller_write_is_eon_owned = true;
    checkpoint_ = next;
    result.checkpoint = next; result.accepted = true; result.error.clear();
    return result;
}

MillenniumDosVirtualVgaEonGraphicsControllerWriteResult
MillenniumDosVirtualVgaEonCompatibilityService::execute_ega_research_panel_rectangle(
    const std::span<const std::uint8_t> driver, const std::uint64_t generation, const bool screen) {
    MillenniumDosVirtualVgaEonGraphicsControllerWriteResult result;
    result.checkpoint = checkpoint_;
    result.error = "Research panel rectangle port count exceeds the owned state";
    // $4e17 uses 84 rows for $13, while $4c89/$4e17 uses 101 for $07.
    const std::uint64_t count = 17U + 6U * (screen ? 84U : 101U);
    if (checkpoint_.ega_graphics_controller_write_count > UINT64_MAX - count) return result;
    result = execute_ega_panel_rectangle(driver, generation);
    if (!result.accepted) return result;
    checkpoint_.ega_graphics_controller_write_count += count - 221U;
    result.checkpoint = checkpoint_;
    return result;
}

MillenniumDosVirtualVgaEonGraphicsControllerWriteResult
MillenniumDosVirtualVgaEonCompatibilityService::execute_ega_secondary_special_rectangle(
    const std::span<const std::uint8_t> driver, const std::uint64_t generation) {
    MillenniumDosVirtualVgaEonGraphicsControllerWriteResult result;
    result.checkpoint = checkpoint_;
    result.error = "Secondary special rectangle port count exceeds owned state";
    constexpr std::uint64_t count = 17U + 6U * 60U;
    if (checkpoint_.ega_graphics_controller_write_count > UINT64_MAX - count) return result;
    result = execute_ega_panel_rectangle(driver, generation);
    if (!result.accepted) return result;
    checkpoint_.ega_graphics_controller_write_count += count - 221U;
    result.checkpoint = checkpoint_;
    return result;
}

MillenniumDosVirtualVgaEonGraphicsControllerWriteResult
MillenniumDosVirtualVgaEonCompatibilityService::execute_ega_f5_rectangle(
    const std::span<const std::uint8_t> driver, const std::uint64_t generation) {
    MillenniumDosVirtualVgaEonGraphicsControllerWriteResult result;
    result.checkpoint = checkpoint_;
    result.error = "F5 rectangle port count exceeds the owned state";
    // The zero pattern skips $4e4f. $4e17 still calls driver functions
    // $0c and $07 for the aligned 90-row rectangle.
    constexpr std::uint64_t count = 17U + 6U * 90U;
    if (checkpoint_.ega_graphics_controller_write_count > UINT64_MAX - count) return result;
    result = execute_ega_panel_rectangle(driver, generation);
    if (!result.accepted) return result;
    checkpoint_.ega_graphics_controller_write_count += count - 221U;
    result.checkpoint = checkpoint_;
    return result;
}

MillenniumDosVirtualVgaEonGraphicsControllerWriteResult
MillenniumDosVirtualVgaEonCompatibilityService::execute_ega_panel_rectangle(
    const std::span<const std::uint8_t> driver, const std::uint64_t generation) {
    MillenniumDosVirtualVgaEonGraphicsControllerWriteResult result;
    result.checkpoint = checkpoint_;
    const auto& state = checkpoint_;
    const auto& gc = state.ega_mode_graphics_controller_registers;
    // The rectangle writes GC0/1/3/8 before its first pixel write.
    constexpr unsigned required = 1U << 5U;
    result.error = "Panel rectangle requires the admitted EGA driver and write-mode-zero state";
    if (!generation || generation != state.generation || !state.function_zero_complete
        || state.original_bios_observed || state.current_mode != 0x0e
        || state.ega_mode_register_profile != MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults
        || (state.ega_mode_graphics_controller_known_mask & required) != required
        || (gc[5] & 3U) || state.ega_graphics_controller_write_count > UINT64_MAX - 221U)
        return result;
    try {
        const auto profile = parse_millennium_dos_video_driver(driver, MillenniumDosVideoDriverKind::ega640);
        if (profile.function_four_address != 0x0c17 || driver[0x0b40] != 0xef
            || driver[0x0c13] != 0xef || driver[0x0676] != 0xef) return result;
    } catch (const std::exception&) { return result; }
    // The aligned 34-row rectangle executes the colour setup, two
    // patterned passes and the solid rectangle pass, including their resets.
    auto next = state;
    for (const auto& [index, value] : {std::pair{0U, 0U}, {1U, 0U}, {3U, 0U}, {5U, 0U}, {8U, 255U}}) {
        next.ega_mode_graphics_controller_registers[index] = static_cast<std::uint8_t>(value);
        next.ega_graphics_controller_registers[index] = static_cast<std::uint8_t>(value);
        next.ega_mode_graphics_controller_known_mask |= static_cast<std::uint16_t>(1U << index);
        next.ega_graphics_controller_known_mask |= static_cast<std::uint16_t>(1U << index);
    }
    next.ega_sequencer_registers[2] = 15;
    next.ega_sequencer_known_mask |= 1U << 2U;
    next.ega_graphics_controller_write_count += 221U;
    next.last_ega_graphics_controller_instruction = 0x0676;
    next.last_ega_graphics_controller_port = 0x03ce;
    next.last_ega_graphics_controller_value = 0xff08;
    next.ega_graphics_controller_write_is_eon_owned = true;
    checkpoint_ = next;
    result.checkpoint = next;
    result.accepted = true;
    result.error.clear();
    return result;
}

MillenniumDosVirtualVgaEonGraphicsControllerWriteResult
MillenniumDosVirtualVgaEonCompatibilityService::execute_ega_map_clear(
    const std::span<const std::uint8_t> driver, const std::uint64_t generation) {
    MillenniumDosVirtualVgaEonGraphicsControllerWriteResult result;
    result.checkpoint = checkpoint_;
    const auto& state = checkpoint_;
    constexpr unsigned required = (1U << 1U) | (1U << 3U) | (1U << 5U) | (1U << 8U);
    result.error = "Map clear requires the admitted EGA write-mode-zero driver";
    if (!generation || generation != state.generation || !state.function_zero_complete
        || state.original_bios_observed || state.current_mode != 0x0e
        || state.ega_mode_register_profile != MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults
        || (state.ega_mode_graphics_controller_known_mask & required) != required
        || (state.ega_mode_graphics_controller_registers[5] & 3U)
        || state.ega_graphics_controller_write_count > UINT64_MAX - 342U) return result;
    try {
        const auto profile = parse_millennium_dos_video_driver(driver, MillenniumDosVideoDriverKind::ega640);
        if (profile.function_four_address != 0xc17 || driver[0x5e5] != 0xef
            || driver[0x64b] != 0xef || driver[0x676] != 0xef) return result;
    } catch (const std::exception&) { return result; }
    // $0498 restores the sequencer mask. The aligned 167-row $0571
    // rectangle writes two bit masks per row and restores the GC state.
    auto next = state;
    for (const auto& [index, value] : {std::pair{0U, 0U}, {1U, 0U}, {3U, 0U}, {8U, 255U}}) {
        next.ega_mode_graphics_controller_registers[index] = static_cast<std::uint8_t>(value);
        next.ega_graphics_controller_registers[index] = static_cast<std::uint8_t>(value);
        next.ega_mode_graphics_controller_known_mask |= static_cast<std::uint16_t>(1U << index);
        next.ega_graphics_controller_known_mask |= static_cast<std::uint16_t>(1U << index);
    }
    next.ega_sequencer_registers[2] = 15;
    next.ega_sequencer_known_mask |= 1U << 2U;
    next.ega_graphics_controller_write_count += 342U;
    next.last_ega_graphics_controller_instruction = 0x676;
    next.last_ega_graphics_controller_port = 0x03ce;
    next.last_ega_graphics_controller_value = 0xff08;
    next.ega_graphics_controller_write_is_eon_owned = true;
    checkpoint_ = next;
    result.checkpoint = next; result.accepted = true; result.error.clear();
    return result;
}

MillenniumDosVirtualVgaEonGraphicsControllerWriteResult
MillenniumDosVirtualVgaEonCompatibilityService::execute_ega_map_points(
    const std::span<const std::uint8_t> driver, const std::uint64_t generation,
    const std::uint8_t color, const std::uint16_t points) {
    MillenniumDosVirtualVgaEonGraphicsControllerWriteResult result;
    result.checkpoint = checkpoint_;
    const auto& state = checkpoint_;
    result.error = "Map points require the admitted EGA write-mode-zero driver";
    if (!generation || generation != state.generation || !state.function_zero_complete
        || state.original_bios_observed || state.current_mode != 0x0e || color > 15 || points > 1024
        || state.ega_mode_register_profile != MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults
        || (state.ega_mode_graphics_controller_known_mask & 0x13aU) != 0x13aU
        || (state.ega_mode_graphics_controller_registers[5] & 3U)
        || state.ega_graphics_controller_write_count > UINT64_MAX - (1U + 6U * points)) return result;
    try { static_cast<void>(parse_millennium_dos_video_driver(driver, MillenniumDosVideoDriverKind::ega640)); }
    catch (const std::exception&) { return result; }
    auto next = state;
    next.ega_sequencer_registers[2] = color;
    next.ega_sequencer_known_mask |= 1U << 2U;
    next.ega_graphics_controller_write_count += 1U + 6U * points;
    next.last_ega_graphics_controller_instruction = 0x04b5;
    next.last_ega_graphics_controller_port = 0x03c5;
    next.last_ega_graphics_controller_value = color;
    if (points) {
        for (const auto& [index, value] : {std::pair{3U, 0U}, {5U, 0U}, {8U, 255U}}) {
            next.ega_mode_graphics_controller_registers[index] = static_cast<std::uint8_t>(value);
            next.ega_graphics_controller_registers[index] = static_cast<std::uint8_t>(value);
            next.ega_mode_graphics_controller_known_mask |= static_cast<std::uint16_t>(1U << index);
            next.ega_graphics_controller_known_mask |= static_cast<std::uint16_t>(1U << index);
        }
        next.last_ega_graphics_controller_instruction = 0x2f4;
        next.last_ega_graphics_controller_port = 0x03ce;
        next.last_ega_graphics_controller_value = 3;
    }
    next.ega_graphics_controller_write_is_eon_owned = true;
    checkpoint_ = next;
    result.checkpoint = next; result.accepted = true; result.error.clear();
    return result;
}

MillenniumDosVirtualVgaEonGraphicsControllerWriteResult
MillenniumDosVirtualVgaEonCompatibilityService::execute_ega_status_map_mask(
    const std::span<const std::uint8_t> game, const std::uint64_t generation) {
    MillenniumDosVirtualVgaEonGraphicsControllerWriteResult result;
    result.checkpoint = checkpoint_;
    if (!generation || generation != checkpoint_.generation || !checkpoint_.function_zero_complete
        || checkpoint_.current_mode != 0x0e || checkpoint_.original_bios_observed
        || checkpoint_.ega_graphics_controller_write_count == std::numeric_limits<std::uint64_t>::max()
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") {
        result.error = "Status map mask requires the admitted game and active EGA state";
        return result;
    }
    // $04b5 is OUT DX,AL in the game's $0498 helper for mode $04.
    auto next = checkpoint_;
    next.ega_sequencer_registers[2] = 0x0f;
    next.ega_sequencer_known_mask = static_cast<std::uint8_t>(next.ega_sequencer_known_mask | (1U << 2U));
    ++next.ega_graphics_controller_write_count;
    next.last_ega_graphics_controller_instruction = 0x04b5;
    next.last_ega_graphics_controller_port = 0x03c5;
    next.last_ega_graphics_controller_value = 0x0f;
    next.ega_graphics_controller_write_is_eon_owned = true;
    checkpoint_ = next;
    result.checkpoint = next;
    result.accepted = true;
    return result;
}

MillenniumDosVirtualVgaEonGraphicsControllerWriteResult
MillenniumDosVirtualVgaEonCompatibilityService::execute_ega_post_gx_clear_map_mask(
    const std::span<const std::uint8_t> driver, const std::uint64_t generation) {
    MillenniumDosVirtualVgaEonGraphicsControllerWriteResult result;
    result.checkpoint = checkpoint_;
    const auto& state = checkpoint_;
    const auto& gc = state.ega_mode_graphics_controller_registers;
    constexpr std::uint16_t required = (1U << 1U) | (1U << 3U) | (1U << 5U) | (1U << 8U);
    if (!generation || generation != state.generation || !state.function_zero_complete
        || state.current_mode != 0x0e || state.original_bios_observed
        || (state.ega_mode_graphics_controller_known_mask & required) != required
        || gc[1] != 0 || gc[3] != 0 || (gc[5] & 3U) != 0 || gc[8] != 0xff
        || driver.size() != 4632 || !span_has_hash(driver, 0x1199, 27,
            "7f1626420ec5b947674138975d8e33a9404fbbdad212acba925353378dc1c392")
        || state.ega_graphics_controller_write_count == std::numeric_limits<std::uint64_t>::max()) {
        result.error = "Post-GX EGA clear requires the admitted handler and known write-mode-zero registers";
        return result;
    }
    auto next = state;
    next.ega_sequencer_registers[2] = 0x0f;
    next.ega_sequencer_known_mask = static_cast<std::uint8_t>(next.ega_sequencer_known_mask | (1U << 2U));
    ++next.ega_graphics_controller_write_count;
    next.last_ega_graphics_controller_instruction = 0x11ae;
    next.last_ega_graphics_controller_port = 0x03c4;
    next.last_ega_graphics_controller_value = 0x0f02;
    next.ega_graphics_controller_write_is_eon_owned = true;
    checkpoint_ = next;
    result.checkpoint = next;
    result.accepted = true;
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
    if (profile_kind == MillenniumDosVideoDriverKind::mcga && expected_mode == 0x13) {
        // INT 10h mode 13h, with the no-clear bit unset.
        next.mcga_mode_memory_clear_completed = true;
        next.mcga_mode_memory_clear_byte_count = 0x10000U;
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
