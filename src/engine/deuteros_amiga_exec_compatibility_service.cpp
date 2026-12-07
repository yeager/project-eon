#include "engine/deuteros_amiga_exec_compatibility_service.hpp"

#include <stdexcept>
#include <utility>

namespace eon {
namespace {
constexpr std::uint16_t supervisor_bit = 0x2000U;
constexpr std::uint32_t user_state_supervisor_stack = 0x0007fff0U;
constexpr std::uint32_t amiga_24_bit_address_limit = 0x01000000U;

bool valid_stack_pointer(const std::uint32_t value) {
    return value != 0 && value < amiga_24_bit_address_limit && (value & 1U) == 0;
}
}

DeuterosAmigaExecCompatibilityService::DeuterosAmigaExecCompatibilityService(
    DeuterosAmigaExecCompatibilityContext eon_context)
    : context_(eon_context) {
    if (context_.generation == 0 || context_.last_sequence != 0
        || (context_.sr & supervisor_bit) != 0
        || !valid_stack_pointer(context_.usp)
        || (context_.isp && !valid_stack_pointer(*context_.isp))
        || context_.active_a7 != context_.usp) {
        throw std::invalid_argument(
            "Invalid Eon-owned Deuteros Exec compatibility process context");
    }
}

DeuterosAmigaExecCompatibilityResult
DeuterosAmigaExecCompatibilityService::reject(
    const DeuterosAmigaExecCompatibilityOperation operation,
    std::string message) const {
    return {false, std::move(message), operation,
        DeuterosAmigaExecCompatibilityProvenance::eon_native_kickstart_13_subset,
        context_};
}

DeuterosAmigaExecCompatibilityResult
DeuterosAmigaExecCompatibilityService::execute_super_state(
    const DeuterosAmigaExecCompatibilityCall& call) {
    constexpr auto operation = DeuterosAmigaExecCompatibilityOperation::super_state;
    if (call.sequence == 0 || call.sequence <= context_.last_sequence
        || call.call_address != 0x4045a
        || call.vector != -0x96 || call.return_address != 0x4045e
        || (context_.sr & supervisor_bit) != 0
        || !valid_stack_pointer(context_.usp)) {
        return reject(operation, "Detached Deuteros Kickstart 1.3 SuperState call");
    }

    // The pinned ROM routes through Supervisor. For this title's user-mode
    // route, its callback sets S and moves USP to A7 before returning.
    // In supervisor mode A7 aliases ISP, so the resulting ISP/A7 both equal
    // the unchanged user stack value. The ROM also computes D0 from its stack
    // path; that value depends on callback state not modeled by this subset,
    // so leave it explicitly unknown until the title's literal D0 load.
    auto next = context_;
    next.last_sequence = call.sequence;
    next.sr = static_cast<std::uint16_t>(next.sr | supervisor_bit);
    next.isp = next.usp;
    next.active_a7 = next.usp;
    next.d0.reset();
    context_ = next;
    return {true, {}, operation,
        DeuterosAmigaExecCompatibilityProvenance::eon_native_kickstart_13_subset,
        context_};
}

DeuterosAmigaExecCompatibilityResult
DeuterosAmigaExecCompatibilityService::execute_user_state(
    const DeuterosAmigaExecCompatibilityCall& call) {
    constexpr auto operation = DeuterosAmigaExecCompatibilityOperation::user_state;
    if (call.sequence == 0 || call.sequence <= context_.last_sequence
        || call.call_address != 0x40468
        || call.vector != -0x9c || call.return_address != 0x4046c
        || (context_.sr & supervisor_bit) == 0
        || call.d0 != user_state_supervisor_stack
        || !valid_stack_pointer(context_.active_a7)) {
        return reject(operation, "Detached Deuteros Kickstart 1.3 UserState call");
    }

    // The title loads D0=$7fff0 immediately before this call. The pinned ROM
    // callback saves the current supervisor A7 into USP, loads D0 into A7,
    // then restores user SR. Thus ISP becomes the supplied stack value while
    // the returned user A7 remains the saved USP.
    auto next = context_;
    next.last_sequence = call.sequence;
    next.usp = next.active_a7;
    next.isp = call.d0;
    next.sr = static_cast<std::uint16_t>(next.sr & ~supervisor_bit);
    next.active_a7 = next.usp;
    next.d0 = call.d0;
    context_ = next;
    return {true, {}, operation,
        DeuterosAmigaExecCompatibilityProvenance::eon_native_kickstart_13_subset,
        context_};
}

} // namespace eon
