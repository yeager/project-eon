#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace eon {

enum class DeuterosAmigaExecCompatibilityOperation : std::uint8_t {
    super_state,
    user_state,
};

enum class DeuterosAmigaExecCompatibilityProvenance : std::uint8_t {
    eon_native_kickstart_13_subset,
};

struct DeuterosAmigaExecCompatibilityContext {
    std::uint64_t generation = 0;
    std::uint64_t last_sequence = 0;
    std::uint32_t usp = 0;
    std::optional<std::uint32_t> isp;
    std::uint32_t active_a7 = 0;
    std::optional<std::uint32_t> d0;
    std::uint16_t sr = 0;
};

struct DeuterosAmigaExecCompatibilityCall {
    std::uint64_t sequence = 0;
    std::uint32_t call_address = 0;
    std::int16_t vector = 0;
    std::uint32_t return_address = 0;
    // UserState's documented ABI consumes D0 as the new supervisor stack.
    std::uint32_t d0 = 0;
};

struct DeuterosAmigaExecCompatibilityResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaExecCompatibilityOperation operation =
        DeuterosAmigaExecCompatibilityOperation::super_state;
    DeuterosAmigaExecCompatibilityProvenance provenance =
        DeuterosAmigaExecCompatibilityProvenance::eon_native_kickstart_13_subset;
    DeuterosAmigaExecCompatibilityContext context;
};

enum class DeuterosAmigaTitleExecCompatibilityState : std::uint8_t {
    stopped_before_open_library,
};

enum class DeuterosAmigaExecCompatibilityInitialProfile : std::uint8_t {
    title_user_mode_entry,
};

struct DeuterosAmigaTitleExecCompatibilityCheckpoint {
    std::uint64_t runtime_generation = 0;
    DeuterosAmigaTitleExecCompatibilityState state =
        DeuterosAmigaTitleExecCompatibilityState::stopped_before_open_library;
    std::uint32_t stop_before_address = 0x4046c;
    DeuterosAmigaExecCompatibilityProvenance provenance =
        DeuterosAmigaExecCompatibilityProvenance::eon_native_kickstart_13_subset;
    DeuterosAmigaExecCompatibilityInitialProfile initial_profile =
        DeuterosAmigaExecCompatibilityInitialProfile::title_user_mode_entry;
    DeuterosAmigaExecCompatibilityContext context;
};

struct DeuterosAmigaTitleExecCompatibilityAdvanceResult {
    bool accepted = false;
    std::string error;
    std::optional<DeuterosAmigaTitleExecCompatibilityCheckpoint> checkpoint;
};

// Models only the title's two hash-identified Kickstart 1.3 Exec calls.
// This is an Eon-owned semantic service: it neither executes 68k instructions
// nor creates a DeuterosAmigaObservedExecReturn.
class DeuterosAmigaExecCompatibilityService {
public:
    static constexpr std::string_view kickstart_rom_sha256 =
        "ee05862d8102a08436ac4056da7d549db31625c7d47b24dfb7b3c9a5c113ca53";
    static constexpr std::string_view super_state_body_sha256 =
        "93ac3f036396eaaa80b4d09dcc025e345990d46a0b79cb058c222e7546e30094";
    static constexpr std::string_view user_state_body_sha256 =
        "20e1d0a1403bb3b7cb0bbd9ef1bcc87a47d1d2907de17bd765d5e2c3ccc8e8e8";

    explicit DeuterosAmigaExecCompatibilityService(
        DeuterosAmigaExecCompatibilityContext eon_context);

    [[nodiscard]] DeuterosAmigaExecCompatibilityResult execute_super_state(
        const DeuterosAmigaExecCompatibilityCall& call);
    [[nodiscard]] DeuterosAmigaExecCompatibilityResult execute_user_state(
        const DeuterosAmigaExecCompatibilityCall& call);
    [[nodiscard]] const DeuterosAmigaExecCompatibilityContext& context() const noexcept {
        return context_;
    }

private:
    [[nodiscard]] DeuterosAmigaExecCompatibilityResult reject(
        DeuterosAmigaExecCompatibilityOperation operation,
        std::string message) const;

    DeuterosAmigaExecCompatibilityContext context_;
};

} // namespace eon
