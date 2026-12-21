#include "engine/native_runtime_memory.hpp"
#include "engine/release_runtime.hpp"

#include <algorithm>
#include <limits>
#include <stdexcept>
#include <utility>

namespace eon {
namespace {

thread_local std::string native_effect_scope;

[[nodiscard]] std::uint64_t width_bytes(const MemoryTransferElementWidth width) {
    switch (width) {
    case MemoryTransferElementWidth::byte: return 1;
    case MemoryTransferElementWidth::word: return 2;
    case MemoryTransferElementWidth::longword: return 4;
    }
    return 0;
}

[[nodiscard]] std::uint32_t width_maximum(const MemoryTransferElementWidth width) {
    switch (width) {
    case MemoryTransferElementWidth::byte: return 0xffU;
    case MemoryTransferElementWidth::word: return 0xffffU;
    case MemoryTransferElementWidth::longword: return 0xffffffffU;
    }
    return 0;
}

[[nodiscard]] bool is_display_location(const NativeRuntimeLocation& location) {
    if (location.address_space == NativeRuntimeAddressSpace::linear)
        return location.offset >= 0xa0000U && location.offset < 0xafa00U;
    if (location.address_space == NativeRuntimeAddressSpace::ega_planar)
        return location.segment && *location.segment < 4U;
    if (location.address_space != NativeRuntimeAddressSpace::dos_segmented
        || !location.segment || location.offset >= 0x10000U
        || *location.segment < 0x9001U || *location.segment >= 0xafa0U)
        return false;
    const auto physical = static_cast<std::uint32_t>(*location.segment) * 16U
        + static_cast<std::uint32_t>(location.offset);
    return physical >= 0xa0000U && physical < 0xafa00U;
}

template<class Visit>
[[nodiscard]] std::uint64_t state_checksum(Visit visit) {
    std::uint64_t hash = 1469598103934665603ULL;
    const auto mix = [&hash](const std::uint8_t value) {
        hash ^= value;
        hash *= 1099511628211ULL;
    };
    visit([&](const NativeRuntimeLocation& location, const std::uint8_t value) {
        mix(static_cast<std::uint8_t>(location.address_space));
        mix(location.segment ? 1U : 0U);
        if (location.segment) {
            mix(static_cast<std::uint8_t>(*location.segment >> 8U));
            mix(static_cast<std::uint8_t>(*location.segment));
        }
        for (unsigned shift=0;shift<64;shift+=8) {
            mix(static_cast<std::uint8_t>(location.offset >> shift));
        }
        mix(value);
    });
    return hash;
}

} // namespace

struct NativeRuntimeMemory::BatchIdNode {
    std::string id;
    BatchIdIndex left, right;
    unsigned height;

