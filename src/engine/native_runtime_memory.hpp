#pragma once

#include "engine/bounded_memory_transfer.hpp"

#include <cstddef>
#include <compare>
#include <cstdint>
#include <map>
#include <memory>
#include <array>
#include <bitset>
#include <tuple>
#include <optional>
#include <string>
#include <vector>

namespace eon {

struct MillenniumDosBdfCheckpoint;

enum class NativeRuntimeAddressSpace : std::uint8_t { linear, dos_segmented, ega_planar };
enum class NativeRuntimeByteOrder : std::uint8_t { little_endian, big_endian };

struct NativeRuntimeLocation {
    NativeRuntimeAddressSpace address_space = NativeRuntimeAddressSpace::linear;
    std::optional<std::uint16_t> segment;
    std::uint64_t offset = 0;
    constexpr bool operator==(const NativeRuntimeLocation&) const = default;
    constexpr auto operator<=>(const NativeRuntimeLocation&) const = default;
};

struct NativeRuntimeWriteEffect {
    std::size_t order = 0;
    NativeRuntimeLocation location;
    MemoryTransferElementWidth width = MemoryTransferElementWidth::byte;
    NativeRuntimeByteOrder byte_order = NativeRuntimeByteOrder::little_endian;
    std::uint32_t value = 0;
};

struct NativeRuntimeEffectBatch {
    std::string id;
    bool fully_admitted = false;
    std::vector<NativeRuntimeWriteEffect> effects;
    // Optional DOS allocation replacement. Only segmented bytes in this
    // physical interval are revoked before the admitted writes are published.
    struct DosReplacementRange { std::uint32_t physical_start = 0, size = 0; };
    std::vector<DosReplacementRange> replace_dos_ranges{};
    // A source-backed write may replace previously known bytes with values
    // that are unknown. These ranges revoke ownership before the other writes
    // in the same atomic batch. Video apertures are deliberately excluded.
    struct LinearInvalidationRange { std::uint64_t start = 0, size = 0; };
    std::vector<LinearInvalidationRange> invalidate_linear_ranges{};
};

struct NativeRuntimeMemoryCell {
    NativeRuntimeLocation location;
    std::uint8_t value = 0;
    constexpr bool operator==(const NativeRuntimeMemoryCell&) const = default;
};

struct NativeRuntimeMemoryCheckpoint {
    std::vector<NativeRuntimeMemoryCell> initialized_bytes;
    std::size_t applied_batch_count = 0;
    std::uint64_t checksum = 0;
};

struct NativeRuntimeMemoryDiagnostics {
    std::size_t initialized_byte_count = 0;
    std::size_t applied_batch_count = 0;
    std::uint64_t checksum = 0;
};

struct NativeRuntimeMemoryApplyResult { bool accepted=false; std::string error; };

// Scope synchronous batches to one caller, including transactional copies.
class NativeRuntimeEffectScope {
public:
    explicit NativeRuntimeEffectScope(std::string identity);
    ~NativeRuntimeEffectScope();
    NativeRuntimeEffectScope(const NativeRuntimeEffectScope&) = delete;
    NativeRuntimeEffectScope& operator=(const NativeRuntimeEffectScope&) = delete;
private:
    std::string previous_;
};

class NativeRuntimeMemory {
public:
    NativeRuntimeMemory(std::uint64_t linear_limit_exclusive = 0x100000000ULL,
        std::uint64_t segmented_offset_limit_exclusive = 0x10000ULL);
    [[nodiscard]] NativeRuntimeMemoryApplyResult apply(const NativeRuntimeEffectBatch& batch);
    [[nodiscard]] std::optional<std::uint8_t> read_byte(
        const NativeRuntimeLocation& location) const;
    // Resolve a DOS read through another initialized segment at the same
    // physical address when the requested segment has no initialized byte.
    // Conflicting fallback aliases and addresses above 1 MiB remain unknown.
    [[nodiscard]] std::optional<std::uint8_t> read_dos_owned_byte(
        std::uint16_t segment, std::uint16_t offset) const;
    [[nodiscard]] std::optional<std::vector<std::uint8_t>> read_linear_range(
        std::uint64_t address, std::size_t size) const;
    [[nodiscard]] std::size_t revision() const noexcept { return batch_count_; }
    // Changes only when an admitted batch touches a presentation aperture.
    [[nodiscard]] std::size_t display_revision() const noexcept { return display_revision_; }
    [[nodiscard]] std::uint64_t checksum() const;
    [[nodiscard]] NativeRuntimeMemoryCheckpoint checkpoint() const;
    // Presentation-only cells for the EGA planes and MCGA aperture, including
    // DOS aliases. Does not calculate or expose a full-memory checksum.
    [[nodiscard]] std::vector<NativeRuntimeMemoryCell> display_cells() const;
    [[nodiscard]] NativeRuntimeMemoryDiagnostics diagnostics() const;

private:
    std::uint64_t linear_limit_exclusive_;
    std::uint64_t segmented_offset_limit_exclusive_;
    static constexpr std::size_t page_size = 4096;
    using WriteStamp = std::pair<std::size_t, std::size_t>;
    using PageStamps = std::array<WriteStamp, page_size>;
    struct Page {
        std::array<std::uint8_t, page_size> values{};
        std::bitset<page_size> initialized;
        // Only DOS video aperture pages need cross-address write ordering.
        std::shared_ptr<PageStamps> display_stamps;
    };
    using PageKey = std::tuple<NativeRuntimeAddressSpace, std::optional<std::uint16_t>, std::uint64_t>;
    using Pages = std::map<PageKey, std::shared_ptr<Page>>;
    static PageKey page_key(const NativeRuntimeLocation& location) {
        return {location.address_space, location.segment, location.offset / page_size};
    }
    template<class Visit> void visit_bytes(Visit visit) const {
        for (const auto& [key, page] : *pages_) {
            const auto& [space, segment, number] = key;
            for (std::size_t i = 0; i < page_size; ++i)
                if (page->initialized[i]) visit(NativeRuntimeLocation{space, segment,
                    number * page_size + i}, page->values[i]);
        }
    }
    std::shared_ptr<Pages> pages_ = std::make_shared<Pages>();
    std::size_t byte_count_ = 0;
    std::size_t display_revision_ = 0;
    // Snapshots share the immutable replay index. An insertion copies only
    // the search path, so transactional snapshots remain inexpensive.
    struct BatchIdNode;
    using BatchIdIndex = std::shared_ptr<const BatchIdNode>;
    static bool contains_batch_id(const BatchIdIndex& index, const std::string& id);
    static BatchIdIndex insert_batch_id(const BatchIdIndex& index, const std::string& id);
    static BatchIdIndex balance_batch_id(const std::string& id, BatchIdIndex left, BatchIdIndex right);
    BatchIdIndex batch_ids_;
    std::size_t batch_count_ = 0;
    mutable std::optional<std::uint64_t> checksum_cache_;
};

[[nodiscard]] std::optional<NativeRuntimeEffectBatch> make_bounded_memory_transfer_batch(
    const BoundedMemoryTransferCheckpoint& checkpoint, std::string id);
[[nodiscard]] std::optional<NativeRuntimeEffectBatch> make_millennium_dos_bdf_effect_batch(
    const MillenniumDosBdfCheckpoint& checkpoint, std::string id);

} // namespace eon
