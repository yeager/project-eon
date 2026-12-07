#include "engine/millennium_dos_video_function_four_eon_compatibility.hpp"

#include "data/millennium_dos_video_driver.hpp"
#include "data/sha256.hpp"

#include <cstddef>
#include <string_view>

namespace eon {
namespace {

constexpr std::string_view title_sha =
    "3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6";
constexpr std::size_t title_selected_caller_size = 17;
constexpr std::string_view title_selected_caller_sha =
    "8017beb49c361801edd0d7d68e8e7ca77975261a7839928f380a56919972ec3d";
constexpr std::size_t title_mcga_to_int10_size = 35;
constexpr std::string_view title_mcga_to_int10_sha =
    "1c2afa83de99564ceb8e9168f7d6fa586ef7ba21ec2b7d1bdaad9291ec3efc0a";
constexpr std::size_t ega_function_four_size = 17;
constexpr std::string_view ega_function_four_sha =
    "3a3e253f24e1c61228b34c57a25d22892dfc62e204a041d8085bc92026ff9c49";
constexpr std::size_t mcga_function_four_size = 11;
constexpr std::string_view mcga_function_four_sha =
    "7fbb6ca31a1a08015162f5cb6278b0feb2be77e40c98b685d7fbeeb09aaaf842";

bool matches(const std::span<const std::uint8_t> bytes, const std::size_t offset,
    const std::size_t expected_size, const std::string_view expected_sha) {
    return offset <= bytes.size() && expected_size <= bytes.size() - offset
        && to_hex(sha256(bytes.subspan(offset, expected_size))) == expected_sha;
}

} // namespace

MillenniumDosVideoFunctionFourEonResult
MillenniumDosVideoFunctionFourEonCompatibilityService::execute(
    const std::span<const std::uint8_t> exact_driver_bytes,
    const std::span<const std::uint8_t> exact_title_bytes,
    const MillenniumDosVideoDriverEonCheckpoint& driver,
    const MillenniumDosVideoFunctionZeroEonCheckpoint& function_zero,
    const MillenniumDosVirtualVgaEonCheckpoint& virtual_vga,
    const std::uint16_t title_segment,
    const std::uint8_t loaded_record_byte,
    const std::uint8_t loaded_driver_state_byte) const {
    MillenniumDosVideoFunctionFourEonResult result;
    auto& out = result.checkpoint;
    const auto fail = [&](const char* message) {
        result.error = message;
        return result;
    };

    out.generation = virtual_vga.generation;
    out.provenance = driver.provenance;
    out.driver_kind = driver.driver_kind;
    out.driver_segment = driver.load_segment;
    out.title_segment = title_segment;
    out.exact_title_hash_admitted = exact_title_bytes.size() == 7022
        && to_hex(sha256(exact_title_bytes)) == title_sha;
    out.exact_driver_hash_admitted = driver.exact_leaf_hash_admitted;
    if (out.generation == 0 || !out.exact_title_hash_admitted
        || !out.exact_driver_hash_admitted || title_segment == 0
        || !driver.driver_bytes_loaded || !driver.eon_owned_vector_installed
        || driver.vector_segment != driver.load_segment
        || driver.admitted_byte_count != exact_driver_bytes.size()
        || function_zero.generation != out.generation
        || function_zero.driver_segment != driver.load_segment
        || function_zero.driver_kind != driver.driver_kind
        || function_zero.provenance != driver.provenance
        || function_zero.outcome != MillenniumDosVideoFunctionZeroEonOutcome::mode_match
        || function_zero.original_bios_observed
        || !virtual_vga.function_zero_complete || virtual_vga.original_bios_observed
        || virtual_vga.sdl_renderer_attached || !virtual_vga.private_int91_return) {
        return fail("Eon function-$0004 requires the matching admitted title and function-zero result");
    }

    const auto& prior_return = *virtual_vga.private_int91_return;
    const bool mcga = driver.driver_kind == MillenniumDosVideoDriverKind::mcga;
    const auto expected_title_callee = std::uint16_t{0x1ac6};
    const auto expected_return = std::uint16_t{0x1ad1};
    const auto expected_function = static_cast<std::uint16_t>(mcga ? 0x0815 : 0x0c17);
    const auto expected_state = static_cast<std::uint16_t>(mcga ? 0x00af : 0x008d);
    const auto expected_return_ax = mcga ? std::uint16_t{0x0101} : std::uint16_t{0x0401};
    const auto expected_leaf_size = mcga ? mcga_function_four_size : ega_function_four_size;
    const auto expected_leaf_sha = mcga ? mcga_function_four_sha : ega_function_four_sha;
    const auto profile = parse_millennium_dos_video_driver(exact_driver_bytes,
        driver.driver_kind);
    const std::size_t title_caller_file_offset = 0x19c6;
    if (prior_return.provenance
            != MillenniumDosPrivateInt91EonProvenance::eon_virtual_vga_count_one_path
        || prior_return.generation != out.generation
        || prior_return.original_bios_observed || prior_return.observer_api_advanced
        || prior_return.driver_return_ax != expected_return_ax
        || prior_return.selected_mode_callee != expected_title_callee
        || prior_return.next_interrupt_address != 0x0127
        || prior_return.next_request_ax != 0x0004
        || prior_return.next_request_bx != 0x1ac5
        || prior_return.next_request_flags != 0x0246
        || prior_return.next_wrapper_return_address != expected_return
        || profile.function_four_address != expected_function
        || profile.function_four_state_address != expected_state
        || !matches(exact_title_bytes, title_caller_file_offset,
            title_selected_caller_size, title_selected_caller_sha)
        || !matches(exact_driver_bytes, expected_function,
            expected_leaf_size, expected_leaf_sha)
        || loaded_record_byte != exact_title_bytes[0x19c5]
        || loaded_driver_state_byte != exact_driver_bytes[expected_state]
        || loaded_record_byte != 0) {
        return fail("Eon function-$0004 request is detached from the selected exact title/driver path");
    }

    out.selected_caller_admitted = true;
    out.driver_bytes_match_loaded_state = true;
    out.interrupt_address = prior_return.next_interrupt_address;
    out.request_ax = prior_return.next_request_ax;
    out.request_bx = prior_return.next_request_bx;
    out.wrapper_return_address = prior_return.next_wrapper_return_address;
    out.function_address = profile.function_four_address;
    out.input_record_byte = loaded_record_byte;
    out.state_address = profile.function_four_state_address;
    out.state_before = loaded_driver_state_byte;
    const auto request_bits = static_cast<std::uint8_t>(loaded_record_byte
        & profile.function_four_input_mask);
    const auto stored = mcga ? request_bits
        : static_cast<std::uint8_t>(request_bits << 3U);
    out.state_after = stored;
    out.driver_return_ax = mcga ? loaded_driver_state_byte
        : static_cast<std::uint8_t>(loaded_driver_state_byte >> 3U);
    out.memory_effects.push_back({driver.load_segment, profile.function_four_state_address,
        stored});

    // Both admitted function-zero returns compare AL with one, so both modes
    // select TITLES.EXE:$1ac6. Its hash-bound call at $1ad1 reaches the first
    // external BIOS request at $046d; the alternative $1ada/$0487 palette
    // route is deliberately not selected here.
    if (!matches(exact_title_bytes, 0x034c,
            title_mcga_to_int10_size, title_mcga_to_int10_sha))
        return fail("Eon selected title caller prefix to INT $10h did not match");
    const auto text_data = exact_title_bytes.subspan(0x004c, 3);
    MillenniumDosVideoFunctionFourEonInt10Boundary bios;
    bios.instruction_address = 0x046d;
    bios.ah = 0x10;
    bios.al = 0x10;
    bios.bx = 0;
    bios.cx = static_cast<std::uint16_t>(
        (static_cast<std::uint16_t>(text_data[1]) << 8U) | text_data[2]);
    bios.ds = title_segment;
    bios.es = title_segment;
    bios.si = 0x014f;
    bios.dh = text_data[0];
    out.first_int10 = bios;
    out.memory_effects.push_back({title_segment, 0x0107, 0x01});
    out.original_bios_observed = false;
    out.observer_api_advanced = false;
    result.accepted = true;
    return result;
}

} // namespace eon
