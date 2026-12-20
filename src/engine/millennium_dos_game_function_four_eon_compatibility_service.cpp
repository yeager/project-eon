#include "engine/millennium_dos_game_function_four_eon_compatibility_service.hpp"

#include "data/millennium_dos_game_flow.hpp"
#include "data/millennium_dos_video_driver.hpp"
#include "data/sha256.hpp"

namespace eon {

MillenniumDosGameFunctionFourEonResult
MillenniumDosGameFunctionFourEonCompatibilityService::execute(
    const std::span<const std::uint8_t> exact_game_bytes,
    const std::span<const std::uint8_t> exact_driver_bytes,
    const MillenniumDosVideoDriverEonCheckpoint& driver,
    const std::uint64_t generation, const std::uint16_t game_segment,
    const std::uint16_t call_address, const std::uint16_t first_private_return_ax,
    const std::uint8_t loaded_record_byte, const std::uint8_t loaded_driver_state_byte) {
    MillenniumDosGameFunctionFourEonResult result;
    auto& out = result.checkpoint;
    const auto fail = [&result](const char* reason) {
        result.error = reason;
        return result;
    };
    try {
        const auto callees = parse_millennium_dos_english_game_startup_callees(
            exact_game_bytes);
        const auto flow = parse_millennium_dos_game_flow(exact_game_bytes);
        const auto prefix = evaluate_millennium_dos_english_startup_prefix(
            exact_game_bytes, first_private_return_ax);
        const auto profile = parse_millennium_dos_video_driver(
            exact_driver_bytes, driver.driver_kind);
        out.generation = generation;
        out.driver_kind = driver.driver_kind;
        out.game_segment = game_segment;
        out.driver_segment = driver.load_segment;
        out.first_private_return_ax = first_private_return_ax;
        out.caller_entry = prefix.selected_entry_address;
        out.private_call_address = call_address;
        out.function_address = profile.function_four_address;
        out.state_address = profile.function_four_state_address;
        out.record_byte = loaded_record_byte;
        out.state_before = loaded_driver_state_byte;
        out.exact_game_hash_admitted = callees.executable_sha256
            == "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57";
        out.exact_driver_hash_admitted = driver.exact_leaf_hash_admitted
            && driver.driver_bytes_loaded && driver.eon_owned_vector_installed
            && driver.load_segment != 0;
        out.caller_bytes_admitted = prefix.outcome
                == MillenniumDosEnglishStartupPrefixOutcome::selected_private_interrupt_boundary
            && prefix.selected_private_call_address == call_address
            && prefix.selected_entry_address == out.caller_entry
            && call_address == (out.caller_entry == callees.equal_entry_address
                ? callees.equal_private_call_address : callees.other_private_call_address)
            && prefix.private_interrupt == 0x91
            && prefix.boundary_address == 0x0129
            && flow.startup_mode_byte_address == 0xda05;
        if (generation == 0 || game_segment == 0 || driver.load_segment == 0
            || !out.exact_game_hash_admitted || !out.exact_driver_hash_admitted
            || !out.caller_bytes_admitted || (call_address != 0xd1a9
                && call_address != 0xd1bd)
            || callees.equal_private_function != 0x0004
            || callees.other_private_function != 0x0004
            || callees.equal_private_record_address != 0xd19f
            || callees.other_private_record_address != 0xd19f
            || callees.equal_private_target_address != 0x0124
            || callees.other_private_target_address != 0x0124
            || profile.function_four_address != (driver.driver_kind
                == MillenniumDosVideoDriverKind::ega640 ? 0x0c17 : 0x0815)
            || profile.function_four_state_address != (driver.driver_kind
                == MillenniumDosVideoDriverKind::ega640 ? 0x008d : 0x00af)) {
            return fail("Millennium game function-$0004 call is detached from its exact caller or driver");
        }

        const auto request_bits = static_cast<std::uint8_t>(loaded_record_byte
            & profile.function_four_input_mask);
        out.state_after = driver.driver_kind == MillenniumDosVideoDriverKind::mcga
            ? request_bits : static_cast<std::uint8_t>(request_bits << 3U);
        // The admitted function-$0004 leaf returns the transformed state in
        // AL; AH remains the caller's zero high byte from AX=$0004.
        const auto returned_al = driver.driver_kind == MillenniumDosVideoDriverKind::mcga
            ? loaded_driver_state_byte
            : static_cast<std::uint8_t>(loaded_driver_state_byte >> 3U);
        out.return_ax = returned_al;
        out.next_call_address = call_address == callees.equal_private_call_address
            ? callees.equal_followup_call_address : callees.other_followup_call_address;
        out.next_call_target = call_address == callees.equal_private_call_address
            ? callees.equal_followup_target_address : callees.other_followup_target_address;
        out.loaded_record_and_state_used = true;
        result.accepted = true;
        return result;
    } catch (const std::exception&) {
        return fail("Millennium game function-$0004 source or caller path is not admitted");
    }
}

} // namespace eon
