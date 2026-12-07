#pragma once

#include "engine/deuteros_amiga_find_task_eon_compatibility_service.hpp"

#include <cstdint>
#include <string>
#include <string_view>

namespace eon {

struct DeuterosAmigaAddPortEonCall {
    std::uint32_t call_address = 0;
    std::uint32_t exec_base_source_address = 0;
    std::int16_t vector = 0;
    std::uint32_t return_address = 0;
    std::uint32_t a1 = 0;
};

struct DeuterosAmigaAddPortEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t port_address = 0x2061c;
    std::uint32_t task_address = 0;
    std::uint32_t message_list_address = 0x20630;
    std::uint32_t caller_pointer_address = 0x20698;
    std::uint32_t caller_pointer_value = 0x205e4;
    std::uint32_t caller_link_address = 0x205f2;
    std::uint32_t caller_link_value = 0x2061c;
    std::uint32_t continuation_address = 0x2072e;
    std::uint32_t caller_d0_value = 0;
    std::uint32_t caller_d1_value = 0;
    bool eon_private_registry_contains_port = false;
    bool eon_message_list_initialized = false;
    bool amiga_exec_public_list_mutated = false;
    bool original_add_port_return_observed = false;
    bool observation_boundary_mutated = false;
    std::uint32_t second_port_address = 0x20676;
    std::uint32_t second_message_list_address = 0x2068a;
    std::uint32_t second_caller_pointer_address = 0x2069c;
    std::uint32_t second_caller_pointer_value = 0x2063e;
    std::uint32_t second_caller_link_address = 0x2064c;
    std::uint32_t second_caller_link_value = 0x20676;
    std::uint32_t second_continuation_address = 0x2079c;
    std::uint32_t second_caller_d0_value = 1;
    std::uint32_t second_caller_d1_value = 0;
    bool eon_private_registry_contains_second_port = false;
    bool second_message_list_initialized = false;
};

struct DeuterosAmigaAddPortEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaAddPortEonCheckpoint checkpoint;
};

// Models Eon's private registration of the title-created, FindTask-backed
// MsgPort and its exact post-call local stores. It does not update the public
// Exec port list or fabricate an AddPort return value (the API is void).
class DeuterosAmigaAddPortEonCompatibilityService {
public:
    static constexpr std::string_view title_stage_sha256 =
        "48d65260e9b5f5cbf8d8b3675a178c81b8764810b61a6a2539a56dcb40a8de03";
    static constexpr std::string_view setup_prefix_sha256 =
        "a5c916b3959fe074f18e12a12d0488a38b2c8b638079fb05d1ad3a0739848001";
    static constexpr std::string_view setup_local_sha256 =
        "b1cc2be3a282d4a49fdc161f1d6b8c74a03be4a7aa5b13b8f2300f179dbb8cde";
    static constexpr std::string_view add_port_call_sha256 =
        "913043cfe14c05c8e74c79915e6922eb2ccd071169a85e1ab0b47f85925ff795";
    static constexpr std::string_view caller_tail_sha256 =
        "f4312fcc6e66dd97c124f167ac5634d69bd32071fada15f48194324bb1b29dd7";
    static constexpr std::string_view second_caller_tail_sha256 =
        "ee1c0c590b6037a7e59608bb83dae26c4ffc510fd53e3a8b05ccff78fab8c2c0";

    DeuterosAmigaAddPortEonCompatibilityService(
        std::uint64_t generation, std::string_view stage_sha256,
        const DeuterosAmigaFindTaskEonCheckpoint& find_task,
        const NativeRuntimeMemory& memory);

    [[nodiscard]] DeuterosAmigaAddPortEonResult execute_add_port(
        const DeuterosAmigaAddPortEonCall& call, NativeRuntimeMemory& memory);
    [[nodiscard]] DeuterosAmigaAddPortEonResult execute_second_add_port(
        const DeuterosAmigaAddPortEonCall& call, NativeRuntimeMemory& memory);
    [[nodiscard]] const DeuterosAmigaAddPortEonCheckpoint& checkpoint() const noexcept {
        return checkpoint_;
    }

private:
    DeuterosAmigaAddPortEonCheckpoint checkpoint_;
    bool executed_ = false;
    bool second_executed_ = false;
};

} // namespace eon
