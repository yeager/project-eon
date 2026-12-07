#include "engine/millennium_dos_title_child_compatibility_service.hpp"

#include "data/sha256.hpp"

#include <limits>
#include <stdexcept>

namespace eon {
namespace {
constexpr auto titles_sha =
    "3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6";
constexpr std::size_t titles_size = 7022;
}

MillenniumDosTitleChildCompatibilityService::
MillenniumDosTitleChildCompatibilityService(
    const std::span<const std::uint8_t> titles_executable,
    const MillenniumDosParagraphAllocation allocation)
    : allocation_(allocation) {
    if (titles_executable.size() != titles_size
        || to_hex(sha256(titles_executable)) != titles_sha
        || allocation.generation == 0 || allocation.allocation_id == 0
        || allocation.segment == 0
        || allocation.paragraph_count < required_paragraphs()
        || allocation.provenance
            != MillenniumDosParagraphProvenance::native_compatibility_arena
        || titles_executable.size()
            > std::numeric_limits<std::uint16_t>::max() - 0x0100U) {
        throw std::runtime_error("Unsupported Millennium DOS title child image allocation");
    }
    effects_.reserve(titles_executable.size());
    for (std::size_t i=0;i<titles_executable.size();++i) {
        effects_.push_back({static_cast<std::uint16_t>(0x0100U+i),
            titles_executable[i]});
    }
}

MillenniumDosTitleChildCompatibilityCheckpoint
MillenniumDosTitleChildCompatibilityService::checkpoint() const {
    return {allocation_,effects_.size(),0x0100,0x0100,0x1b80,true,
        false,false,false};
}

MillenniumDosTitleComCompatibilityService::MillenniumDosTitleComCompatibilityService(
    const std::span<const std::uint8_t> titles_executable,
    const MillenniumDosParagraphAllocation process_allocation,
    const MillenniumDosParagraphAllocation environment_allocation,
    const std::uint64_t sequence_after_allocations) {
    constexpr std::uint32_t segment_limit = 0x10000;
    const auto process_end = static_cast<std::uint32_t>(process_allocation.segment)
        + process_allocation.paragraph_count;
    const auto environment_end = static_cast<std::uint32_t>(environment_allocation.segment)
        + environment_allocation.paragraph_count;
    if (titles_executable.size() != titles_size
        || to_hex(sha256(titles_executable)) != titles_sha
        || sequence_after_allocations == 0
        || process_allocation.generation == 0
        || process_allocation.generation != environment_allocation.generation
        || process_allocation.allocation_id == 0
        || environment_allocation.allocation_id == 0
        || process_allocation.provenance
            != MillenniumDosParagraphProvenance::native_compatibility_arena
        || environment_allocation.provenance
            != MillenniumDosParagraphProvenance::native_compatibility_arena
        || process_allocation.paragraph_count != process_paragraphs()
        || environment_allocation.paragraph_count != environment_paragraphs()
        || process_allocation.segment == 0 || environment_allocation.segment == 0
        || process_end > segment_limit || environment_end > segment_limit
        || environment_allocation.segment < process_end) {
        throw std::runtime_error("Unsupported Eon-owned Millennium DOS COM process contract");
    }

    checkpoint_.generation = process_allocation.generation;
    checkpoint_.process_allocation = process_allocation;
    checkpoint_.environment_allocation = environment_allocation;
    checkpoint_.cs = process_allocation.segment;
    checkpoint_.ds = process_allocation.segment;
    checkpoint_.es = process_allocation.segment;
    checkpoint_.ss = process_allocation.segment;
    checkpoint_.last_sequence = sequence_after_allocations;
    checkpoint_.exact_leaf_admitted = true;
    checkpoint_.minimal_psp_fields_initialized = true;
    checkpoint_.empty_environment_initialized = true;
    checkpoint_.initial_com_return_word_initialized = true;

    load_effects_.reserve(0x100 + titles_executable.size() + 4);
    std::vector<std::uint8_t> psp(0x100, 0);
    psp[0] = 0xcd; // Eon contract's minimal INT 20h terminator stub.
    psp[1] = 0x20;
    const auto process_end_segment = static_cast<std::uint16_t>(process_end);
    psp[2] = static_cast<std::uint8_t>(process_end_segment & 0xffU);
    psp[3] = static_cast<std::uint8_t>(process_end_segment >> 8U);
    psp[0x2c] = static_cast<std::uint8_t>(environment_allocation.segment & 0xffU);
    psp[0x2d] = static_cast<std::uint8_t>(environment_allocation.segment >> 8U);
    psp[0x80] = 0;    // Empty command tail.
    psp[0x81] = 0x0d; // CR terminator.
    for (std::size_t offset = 0; offset < psp.size(); ++offset)
        load_effects_.push_back({process_allocation.segment,
            static_cast<std::uint16_t>(offset), psp[offset]});
    for (std::size_t offset = 0; offset < titles_executable.size(); ++offset)
        load_effects_.push_back({process_allocation.segment,
            static_cast<std::uint16_t>(0x0100U + offset), titles_executable[offset]});
    // A two-byte empty DOS-style environment (double NUL); the remaining
    // allocated paragraph bytes stay uninitialized in sparse native memory.
    load_effects_.push_back({environment_allocation.segment, 0, 0});
    load_effects_.push_back({environment_allocation.segment, 1, 0});
    // The chosen COM entry convention starts with SP=$fffe and a zero return
    // word. It is an Eon ABI choice, not a value recovered from DOS.
    load_effects_.push_back({process_allocation.segment, 0xfffe, 0});
    load_effects_.push_back({process_allocation.segment, 0xffff, 0});
}

void MillenniumDosTitleComCompatibilityService::execute_exact_entry_prefix(
    const std::uint64_t sequence, const std::uint16_t prefix_address,
    const std::uint16_t jump_address, const std::uint16_t jump_destination) {
    if (checkpoint_.state != MillenniumDosTitleComCompatibilityState::loaded_com_entry
        || sequence <= checkpoint_.last_sequence || prefix_address != 0x0100
        || jump_address != 0x0104 || jump_destination != 0x1b80) {
        throw std::runtime_error("Detached Eon-owned TITLES.EXE COM entry prefix");
    }
    const auto stack_pointer = static_cast<std::uint16_t>(checkpoint_.sp - 2U);
    prefix_effects_ = {
        {checkpoint_.ss, stack_pointer,
            static_cast<std::uint8_t>(checkpoint_.cs & 0xffU)},
        {checkpoint_.ss, static_cast<std::uint16_t>(stack_pointer + 1U),
            static_cast<std::uint8_t>(checkpoint_.cs >> 8U)},
    };
    checkpoint_.ds = checkpoint_.cs;
    checkpoint_.es = checkpoint_.cs;
    checkpoint_.sp = stack_pointer;
    checkpoint_.ip = jump_destination;
    checkpoint_.last_sequence = sequence;
    checkpoint_.state = MillenniumDosTitleComCompatibilityState::title_entry_prefix_executed;
}

MillenniumDosTitleComCompatibilityCheckpoint
MillenniumDosTitleComCompatibilityService::checkpoint() const {
    return checkpoint_;
}

} // namespace eon
