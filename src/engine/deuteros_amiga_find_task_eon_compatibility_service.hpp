#pragma once

#include "engine/native_runtime_memory.hpp"

#include <cstdint>
#include <string>
#include <string_view>

namespace eon {

enum class DeuterosAmigaFindTaskEonProvenance : std::uint8_t {
    eon_owned_opaque_task_and_title_local_code,
};

enum class DeuterosAmigaFindTaskEonState : std::uint8_t {
    stopped_before_add_port_call,
};

struct DeuterosAmigaFindTaskEonCall {
    std::uint32_t call_address = 0;
    std::uint32_t exec_base_source_address = 0;
    std::int16_t vector = 0;
    std::uint32_t return_address = 0;
    std::uint32_t a1 = 0;
};

struct DeuterosAmigaFindTaskEonCheckpoint {
    std::uint64_t generation = 0;
    DeuterosAmigaFindTaskEonProvenance provenance =
        DeuterosAmigaFindTaskEonProvenance::eon_owned_opaque_task_and_title_local_code;
    DeuterosAmigaFindTaskEonState state =
        DeuterosAmigaFindTaskEonState::stopped_before_add_port_call;
    std::uint32_t task_address = 0;
    std::uint32_t task_object_size = 0x20;
    std::uint32_t eon_stack_base = 0;
    std::uint32_t eon_stack_size = 0x100;
    std::uint32_t saved_d0_address = 0;
    std::uint32_t find_task_result = 0;
    std::uint32_t descriptor_address = 0x2061c;
    std::uint32_t stop_before_address = 0x20708;
    bool amiga_os_task_layout_claimed = false;
    bool observation_boundary_mutated = false;
};

struct DeuterosAmigaFindTaskEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaFindTaskEonCheckpoint checkpoint;
};

// Eon's narrowly scoped FindTask(NULL) contract returns an opaque address in
// Eon's own 24-bit runtime map. It is not an observed AmigaOS Task pointer or
// a claim that Eon's zero-filled opaque object has an AmigaOS Task layout.
// The service then applies only the hash-locked local caller stores through
// $20708, on an Eon-owned stack, without touching observation-only state.
class DeuterosAmigaFindTaskEonCompatibilityService {
public:
    static constexpr std::string_view title_stage_sha256 =
        "48d65260e9b5f5cbf8d8b3675a178c81b8764810b61a6a2539a56dcb40a8de03";
    static constexpr std::string_view find_task_prefix_sha256 =
        "a5c916b3959fe074f18e12a12d0488a38b2c8b638079fb05d1ad3a0739848001";
    static constexpr std::string_view caller_setup_sha256 =
        "b1cc2be3a282d4a49fdc161f1d6b8c74a03be4a7aa5b13b8f2300f179dbb8cde";

    DeuterosAmigaFindTaskEonCompatibilityService(
        std::uint64_t generation, std::string_view stage_sha256,
        const NativeRuntimeMemory& memory);

    [[nodiscard]] DeuterosAmigaFindTaskEonResult execute_find_task_null(
        const DeuterosAmigaFindTaskEonCall& call, NativeRuntimeMemory& memory);
    [[nodiscard]] const DeuterosAmigaFindTaskEonCheckpoint& checkpoint() const noexcept {
        return checkpoint_;
    }

private:
    DeuterosAmigaFindTaskEonCheckpoint checkpoint_;
    bool executed_ = false;
};

} // namespace eon
