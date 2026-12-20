#include "engine/deuteros_atari_display_service.hpp"

#include <cassert>

int main() {
    // Synthetic profile fixture for the narrow policy, not a media observation.
    eon::DeuterosAtariState1DisplayServiceBoundary source;
    source.branch_relative_offset = 0x48000;
    source.branch_displacement = 0x09c2;
    source.branch_target_relative_offset = 0x489c6;
    source.branch_sha256 = "6321ea5a7fcf59fb3f07d02b6bd333a62b9c897be5a67b233a83b3c935a38bf6";
    source.service_setup_relative_offset = 0x489c6;
    source.service_setup_byte_count = 18;
    source.service_setup_sha256 = "a07c7766104d5bf581862d24de4e594b60414625824e8360b1677cf92e88c6f3";
    source.first_longword_push_opcode = 0x2f3c;
    source.first_longword_argument = 0xffffffffU;
    source.second_longword_push_opcode = 0x2f17;
    source.selector_push_opcode = 0x3f3c;
    source.xbios_selector = 5;
    source.trap_opcode = 0x4e4e;
    source.stack_cleanup_opcode = 0x4fef;
    source.stack_cleanup_bytes = 12;
    const auto intent = eon::admit_deuteros_atari_display_intent(source, {4, 9, 0}, 4, 8);
    assert(intent && intent->resolution == 0 && intent->preserve_logical_address
        && intent->preserve_physical_address && intent->caller_stack_cleanup_bytes == 12);
    assert(!eon::admit_deuteros_atari_display_intent(source, {3, 9, 0}, 4, 8));
    assert(!eon::admit_deuteros_atari_display_intent(source, {4, 8, 0}, 4, 8));
    assert(!eon::admit_deuteros_atari_display_intent(source, {4, 9, 0xffff}, 4, 8));
    source.service_setup_sha256.clear();
    assert(!eon::admit_deuteros_atari_display_intent(source, {4, 9, 0}, 4, 8));
}
