#include "engine/millennium_dos_title_timer_eon_compatibility_service.hpp"

#include "data/sha256.hpp"

#include <limits>
#include <stdexcept>
#include <utility>

namespace eon {
namespace {

constexpr std::uint64_t load_bias = 0x100;
constexpr std::size_t handler_offset = 0x11d8 - load_bias;
constexpr std::size_t handler_size = 106;
constexpr std::size_t callback_offset = 0x1178 - load_bias;
constexpr std::size_t callback_size = 1;

[[nodiscard]] NativeRuntimeLocation location(
    const std::uint16_t segment, const std::uint16_t offset) {
    return {NativeRuntimeAddressSpace::dos_segmented, segment, offset};
}

[[nodiscard]] std::optional<std::uint8_t> byte(
    const NativeRuntimeMemory& memory, const std::uint16_t segment,
    const std::uint16_t offset) {
    return memory.read_byte(location(segment, offset));
}

[[nodiscard]] std::optional<std::uint16_t> word(
    const NativeRuntimeMemory& memory, const std::uint16_t segment,
    const std::uint16_t offset) {
    const auto low = byte(memory, segment, offset);
    if (!low || offset == std::numeric_limits<std::uint16_t>::max()) return std::nullopt;
    const auto high = byte(memory, segment, static_cast<std::uint16_t>(offset + 1U));
    if (!high) return std::nullopt;
    return static_cast<std::uint16_t>(*low | (static_cast<std::uint16_t>(*high) << 8U));
}

[[nodiscard]] NativeRuntimeWriteEffect byte_effect(
    const std::size_t order, const std::uint16_t segment,
    const std::uint16_t offset, const std::uint8_t value) {
    return {order, location(segment, offset), MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::little_endian, value};
}

[[nodiscard]] NativeRuntimeWriteEffect word_effect(
    const std::size_t order, const std::uint16_t segment,
    const std::uint16_t offset, const std::uint16_t value) {
    return {order, location(segment, offset), MemoryTransferElementWidth::word,
        NativeRuntimeByteOrder::little_endian, value};
}

} // namespace

MillenniumDosTitleTimerEonCompatibilityService::
MillenniumDosTitleTimerEonCompatibilityService(
    const std::uint64_t generation, const std::uint16_t cs_segment,
    const std::span<const std::uint8_t> original_titles_exe) {
    if (generation == 0 || cs_segment == 0 || original_titles_exe.size() != 7'022
        || to_hex(sha256(original_titles_exe)) != executable_sha256
        || to_hex(sha256(original_titles_exe.subspan(handler_offset, handler_size)))
            != handler_sha256
        || to_hex(sha256(original_titles_exe.subspan(callback_offset, callback_size)))
            != callback_sha256) {
        throw std::invalid_argument("Unsupported English Millennium DOS title timer image");
    }
    checkpoint_.generation = generation;
    checkpoint_.cs_segment = cs_segment;
}

MillenniumDosTitleTimerEonResult
MillenniumDosTitleTimerEonCompatibilityService::reject(std::string message) const {
    return {false, std::move(message), checkpoint_,
        MillenniumDosTitleTimerBranch::below_threshold, {}};
}

MillenniumDosTitleTimerEonResult
MillenniumDosTitleTimerEonCompatibilityService::tick(
    const std::uint64_t generation, const std::uint16_t cs_segment,
    const std::uint64_t sequence, NativeRuntimeMemory& memory) {
    if (generation != checkpoint_.generation || cs_segment != checkpoint_.cs_segment
        || sequence == 0
        || checkpoint_.last_sequence == std::numeric_limits<std::uint64_t>::max()
        || sequence != checkpoint_.last_sequence + 1U) {
        return reject("Detached, wrong-generation, wrong-segment, or nonsequential title timer tick");
    }

    const auto counter = word(memory, checkpoint_.cs_segment, 0x1181);
    const auto threshold = word(memory, checkpoint_.cs_segment, 0x1183);
    const auto alternate_flag = byte(memory, checkpoint_.cs_segment, 0x118d);
    const auto title_flag = byte(memory, checkpoint_.cs_segment, 0x0109);
    const auto callback_pointer = word(memory, checkpoint_.cs_segment, 0x1185);
    if (!counter || !threshold || !alternate_flag || !title_flag || !callback_pointer) {
        return reject("Title timer required state is not owned in CS");
    }
    if (*callback_pointer != 0x1178) {
        return reject("Title timer callback pointer does not name the admitted RET");
    }

    const auto next_counter = static_cast<std::uint16_t>(*counter + 1U);
    MillenniumDosTitleTimerBranch branch = MillenniumDosTitleTimerBranch::below_threshold;
    std::uint16_t resulting_counter = next_counter;
    std::uint8_t resulting_title_flag = 1;
    std::optional<std::uint16_t> alternate_counter;
    std::optional<std::uint16_t> alternate_cycle;
    bool write_alternate_cycle = false;
    if (next_counter >= *threshold) {
        if (*alternate_flag != 0) {
            branch = MillenniumDosTitleTimerBranch::alternate_rollover;
            resulting_counter = 0;
            resulting_title_flag = *title_flag;
            alternate_counter = word(memory, checkpoint_.cs_segment, 0x1189);
            alternate_cycle = word(memory, checkpoint_.cs_segment, 0x118b);
            if (!alternate_counter || !alternate_cycle) {
                return reject("Title timer alternate rollover state is not owned in CS");
            }
            *alternate_counter = static_cast<std::uint16_t>(*alternate_counter + 1U);
            const auto high = static_cast<std::uint8_t>(*alternate_cycle >> 8U);
            auto low = static_cast<std::uint8_t>(*alternate_cycle & 0xffU);
            if (high == 0) {
                write_alternate_cycle = true;
                resulting_title_flag = 1;
                low = static_cast<std::uint8_t>(low + 1U);
                if (low >= 4) low = 1;
                *alternate_cycle = static_cast<std::uint16_t>(0x0100U | low);
            }
        } else if (*title_flag == 0) {
            branch = MillenniumDosTitleTimerBranch::callback_rollover;
            resulting_counter = 0;
            resulting_title_flag = *title_flag;
        }
    }

    std::vector<NativeRuntimeWriteEffect> effects;
    effects.reserve(4);
    effects.push_back(word_effect(1, checkpoint_.cs_segment, 0x1181, resulting_counter));
    if (branch == MillenniumDosTitleTimerBranch::below_threshold
        || (branch == MillenniumDosTitleTimerBranch::callback_rollover
            && *title_flag != 0)) {
        effects.push_back(byte_effect(2, checkpoint_.cs_segment, 0x10da,
            resulting_title_flag));
    }
    if (alternate_counter) {
        effects.push_back(word_effect(effects.size() + 1U,
            checkpoint_.cs_segment, 0x1189, *alternate_counter));
    }
    if (write_alternate_cycle) {
        effects.push_back(word_effect(effects.size() + 1U,
            checkpoint_.cs_segment, 0x118b, *alternate_cycle));
    }

    NativeRuntimeEffectBatch batch{
        "millennium-dos-title-timer-" + std::to_string(checkpoint_.generation)
            + "-" + std::to_string(sequence), true, std::move(effects)};
    const auto applied = memory.apply(batch);
    if (!applied.accepted) return reject(applied.error);

    auto next = checkpoint_;
    next.last_sequence = sequence;
    next.counter = resulting_counter;
    next.threshold = *threshold;
    next.alternate_flag = *alternate_flag;
    next.title_flag = resulting_title_flag;
    next.callback_pointer = *callback_pointer;
    next.alternate_counter = alternate_counter.value_or(0);
    next.alternate_cycle = alternate_cycle.value_or(0);
    checkpoint_ = next;
    return {true, {}, checkpoint_, branch, std::move(batch)};
}

} // namespace eon
