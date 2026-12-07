#include "data/deuteros_amiga_title_stage.hpp"

#include "data/sha256.hpp"

#include <stdexcept>
#include <string_view>

namespace eon {

DeuterosAmigaTitleZeroResponseLoopStep
evaluate_deuteros_amiga_title_zero_response_loop_step(
    const std::span<const std::uint8_t> original_stage_bytes,
    const std::uint32_t stage_destination,
    const std::uint32_t call_address,
    const std::uint16_t state_word,
    const std::uint8_t helper_response_low_byte) {
    constexpr std::uint32_t first_call = 0x40638;
    constexpr std::uint32_t repeat_call = 0x40662;
    constexpr std::uint32_t outer_return = 0x40574;
    constexpr std::uint32_t state_address = 0x1bf36;
    constexpr std::uint32_t custom_color_address = 0xdff180;
    constexpr std::string_view stage_hash =
        "48d65260e9b5f5cbf8d8b3675a178c81b8764810b61a6a2539a56dcb40a8de03";
    constexpr std::string_view gate_hash =
        "68ccbd8edf32800e43fe55c47356e162896b8500b01d2e9fd461191ba1760736";
    constexpr std::string_view caller_hash =
        "b47192ea229873ef1ae47f841d044393bfd3e7e1a7fc0ca92308a555c2eb84d0";
    constexpr std::string_view initial_state_hash =
        "96a296d224f285c67bee93c30f8a309157f0daa35dc5b87e410b78630a09cfc7";
    if (stage_destination != 0x13000 || original_stage_bytes.size() != 0x6ca00
        || to_hex(sha256(original_stage_bytes)) != stage_hash
        || first_call < stage_destination || repeat_call < stage_destination
        || state_address < stage_destination) {
        throw std::runtime_error("Unsupported Deuteros title response-loop stage identity");
    }
    const auto gate_offset = static_cast<std::size_t>(0x405c6 - stage_destination);
    const auto caller_offset = static_cast<std::size_t>(first_call - stage_destination);
    const auto state_offset = static_cast<std::size_t>(state_address - stage_destination);
    if (gate_offset > original_stage_bytes.size()
        || 10U > original_stage_bytes.size() - gate_offset
        || caller_offset > original_stage_bytes.size()
        || 60U > original_stage_bytes.size() - caller_offset
        || state_offset > original_stage_bytes.size()
        || 2U > original_stage_bytes.size() - state_offset
        || to_hex(sha256(original_stage_bytes.subspan(gate_offset, 10))) != gate_hash
        || to_hex(sha256(original_stage_bytes.subspan(caller_offset, 60))) != caller_hash
        || to_hex(sha256(original_stage_bytes.subspan(state_offset, 2))) != initial_state_hash
        || original_stage_bytes[state_offset] != 0
        || original_stage_bytes[state_offset + 1U] != 0) {
        throw std::runtime_error("Deuteros title response-loop caller or state bytes changed");
    }

    DeuterosAmigaTitleZeroResponseLoopStep result;
    result.call_address = call_address;
    result.return_address = call_address + 6U;
    result.response_low_byte = helper_response_low_byte;
    result.state_word_before = state_word;
    result.state_word_after = state_word;
    if (call_address == first_call && state_word == 0) {
        if (helper_response_low_byte == 0x43) {
            result.state_word_after = static_cast<std::uint16_t>(state_word ^ 0x0101U);
            result.state_word_write = std::pair{state_address, result.state_word_after};
            result.next_address = repeat_call;
        } else {
            result.next_address = outer_return;
            result.stopped_at_external_boundary = true;
        }
    } else if (call_address == repeat_call && state_word == 0x0101) {
        if (helper_response_low_byte == 0x43) {
            result.next_address = outer_return;
            result.stopped_at_external_boundary = true;
        } else {
            result.custom_register_write = std::pair{custom_color_address, 0x0f00};
            result.next_address = repeat_call;
        }
    } else {
        throw std::runtime_error("Deuteros title response does not match the admitted caller state");
    }
    return result;
}

} // namespace eon
