#pragma once

#include "data/deuteros_amiga_title_stage.hpp"
#include "engine/deuteros_amiga_title_hit_selection_eon_compatibility_service.hpp"
#include "engine/deuteros_amiga_title_service_batch_boundary_session.hpp"
#include "engine/deuteros_amiga_trackdisk_eon_compatibility_service.hpp"
#include "engine/native_runtime_memory.hpp"

#include <array>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>

namespace eon {

struct DeuterosAmigaGraphicsEonCheckpoint;

struct DeuterosAmigaTitleInitializerEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t caller_address = 0x40536;
    std::uint32_t call_address = 0x4053c;
    std::uint32_t target_address = 0x20cfe;
    std::uint32_t local_entry_address = 0x20e18;
    std::uint32_t entry_d0 = 0;
    std::uint32_t local_return_address = 0x20d04;
    std::array<std::uint32_t, 6> write_addresses{{
        0x13006, 0x13052, 0x1301a, 0x13036, 0x13126, 0x1304c}};
    std::array<std::uint32_t, 6> write_values{};
    std::uint32_t stop_before_address = 0x20e6a;
    std::uint32_t unresolved_call_target = 0x1fb9a;
    std::string initializer_prefix_sha256;
    std::string local_prefix_sha256;
    std::string evidence_scope = "bounded-initializer-prefix";
    std::uint16_t selected_selector_index = 0;
    std::uint32_t selected_selector_identity = 0;
    std::uint32_t selected_action_target = 0;
    bool title_action_candidate = false;
    bool title_action_call_executed = false;
    std::uint32_t command_stream_address = 0;
    std::uint32_t command_stream_bytes = 0;
    std::string command_stream_sha256;
    std::uint8_t command_opcode = 0;
    std::uint32_t command_opcode_address = 0;
    std::uint32_t command_call_address = 0;
    std::uint32_t command_call_target = 0;
    bool eon_command_candidate = false;
    bool eon_first_mask_selection_applied = false;
    std::uint32_t first_mask_pointer_cell = 0;
    std::uint32_t first_mask_pointer = 0;
    std::uint32_t next_command_address = 0;
    std::uint8_t next_command_opcode = 0;
    bool eon_first_position_applied = false;
    std::uint32_t first_position = 0;
    bool eon_first_repeat_applied = false;
    std::uint32_t first_repeat_pointer_after = 0;
    bool eon_second_position_applied = false;
    std::uint32_t second_position = 0;
    bool eon_second_mask_selection_applied = false;
    std::uint32_t second_mask_pointer = 0;
    bool eon_interpreter_return_completed = false;
    std::uint32_t restored_dispatch_index = 0;
    std::uint32_t next_initializer_index = 0;
    bool eon_initializer_dispatch_completed = false;
    std::uint32_t initializer_dispatch_target = 0;
    std::uint32_t pending_glyph_source = 0;
    std::uint8_t pending_glyph_code = 0;
    std::uint32_t pending_glyph_destination = 0;
    bool original_command_bytes_observed = false;
    bool eon_branch_only = true;
    bool merged_into_observed_guest_state = false;
    bool gameplay_action_selection = false;
    std::string provenance = "eon-native-deuteros-title-initializer-prefix";
};

// Models only the local $20e18 setup reached from the current owned
// $40536->$20cfe continuation. The first unresolved service call at $20e6a
// is reported as a stop; no service result or later initializer effects are
// supplied.
class DeuterosAmigaTitleInitializerEonCompatibilityService {
public:
    static constexpr std::string_view title_stage_sha256 =
        "48d65260e9b5f5cbf8d8b3675a178c81b8764810b61a6a2539a56dcb40a8de03";
    static constexpr std::string_view initializer_prefix_sha256 =
        "ed9b6fe66a8c55c46eb32cf367b6c3066ae7cc8bad91c0eb666f8b7c0e3d3a72";
    static constexpr std::string_view local_prefix_sha256 =
        "6de68afbef20846f036e9a3a886a275306820fa0c4081fdba060f7d1499a8992";
    static void advance_first_command_candidate(
        DeuterosAmigaTitleInitializerEonCheckpoint&,
        const DeuterosAmigaTrackdiskEonCheckpoint&,
        const NativeRuntimeMemory& active_memory,
        NativeRuntimeMemory& eon_branch_memory);
    // Execute the bounded opcode-$11 helper on the detached Eon branch.
    [[nodiscard]] static bool advance_first_mask_selection(
        DeuterosAmigaTitleInitializerEonCheckpoint&, NativeRuntimeMemory&);
    [[nodiscard]] static bool advance_first_position(
        DeuterosAmigaTitleInitializerEonCheckpoint&,
        const DeuterosAmigaGraphicsEonCheckpoint&, NativeRuntimeMemory&);
    [[nodiscard]] static bool advance_first_repeat(
        DeuterosAmigaTitleInitializerEonCheckpoint&,
        const DeuterosAmigaGraphicsEonCheckpoint&, NativeRuntimeMemory&);
    [[nodiscard]] static bool advance_second_position(
        DeuterosAmigaTitleInitializerEonCheckpoint&,
        const DeuterosAmigaGraphicsEonCheckpoint&, NativeRuntimeMemory&);
    [[nodiscard]] static bool advance_second_mask_selection(
        DeuterosAmigaTitleInitializerEonCheckpoint&, NativeRuntimeMemory&);
    [[nodiscard]] static bool advance_interpreter_return(
        DeuterosAmigaTitleInitializerEonCheckpoint&, const NativeRuntimeMemory&);
    [[nodiscard]] static bool advance_initializer_dispatch(
        DeuterosAmigaTitleInitializerEonCheckpoint&, const NativeRuntimeMemory& active_memory,
        NativeRuntimeMemory& branch_memory);
    // Transfer only the selected outer table word between generation-matched
    // Eon branches. The target's other bytes and the source remain unchanged.
    [[nodiscard]] static bool transfer_outer_dispatch_word(
        std::uint64_t generation, const DeuterosAmigaTitleInitializerEonCheckpoint&,
        const NativeRuntimeMemory& source, NativeRuntimeMemory& destination);

    DeuterosAmigaTitleInitializerEonCompatibilityService(
        std::uint64_t generation,
        const DeuterosAmigaTitlePostAdjustedCallerIndirectPlan& caller,
        std::span<const std::uint8_t> original_stage_bytes,
        const NativeRuntimeMemory& memory);

    DeuterosAmigaTitleInitializerEonCompatibilityService(
        std::uint64_t generation,
        const DeuterosAmigaTitleHitSelectionOutcome& title_selection,
        const DeuterosAmigaTitlePreDispatchOutcome& title_pre_dispatch,
        const DeuterosAmigaTitleActionDispatchProfile& profile,
        std::span<const std::uint8_t> original_stage_bytes,
        const NativeRuntimeMemory& memory);

    [[nodiscard]] const DeuterosAmigaTitleInitializerEonCheckpoint& checkpoint()
        const noexcept { return checkpoint_; }
    [[nodiscard]] const NativeRuntimeEffectBatch& effects() const noexcept {
        return effects_;
    }

private:
    void initialize_prefix(std::uint64_t generation, std::uint32_t caller_address,
        std::uint32_t call_address,
        std::string evidence_scope, std::span<const std::uint8_t> original_stage_bytes,
        const NativeRuntimeMemory& memory);

    DeuterosAmigaTitleInitializerEonCheckpoint checkpoint_;
    NativeRuntimeEffectBatch effects_;
};

} // namespace eon
