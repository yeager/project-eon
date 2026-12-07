#include "engine/deuteros_amiga_exec_compatibility_service.hpp"
#include "engine/deuteros_amiga_title_exec_boundary_session.hpp"

#include <cassert>
#include <stdexcept>
#include <type_traits>

int main() {
    using namespace eon;
    static_assert(!std::is_same_v<DeuterosAmigaExecCompatibilityContext,
        DeuterosAmigaObservedExecReturn>);
    assert(DeuterosAmigaExecCompatibilityService::kickstart_rom_sha256
        == "ee05862d8102a08436ac4056da7d549db31625c7d47b24dfb7b3c9a5c113ca53");
    assert(DeuterosAmigaExecCompatibilityService::super_state_body_sha256
        == "93ac3f036396eaaa80b4d09dcc025e345990d46a0b79cb058c222e7546e30094");
    assert(DeuterosAmigaExecCompatibilityService::user_state_body_sha256
        == "20e1d0a1403bb3b7cb0bbd9ef1bcc87a47d1d2907de17bd765d5e2c3ccc8e8e8");

    DeuterosAmigaExecCompatibilityService service({
        1, 0, 0x00040b62, std::nullopt, 0x00040b62, 0x12345678, 0x0010});
    const auto super = service.execute_super_state({
        1, 0x4045a, -0x96, 0x4045e, 0});
    assert(super.accepted && super.error.empty()
        && super.operation == DeuterosAmigaExecCompatibilityOperation::super_state
        && super.provenance
            == DeuterosAmigaExecCompatibilityProvenance::eon_native_kickstart_13_subset
        && super.context.last_sequence == 1
        && super.context.sr == 0x2010
        && !super.context.d0
        && super.context.usp == 0x00040b62
        && super.context.isp == 0x00040b62
        && super.context.active_a7 == 0x00040b62);

    const auto before_rejection = service.context();
    const auto wrong_vector = service.execute_user_state({
        2, 0x40468, -0x96, 0x4046c, 0x0007fff0});
    assert(!wrong_vector.accepted && !wrong_vector.error.empty()
        && service.context().last_sequence == before_rejection.last_sequence
        && service.context().sr == before_rejection.sr
        && service.context().isp == before_rejection.isp);

    const auto user = service.execute_user_state({
        2, 0x40468, -0x9c, 0x4046c, 0x0007fff0});
    assert(user.accepted && user.error.empty()
        && user.operation == DeuterosAmigaExecCompatibilityOperation::user_state
        && user.context.last_sequence == 2
        && user.context.sr == 0x0010
        && user.context.d0 && *user.context.d0 == 0x0007fff0
        && user.context.usp == 0x00040b62
        && user.context.isp == 0x0007fff0
        && user.context.active_a7 == 0x00040b62);

    const auto after_user = service.context();
    assert(!service.execute_super_state({
        2, 0x4045a, -0x96, 0x4045e, 0}).accepted);
    assert(service.context().last_sequence == after_user.last_sequence
        && service.context().sr == after_user.sr
        && service.context().isp == after_user.isp);

    bool invalid_context_rejected = false;
    try {
        (void)DeuterosAmigaExecCompatibilityService(
            {2, 0, 0x00040b62, std::nullopt,
                0x00040b62, 0, 0x2010});
    } catch (const std::invalid_argument&) {
        invalid_context_rejected = true;
    }
    assert(invalid_context_rejected);

    bool out_of_range_stack_rejected = false;
    try {
        (void)DeuterosAmigaExecCompatibilityService(
            {3, 0, 0x01000000, std::nullopt,
                0x01000000, 0, 0x0010});
    } catch (const std::invalid_argument&) {
        out_of_range_stack_rejected = true;
    }
    assert(out_of_range_stack_rejected);
    return 0;
}
