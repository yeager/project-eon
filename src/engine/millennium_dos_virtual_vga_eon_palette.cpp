#include "engine/millennium_dos_virtual_vga_eon_palette.hpp"

#include "data/millennium_dos_video_driver.hpp"
#include "data/sha256.hpp"

#include <algorithm>
#include <array>
#include <cstddef>

namespace eon {
namespace {

constexpr std::string_view title_sha =
    "3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6";
constexpr std::string_view palette_sha =
    "9d1fdeadf710e7f0a6736f172415e15d7db87480588ec771327f30128afb43e9";
constexpr std::string_view allocation_path_sha =
    "62bb857bf927ca3392900f9a8f26b9ab23f0780cd84c0ccf248f084e17c02ba7";
constexpr std::string_view mode_one_loop_tail_sha =
    "aadfaf1699f751e5de79efcc064c37fedc7db9b0481e152777ba1435cc5b606e";
constexpr std::string_view mode_one_caller_tail_sha =
    "ecdc5c4190c6e33928dc5cea98f891731bf3cd941b969f93e17f095ed7418f40";
constexpr std::string_view main_call_sha =
    "076161dddab78341dd9a014e90cff175b9f76ea5d0184ec2f6c244f09f659bc6";

bool span_has_hash(const std::span<const std::uint8_t> bytes,
    const std::size_t offset, const std::size_t length,
    const std::string_view expected) {
    return offset <= bytes.size() && length <= bytes.size() - offset
        && to_hex(sha256(bytes.subspan(offset, length))) == expected;
}

} // namespace

MillenniumDosVirtualVgaEonPaletteResult
MillenniumDosVirtualVgaEonPaletteService::execute(
    const std::span<const std::uint8_t> exact_driver_bytes,
    const std::span<const std::uint8_t> exact_title_bytes,
    const std::span<const std::uint8_t> loaded_palette_bytes,
    const MillenniumDosVideoDriverEonCheckpoint& driver,
    const MillenniumDosVideoFunctionZeroEonCheckpoint& function_zero,
    const MillenniumDosVideoFunctionFourEonCheckpoint& function_four) const {
    MillenniumDosVirtualVgaEonPaletteResult result;
    auto& out = result.checkpoint;
    const auto fail = [&](const char* message) {
        result.error = message;
        return result;
    };

    out.generation = function_four.generation;
    out.provenance = function_four.provenance;
    out.driver_kind = function_four.driver_kind;
    out.driver_segment = function_four.driver_segment;
    out.title_segment = function_four.title_segment;
    if (out.generation == 0 || out.driver_segment == 0 || out.title_segment == 0
        || !driver.exact_leaf_hash_admitted || !driver.driver_bytes_loaded
        || !driver.eon_owned_vector_installed || driver.load_segment != out.driver_segment
        || driver.driver_kind != out.driver_kind || driver.provenance != out.provenance
        || function_zero.generation != out.generation
        || function_zero.driver_segment != out.driver_segment
        || function_zero.driver_kind != out.driver_kind
        || function_zero.provenance != out.provenance
        || function_zero.outcome != MillenniumDosVideoFunctionZeroEonOutcome::mode_match
        || function_zero.original_bios_observed
        || !function_four.exact_title_hash_admitted
        || !function_four.exact_driver_hash_admitted
        || !function_four.selected_caller_admitted
        || !function_four.driver_bytes_match_loaded_state
        || function_four.original_bios_observed || function_four.observer_api_advanced
        || function_four.driver_segment != driver.load_segment
        || function_four.wrapper_return_address != 0x1ad1
        || function_four.function_address
            != (out.driver_kind == MillenniumDosVideoDriverKind::mcga ? 0x0815 : 0x0c17)
        || !function_four.first_int10
        || function_four.first_int10->instruction_address != 0x046d
        || function_four.first_int10->interrupt_number != 0x10
        || function_four.first_int10->ah != 0x10
        || function_four.first_int10->al != 0x10
        || function_four.first_int10->bx != 0
        || function_four.first_int10->ds != out.title_segment
        || function_four.first_int10->es != out.title_segment
        || exact_title_bytes.size() != 7022
        || to_hex(sha256(exact_title_bytes)) != title_sha
        || loaded_palette_bytes.size() != 48
        || loaded_palette_bytes.size() != 0x30
        || to_hex(sha256(loaded_palette_bytes)) != palette_sha
        || !std::equal(loaded_palette_bytes.begin(), loaded_palette_bytes.end(),
            exact_title_bytes.begin() + 0x4c)
        || !span_has_hash(exact_title_bytes, 0x4c, 48, palette_sha)
        || !span_has_hash(exact_title_bytes, 0x1a1f, 67, allocation_path_sha)
        || !span_has_hash(exact_title_bytes, 0x036f, 8, mode_one_loop_tail_sha)
        || !span_has_hash(exact_title_bytes, 0x19d4, 6, mode_one_caller_tail_sha)
        || !span_has_hash(exact_title_bytes, 0x1ab5, 6, main_call_sha)) {
        return fail("Eon VGA palette requires the exact prepared function-$0004 request and title");
    }

    MillenniumDosVideoDriverProfile profile;
    try {
        profile = parse_millennium_dos_video_driver(exact_driver_bytes, out.driver_kind);
    } catch (const std::exception&) {
        return fail("Eon VGA palette driver image is not hash-admitted");
    }
    if (driver.admitted_byte_count != exact_driver_bytes.size()
        || profile.function_four_address != function_four.function_address
        || function_four.input_record_byte != 0 || function_four.state_after != 0
        || function_four.driver_return_ax != 0
        || function_four.state_address != profile.function_four_state_address
        || function_four.first_int10->cx != 0
        || function_four.first_int10->si != 0x014f
        || function_four.first_int10->dh != std::optional<std::uint8_t>{loaded_palette_bytes[0]}) {
        return fail("Eon VGA palette caller registers do not match the first RGB triplet");
    }

    // The full media identity and bounded loop/tail hashes bind these bytes to
    // the 16 local requests. Each update is explicitly Eon palette state;
    // no original BIOS return or renderer mutation is modeled.
    for (std::size_t index = 0; index < out.palette.size(); ++index) {
        const auto source = index * 3U;
        const MillenniumDosVirtualVgaEonRgb6 color{
            loaded_palette_bytes[source], loaded_palette_bytes[source + 1U],
            loaded_palette_bytes[source + 2U]};
        if (color.red > 63U || color.green > 63U || color.blue > 63U)
            return fail("Eon VGA palette contains a component outside the RGB6 range");
        out.palette[index] = color;
        out.writes[index] = {0x046d,
            static_cast<std::uint16_t>(0x014cU + source),
            static_cast<std::uint8_t>(index), color};
        ++out.request_count;
    }

    out.title_sha256 = std::string(title_sha);
    out.palette_sha256 = std::string(palette_sha);
    out.remaining_loop_iterations_executed = 15;
    out.eon_palette_updated = true;
    // The original local tail repeats CS:$0107 := 1 before calling $1b1f.
    out.memory_effects.push_back({out.title_segment, 0x0107, 0x01});
    out.next_dos_boundary = MillenniumDosVirtualVgaEonDosBoundary{
        0x1b26, 0x1b28, 0x21, 0x4a, 0x01, 0x1000, out.title_segment, false};
    out.sdl_renderer_applied = false;
    out.original_bios_observed = false;
    out.observer_api_advanced = false;
    result.accepted = true;
    return result;
}

} // namespace eon
