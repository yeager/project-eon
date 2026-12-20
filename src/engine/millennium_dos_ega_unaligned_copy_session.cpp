#include "engine/millennium_dos_ega_unaligned_copy_session.hpp"

#include "data/sha256.hpp"

#include <stdexcept>
#include <utility>

namespace eon {

MillenniumDosEgaUnalignedCopyOutcome
MillenniumDosEgaUnalignedCopySession::execute_first_xchg(
    const std::span<const std::uint8_t> exact_ega_driver,
    const MillenniumDosEgaLatchRegisterState& registers,
    NativeRuntimeMemory& memory, const std::uint16_t source_segment,
    const std::uint16_t source_offset, const std::uint16_t destination_offset,
    const std::uint8_t shift_count, const std::uint16_t xchg_instruction_address,
    std::string effect_id) {
    constexpr std::size_t routine_offset = 0x0a5d;
    constexpr std::size_t routine_size = 0x00d1;
    constexpr std::string_view expected_driver_hash =
        "ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a";
    constexpr std::string_view expected_routine_hash =
        "eebda597796fd3b5528fe6f1700589ca28f7cfb91c3d06ae7690c82df6fa5e7e";
    if (exact_ega_driver.size() != 4'632
        || to_hex(sha256(exact_ega_driver)) != expected_driver_hash
        || exact_ega_driver.size() - routine_offset < routine_size
        || to_hex(sha256(exact_ega_driver.subspan(routine_offset,routine_size)))
            != expected_routine_hash
        || source_segment == 0 || source_offset > 0xfffeU || shift_count > 7U
        || effect_id.empty()) {
        throw std::runtime_error("Unsupported or unbounded EGA640 unaligned-copy inputs");
    }
    const auto first = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
        source_segment,source_offset});
    const auto second = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
        source_segment,static_cast<std::uint16_t>(source_offset + 1U)});
    if (!first || !second) {
        throw std::runtime_error("EGA640 unaligned XCHG source word is not fully owned");
    }
    // MOV CH,[SI]; INC SI; LODSB; MOV AH,CH forms AH:AL
    // from the earlier and later source bytes respectively.
    const auto source_word = static_cast<std::uint16_t>(*second
        | (static_cast<std::uint16_t>(*first) << 8U));
    const auto cpu_data = static_cast<std::uint8_t>(source_word >> shift_count);
    auto xchg = MillenniumDosEgaLatchXchg::execute(exact_ega_driver,registers,
        xchg_instruction_address,destination_offset,cpu_data,memory,
        effect_id + "-xchg");

    MillenniumDosEgaUnalignedCopyOutcome outcome;
    outcome.xchg_instruction_address = xchg_instruction_address;
    outcome.next_instruction_address = static_cast<std::uint16_t>(
        xchg_instruction_address + 3U);
    outcome.source_segment = source_segment;
    outcome.source_offset = source_offset;
    outcome.destination_offset = destination_offset;
    outcome.first_source_byte = *first;
    outcome.second_source_byte = *second;
    outcome.shift_count = shift_count;
    outcome.cpu_data_written = cpu_data;
    outcome.xchg = std::move(xchg);
    outcome.stopped_at_next_instruction_boundary = true;
    return outcome;
}

} // namespace eon
