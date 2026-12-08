#include "engine/millennium_dos_ega_latch_xchg.hpp"

#include "data/sha256.hpp"

#include <bit>
#include <stdexcept>
#include <utility>

namespace eon {
namespace {

constexpr std::uint16_t register_bit(const unsigned index) {
    return static_cast<std::uint16_t>(1U << index);
}

std::uint8_t rotate_right(const std::uint8_t value, const unsigned count) {
    return std::rotr(value, static_cast<int>(count));
}

std::uint8_t apply_logical_function(const std::uint8_t source,
    const std::uint8_t latch, const unsigned function) {
    switch (function) {
    case 0: return source;
    case 1: return static_cast<std::uint8_t>(source & latch);
    case 2: return static_cast<std::uint8_t>(source | latch);
    case 3: return static_cast<std::uint8_t>(source ^ latch);
    default: throw std::runtime_error("Unsupported EGA logical function");
    }
}

} // namespace

MillenniumDosEgaLatchXchgOutcome MillenniumDosEgaLatchXchg::execute(
    const std::span<const std::uint8_t> exact_ega_driver,
    const MillenniumDosEgaLatchRegisterState& registers,
    const std::uint16_t instruction_address,
    const std::uint16_t destination_offset, const std::uint8_t cpu_data,
    NativeRuntimeMemory& memory, std::string effect_id) {
    constexpr std::string_view expected_driver_hash =
        "ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a";
    constexpr std::uint16_t required_registers = register_bit(0) | register_bit(1)
        | register_bit(3) | register_bit(4) | register_bit(5)
        | register_bit(6) | register_bit(8);
    constexpr std::array<std::uint16_t, 3> admitted_instructions{0x0ae4,0x0af8,0x0b10};
    if (exact_ega_driver.size() != 4'632
        || to_hex(sha256(exact_ega_driver)) != expected_driver_hash
        || (instruction_address != admitted_instructions[0]
            && instruction_address != admitted_instructions[1]
            && instruction_address != admitted_instructions[2])
        || exact_ega_driver[instruction_address] != 0x26U
        || exact_ega_driver[instruction_address + 1U] != 0x86U
        || exact_ega_driver[instruction_address + 2U] != 0x05U) {
        throw std::runtime_error("EGA latch operation is outside the hash-admitted XCHG sites");
    }
    if ((registers.graphics_controller_known_mask & required_registers)
            != required_registers
        || !registers.sequencer_map_mask_known
        || (registers.sequencer_map_mask & 0xf0U) != 0
        || (registers.graphics_controller[0] & 0xf0U) != 0
        || (registers.graphics_controller[1] & 0xf0U) != 0
        || (registers.graphics_controller[3] & 0xe0U) != 0
        || (registers.graphics_controller[4] & 0xfcU) != 0
        || registers.graphics_controller[5] != 0
        || registers.graphics_controller[6] != 0x05U) {
        throw std::runtime_error("EGA latch operation lacks compatible known mode-0 registers");
    }
    if (destination_offset >= 16'000U || effect_id.empty()) {
        throw std::runtime_error("EGA latch destination or effect identity is outside its bound");
    }

    MillenniumDosEgaLatchXchgOutcome outcome;
    outcome.instruction_address = instruction_address;
    outcome.destination_offset = destination_offset;
    outcome.cpu_data_before_read = cpu_data;
    outcome.bit_mask = registers.graphics_controller[8];
    outcome.sequencer_map_mask = registers.sequencer_map_mask;

    for (std::uint8_t plane = 0; plane < 4U; ++plane) {
        const auto value = memory.read_byte({NativeRuntimeAddressSpace::ega_planar,
            plane,destination_offset});
        if (!value) {
            throw std::runtime_error("EGA latch read requires all four owned destination planes");
        }
        outcome.latches_before_write[plane] = *value;
    }
    outcome.read_data_returned_in_al = outcome.latches_before_write[
        registers.graphics_controller[4] & 0x03U];

    const auto rotated_data = rotate_right(cpu_data,
        registers.graphics_controller[3] & 0x07U);
    const auto logical_function = (registers.graphics_controller[3] >> 3U) & 0x03U;
    NativeRuntimeEffectBatch batch{std::move(effect_id),true,{}};
    for (std::uint8_t plane = 0; plane < 4U; ++plane) {
        if ((registers.sequencer_map_mask & (1U << plane)) == 0) {
            outcome.plane_values_after_write[plane] = outcome.latches_before_write[plane];
            continue;
        }
        const auto source = (registers.graphics_controller[1] & (1U << plane)) != 0
            ? ((registers.graphics_controller[0] & (1U << plane)) != 0 ? 0xffU : 0U)
            : rotated_data;
        const auto logical = apply_logical_function(static_cast<std::uint8_t>(source),
            outcome.latches_before_write[plane],logical_function);
        const auto mask = registers.graphics_controller[8];
        const auto value = static_cast<std::uint8_t>((logical & mask)
            | (outcome.latches_before_write[plane] & static_cast<std::uint8_t>(~mask)));
        outcome.plane_values_after_write[plane] = value;
        outcome.plane_write_mask = static_cast<std::uint8_t>(
            outcome.plane_write_mask | (1U << plane));
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::ega_planar,plane,destination_offset},
            MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::little_endian,value});
    }
    if (!batch.effects.empty()) {
        const auto applied = memory.apply(batch);
        if (!applied.accepted) throw std::runtime_error(applied.error);
        outcome.memory_applied = true;
    }
    return outcome;
}

} // namespace eon
