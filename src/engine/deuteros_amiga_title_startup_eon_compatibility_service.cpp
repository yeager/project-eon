#include "engine/deuteros_amiga_title_startup_eon_compatibility_service.hpp"

#include <stdexcept>
#include <string>

namespace eon {

DeuterosAmigaTitleStartupEonCompatibilityService::
DeuterosAmigaTitleStartupEonCompatibilityService(
    const std::uint64_t generation,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const std::string_view stage_sha256,
    const DeuterosAmigaTitleStageProfile& stage,
    const DeuterosAmigaTitleCallbackRegistrationProfile& callback,
    const NativeRuntimeMemory& memory) {
    constexpr std::array<std::uint16_t, 4> offsets{0x40, 0x42, 0x9a, 0x96};
    constexpr std::array<std::uint16_t, 4> values{0x7fff, 0x7fff, 0xc000, 0x87ff};
    if (generation == 0 || graphics.generation != generation
        || graphics.stop_before_address != 0x40498
        || stage_sha256 != title_stage_sha256
        || stage.initialization_custom_base_address != 0xdff000
        || stage.initialization_custom_offsets != offsets
        || stage.initialization_custom_values != values
        || stage.initialization_internal_calls[3] != 0x1ef74
        || stage.initialization_internal_calls[4] != 0x206d4
        || callback.registration_entry_address != 0x1ef74
        || callback.descriptor_address != 0x1ef48
        || callback.descriptor_callback_offset != 0x12
        || callback.callback_address != 0x1f056
        || callback.request_address != 0x1eefa
        || callback.request_command_offset != 0x1c
        || callback.request_command_value != 9
        || callback.request_descriptor_offset != 0x28
        || callback.reply_port_address != 0x1eed8
        || callback.add_port_call_address != 0x1ef90
        || callback.add_port_exec_vector != -0x162
        || callback.add_port_return_address != 0x1ef94
        || callback.input_device_name_address != 0x1edfc
        || callback.input_device_name != "input.device"
        || callback.open_device_call_address != 0x1efb0
        || callback.open_device_exec_vector != -0x1bc
        || callback.exec_base_address != 4 || callback.exec_vector != -0x1ce
        || callback.registration_return_address != 0x1f052
        || callback.registration_sha256 != registration_sha256) {
        throw std::runtime_error("Unsupported Deuteros Eon title startup profile");
    }

    const auto owned = [&](const std::uint32_t address, const std::uint32_t size) {
        for (std::uint32_t offset = 0; offset < size; ++offset) {
            if (!memory.read_byte({NativeRuntimeAddressSpace::linear,
                    std::nullopt, address + offset})) return false;
        }
        return true;
    };
    if (!owned(0x1ef5e, 5)) {
        throw std::runtime_error("Deuteros title local initialization memory is not owned");
    }

    checkpoint_.generation = generation;
    for (std::size_t index = 0; index < offsets.size(); ++index) {
        checkpoint_.custom_register_intents[index] = {
            std::array<std::uint32_t, 4>{0x40498, 0x4049e, 0x404a4, 0x404aa}[index],
            0xdff000, offsets[index], values[index]};
    }
    checkpoint_.hardware_written = false;
    checkpoint_.observation_boundary_mutated = false;
    effects_ = {"deuteros-amiga-title-startup-eon-compatibility-"
        + std::to_string(generation), true, {}};
    effects_.effects = {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ef62},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ef5e},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, 0},
    };
}

NativeRuntimeEffectBatch
DeuterosAmigaTitleStartupEonCompatibilityService::add_port_effects(
    const DeuterosAmigaTitleCallbackRegistrationProfile& callback,
    const NativeRuntimeMemory& memory) const {
    if (checkpoint_.state != DeuterosAmigaTitleStartupEonState::stopped_before_add_port
        || checkpoint_.stop_before_address != callback.add_port_call_address
        || callback.reply_port_address != checkpoint_.pending_port_address
        || callback.add_port_exec_vector != -0x162
        || callback.add_port_return_address != 0x1ef94
        || callback.open_device_call_address != 0x1efb0
        || callback.open_device_exec_vector != -0x1bc
        || callback.input_device_name != "input.device") {
        throw std::runtime_error("Unsupported Deuteros Eon AddPort profile");
    }
    const auto read = [&memory](const std::uint32_t address) {
        return memory.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, address});
    };
    for (std::uint32_t offset = 0; offset < 0x22; ++offset) {
        const auto value = read(checkpoint_.pending_port_address + offset);
        if (!value || *value != 0) {
            throw std::runtime_error("Deuteros input reply port is not the exact zeroed MsgPort");
        }
    }
    for (std::uint32_t offset = 0; offset < 4; ++offset) {
        if (!read(callback.request_address + 0x0e + offset)) {
            throw std::runtime_error("Deuteros IORequest reply-port field is not owned");
        }
    }
    const auto list_address = checkpoint_.pending_port_address + 0x14;
    NativeRuntimeEffectBatch batch{
        "deuteros-amiga-input-reply-port-add-" + std::to_string(checkpoint_.generation),
        true, {}};
    batch.effects = {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, list_address},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian,
            list_address + 4},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, list_address + 4},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, 0},
        {3, {NativeRuntimeAddressSpace::linear, std::nullopt, list_address + 8},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian,
            list_address},
        {4, {NativeRuntimeAddressSpace::linear, std::nullopt,
                callback.request_address + 0x0e},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian,
            checkpoint_.pending_port_address},
    };
    return batch;
}

void DeuterosAmigaTitleStartupEonCompatibilityService::mark_add_port_committed() noexcept {
    checkpoint_.port_registered = true;
    checkpoint_.state = DeuterosAmigaTitleStartupEonState::stopped_before_open_device;
    checkpoint_.stop_before_address = 0x1efb0;
}

} // namespace eon