    static unsigned node_height(const BatchIdIndex& node) { return node ? node->height : 0U; }
    BatchIdNode(const std::string& value, BatchIdIndex low, BatchIdIndex high)
        : id(value), left(std::move(low)), right(std::move(high)),
          height(1U + std::max(node_height(left), node_height(right))) {}
};

bool NativeRuntimeMemory::contains_batch_id(const BatchIdIndex& index, const std::string& id) {
    auto node = index;
    while (node) {
        if (id == node->id) return true;
        node = id < node->id ? node->left : node->right;
    }
    return false;
}

NativeRuntimeMemory::BatchIdIndex NativeRuntimeMemory::balance_batch_id(
    const std::string& id, BatchIdIndex left, BatchIdIndex right) {
    const auto make = [](const std::string& value, BatchIdIndex low, BatchIdIndex high) {
        return std::make_shared<const BatchIdNode>(value, std::move(low), std::move(high));
    };
    if (BatchIdNode::node_height(left) > BatchIdNode::node_height(right) + 1U) {
        if (BatchIdNode::node_height(left->left) >= BatchIdNode::node_height(left->right))
            return make(left->id, left->left, make(id, left->right, std::move(right)));
        const auto middle = left->right;
        return make(middle->id, make(left->id, left->left, middle->left),
            make(id, middle->right, std::move(right)));
    }
    if (BatchIdNode::node_height(right) > BatchIdNode::node_height(left) + 1U) {
        if (BatchIdNode::node_height(right->right) >= BatchIdNode::node_height(right->left))
            return make(right->id, make(id, std::move(left), right->left), right->right);
        const auto middle = right->left;
        return make(middle->id, make(id, std::move(left), middle->left),
            make(right->id, middle->right, right->right));
    }
    return make(id, std::move(left), std::move(right));
}

NativeRuntimeMemory::BatchIdIndex NativeRuntimeMemory::insert_batch_id(
    const BatchIdIndex& index, const std::string& id) {
    if (!index) return std::make_shared<const BatchIdNode>(id, nullptr, nullptr);
    if (id < index->id)
        return balance_batch_id(index->id, insert_batch_id(index->left, id), index->right);
    return balance_batch_id(index->id, index->left, insert_batch_id(index->right, id));
}

NativeRuntimeEffectScope::NativeRuntimeEffectScope(std::string identity) {
    if (identity.empty()) throw std::invalid_argument("Runtime effect scope requires an identity");
    auto next = native_effect_scope.empty() ? std::move(identity) : native_effect_scope + "/" + identity;
    previous_ = std::move(native_effect_scope);
    native_effect_scope = std::move(next);
}

NativeRuntimeEffectScope::~NativeRuntimeEffectScope() {
    native_effect_scope = std::move(previous_);
}

NativeRuntimeMemory::NativeRuntimeMemory(const std::uint64_t linear_limit_exclusive,
    const std::uint64_t segmented_offset_limit_exclusive)
    : linear_limit_exclusive_(linear_limit_exclusive),
      segmented_offset_limit_exclusive_(segmented_offset_limit_exclusive) {
    if (linear_limit_exclusive_ == 0 || segmented_offset_limit_exclusive_ == 0) {
        throw std::invalid_argument("Runtime memory requires finite nonzero address limits");
    }
}

NativeRuntimeMemoryApplyResult NativeRuntimeMemory::apply(const NativeRuntimeEffectBatch& batch) {
    if (!batch.fully_admitted || batch.id.empty()
        || (batch.effects.empty() && batch.invalidate_linear_ranges.empty())) {
        return {false,"Runtime memory accepts only a named, complete admitted effect batch"};
    }
    const auto identity = native_effect_scope.empty() ? batch.id : native_effect_scope + "/" + batch.id;
    if (contains_batch_id(batch_ids_, identity)) {
        return {false,"Runtime memory effect batch was already applied: " + identity};
    }
    for (const auto& range : batch.replace_dos_ranges)
        if (range.size == 0 || range.physical_start >= 0x100000U
            || range.size > 0x100000U - range.physical_start
            || (range.physical_start < 0xafa00U
                && range.physical_start + range.size > 0xa0000U))
            return {false,"DOS replacement must be non-wrapping and outside the video aperture"};
    for (std::size_t i = 0; i < batch.invalidate_linear_ranges.size(); ++i) {
        const auto& range = batch.invalidate_linear_ranges[i];
        if (!range.size || range.start >= linear_limit_exclusive_
            || range.size > linear_limit_exclusive_ - range.start
            || (range.start < 0xafa00U && range.start + range.size > 0xa0000U))
            return {false,"Linear invalidation must be bounded and outside the video aperture"};
        for (std::size_t j = 0; j < i; ++j) {
            const auto& other = batch.invalidate_linear_ranges[j];
            if (range.start < other.start + other.size && other.start < range.start + range.size)
                return {false,"Linear invalidation ranges overlap"};
        }
    }

    std::vector<std::pair<NativeRuntimeLocation, std::uint8_t>> pending;
    pending.reserve(batch.effects.size());
    for (std::size_t index=0; index<batch.effects.size(); ++index) {
        const auto& effect=batch.effects[index];
        if (effect.order != index+1) {
            return {false,"Runtime memory effects are duplicated, gapped, or reordered"};
        }
        const auto width=width_bytes(effect.width);
        if (width==0 || effect.value>width_maximum(effect.width)) {
            return {false,"Runtime memory effect value exceeds its explicit width"};
        }
        if (effect.location.address_space!=NativeRuntimeAddressSpace::linear
            && effect.location.address_space!=NativeRuntimeAddressSpace::dos_segmented
            && effect.location.address_space!=NativeRuntimeAddressSpace::ega_planar) {
            return {false,"Runtime memory effect address space is invalid"};
        }
        if (effect.byte_order!=NativeRuntimeByteOrder::little_endian
            && effect.byte_order!=NativeRuntimeByteOrder::big_endian) {
            return {false,"Runtime memory effect byte order is invalid"};
        }
        const auto limit=effect.location.address_space==NativeRuntimeAddressSpace::linear
            ? linear_limit_exclusive_
            : effect.location.address_space==NativeRuntimeAddressSpace::ega_planar
                ? 0x10000U : segmented_offset_limit_exclusive_;
        const bool segment_required = effect.location.address_space
            != NativeRuntimeAddressSpace::linear;
        if (segment_required != effect.location.segment.has_value()
            || (effect.location.address_space==NativeRuntimeAddressSpace::ega_planar
                && *effect.location.segment >= 4U)
            || effect.location.offset > limit || width > limit-effect.location.offset) {
            return {false,"Runtime memory effect location is invalid or out of bounds"};
        }
        for (std::uint64_t byte=0;byte<width;++byte) {
            auto location=effect.location;
            location.offset+=byte;
            const auto shift=effect.byte_order==NativeRuntimeByteOrder::little_endian
                ? static_cast<unsigned>(byte*8U)
                : static_cast<unsigned>((width-1U-byte)*8U);
            pending.emplace_back(location, static_cast<std::uint8_t>(effect.value >> shift));
        }
    }

    // Effects have already been checked in source order. Sorting the expanded
    // bytes groups page writes and detects overlaps before any state is changed.
    const auto by_location = [](const auto& a, const auto& b) { return a.first < b.first; };
    if (!std::is_sorted(pending.begin(), pending.end(), by_location))
        std::sort(pending.begin(), pending.end(), by_location);
    if (std::adjacent_find(pending.begin(), pending.end(),
            [](const auto& a, const auto& b) { return a.first == b.first; }) != pending.end()) {
        return {false,"Runtime memory effects overlap within one admitted batch"};
    }
    if (!batch.invalidate_linear_ranges.empty())
        for (const auto& [location, value] : pending) {
            (void)value;
            if (location.address_space != NativeRuntimeAddressSpace::linear) continue;
            for (const auto& range : batch.invalidate_linear_ranges)
                if (location.offset >= range.start && location.offset - range.start < range.size)
                    return {false,"Linear invalidation overlaps an admitted write"};
        }

    auto staged = std::make_shared<Pages>(*pages_);
    std::optional<PageKey> last_key;
    auto count = byte_count_;
    for (const auto& range : batch.invalidate_linear_ranges) {
        const auto end = range.start + range.size;
        for (auto it = staged->lower_bound({NativeRuntimeAddressSpace::linear, std::nullopt,
                 range.start / page_size});
             it != staged->end() && std::get<0>(it->first) == NativeRuntimeAddressSpace::linear;
             ) {
            const auto base = std::get<2>(it->first) * page_size;
            if (base >= end) break;
            auto page = std::make_shared<Page>(*it->second);
            for (std::size_t index = 0; index < page_size; ++index) {
                const auto address = base + index;
                if (address >= range.start && address < end && page->initialized[index]) {
                    page->initialized.reset(index);
                    page->values[index] = 0;
                    --count;
                }
            }
            if (page->initialized.none()) it = staged->erase(it);
            else { it->second = std::move(page); ++it; }
        }
    }
    for (const auto& range : batch.replace_dos_ranges) {
        const auto start = range.physical_start;
        const auto end = start + range.size;
        for (auto it = staged->lower_bound({NativeRuntimeAddressSpace::dos_segmented, 0, 0});
             it != staged->end() && std::get<0>(it->first) == NativeRuntimeAddressSpace::dos_segmented;) {
            const auto& [space, segment, number] = it->first;
            if (!segment || number >= 0x10000U / page_size) { ++it; continue; }
            const auto base = static_cast<std::uint64_t>(*segment) * 16U + number * page_size;
            if (base >= end || base + page_size <= start) { ++it; continue; }
            auto page = std::make_shared<Page>(*it->second);
            for (std::size_t i = 0; i < page_size; ++i) {
                if (base + i >= start && base + i < end && page->initialized[i]) {
                    page->initialized.reset(i);
                    --count;
                }
            }
            if (page->initialized.none()) it = staged->erase(it);
            else { it->second = std::move(page); ++it; }
        }
    }
    bool display_written = false;
    for (const auto& [location,value] : pending) {
        display_written = display_written || is_display_location(location);
        const auto key = page_key(location);
        auto& page = (*staged)[key];
        if (!last_key || *last_key != key) {
            page = page ? std::make_shared<Page>(*page) : std::make_shared<Page>();
            last_key = key;
        }
        const auto index = static_cast<std::size_t>(location.offset % page_size);
        if (!page->initialized[index]) { page->initialized.set(index); ++count; }
        page->values[index] = value;
    }
    // Preserve source order even when distinct locations alias one video byte.
    // The raw page values remain independently addressable for evidence.
    if (display_written) {
        for (const auto& effect : batch.effects) {
            const auto width = width_bytes(effect.width);
            for (std::uint64_t byte = 0; byte < width; ++byte) {
                auto location = effect.location;
                location.offset += byte;
                if (!is_display_location(location)
                    || location.address_space == NativeRuntimeAddressSpace::ega_planar) continue;
                auto& page = *staged->at(page_key(location));
                if (!page.display_stamps) page.display_stamps = std::make_shared<PageStamps>();
                else if (page.display_stamps.use_count() != 1)
                    page.display_stamps = std::make_shared<PageStamps>(*page.display_stamps);
                (*page.display_stamps)[location.offset % page_size] =
                    {batch_count_ + 1U, effect.order};
            }
        }
    }
    batch_ids_ = insert_batch_id(batch_ids_, identity);
    ++batch_count_;
    pages_ = std::move(staged);
    byte_count_ = count;
    if (display_written) ++display_revision_;
    checksum_cache_.reset();
    return {true,{}};
}

std::optional<std::uint8_t> NativeRuntimeMemory::read_byte(
    const NativeRuntimeLocation& location) const {
    const auto found=pages_->find(page_key(location));
    const auto index=static_cast<std::size_t>(location.offset % page_size);
    if (found==pages_->end() || !found->second->initialized[index]) return std::nullopt;
    return found->second->values[index];
}

std::optional<std::uint8_t> NativeRuntimeMemory::read_dos_owned_byte(
    const std::uint16_t segment, const std::uint16_t offset) const {
    const auto physical = static_cast<std::uint32_t>(segment) * 16U + offset;
    if (offset >= segmented_offset_limit_exclusive_ || physical >= 0x100000U) return std::nullopt;
    if (physical >= 0xa0000U && physical < 0xafa00U) {
        WriteStamp latest{};
        std::optional<std::uint8_t> value;
        const auto consider = [&](const NativeRuntimeLocation& location) {
            const auto page = pages_->find(page_key(location));
            const auto index = static_cast<std::size_t>(location.offset % page_size);
            if (page == pages_->end() || !page->second->initialized[index]
                || !page->second->display_stamps) return;
            const auto stamp = (*page->second->display_stamps)[index];
            if (!value || latest < stamp) {
                latest = stamp;
                value = page->second->values[index];
            }
        };
        consider({NativeRuntimeAddressSpace::linear, std::nullopt, physical});
        const auto first = (physical - 0xffffU + 15U) / 16U;
        const auto last = physical / 16U;
        auto current = pages_->lower_bound({NativeRuntimeAddressSpace::dos_segmented,
            static_cast<std::uint16_t>(first), 0});
        while (current != pages_->end() && std::get<0>(current->first) == NativeRuntimeAddressSpace::dos_segmented
            && std::get<1>(current->first) && *std::get<1>(current->first) <= last) {
            const auto candidate = *std::get<1>(current->first);
            const auto candidate_offset = physical - static_cast<std::uint32_t>(candidate) * 16U;
            if (candidate_offset < segmented_offset_limit_exclusive_)
                consider({NativeRuntimeAddressSpace::dos_segmented, candidate, candidate_offset});
            if (candidate == 0xffffU) break;
            current = pages_->lower_bound({NativeRuntimeAddressSpace::dos_segmented,
                static_cast<std::uint16_t>(candidate + 1U), 0});
        }
        return value;
    }
    if (const auto direct = read_byte({NativeRuntimeAddressSpace::dos_segmented, segment, offset}))
        return direct;

    const auto first = physical > 0xffffU ? (physical - 0xffffU + 15U) / 16U : 0U;
    const auto last = physical / 16U;
    std::optional<std::uint8_t> value;
    auto current = pages_->lower_bound({NativeRuntimeAddressSpace::dos_segmented,
        static_cast<std::uint16_t>(first), 0});
    while (current != pages_->end() && std::get<0>(current->first) == NativeRuntimeAddressSpace::dos_segmented
        && std::get<1>(current->first) && *std::get<1>(current->first) <= last) {
        const auto candidate_segment = *std::get<1>(current->first);
        const auto candidate_offset = physical - static_cast<std::uint32_t>(candidate_segment) * 16U;
        if (candidate_offset < segmented_offset_limit_exclusive_) {
            const auto candidate = read_byte({NativeRuntimeAddressSpace::dos_segmented,
                candidate_segment, candidate_offset});
            if (candidate) {
                if (value && *value != *candidate) return std::nullopt;
                value = *candidate;
            }
        }
        if (candidate_segment == 0xffffU) break;
        current = pages_->lower_bound({NativeRuntimeAddressSpace::dos_segmented,
            static_cast<std::uint16_t>(candidate_segment + 1U), 0});
    }
    return value;
}

std::optional<std::vector<std::uint8_t>> NativeRuntimeMemory::read_linear_range(
    const std::uint64_t address, const std::size_t size) const {
    if (address > linear_limit_exclusive_
        || size > linear_limit_exclusive_ - address) return std::nullopt;
    std::vector<std::uint8_t> result;
    result.reserve(size);
    while (result.size() < size) {
        const auto offset = address + result.size();
        const auto found = pages_->find(page_key({NativeRuntimeAddressSpace::linear, std::nullopt, offset}));
        if (found == pages_->end()) return std::nullopt;
        const auto first = static_cast<std::size_t>(offset % page_size);
        const auto count = std::min(page_size - first, size - result.size());
        const auto& page = *found->second;
        for (std::size_t i = first; i < first + count; ++i) {
            if (!page.initialized[i]) return std::nullopt;
            result.push_back(page.values[i]);
        }
    }
    return result;
}

std::uint64_t NativeRuntimeMemory::checksum() const {
    if (!checksum_cache_) checksum_cache_ = state_checksum([this](auto visit) { visit_bytes(visit); });
    return *checksum_cache_;
}

NativeRuntimeMemoryCheckpoint NativeRuntimeMemory::checkpoint() const {
    NativeRuntimeMemoryCheckpoint result;
    result.applied_batch_count=batch_count_;
    result.checksum=checksum();
    result.initialized_bytes.reserve(byte_count_);
    visit_bytes([&](const auto& location, auto value) { result.initialized_bytes.push_back({location,value}); });
    return result;
}

std::vector<NativeRuntimeMemoryCell> NativeRuntimeMemory::display_cells() const {
    std::vector<NativeRuntimeMemoryCell> result;
    struct VideoByte {
        WriteStamp stamp{};
        std::optional<NativeRuntimeMemoryCell> cell;
    };
    // The MCGA bus and DOS aliases share this 64,000-byte visible aperture.
    std::vector<VideoByte> video(64'000);
    const auto append_range = [&](const PageKey& first, const PageKey& end) {
      for (auto it = pages_->lower_bound(first), last = pages_->lower_bound(end); it != last; ++it) {
       const auto& [key, page] = *it;
       const auto& [space, segment, number] = key;
       for (std::size_t i = 0; i < page_size; ++i) {
        if (!page->initialized[i]) continue;
        const NativeRuntimeLocation location{space, segment, number * page_size + i};
        if (!is_display_location(location)) continue;
        if (space == NativeRuntimeAddressSpace::ega_planar) {
            result.push_back({location, page->values[i]});
            continue;
        }
        const auto physical = location.offset + (segment ? static_cast<std::uint64_t>(*segment) * 16U : 0U);
        const auto index = static_cast<std::size_t>(physical - 0xa0000U);
        if (index >= video.size() || !page->display_stamps) continue;
        const auto stamp = (*page->display_stamps)[i];
        if (!video[index].cell || video[index].stamp < stamp)
            video[index] = {stamp, NativeRuntimeMemoryCell{location, page->values[i]}};
       }
      }
    };
    append_range({NativeRuntimeAddressSpace::linear, std::nullopt, 0xa0000 / page_size},
        {NativeRuntimeAddressSpace::linear, std::nullopt, (0xafa00 + page_size - 1) / page_size});
    append_range({NativeRuntimeAddressSpace::dos_segmented, 0x9001, 0},
        {NativeRuntimeAddressSpace::dos_segmented, 0xafa0, 0});
    append_range({NativeRuntimeAddressSpace::ega_planar, 0, 0},
        {NativeRuntimeAddressSpace::ega_planar, 4, 0});
    for (const auto& byte : video) if (byte.cell) result.push_back(*byte.cell);
    std::sort(result.begin(), result.end(), [](const auto& a, const auto& b) {
        return a.location < b.location;
    });
    return result;
}

NativeRuntimeMemoryDiagnostics NativeRuntimeMemory::diagnostics() const {
    return {byte_count_,batch_count_,checksum()};
}

std::optional<NativeRuntimeEffectBatch> make_bounded_memory_transfer_batch(
    const BoundedMemoryTransferCheckpoint& checkpoint, std::string id) {
    if (!checkpoint.complete || checkpoint.next_index!=checkpoint.contract.element_count
        || checkpoint.effects.size()!=checkpoint.contract.element_count || id.empty()) {
        return std::nullopt;
    }
    NativeRuntimeEffectBatch batch{std::move(id),true,{}};
    batch.effects.reserve(checkpoint.effects.size());
    for (const auto& effect : checkpoint.effects) {
        if (effect.index+1 != batch.effects.size()+1) return std::nullopt;
        batch.effects.push_back({effect.index+1,
            {NativeRuntimeAddressSpace::linear,std::nullopt,effect.destination_address},
            checkpoint.contract.element_width,NativeRuntimeByteOrder::big_endian,effect.value});
    }
    return batch;
}

std::optional<NativeRuntimeEffectBatch> make_millennium_dos_bdf_effect_batch(
    const MillenniumDosBdfCheckpoint& checkpoint, std::string id) {
    if (id.empty() || !checkpoint.terminal_transfer
        || !checkpoint.terminal_transfer->returned || !checkpoint.mode_two
        || checkpoint.mode_two->state!=MillenniumDosBdfModeTwoState::returned) {
        return std::nullopt;
    }
    const auto& mode=*checkpoint.mode_two;
    if (mode.far_effects.empty()==mode.far_byte_effects.empty()) return std::nullopt;
    NativeRuntimeEffectBatch batch{std::move(id),true,{}};
    batch.effects.reserve(mode.far_effects.size()+mode.far_byte_effects.size());
    for (const auto& effect : mode.far_effects) {
        batch.effects.push_back({batch.effects.size()+1,
            {NativeRuntimeAddressSpace::dos_segmented,effect.segment,effect.offset},
            MemoryTransferElementWidth::word,NativeRuntimeByteOrder::little_endian,effect.value});
    }
    for (const auto& effect : mode.far_byte_effects) {
        batch.effects.push_back({batch.effects.size()+1,
            {NativeRuntimeAddressSpace::dos_segmented,effect.segment,effect.offset},
            MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::little_endian,effect.value});
    }
    return batch;
}

} // namespace eon
