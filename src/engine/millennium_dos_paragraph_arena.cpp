#include "engine/millennium_dos_paragraph_arena.hpp"

#include <algorithm>
#include <stdexcept>

namespace eon {

MillenniumDosParagraphArena::MillenniumDosParagraphArena(
    const std::uint64_t generation, const std::uint16_t begin_segment,
    const std::uint16_t end_segment_exclusive)
    : generation_(generation), begin_segment_(begin_segment),
      end_segment_exclusive_(end_segment_exclusive), next_segment_(begin_segment) {
    if (generation == 0 || begin_segment == 0
        || end_segment_exclusive <= begin_segment) {
        throw std::runtime_error("Invalid Millennium DOS compatibility paragraph arena");
    }
}

MillenniumDosParagraphAllocationResult MillenniumDosParagraphArena::allocate(
    const std::uint32_t paragraph_count) {
    if (paragraph_count == 0 || paragraph_count > 0xffffU) {
        return {std::nullopt,"DOS compatibility allocation has invalid paragraph count"};
    }
    auto next = static_cast<std::uint32_t>(next_segment_);
    const auto end = static_cast<std::uint32_t>(end_segment_exclusive_);
    if (resident_segment_) {
        // EXEC leaves a resident driver inside the arena. Search all holes
        // in address order for each request so small later requests can use
        // space before it after a larger allocation has crossed it.
        auto occupied = allocations_;
        std::ranges::sort(occupied, {}, &MillenniumDosParagraphAllocation::segment);
        next = begin_segment_;
        for (const auto& allocation : occupied) {
            if (next + paragraph_count <= allocation.segment) break;
            next = std::max(next, static_cast<std::uint32_t>(allocation.segment)
                + allocation.paragraph_count);
        }
    }
    if (paragraph_count > end - next) {
        return {std::nullopt,"DOS compatibility paragraph arena is exhausted"};
    }
    const auto allocation = MillenniumDosParagraphAllocation{
        generation_,next_allocation_id_++,static_cast<std::uint16_t>(next),
        static_cast<std::uint16_t>(paragraph_count),
        MillenniumDosParagraphProvenance::native_compatibility_arena};
    next_segment_=std::max(next_segment_, static_cast<std::uint16_t>(next+paragraph_count));
    allocations_.push_back(allocation);
    return {allocation,{}};
}

MillenniumDosParagraphResizeResult MillenniumDosParagraphArena::resize_exact(
    const std::uint16_t segment, const std::uint16_t paragraph_count) {
    for (const auto& allocation : allocations_) {
        if (allocation.segment == segment) {
            if (allocation.paragraph_count != paragraph_count) {
                return {false, allocation.paragraph_count,
                    "Compatibility arena only admits an unchanged exact block resize"};
            }
            return {true, allocation.paragraph_count, {}};
        }
    }
    return {false, static_cast<std::uint16_t>(end_segment_exclusive_ - next_segment_),
        "Compatibility arena does not own the requested block segment"};
}

bool MillenniumDosParagraphArena::owns_segment(const std::uint16_t segment) const noexcept {
    return std::ranges::any_of(allocations_, [segment](const auto& allocation) {
        return allocation.segment == segment;
    });
}

bool MillenniumDosParagraphArena::retain_resident(const std::uint16_t retained_segment) {
    const auto found = std::find_if(allocations_.begin(), allocations_.end(),
        [retained_segment](const auto& allocation) { return allocation.segment == retained_segment; });
    if (found == allocations_.end()) return false;
    const auto resident = *found;
    next_segment_ = begin_segment_;
    resident_segment_ = resident.segment;
    allocations_ = {resident};
    return true;
}

std::uint16_t MillenniumDosParagraphArena::remaining_contiguous() const {
    if (resident_segment_) {
        auto occupied = allocations_;
        std::ranges::sort(occupied, {}, &MillenniumDosParagraphAllocation::segment);
        std::uint32_t cursor = begin_segment_, largest = 0;
        for (const auto& allocation : occupied) {
            if (allocation.segment > cursor)
                largest = std::max(largest, static_cast<std::uint32_t>(allocation.segment) - cursor);
            cursor = std::max(cursor, static_cast<std::uint32_t>(allocation.segment)
                + allocation.paragraph_count);
        }
        return static_cast<std::uint16_t>(std::max(largest,
            static_cast<std::uint32_t>(end_segment_exclusive_) - cursor));
    }
    return static_cast<std::uint16_t>(end_segment_exclusive_ - next_segment_);
}

MillenniumDosParagraphArenaCheckpoint MillenniumDosParagraphArena::checkpoint() const {
    return {generation_,begin_segment_,end_segment_exclusive_,next_segment_,resident_segment_,allocations_};
}

} // namespace eon
