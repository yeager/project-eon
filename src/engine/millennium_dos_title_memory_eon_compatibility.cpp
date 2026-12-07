#include "engine/millennium_dos_title_memory_eon_compatibility.hpp"

#include "data/sha256.hpp"

#include <algorithm>
#include <string_view>
#include <utility>

namespace eon {
namespace {

constexpr std::string_view title_sha =
    "3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6";
constexpr std::string_view allocation_path_sha =
    "62bb857bf927ca3392900f9a8f26b9ab23f0780cd84c0ccf248f084e17c02ba7";
constexpr std::string_view library_name_sha =
    "62bfc3e4275f23097edf305a3e1144d3eac79b4a4c75cc35cfbb3eb0b9255aed";

bool hash_span(const std::span<const std::uint8_t> bytes, const std::size_t offset,
    const std::size_t size, const std::string_view expected) {
    return offset <= bytes.size() && size <= bytes.size() - offset
        && to_hex(sha256(bytes.subspan(offset, size))) == expected;
}

} // namespace

MillenniumDosTitleMemoryEonResult
MillenniumDosTitleMemoryEonCompatibilityService::execute(
    const std::span<const std::uint8_t> exact_title_bytes,
    const MillenniumDosVirtualVgaEonPaletteCheckpoint& palette,
    const MillenniumDosTitleComCompatibilityCheckpoint& process,
    MillenniumDosCompatibilityRunner& runner) const {
    MillenniumDosTitleMemoryEonResult result;
    auto& out = result.checkpoint;
    const auto fail = [&](const char* message) {
        result.error = message;
        return result;
    };

    const auto title_segment = process.cs;
    const auto runner_arena = runner.title_paragraph_arena_checkpoint();
    const auto process_allocation = std::find_if(runner_arena.allocations.begin(),
        runner_arena.allocations.end(), [&](const auto& allocation) {
            return allocation.segment == title_segment;
        });
    if (exact_title_bytes.size() != 7022 || to_hex(sha256(exact_title_bytes)) != title_sha
        || !hash_span(exact_title_bytes, 0x1a1f, 67, allocation_path_sha)
        || !hash_span(exact_title_bytes, 0x0d4e, 10, library_name_sha)
        || palette.generation == 0 || !palette.eon_palette_updated
        || palette.request_count != 16 || palette.remaining_loop_iterations_executed != 15
        || palette.original_bios_observed || palette.observer_api_advanced
        || !palette.next_dos_boundary
        || palette.next_dos_boundary->instruction_address != 0x1b26
        || palette.next_dos_boundary->interrupt_number != 0x21
        || palette.next_dos_boundary->ah != 0x4a
        || palette.next_dos_boundary->bx != 0x1000
        || palette.next_dos_boundary->es != title_segment
        || process.generation != palette.generation || !process.exact_leaf_admitted
        || process.cs == 0 || process.cs != process.ds || process.cs != process.es
        || process.process_allocation.generation != palette.generation
        || process.process_allocation.segment != title_segment
        || process.process_allocation.paragraph_count != 0x1000
        || process_allocation == runner_arena.allocations.end()
        || process_allocation->generation != palette.generation
        || process_allocation->paragraph_count != 0x1000
        || runner_arena.generation != palette.generation) {
        return fail("Eon DOS memory service requires the exact prepared title and arena process");
    }

    auto staged_runner = runner;
    out.generation = palette.generation;
    out.driver_kind = palette.driver_kind;
    out.title_segment = title_segment;
    out.process_paragraphs = process.process_allocation.paragraph_count;

    // INT $21/AH=$4a is modeled only for the existing Eon COM allocation.
    // The title asks for the same $1000-paragraph extent already reserved.
    const auto resize = staged_runner.resize_title_paragraphs(title_segment, 0x1000);
    if (resize.accepted) {
        out.resize_matched_eon_process_block = true;
        out.calls[out.completed_call_count++] = {
            0x1b26,0x1b28,0x21,0x4a,0x01,0x1000,title_segment,
            0x0001,0x1000,0x0202,false,true,false};
    } else {
        out.calls[out.completed_call_count++] = {
            0x1b26,0x1b28,0x21,0x4a,0x01,0x1000,title_segment,
            0x0009,resize.maximum_paragraphs,0x0203,true,true,false};
    }

    // The next exact request is $fa00 paragraphs. Eon's owned arena is
    // intentionally finite, so this request can only produce an Eon-specific
    // insufficient-memory result and maximum-block count.
    const auto oversized = staged_runner.allocate_title_paragraphs(0xfa00);
    std::uint16_t oversized_ax = 0;
    std::uint16_t max_block = 0;
    bool oversized_carry = false;
    if (oversized.allocation) {
        oversized_ax = oversized.allocation->segment;
    } else {
        staged_runner.record_automatic_operation();
        oversized_ax = 0x0008;
        max_block = staged_runner.remaining_title_paragraphs();
        oversized_carry = true;
        out.oversized_allocation_failed_in_eon_arena = true;
    }
    const auto oversized_request_ax = static_cast<std::uint16_t>(0x4800U
        | (out.calls[0].result_ax & 0x00ffU));
    out.calls[out.completed_call_count++] = {
        0x1b2d,0x1b2f,0x21,0x48,
        static_cast<std::uint8_t>(oversized_request_ax & 0xffU),0xfa00,0,
        oversized_ax,static_cast<std::uint16_t>(
            oversized_carry ? max_block : 0x00faU),
        static_cast<std::uint16_t>(oversized_carry ? 0x0203 : 0x0202),
        oversized_carry,true,false};
    out.oversized_allocation_maximum = static_cast<std::uint16_t>(
        oversized_carry ? max_block : 0U);
    out.memory_writes.push_back({title_segment,0x1aa2,
        static_cast<std::uint16_t>(oversized_carry ? max_block : 0x00faU)});

    // The exact caller copies AX to ES and issues AH=$49. The oversized
    // request's Eon error value is not a segment owned by this arena, so the
    // Eon free fails; the recovered caller ignores this carry/result.
    const auto returned_segment = oversized_ax;
    const bool segment_is_owned = staged_runner.owns_title_paragraph_segment(returned_segment);
    if (segment_is_owned)
        return fail("Unexpected arena-owned segment returned by oversized Eon allocation");
    staged_runner.record_automatic_operation();
    constexpr std::uint16_t free_result_ax = 0x0009; // Eon invalid-block result.
    const auto free_request_ax = static_cast<std::uint16_t>(0x4900U
        | (oversized_ax & 0x00ffU));
    out.calls[out.completed_call_count++] = {
        0x1b38,0x1b3a,0x21,0x49,
        static_cast<std::uint8_t>(free_request_ax & 0xffU),max_block,returned_segment,
        free_result_ax,max_block,0x0203,true,true,true};
    out.invalid_free_failure_ignored = true;

    const auto allocate_buffer = [&](const std::uint16_t instruction,
        const std::uint16_t return_address, const std::uint16_t requested,
        const std::uint16_t request_ax) {
        const auto allocation = staged_runner.allocate_title_paragraphs(requested);
        std::uint16_t ax = 0;
        std::uint16_t bx = requested;
        bool carry = false;
        if (allocation.allocation) {
            ax = allocation.allocation->segment;
        } else {
            staged_runner.record_automatic_operation();
            ax = 0x0008;
            bx = staged_runner.remaining_title_paragraphs();
            carry = true;
        }
        out.calls[out.completed_call_count++] = {
            instruction,return_address,0x21,0x48,
            static_cast<std::uint8_t>(request_ax & 0xffU),requested,0,
            ax,bx,static_cast<std::uint16_t>(carry ? 0x0203 : 0x0202),
            carry,true,false};
        return std::pair{ax,carry};
    };

    const auto first_ax = static_cast<std::uint16_t>(0x4800U
        | (free_result_ax & 0x00ffU));
    const auto [first_segment_or_error, first_carry] = allocate_buffer(
        0x1b3f,0x1b41,0x1000,first_ax);
    out.memory_writes.push_back({title_segment,0x010e,first_segment_or_error});
    if (first_carry) {
        out.memory_writes.push_back({title_segment,0x1a9c,first_segment_or_error});
        out.failure_address = 0x1c6a;
        out.stop = MillenniumDosTitleMemoryEonStop::first_buffer_allocation_failure;
    } else {
        out.first_buffer_segment = first_segment_or_error;
        const auto second_ax = static_cast<std::uint16_t>(0x4800U
            | (first_segment_or_error & 0x00ffU));
        const auto [second_segment_or_error, second_carry] = allocate_buffer(
            0x1b4f,0x1b51,0x0fa1,second_ax);
        out.memory_writes.push_back({title_segment,0x0112,second_segment_or_error});
        if (second_carry) {
            out.memory_writes.push_back({title_segment,0x1a9c,second_segment_or_error});
            out.failure_address = 0x1c6a;
            out.stop = MillenniumDosTitleMemoryEonStop::second_buffer_allocation_failure;
        } else {
            out.second_buffer_segment = second_segment_or_error;
            out.stop = MillenniumDosTitleMemoryEonStop::next_file_open_request;
            out.next_open_boundary = MillenniumDosTitleMemoryEonOpenBoundary{
                0x1af9,0x1afb,0x21,0x3d00,0x0fa1,title_segment,0x0e4e,10,
                std::string(library_name_sha)};
        }
    }

    out.runner_last_sequence = staged_runner.next_sequence() - 1U;
    out.title_arena_after = staged_runner.title_paragraph_arena_checkpoint();
    out.original_dos_observed = false;
    out.observer_api_advanced = false;
    runner = std::move(staged_runner);
    result.accepted = true;
    return result;
}

} // namespace eon
