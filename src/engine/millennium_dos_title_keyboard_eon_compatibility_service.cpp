#include "engine/millennium_dos_title_keyboard_eon_compatibility_service.hpp"

#include "data/sha256.hpp"

#include <limits>
#include <optional>
#include <stdexcept>
#include <utility>

namespace eon {
namespace {

constexpr std::size_t handler_offset = 0x126aU - 0x100U;
constexpr std::size_t handler_size = 52;

[[nodiscard]] NativeRuntimeLocation location(const std::uint16_t segment,
    const std::uint16_t offset) {
    return {NativeRuntimeAddressSpace::dos_segmented, segment, offset};
}

[[nodiscard]] std::optional<std::uint16_t> read_word(
    const NativeRuntimeMemory& memory, const std::uint16_t segment,
    const std::uint16_t offset) {
    if (offset == std::numeric_limits<std::uint16_t>::max()) return std::nullopt;
    const auto low = memory.read_byte(location(segment, offset));
    const auto high = memory.read_byte(location(segment,
        static_cast<std::uint16_t>(offset + 1U)));
    if (!low || !high) return std::nullopt;
    return static_cast<std::uint16_t>(*low
        | (static_cast<std::uint16_t>(*high) << 8U));
}

} // namespace

MillenniumDosTitleKeyboardEonCompatibilityService::
MillenniumDosTitleKeyboardEonCompatibilityService(
    const std::uint64_t generation, const std::uint16_t cs_segment,
    const std::span<const std::uint8_t> original_titles_exe) {
    if (generation == 0 || cs_segment == 0 || original_titles_exe.size() != 7022
        || to_hex(sha256(original_titles_exe)) != executable_sha256
        || to_hex(sha256(original_titles_exe.subspan(handler_offset, handler_size)))
            != handler_sha256) {
        throw std::invalid_argument("Unsupported English Millennium DOS keyboard handler");
    }
    checkpoint_.generation = generation;
    checkpoint_.cs_segment = cs_segment;
}

MillenniumDosTitleKeyboardEonResult
MillenniumDosTitleKeyboardEonCompatibilityService::submit(
    const std::uint64_t generation, const std::uint16_t cs_segment,
    const std::uint64_t sequence, const std::uint8_t set1_scan_code,
    const bool key_down, const std::span<const std::uint8_t> original_titles_exe,
    NativeRuntimeMemory& memory) {
    const auto reject = [this](std::string message) {
        return MillenniumDosTitleKeyboardEonResult{
            false, std::move(message), checkpoint_};
    };
    if (generation != checkpoint_.generation || cs_segment != checkpoint_.cs_segment
        || sequence == 0 || checkpoint_.last_sequence == std::numeric_limits<std::uint64_t>::max()
        || sequence != checkpoint_.last_sequence + 1U
        || set1_scan_code > 0x7fU || original_titles_exe.size() != 7022
        || to_hex(sha256(original_titles_exe)) != executable_sha256
        || to_hex(sha256(original_titles_exe.subspan(handler_offset, handler_size)))
            != handler_sha256) {
        return reject("Detached Millennium DOS Eon keyboard event");
    }

    const auto handler_offset_in_memory = std::uint16_t{0x126a};
    for (std::uint16_t index = 0; index < handler_size; ++index) {
        const auto address = static_cast<std::uint16_t>(handler_offset_in_memory + index);
        if (memory.read_byte(location(cs_segment, address))
            != std::optional<std::uint8_t>{original_titles_exe[address - 0x100U]}) {
            return reject("Millennium DOS keyboard handler bytes are not owned in CS");
        }
    }
    const auto vector_offset = read_word(memory, 0, 0x24);
    const auto vector_segment = read_word(memory, 0, 0x26);
    if (vector_offset != std::optional<std::uint16_t>{0x126a}
        || vector_segment != std::optional<std::uint16_t>{cs_segment}) {
        return reject("Millennium DOS Eon INT 9 vector is not installed at the admitted handler");
    }

    const auto state_address = static_cast<std::uint16_t>(0x1a1cU + set1_scan_code);
    if (!memory.read_byte(location(cs_segment, state_address))
        || !memory.read_byte(location(cs_segment, 0x10d9))) {
        return reject("Millennium DOS Eon keyboard state cells are not owned");
    }

    NativeRuntimeEffectBatch batch{
        "millennium-dos-title-keyboard-eon-"
            + std::to_string(generation) + "-" + std::to_string(sequence),
        true,
        {
            {1, location(cs_segment, state_address),
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian,
                key_down ? 1U : 0U},
            {2, location(cs_segment, 0x10d9),
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian,
                set1_scan_code},
        },
    };
    const auto applied = memory.apply(batch);
    if (!applied.accepted) return reject(applied.error);

    checkpoint_.last_sequence = sequence;
    checkpoint_.last_scan_code = set1_scan_code;
    checkpoint_.last_state_address = state_address;
    checkpoint_.key_down = key_down;
    return {true, {}, checkpoint_};
}

} // namespace eon
