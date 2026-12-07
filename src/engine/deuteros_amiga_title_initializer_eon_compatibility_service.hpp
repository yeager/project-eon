#pragma once

#include "data/deuteros_amiga_title_stage.hpp"
#include "engine/deuteros_amiga_title_service_batch_boundary_session.hpp"
#include "engine/native_runtime_memory.hpp"

#include <array>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>

namespace eon {

struct DeuterosAmigaTitleInitializerEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t caller_address = 0x40536;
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

    DeuterosAmigaTitleInitializerEonCompatibilityService(
        std::uint64_t generation,
        const DeuterosAmigaTitlePostAdjustedCallerIndirectPlan& caller,
        std::span<const std::uint8_t> original_stage_bytes,
        const NativeRuntimeMemory& memory);

    [[nodiscard]] const DeuterosAmigaTitleInitializerEonCheckpoint& checkpoint()
        const noexcept { return checkpoint_; }
    [[nodiscard]] const NativeRuntimeEffectBatch& effects() const noexcept {
        return effects_;
    }

private:
    DeuterosAmigaTitleInitializerEonCheckpoint checkpoint_;
    NativeRuntimeEffectBatch effects_;
};

} // namespace eon
