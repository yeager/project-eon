#include "engine/millennium_dos_title_dos_vector_zero_eon_compatibility.hpp"

#include "data/sha256.hpp"

#include <string_view>

namespace eon {
namespace {

constexpr std::string_view title_sha =
    "3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6";
constexpr std::string_view post_palette_caller_sha =
    "802c3d3da0e9eebe7f5ccfaac938d6c4eba76d4dc6ffb190ef9d719d0a0c4044";
constexpr std::string_view setup_entry_sha =
    "2ae282914321d47977eaac0044e4e15d5f4bbd885be6cfa88530c9ae1db0eb30";
constexpr std::string_view setup_call_sha =
    "a24ba091ed9f92134fd4c8c2f40e7fc1408c26b078d4938081b1b5c89e3953b4";
constexpr std::string_view helper_prefix_sha =
    "d0bf1c73c98319c31b21671ceab22a72f4885aa72968595b794119a8c77f7494";
constexpr std::string_view helper_int_span_sha =
    "a00fdf978777b8b563efc5c4d39f3e3fbafea0ef764f134c6ee308d9927b6e73";

bool hash_span(const std::span<const std::uint8_t> bytes,
    const std::size_t offset, const std::size_t length,
    const std::string_view expected) {
    return offset <= bytes.size() && length <= bytes.size() - offset
        && to_hex(sha256(bytes.subspan(offset, length))) == expected;
}

} // namespace

MillenniumDosTitleDosVectorZeroEonResult
MillenniumDosTitleDosVectorZeroEonCompatibilityService::execute(
    const std::span<const std::uint8_t> exact_title_bytes,
    const MillenniumDosTitleComCompatibilityCheckpoint& process,
    const MillenniumDosTitleLibraryReadEonCheckpoint& library_read,
    const std::optional<MillenniumDosVirtualVgaEonPaletteBlockCheckpoint>&
        palette_block) const {
    MillenniumDosTitleDosVectorZeroEonResult result;
    auto& out = result.checkpoint;
    const auto fail = [&](const char* message) {
        result.error = message;
        return result;
    };

    const bool title_admitted = exact_title_bytes.size() == 7022
        && to_hex(sha256(exact_title_bytes)) == title_sha
        && process.exact_leaf_admitted;
    const bool caller_admitted = hash_span(exact_title_bytes, 0x1aef, 3,
        post_palette_caller_sha);
    const bool entry_admitted = hash_span(exact_title_bytes, 0x19ac, 8,
        setup_entry_sha);
    const bool setup_call_admitted = hash_span(exact_title_bytes, 0x19b0, 3,
        setup_call_sha);
    const bool helper_admitted = hash_span(exact_title_bytes, 0x0fec, 8,
            helper_prefix_sha)
        && hash_span(exact_title_bytes, 0x0fec, 10, helper_int_span_sha);
    const bool base_contract = title_admitted && caller_admitted && entry_admitted
        && setup_call_admitted && helper_admitted
        && process.generation != 0 && process.cs != 0
        && process.provenance
            == MillenniumDosTitleComCompatibilityProvenance::eon_owned_com_process_contract
        && process.state == MillenniumDosTitleComCompatibilityState::title_entry_prefix_executed
        && library_read.generation == process.generation
        && library_read.title_segment == process.cs
        && library_read.completed_call_count == 10
        && library_read.fixed_nine_read_calls_executed
        && library_read.all_read_destinations_bounded
        && !library_read.original_dos_observed
        && !library_read.observer_api_advanced;
    const bool mcga_path = library_read.driver_kind == MillenniumDosVideoDriverKind::mcga
        && library_read.selected_mode == 1 && palette_block
        && palette_block->generation == process.generation
        && palette_block->next_boundary == 0x1bef
        && palette_block->local_return_executed
        && !palette_block->original_bios_observed
        && !palette_block->observer_api_advanced;
    const bool ega_path = library_read.driver_kind == MillenniumDosVideoDriverKind::ega640
        && library_read.selected_mode == 4
        && library_read.stop == MillenniumDosTitleLibraryReadEonStop::next_opaque_setup_call
        && library_read.next_boundary
        && library_read.next_boundary->instruction_address == 0x1bef
        && library_read.next_boundary->call_target == 0x1aac;
    if (!base_contract || (!mcga_path && !ega_path))
        return fail("Eon DOS vector-zero prefix requires the hash-bound MCGA or EGA caller at $1bef");

    out.generation = process.generation;
    out.driver_kind = library_read.driver_kind;
    out.selected_mode = library_read.selected_mode;
    out.title_segment = process.cs;
    out.exact_title_leaf_admitted = true;
    out.caller_return_hash_admitted = true;
    out.setup_entry_hash_admitted = true;
    out.get_vector_helper_hash_admitted = true;
    out.ds_es_restored_from_cs = true;
    out.direction_flag_cleared = true;
    out.local_register_effects = {
        {0x1aad, "DS", process.cs},
        {0x1aaf, "ES", process.cs},
        {0x10f0, "FLAGS.DF", 0},
        {0x10f1, "AX", 0x3500},
    };
    out.next_boundary = MillenniumDosTitleDosVectorZeroEonBoundary{
        0x10f4, 0x10f6, 0x21, 0x35, 0x00, 0x3500, process.cs,
        process.cs, 0x1ab3};
    out.dos_vector_result_supplied = false;
    out.vector_table_mutated = false;
    out.original_dos_observed = false;
    out.observer_api_advanced = false;
    result.accepted = true;
    return result;
}

} // namespace eon
