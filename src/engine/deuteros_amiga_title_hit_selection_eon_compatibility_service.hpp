#pragma once

#include "data/deuteros_amiga_title_stage.hpp"
#include "engine/native_runtime_memory.hpp"

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>

namespace eon {

class DeuterosAmigaGraphicsEonCompatibilityService;
enum class DeuterosAmigaTitleHitMapBranch : std::uint8_t {
    upper,
    lower,
};

struct DeuterosAmigaTitleHitSelectionOutcome {
    std::uint64_t sequence = 0;
    std::uint32_t selector_entry_address = 0x223f0;
    DeuterosAmigaTitleHitMapBranch branch = DeuterosAmigaTitleHitMapBranch::upper;
    std::uint16_t mouse_x = 0;
    std::uint16_t mouse_y = 0;
    std::uint16_t map_slot = 0;
    bool map_slot_valid = false;
    // Exact local word written to $2229e. Values above the verified dispatch
    // table's 0..15 range are preserved as selector state only; they have no
    // dispatch_target and must not be used for an indirect table read.
    std::uint16_t selector_index = 0;
    std::uint32_t selector_identity = 0;
    std::uint32_t previous_selector_identity = 0;
    std::optional<std::uint32_t> dispatch_target;
    std::uint32_t mode_flag_write_instruction_address = 0x22404;
    std::uint32_t cursor_mode_write_instruction_address = 0;
    std::optional<std::uint32_t> map_slot_write_instruction_address;
    std::optional<std::uint32_t> selector_index_write_instruction_address;
    std::optional<std::uint32_t> selector_identity_write_instruction_address;
    std::uint32_t stop_before_address = 0;
    // The title's outer caller is hash-locked separately. Its MOVEA.L is at
    // $2238c; the indirect JSR at $2238e remains a hard stop.
    std::uint32_t caller_indirect_call_address = 0x2238e;
    bool selector_changed = false;
    bool operator==(const DeuterosAmigaTitleHitSelectionOutcome&) const = default;
};

struct DeuterosAmigaTitlePreDispatchOutcome {
    std::uint64_t sequence = 0;
    std::uint16_t selector_index = 0;
    std::uint32_t selector_identity = 0;
    std::uint32_t selected_row_address = 0;
    std::uint16_t mode_word = 0;
    std::uint16_t flags_before = 0;
    std::uint16_t flags_after = 0;
    std::uint32_t action_target = 0;
    std::uint32_t stop_before_address = 0x2238e;
    bool original_action_call_executed = false;
    // Low word sampled at the admitted Earth shuttle action. $1f452
    // compares only the low word of the elapsed VBL counter.
    std::uint16_t earth_shuttle_clock_low = 0;
};

struct DeuterosAmigaTitlePreDispatchResult {
    bool accepted = false;
    std::string error;
    std::optional<DeuterosAmigaTitlePreDispatchOutcome> outcome;
};

struct DeuterosAmigaTitleHitSelectionResult {
    bool accepted = false;
    std::string error;
    std::optional<DeuterosAmigaTitleHitSelectionOutcome> outcome;
};

// Models the local coordinate/hit-map arithmetic and one exact pre-dispatch
// path in the English Disk 1 title stage. The first step stops before the
// selector's unresolved services; the explicit zero-$222be pre-dispatch step
// applies only hash-bound local descriptor/state writes and stops before the
// action target's indirect JSR. The X >= $61 descriptor path remains a boundary.
class DeuterosAmigaTitleHitSelectionEonCompatibilityService {
public:
    static constexpr std::string_view title_stage_sha256 =
        "48d65260e9b5f5cbf8d8b3675a178c81b8764810b61a6a2539a56dcb40a8de03";
    static constexpr std::string_view selector_sha256 =
        "82dadd8a4a30271e9051f57913a6281a9861c0ff5baa44f0b136443932ed922b";

    explicit DeuterosAmigaTitleHitSelectionEonCompatibilityService(
        std::uint64_t generation);

    [[nodiscard]] DeuterosAmigaTitleHitSelectionResult advance(
        std::uint64_t sequence, std::uint32_t current_instruction_address,
        const DeuterosAmigaTitleActionDispatchProfile& profile,
        std::span<const std::uint8_t> original_stage_bytes,
        std::uint32_t stage_destination, NativeRuntimeMemory& memory);

    // Applies the source-defined zero-$222be pre-dispatch prefix for one
    // selected hit. It stops before the action's indirect JSR at $2238e.
    [[nodiscard]] DeuterosAmigaTitlePreDispatchResult advance_pre_dispatch(
        std::uint64_t sequence,
        const DeuterosAmigaTitleHitSelectionOutcome& selection,
        const DeuterosAmigaTitleActionDispatchProfile& profile,
        std::span<const std::uint8_t> original_stage_bytes,
        std::uint32_t stage_destination, NativeRuntimeMemory& memory,
        DeuterosAmigaGraphicsEonCompatibilityService* graphics = nullptr);

    [[nodiscard]] std::uint64_t generation() const noexcept { return generation_; }
    [[nodiscard]] std::uint64_t last_sequence() const noexcept { return last_sequence_; }
    [[nodiscard]] const std::optional<DeuterosAmigaTitleHitSelectionOutcome>&
    last_selection_outcome() const noexcept { return last_selection_outcome_; }

private:
    std::uint64_t generation_ = 0;
    std::uint64_t last_sequence_ = 0;
    std::uint64_t last_pre_dispatch_sequence_ = 0;
    std::optional<DeuterosAmigaTitleHitSelectionOutcome> last_selection_outcome_;
};

} // namespace eon
