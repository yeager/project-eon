#include "engine/deuteros_amiga_input_device_eon_compatibility_service.hpp"
#include "engine/host_held_keys.hpp"

#include <cassert>
#include <stdexcept>

int main() {
    eon::HostHeldKeys<8> keys;
    keys.set(2, true);
    keys.set(5, true);
    keys.set(2, false);
    keys.set(99, true);
    unsigned released = 0;
    keys.release_all([&](std::size_t key) { assert(key == 5); ++released; });
    keys.release_all([&](std::size_t) { assert(false); });
    assert(released == 1);
    keys.set(1, true);
    keys.clear();
    keys.release_all([&](std::size_t) { assert(false); });
    using namespace eon;
    DeuterosAmigaTitleCallbackRegistrationProfile profile;
    profile.registration_entry_address = 0x1ef74;
    profile.descriptor_address = 0x1ef48;
    profile.callback_address = 0x1f056;
    profile.request_address = 0x1eefa;
    profile.request_command_offset = 0x1c;
    profile.request_command_value = 9;
    profile.request_descriptor_offset = 0x28;
    profile.exec_base_address = 4;
    profile.exec_vector = -0x1ce;
    profile.registration_return_address = 0x1f052;
    profile.reply_port_address = 0x1eed8;
    profile.open_device_call_address = 0x1efb0;
    profile.open_device_exec_vector = -0x1bc;
    profile.input_device_name_address = 0x1edfc;
    profile.input_device_name = "input.device";
    profile.registration_sha256 = std::string(
        DeuterosAmigaInputDeviceEonCompatibilityService::registration_sha256);

    bool zero_generation_rejected = false;
    try {
        (void)DeuterosAmigaInputDeviceEonCompatibilityService(0, profile);
    } catch (const std::invalid_argument&) {
        zero_generation_rejected = true;
    }
    assert(zero_generation_rejected);

    DeuterosAmigaInputDeviceEonCompatibilityService service(7, profile);
    assert(service.checkpoint().state
        == DeuterosAmigaInputDeviceEonState::awaiting_open_device);
    const auto wrong_open = service.open_device({
        0x1efb0, -0x1bc, 0x1edfc, 0x1eefa, 1, 0, 0x1efb4});
    assert(!wrong_open.accepted
        && !service.checkpoint().eon_open_device_succeeded);

    const auto opened = service.open_device({
        0x1efb0, -0x1bc, 0x1edfc, 0x1eefa, 0, 0, 0x1efb4});
    assert(opened.accepted
        && opened.checkpoint.generation == 7
        && opened.checkpoint.state
            == DeuterosAmigaInputDeviceEonState::awaiting_add_handler
        && opened.checkpoint.eon_open_device_succeeded
        && !opened.checkpoint.original_open_device_result_observed);

    const auto wrong_return = service.add_handler({
        0x1f04e, -0x1ce, 0x1eefa, 9, 0x1ef48, 0x1f056, 0x1ef40, 127,
        0x1f053});
    assert(!wrong_return.accepted
        && !service.checkpoint().eon_handler_registered
        && service.checkpoint().state
            == DeuterosAmigaInputDeviceEonState::awaiting_add_handler);

    const auto handler_after_open = service.add_handler({
        0x1f04e, -0x1ce, 0x1eefa, 9, 0x1ef48, 0x1f056, 0x1ef40, 127,
        0x1f052});
    assert(handler_after_open.accepted
        && handler_after_open.checkpoint.state
            == DeuterosAmigaInputDeviceEonState::handler_registered
        && handler_after_open.checkpoint.eon_handler_registered
        && !handler_after_open.checkpoint.original_send_io_result_observed
        && !handler_after_open.checkpoint.sdl_event_mapping_installed
        && handler_after_open.checkpoint.stop_before_address == 0x1f056);
    assert(!service.open_device({
        0x1efb0, -0x1bc, 0x1edfc, 0x1eefa, 0, 0, 0x1efb4}).accepted);

    DeuterosAmigaInputDeviceEonCompatibilityService ordered(8, profile);
    assert(!ordered.add_handler({
        0x1f04e, -0x1ce, 0x1eefa, 9, 0x1ef48, 0x1f056, 0x1ef40, 127,
        0x1f052}).accepted);
    assert(ordered.open_device({
        0x1efb0, -0x1bc, 0x1edfc, 0x1eefa, 0, 0, 0x1efb4}).accepted);
    const auto detached = ordered.add_handler({
        0x1f04e, -0x1ce, 0x1eefa, 9, 0x1ef48, 0x1f056, 0x1ef40, 126,
        0x1f052});
    assert(!detached.accepted
        && !ordered.checkpoint().eon_handler_registered
        && ordered.checkpoint().state
            == DeuterosAmigaInputDeviceEonState::awaiting_add_handler);

    bool unsupported_profile_rejected = false;
    profile.callback_address = 0x1f058;
    try {
        (void)DeuterosAmigaInputDeviceEonCompatibilityService(9, profile);
    } catch (const std::invalid_argument&) {
        unsupported_profile_rejected = true;
    }
    assert(unsupported_profile_rejected);
    return 0;
}
