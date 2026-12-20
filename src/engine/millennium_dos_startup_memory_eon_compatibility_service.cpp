#include "engine/millennium_dos_startup_memory_eon_compatibility_service.hpp"

#include "data/sha256.hpp"
#include "engine/millennium_dos_native_process.hpp"

#include <algorithm>

namespace eon {
namespace {

constexpr std::string_view game_sha256 =
    "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57";
constexpr std::string_view callee_span_sha256 =
    "6a25456c84ea3cad4b462045d75a541b48bd1c73bfc7be746506a4ffd4a7e6ee";
constexpr std::string_view helper_span_sha256 =
    "06a31ffeae96544b136159050eabb961328023c749e073cd9e9e0b752a905884";
constexpr std::string_view filename_span_sha256 =
    "91032791cbe9e4cfaa88d2f3d9d4882e58dd66ccfbc8a0c457af21dfcefd63ae";

bool matches(const std::span<const std::uint8_t> bytes, const std::size_t offset,
    const std::size_t length, const std::string_view expected) {
    return offset <= bytes.size() && length <= bytes.size() - offset
        && to_hex(sha256(bytes.subspan(offset, length))) == expected;
}

} // namespace

MillenniumDosStartupMemoryEonResult
MillenniumDosStartupMemoryEonCompatibilityService::execute(
    const std::span<const std::uint8_t> exact_game_bytes,
    const MillenniumDosNativeStartupDosMemoryRequest& request,
    const std::uint16_t process_segment,
    MillenniumDosCompatibilityRunner& runner) const {
    MillenniumDosStartupMemoryEonResult result;
    const auto fail = [&](const char* reason) {
        result.error = reason;
        return result;
    };

    // COM offsets are file offsets + $100. The first callsite prefix is
    // independently admitted by the native process; this validates the
    // precise local successor, generic DOS open helper, and referenced name.
    if (exact_game_bytes.size() != 54'391
        || to_hex(sha256(exact_game_bytes)) != game_sha256
        || !matches(exact_game_bytes, 0xd1fa - 0x100, 54, callee_span_sha256)
        || !matches(exact_game_bytes, 0xd1d1 - 0x100, 5, helper_span_sha256)
        || !matches(exact_game_bytes, 0x100d - 0x100, 12, filename_span_sha256)
        || request.interrupt_instruction_address != 0xd201
        || request.interrupt_number != 0x21 || request.ah != 0x4a
        || request.bx != 0x1000 || request.es != process_segment
        || request.original_dos_return_observed || !request.eon_owned_request
        || process_segment == 0 || runner.code_segment() == 0) {
        return fail("Eon startup memory service is detached from the exact game request");
    }

    const auto arena = runner.title_paragraph_arena_checkpoint();
    const auto process = std::find_if(arena.allocations.begin(), arena.allocations.end(),
        [process_segment](const auto& allocation) {
            return allocation.segment == process_segment
                && allocation.paragraph_count == 0x1000;
        });
    if (arena.generation == 0 || process == arena.allocations.end()
        || process->generation != arena.generation
        || process->provenance != MillenniumDosParagraphProvenance::native_compatibility_arena) {
        return fail("Eon startup memory service requires its owned 2200AD process block");
    }

    auto staged_runner = runner;
    auto& out = result.checkpoint;
    out.generation = arena.generation;
    out.process_segment = process_segment;
    out.executable_sha256 = std::string(game_sha256);
    out.callee_span_sha256 = std::string(callee_span_sha256);
    out.helper_span_sha256 = std::string(helper_span_sha256);
    out.filename_span_sha256 = std::string(filename_span_sha256);
    out.calls.reserve(4);

    const auto resize = staged_runner.resize_title_paragraphs(process_segment, 0x1000);
    if (!resize.accepted)
        return fail("Eon startup resize did not match the owned game process block");
    out.resize_matched_eon_process_block = true;
    out.calls.push_back({0xd201, 0x4a, 0x1000, process_segment,
        0x0001, 0x1000, false, true, std::nullopt});

    // Eon's finite arena cannot satisfy this request. DOS error values are
    // modeled as Eon compatibility results only, never as observed returns.
    const auto oversized = staged_runner.allocate_title_paragraphs(0xfa00);
    if (oversized.allocation)
        return fail("Eon arena unexpectedly admitted the oversized startup block");
    staged_runner.record_automatic_operation();
    out.oversized_error_ax = 0x0008;
    out.oversized_maximum_paragraphs = staged_runner.remaining_title_paragraphs();
    out.oversized_allocation_failed_in_eon_arena = true;
    out.calls.push_back({0xd208, 0x48, 0xfa00, 0,
        out.oversized_error_ax, out.oversized_maximum_paragraphs, true, true, 0x4801});

    // Source moves the error AX into ES and ignores AH=49's error outcome.
    // The failed Eon allocation did not create an owned block at segment 8.
    if (staged_runner.owns_title_paragraph_segment(out.oversized_error_ax))
        return fail("Eon oversized-allocation error unexpectedly names an owned block");
    staged_runner.record_automatic_operation();
    out.invalid_free_error_ax = 0x0009;
    out.invalid_free_failure_ignored = true;
    out.calls.push_back({0xd213, 0x49, out.oversized_maximum_paragraphs,
        out.oversized_error_ax, out.invalid_free_error_ax,
        out.oversized_maximum_paragraphs, true, true, 0x4908});

    const auto small = staged_runner.allocate_title_paragraphs(0x00a6);
    if (!small.allocation)
        return fail("Eon arena cannot satisfy the source's $00a6-paragraph request");
    out.small_allocation = *small.allocation;
    out.calls.push_back({0xd21a, 0x48, 0x00a6, 0, small.allocation->segment,
        0x00a6, false, true, 0x4809});
    out.memory_writes.push_back({process_segment, 0x0114, small.allocation->segment});

    out.next_open.ds = process_segment;
    out.next_open.dx = 0x100d;
    out.next_open.original_dos_return_observed = false;
    out.next_open.file_bytes_read = false;
    out.title_arena_after = staged_runner.title_paragraph_arena_checkpoint();
    runner = std::move(staged_runner);
    result.accepted = true;
    return result;
}

} // namespace eon
