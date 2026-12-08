#include "engine/deuteros_amiga_input_device_eon_compatibility_service.hpp"

#include <stdexcept>
#include <utility>

namespace eon {

DeuterosAmigaInputDeviceEonCompatibilityService::
DeuterosAmigaInputDeviceEonCompatibilityService(
    const std::uint64_t generation,
    const DeuterosAmigaTitleCallbackRegistrationProfile& profile) {
    if (generation == 0
        || profile.registration_entry_address != 0x1ef74
        || profile.descriptor_address != 0x1ef48
        || profile.callback_address != 0x1f056
        || profile.request_address != 0x1eefa
        || profile.request_command_offset != 0x1c
        || profile.request_command_value != 9
        || profile.request_descriptor_offset != 0x28
        || profile.exec_base_address != 4
        || profile.exec_vector != -0x1ce
        || profile.registration_return_address != 0x1f052
        || profile.reply_port_address != 0x1eed8
        || profile.open_device_call_address != 0x1efb0
        || profile.open_device_exec_vector != -0x1bc
        || profile.input_device_name_address != 0x1edfc
        || profile.input_device_name != "input.device"
        || profile.registration_sha256 != registration_sha256) {
        throw std::invalid_argument("Unsupported Deuteros input.device registration profile");
    }
    checkpoint_.generation = generation;
    profile_ = profile;
}

DeuterosAmigaInputDeviceEonResult
DeuterosAmigaInputDeviceEonCompatibilityService::reject(std::string message) const {
    return {false, std::move(message), checkpoint_,
        DeuterosAmigaInputDeviceEonHostEventDisposition::ignored_by_eon_mapping,
        0, std::nullopt, std::nullopt, std::nullopt, std::nullopt,
        std::nullopt, std::nullopt, std::nullopt};
}

DeuterosAmigaInputDeviceEonResult
DeuterosAmigaInputDeviceEonCompatibilityService::open_device(
    const DeuterosAmigaInputDeviceEonOpenDeviceCall& call) {
    if (checkpoint_.state != DeuterosAmigaInputDeviceEonState::awaiting_open_device
        || call.call_address != checkpoint_.open_device_call_address
        || call.exec_vector != -0x1bc || call.name_address != 0x1edfc
        || call.request_address != 0x1eefa || call.d0 != 0 || call.d1 != 0
        || call.return_address != checkpoint_.open_device_return_address) {
        return reject("Detached Deuteros Eon input.device OpenDevice call");
    }
    checkpoint_.eon_open_device_succeeded = true;
    checkpoint_.state = DeuterosAmigaInputDeviceEonState::awaiting_add_handler;
    checkpoint_.stop_before_address = checkpoint_.add_handler_call_address;
    return {true, {}, checkpoint_,
        DeuterosAmigaInputDeviceEonHostEventDisposition::ignored_by_eon_mapping,
        0, std::nullopt, std::nullopt, std::nullopt, std::nullopt,
        std::nullopt, std::nullopt, std::nullopt};
}

DeuterosAmigaInputDeviceEonResult
DeuterosAmigaInputDeviceEonCompatibilityService::add_handler(
    const DeuterosAmigaInputDeviceEonAddHandlerCall& call) {
    if (checkpoint_.state != DeuterosAmigaInputDeviceEonState::awaiting_add_handler
        || !checkpoint_.eon_open_device_succeeded
        || call.call_address != checkpoint_.add_handler_call_address
        || call.exec_vector != -0x1ce || call.request_address != 0x1eefa
        || call.command != checkpoint_.add_handler_command
        || call.descriptor_address != checkpoint_.descriptor_address
        || call.callback_address != checkpoint_.callback_address
        || call.callback_data_address != checkpoint_.callback_data_address
        || call.priority != checkpoint_.priority
        || call.return_address != checkpoint_.add_handler_return_address) {
        return reject("Detached Deuteros Eon input.device IND_ADDHANDLER call");
    }
    checkpoint_.eon_handler_registered = true;
    checkpoint_.state = DeuterosAmigaInputDeviceEonState::handler_registered;
    // SendIO returns locally at $1f052; the first callback event remains a
    // separate host-input boundary and is not synthesized by this service.
    checkpoint_.stop_before_address = checkpoint_.callback_address;
    return {true, {}, checkpoint_,
        DeuterosAmigaInputDeviceEonHostEventDisposition::ignored_by_eon_mapping,
        0, std::nullopt, std::nullopt, std::nullopt, std::nullopt,
        std::nullopt, std::nullopt, std::nullopt};
}

} // namespace eon
