#pragma once

#include "data/deuteros_amiga_title_stage.hpp"
#include "engine/deuteros_amiga_graphics_eon_compatibility_service.hpp"
#include "engine/native_runtime_memory.hpp"

#include <array>
#include <cstdint>
#include <string_view>

namespace eon {

struct DeuterosAmigaTitleCustomRegisterShadowIntent {
    std::uint32_t instruction_address = 0;
    std::uint32_t base_address = 0;
    std::uint16_t register_offset = 0;
    std::uint16_t value = 0;
    bool operator==(const DeuterosAmigaTitleCustomRegisterShadowIntent&) const = default;
};

enum class DeuterosAmigaTitleStartupEonState : std::uint8_t {
    stopped_before_add_port,
    stopped_before_open_device,
};

enum class DeuterosAmigaTitleStartupEonProvenance : std::uint8_t {
    eon_native_custom_register_shadow_and_title_local_prefix,
};

struct DeuterosAmigaTitleStartupEonCheckpoint {
    std::uint64_t generation = 0;
    DeuterosAmigaTitleStartupEonProvenance provenance =
        DeuterosAmigaTitleStartupEonProvenance::
            eon_native_custom_register_shadow_and_title_local_prefix;
    DeuterosAmigaTitleStartupEonState state =
        DeuterosAmigaTitleStartupEonState::stopped_before_add_port;
    std::array<DeuterosAmigaTitleCustomRegisterShadowIntent, 4> custom_register_intents{};
    std::uint32_t local_zero_long_address = 0x1ef5e;
    std::uint32_t local_zero_byte_address = 0x1ef62;
    std::uint32_t pending_call_address = 0x1ef90;
    std::int16_t pending_exec_vector = -0x162;
    std::uint32_t pending_port_address = 0x1eed8;
    bool port_registered = false;
    std::uint32_t open_device_call_address = 0x1efb0;
    std::uint32_t open_device_name_address = 0x1edfc;
    std::uint32_t open_device_request_address = 0x1eefa;
    std::int16_t open_device_exec_vector = -0x1bc;
    std::uint32_t open_device_return_address = 0x1efb4;
    std::uint32_t open_device_d0 = 0;
    std::uint32_t open_device_d1 = 0;
    bool open_device_result_observed = false;
    // The title opens input.device immediately after publishing this port.
    std::uint32_t stop_before_address = 0x1ef90;
    bool hardware_written = false;
    bool observation_boundary_mutated = false;
};

// Eon-native semantic startup subset: records four shadow register intents
// and applies only the two exact local initialization stores that precede the
// unresolved AddPort call. It never writes custom-chip memory or
// observation-only records.
class DeuterosAmigaTitleStartupEonCompatibilityService {
public:
    static constexpr std::string_view title_stage_sha256 =
        "48d65260e9b5f5cbf8d8b3675a178c81b8764810b61a6a2539a56dcb40a8de03";
    static constexpr std::string_view registration_sha256 =
        "f571a8e5e48c29fe3d6f493e503e2a3a0b3328ac4cafb425808eff48804c4f27";

    DeuterosAmigaTitleStartupEonCompatibilityService(
        std::uint64_t generation,
        const DeuterosAmigaGraphicsEonCheckpoint& graphics,
        std::string_view stage_sha256,
        const DeuterosAmigaTitleStageProfile& stage,
        const DeuterosAmigaTitleCallbackRegistrationProfile& callback,
        const NativeRuntimeMemory& memory);

    [[nodiscard]] const DeuterosAmigaTitleStartupEonCheckpoint& checkpoint() const noexcept {
        return checkpoint_;
    }
    [[nodiscard]] const NativeRuntimeEffectBatch& effects() const noexcept {
        return effects_;
    }
    [[nodiscard]] NativeRuntimeEffectBatch add_port_effects(
        const DeuterosAmigaTitleCallbackRegistrationProfile& callback,
        const NativeRuntimeMemory& memory) const;
    void mark_add_port_committed() noexcept;

private:
    DeuterosAmigaTitleStartupEonCheckpoint checkpoint_;
    NativeRuntimeEffectBatch effects_;
};

} // namespace eon
