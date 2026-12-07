#pragma once

#include "engine/millennium_dos_title_dos_vector_zero_eon_compatibility.hpp"
#include "engine/native_runtime_memory.hpp"

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace eon {

enum class MillenniumDosTitleVirtualVectorOperationEon : std::uint8_t {
    get_vector,
    set_vector,
};

enum class MillenniumDosTitleVirtualVectorWriteKindEon : std::uint8_t {
    default_handler_seed,
    returned_old_pointer_store,
    set_vector,
};

struct MillenniumDosTitleVirtualVectorCallEon {
    std::uint16_t instruction_address = 0;
    std::uint16_t return_address = 0;
    std::uint16_t ax = 0;
    std::uint8_t vector_number = 0;
    std::uint16_t ds = 0;
    std::uint16_t dx = 0;
    std::uint16_t returned_bx = 0;
    std::uint16_t returned_es = 0;
    bool eon_owned_result = false;
    bool bx_preserved_by_set_policy = false;
};

struct MillenniumDosTitleVirtualVectorWriteEon {
    MillenniumDosTitleVirtualVectorWriteKindEon kind =
        MillenniumDosTitleVirtualVectorWriteKindEon::default_handler_seed;
    std::uint16_t segment = 0;
    std::uint16_t offset = 0;
    std::uint16_t value = 0;
};

struct MillenniumDosTitleVirtualDosBios15BoundaryEon {
    std::uint16_t instruction_address = 0x1ab9;
    std::uint16_t return_address = 0x1abb;
    std::uint8_t interrupt_number = 0x15;
    std::uint16_t ax = 0x011b;
    std::uint16_t bx = 0x1146;
    std::optional<std::uint16_t> cx;
    std::uint16_t dx = 0x1124;
    std::uint16_t cs = 0;
    std::uint16_t ds = 0;
    std::uint16_t es = 0;
    std::optional<std::uint16_t> si;
    std::optional<std::uint16_t> di;
    std::optional<std::uint16_t> bp;
    std::optional<std::uint16_t> ss;
    std::optional<std::uint16_t> sp;
    std::optional<std::uint16_t> flags;
    std::uint16_t known_ax_mask = 0xffff;
    std::uint16_t known_bx_mask = 0xffff;
    std::uint16_t known_dx_mask = 0xffff;
    std::uint16_t known_cs_mask = 0xffff;
    std::uint16_t known_ds_mask = 0xffff;
    std::uint16_t known_es_mask = 0xffff;
    std::uint16_t known_flags_mask = 0x0400; // DF is cleared; other FLAGS bits are unknown.
    std::uint16_t known_flags_value = 0;
    std::uint8_t ah = 0x01;
    std::uint8_t al = 0x1b;
    std::uint8_t bh = 0x11;
    std::uint8_t bl = 0x46;
};

struct MillenniumDosTitleVirtualDosVectorPolicyEonCheckpoint {
    std::uint64_t generation = 0;
    MillenniumDosVideoDriverKind driver_kind = MillenniumDosVideoDriverKind::mcga;
    std::uint8_t selected_mode = 1;
    std::uint16_t title_segment = 0;
    std::uint16_t handler_offset = 0x1124;
    std::string exact_handler_sha256;
    std::array<MillenniumDosTitleVirtualVectorCallEon, 4> calls{};
    std::size_t completed_call_count = 0;
    std::vector<MillenniumDosTitleVirtualVectorWriteEon> memory_writes;
    std::optional<MillenniumDosTitleVirtualDosBios15BoundaryEon> next_boundary;
    std::uint16_t final_ivt0_offset = 0x1124;
    std::uint16_t final_ivt0_segment = 0;
    std::uint16_t final_ivt4_offset = 0x1124;
    std::uint16_t final_ivt4_segment = 0;
    bool explicit_eon_vector_policy = true;
    bool initial_ivt0_was_empty = false;
    bool initial_ivt4_was_empty = false;
    bool exact_handler_loaded_and_hash_bound = false;
    bool vector0_get_result_eon_owned = false;
    bool vector4_get_result_eon_owned = false;
    bool vector0_set_applied = false;
    bool vector4_set_applied = false;
    bool ah25_preserves_bx_eon_contract = false;
    bool handler_invocations_remain_boundary = true;
    bool original_dos_observed = false;
    bool observer_api_advanced = false;
    bool bios_result_supplied = false;
    // The full Eon startup route executed the exact palette/library/title
    // setup that led to this vector policy, so its earlier scheduler-only
    // request boundaries are superseded without altering their records.
    bool preceding_eon_setup_boundaries_superseded = false;
};

struct MillenniumDosTitleVirtualDosVectorPolicyEonResult {
    bool accepted = false;
    std::string error;
    MillenniumDosTitleVirtualDosVectorPolicyEonCheckpoint checkpoint;
};

// Installs an Eon-defined virtual vector table using only the title's exact
// hash-bound INT 0/INT 4 handler, models the exact AH=35/AH=25 calls, and stops
// before the first BIOS INT 15 result. This is not a DOS observation.
class MillenniumDosTitleVirtualDosVectorPolicyEonService final {
public:
    [[nodiscard]] MillenniumDosTitleVirtualDosVectorPolicyEonResult execute(
        std::span<const std::uint8_t> exact_title_bytes,
        std::span<const std::uint8_t> loaded_handler_bytes,
        const MillenniumDosTitleComCompatibilityCheckpoint& process,
        const MillenniumDosTitleDosVectorZeroEonCheckpoint& prefix,
        const NativeRuntimeMemory& memory) const;
};

} // namespace eon
