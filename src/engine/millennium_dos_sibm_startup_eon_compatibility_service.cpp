#include "engine/millennium_dos_sibm_startup_eon_compatibility_service.hpp"

#include "data/sha256.hpp"

#include <algorithm>
#include <array>
#include <string_view>
#include <utility>

namespace eon {
namespace {

constexpr std::string_view game_sha256 =
    "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57";
constexpr std::string_view driver_sha256 =
    "f3224caa43c1149907f852fa98816ed68c489b70f1ba795592d684d4e51f31b1";
constexpr std::string_view function_zero_sha256 =
    "fa8089e4e17500d3b1ee5b66b882fcd1437f10772ec80fc992fe59e1f82147bf";
constexpr std::string_view speaker_reset_sha256 =
    "d21f5933a6d4c78d72fe1218d756c370f1a7b0504fa14759777631c33b527e10";
constexpr std::string_view vector_install_sha256 =
    "4fd2fb8ee42b5990f90a0d449db7486bfdb01270e499d490b2ce9ccd2e3f456d";
constexpr std::string_view function_c_sha256 =
    "af3ef2f085bffc200b4e411f94523e3d3e5d2f9bb05f9217cafb85facd6f55f3";
constexpr std::string_view function_b_sha256 =
    "e7059c363caa3ed2746199de05a525037daa6fd63dcd69f92cd017bb45e70047";
constexpr std::string_view caller_sha256 =
    "740350da62a5ab1b8d22db32c907d89449e81964dcc1ba55cd585f0455fe391a";
constexpr std::string_view first_filename_table_sha256 =
    "b741567f5563ed48fd2050146acad4018020b122da50537493bbc2b896ad06ed";

[[nodiscard]] bool has_hash(const std::span<const std::uint8_t> bytes,
    const std::size_t offset, const std::size_t count,
    const std::string_view expected) {
    return offset <= bytes.size() && count <= bytes.size() - offset
        && to_hex(sha256(bytes.subspan(offset, count))) == expected;
}

[[nodiscard]] std::uint16_t read_word(const std::span<const std::uint8_t> bytes,
    const std::size_t offset) {
    if (offset > bytes.size() || 2U > bytes.size() - offset)
        return 0;
    return static_cast<std::uint16_t>(bytes[offset]
        | static_cast<std::uint16_t>(bytes[offset + 1U]) << 8U);
}

void write_byte(MillenniumDosSibmStartupEonCheckpoint& checkpoint,
    const std::uint16_t segment, const std::uint16_t offset,
    const std::uint8_t value) {
    checkpoint.memory_writes.push_back({segment, offset, value});
}

void write_word(MillenniumDosSibmStartupEonCheckpoint& checkpoint,
    const std::uint16_t segment, const std::uint16_t offset,
    const std::uint16_t value) {
    write_byte(checkpoint, segment, offset, static_cast<std::uint8_t>(value));
    write_byte(checkpoint, segment, static_cast<std::uint16_t>(offset + 1U),
        static_cast<std::uint8_t>(value >> 8U));
}

} // namespace

MillenniumDosSibmStartupEonResult
MillenniumDosSibmStartupEonCompatibilityService::execute(
    const std::span<const std::uint8_t> exact_game_executable,
    const std::span<const std::uint8_t> exact_sibm_driver,
    const std::uint64_t generation, const std::uint16_t game_segment,
    const std::uint16_t driver_segment,
    const MillenniumDosStartupInt95RequestProfile& first_request,
    const std::uint8_t prior_pc_speaker_port_61,
    const std::uint16_t eon_prior_int08_offset,
    const std::uint16_t eon_prior_int08_segment,
    MillenniumDosCompatibilityRunner& runner, const NativeRuntimeMemory* owned_memory) const {
    MillenniumDosSibmStartupEonResult result;
    auto& out = result.checkpoint;
    const auto fail = [&](const char* message) {
        result.error = message;
        return result;
    };

    constexpr std::array<std::uint8_t, 9> first_voice_name{
        'S','F','X','1','.','V','O','C',0};
    if (generation == 0 || game_segment == 0 || driver_segment == 0
        || runner.generation() != generation
        || runner.paragraph_arena_checkpoint().generation != generation
        || exact_game_executable.size() != 54'391
        || to_hex(sha256(exact_game_executable)) != game_sha256
        || exact_sibm_driver.size() != 2'871
        || to_hex(sha256(exact_sibm_driver)) != driver_sha256
        || !has_hash(exact_game_executable, 0xcf9f, 0x28, caller_sha256)
        || !has_hash(exact_game_executable, 0xcf5c, 0x1c,
            first_filename_table_sha256)
        || !has_hash(exact_sibm_driver, 0x04a8, 0x20, function_zero_sha256)
        || !has_hash(exact_sibm_driver, 0x01f6, 0x0d, speaker_reset_sha256)
        || !has_hash(exact_sibm_driver, 0x0221, 0x2a, vector_install_sha256)
        || !has_hash(exact_sibm_driver, 0x0a27, 0x76, function_c_sha256)
        || !has_hash(exact_sibm_driver, 0x09e7, 0x40, function_b_sha256)
        || read_word(exact_sibm_driver, 0x0020) != 0x04a8
        || read_word(exact_sibm_driver, 0x0036) != 0x09e7
        || read_word(exact_sibm_driver, 0x0038) != 0x0a27
        || exact_game_executable[0xcedd] != first_voice_name[0]
        || !std::equal(first_voice_name.begin(), first_voice_name.end(),
            exact_game_executable.begin() + 0xcedd)
        || first_request.executable_sha256 != game_sha256
        || (first_request.selector_value != 0x04 && first_request.selector_value != 0x01)
        || first_request.first_request_call_address != 0xd099
        || first_request.interrupt_instruction_address != 0xcf98
        || first_request.interrupt_number != 0x95
        || first_request.ax_at_interrupt != 0
        || first_request.stack_words_after_wrapper_return_ip
            != std::array<std::uint16_t, 4>{{0, 0x0220, 7, 1}}
        || exact_sibm_driver[0x00cd] != 0
        || exact_sibm_driver[0x00b1] != 0) {
        return fail("SIBM startup requires the exact English caller, first driver state, and loaded ABI");
    }

    if (owned_memory) {
        out.owned_irq0_initial_state = capture_millennium_dos_sibm_irq0_initial_state(
            *owned_memory, driver_segment, exact_sibm_driver);
        if (!out.owned_irq0_initial_state)
            return fail("SIBM startup requires owned IRQ0 initialization and driver code bytes");
    }
    auto staged_runner = runner;
    out.generation = generation;
    out.driver_segment = driver_segment;
    out.game_executable_sha256 = std::string(game_sha256);
    out.driver_sha256 = std::string(driver_sha256);
    out.function_zero_sha256 = std::string(function_zero_sha256);
    out.function_c_sha256 = std::string(function_c_sha256);
    out.caller_sha256 = std::string(caller_sha256);
    out.first_filename_table_sha256 = std::string(first_filename_table_sha256);
    out.function_zero_first_call = true;
    out.function_zero_return_ax = 0;
    out.function_c_return_ax = 0;
    out.pc_speaker_port_61_after_reset = static_cast<std::uint8_t>(
        prior_pc_speaker_port_61 & 0xfcU);
    out.pc_speaker_reset_eon_owned = true;
    out.eon_prior_int08_offset = eon_prior_int08_offset;
    out.eon_prior_int08_segment = eon_prior_int08_segment;
    out.installed_int08_segment = driver_segment;
    out.int08_prior_vector_eon_owned = true;
    out.int08_vector_installed_eon_owned = true;

    // Function zero's AX=$35/AH=$25 exchange is represented by an explicit
    // Eon IVT policy. This is the current Eon-owned vector when present, or
    // the Eon null-vector default; it is never labelled an observed DOS value.
    write_byte(out, driver_segment, 0x00cd, 1);
    write_byte(out, driver_segment, 0x00b1, 0x10);
    write_word(out, driver_segment, 0x0180, eon_prior_int08_offset);
    write_word(out, driver_segment, 0x0182, eon_prior_int08_segment);
    write_word(out, 0, 0x0020, out.installed_int08_offset);
    write_word(out, 0, 0x0022, driver_segment);

    // Function C passes byte sizes 15, 60, 60, and 60 to the driver's
    // paragraph helper. DOS results are replaced by the generation-local
    // arena's explicitly Eon-owned segment keys.
    constexpr std::array<std::uint16_t, 4> requested_paragraphs{{1, 4, 4, 4}};
    std::array<MillenniumDosParagraphAllocation, 4> allocations{};
    for (std::size_t index = 0; index < requested_paragraphs.size(); ++index) {
        const auto allocated = staged_runner.allocate_paragraphs(
            requested_paragraphs[index]);
        if (!allocated.allocation)
            return fail("Eon SIBM function-C paragraph arena could not satisfy its exact requests");
        allocations[index] = *allocated.allocation;
        out.allocations.push_back(*allocated.allocation);
    }

    constexpr std::array<std::uint16_t, 4> pointer_offsets{{
        0x0072, 0x0076, 0x007a, 0x007e}};
    for (std::size_t index = 0; index < allocations.size(); ++index) {
        write_word(out, driver_segment, pointer_offsets[index], 0);
        write_word(out, driver_segment,
            static_cast<std::uint16_t>(pointer_offsets[index] + 2U),
            allocations[index].segment);
    }
    write_byte(out, driver_segment, 0x0071, 1);
    for (std::uint16_t offset = 0; offset < 15; ++offset)
        write_byte(out, allocations[0].segment, offset, 0);

    out.next_function_b_request.game_segment = game_segment;
    out.next_function_b_request.stack_words = {
        0x000b, 0xcfdd, game_segment, 0x0001};
    result.accepted = true;
    runner = std::move(staged_runner);
    return result;
}

} // namespace eon
