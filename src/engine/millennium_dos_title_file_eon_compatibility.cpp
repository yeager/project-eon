#include "engine/millennium_dos_title_file_eon_compatibility.hpp"

#include "data/sha256.hpp"

#include <algorithm>
#include <string_view>
#include <utility>

namespace eon {
namespace {

constexpr std::string_view title_sha =
    "3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6";
constexpr std::string_view library_sha =
    "6bc6484fbea66a8e4eaf61b53d7eeab62a358b2c76a40897cca9f80c861b7678";
constexpr std::string_view title_library_name_sha =
    "62bfc3e4275f23097edf305a3e1144d3eac79b4a4c75cc35cfbb3eb0b9255aed";
constexpr std::string_view file_helper_sha =
    "4fd3a9694c9ea36d7baf33607ed0b70ac764bb1f27bb6b686c3401bce5ef6b3d";
constexpr std::string_view sized_allocation_prefix_sha =
    "b24d8fd1fa6200c9ea1cf43cfdd413e90089b63d0608efb3866beb8b782b5f3a";
constexpr std::string_view allocation_tail_sha =
    "aa3738ee068dcdc02e63c90b3021d9da8672878ef0bae3af7a6ac35f50a3a578";
constexpr std::string_view caller_to_library_sha =
    "e46d29382663f4876715eaf8aa2808956def21c90460f7b629c2adb213696f7c";
constexpr std::string_view library_loader_sha =
    "63d5b5a645879a0a79ed0a7c880051e98ddf62b91f07616c0a72d035ee9581cf";
constexpr std::string_view dos_io_helpers_sha =
    "d74f413ecf61f099d786f957f3f7a17e0044a78027bac844912b087e33d27b27";

bool hash_span(const std::span<const std::uint8_t> bytes,
    const std::size_t offset, const std::size_t size,
    const std::string_view expected) {
    return offset <= bytes.size() && size <= bytes.size() - offset
        && to_hex(sha256(bytes.subspan(offset, size))) == expected;
}

const MillenniumDosParagraphAllocation* find_allocation(
    const MillenniumDosParagraphArenaCheckpoint& arena,
    const std::uint16_t segment) {
    const auto found = std::ranges::find_if(arena.allocations,
        [segment](const auto& allocation) { return allocation.segment == segment; });
    return found == arena.allocations.end() ? nullptr : &*found;
}

} // namespace

MillenniumDosTitleFileEonResult
MillenniumDosTitleFileEonCompatibilityService::execute(
    const std::span<const std::uint8_t> exact_title_bytes,
    const std::span<const std::uint8_t> exact_title_library_bytes,
    const MillenniumDosTitleMemoryEonCheckpoint& memory_chain,
    const MillenniumDosTitleComCompatibilityCheckpoint& process,
    MillenniumDosCompatibilityRunner& runner) const {
    MillenniumDosTitleFileEonResult result;
    auto& out = result.checkpoint;
    const auto fail = [&](const char* message) {
        result.error = message;
        return result;
    };

    const auto title_segment = process.cs;
    const auto input_segment = memory_chain.second_buffer_segment.value_or(0);
    const auto arena = runner.title_paragraph_arena_checkpoint();
    const auto* process_allocation = find_allocation(arena, title_segment);
    const auto* input_allocation = find_allocation(arena, input_segment);
    const auto name_matches = exact_title_bytes.size() == 7022
        && exact_title_bytes[0x0d4e] == 't' && exact_title_bytes[0x0d4f] == 'i'
        && exact_title_bytes[0x0d50] == 't' && exact_title_bytes[0x0d51] == 'l'
        && exact_title_bytes[0x0d52] == 'e' && exact_title_bytes[0x0d53] == '.'
        && exact_title_bytes[0x0d54] == 'l' && exact_title_bytes[0x0d55] == 'i'
        && exact_title_bytes[0x0d56] == 'b' && exact_title_bytes[0x0d57] == 0;
    const bool title_admitted = exact_title_bytes.size() == 7022
        && to_hex(sha256(exact_title_bytes)) == title_sha;
    const bool library_admitted = exact_title_library_bytes.size() == 18907
        && to_hex(sha256(exact_title_library_bytes)) == library_sha;
    const bool callers_admitted = title_admitted
        && hash_span(exact_title_bytes, 0x0d4e, 10, title_library_name_sha)
        && hash_span(exact_title_bytes, 0x1a1f, 67,
            "62bb857bf927ca3392900f9a8f26b9ab23f0780cd84c0ccf248f084e17c02ba7")
        && hash_span(exact_title_bytes, 0x19f6, 41, file_helper_sha)
        && hash_span(exact_title_bytes, 0x1a62, 6, sized_allocation_prefix_sha)
        && hash_span(exact_title_bytes, 0x1a62, 30, allocation_tail_sha)
        && hash_span(exact_title_bytes, 0x1abb, 52, caller_to_library_sha)
        && hash_span(exact_title_bytes, 0x0d5f, 268, library_loader_sha)
        && hash_span(exact_title_bytes, 0x0436, 109, dos_io_helpers_sha);
    const auto previous_runner_arena = memory_chain.title_arena_after;
    const bool same_arena = arena.generation == memory_chain.generation
        && previous_runner_arena.generation == arena.generation
        && previous_runner_arena.allocations.size() == arena.allocations.size()
        && previous_runner_arena.next_segment == arena.next_segment;
    if (!title_admitted || !library_admitted || !callers_admitted || !name_matches
        || memory_chain.generation == 0
        || memory_chain.stop != MillenniumDosTitleMemoryEonStop::next_file_open_request
        || !memory_chain.next_open_boundary
        || memory_chain.next_open_boundary->instruction_address != 0x1af9
        || memory_chain.next_open_boundary->ax != 0x3d00
        || memory_chain.next_open_boundary->bx != 0x0fa1
        || memory_chain.next_open_boundary->ds != title_segment
        || memory_chain.next_open_boundary->dx != 0x0e4e
        || memory_chain.next_open_boundary->filename_length != 10
        || memory_chain.next_open_boundary->filename_sha256 != title_library_name_sha
        || memory_chain.title_segment != title_segment
        || !memory_chain.second_buffer_segment
        || memory_chain.completed_call_count != 5
        || memory_chain.calls[4].bx != 0x0fa1
        || process.generation != memory_chain.generation || !process.exact_leaf_admitted
        || process.cs == 0 || process.cs != process.ds || process.cs != process.es
        || process.process_allocation.generation != memory_chain.generation
        || !process_allocation || process_allocation->generation != memory_chain.generation
        || process_allocation->paragraph_count != 0x1000
        || !input_allocation || input_allocation->generation != memory_chain.generation
        || input_allocation->paragraph_count != 0x0fa1
        || !same_arena || !runner.owns_title_paragraph_segment(title_segment)
        || !runner.owns_title_paragraph_segment(input_segment)) {
        return fail("Eon TITLE.LIB service requires the exact English caller, source, and allocated input buffer");
    }

    out.generation = memory_chain.generation;
    out.title_segment = title_segment;
    out.driver_kind = memory_chain.driver_kind;
    out.selected_mode = memory_chain.driver_kind
            == MillenniumDosVideoDriverKind::mcga ? 1U : 4U;
    out.input_buffer_segment = input_segment;
    out.input_buffer_paragraphs = 0x0fa1;
    out.verified_library_size = static_cast<std::uint32_t>(exact_title_library_bytes.size());
    out.exact_title_hash_admitted = true;
    out.exact_title_library_hash_admitted = true;
    out.exact_caller_hashes_admitted = true;
    out.exact_title_library_name_admitted = true;
    out.input_buffer_owned = true;

    auto staged_runner = runner;
    constexpr std::uint16_t eon_handle = 1;
    out.first_open_eon_handle = eon_handle;
    out.loader_open_eon_handle = eon_handle;

    // The title helper opens the exact verified leaf and seeks to end. These
    // return values belong to this Eon read-only source service.
    staged_runner.record_automatic_operation();
    out.calls[out.completed_call_count++] = {
        0x1af9,0x1afb,0x3d00,0x0fa1,0,0x0e4e,title_segment,0,
        eon_handle,0,0,0,0x0202,false,false};
    staged_runner.record_automatic_operation();
    out.calls[out.completed_call_count++] = {
        0x1b09,0x1b0b,0x4202,eon_handle,0,0,0,title_segment,
        0x49db,0,0,0,0x0202,false,false};
    staged_runner.record_automatic_operation();
    out.calls[out.completed_call_count++] = {
        0x1b12,0x1b14,0x3e00,eon_handle,0,0,0,title_segment,
        0,0,0,0,0x0202,false,true};

    const auto rounded = static_cast<std::uint16_t>(
        static_cast<std::uint16_t>(exact_title_library_bytes.size()) + 0x000fU);
    const auto paragraphs = static_cast<std::uint16_t>(rounded >> 4U);
    if (paragraphs != 0x049eU)
        return fail("Eon TITLE.LIB paragraph arithmetic did not match the admitted leaf length");
    out.rounded_library_size = rounded;
    out.requested_library_paragraphs = paragraphs;

    const auto large_allocation = staged_runner.allocate_title_paragraphs(paragraphs);
    if (!large_allocation.allocation) {
        staged_runner.record_automatic_operation();
        const auto error_ax = static_cast<std::uint16_t>(0x0008);
        out.calls[out.completed_call_count++] = {
            0x1b64,0x1b66,static_cast<std::uint16_t>(0x4800U
                | (paragraphs & 0x00ffU)),paragraphs,0x0004,0,title_segment,0,
            error_ax,staged_runner.remaining_title_paragraphs(),0,0,0x0203,true,false};
        out.memory_writes.push_back({title_segment,0x1a9c,error_ax});
        out.failure_address = 0x1c6a;
        out.stop = MillenniumDosTitleFileEonStop::sized_library_allocation_failure;
        out.runner_last_sequence = staged_runner.next_sequence() - 1U;
        out.title_arena_after = staged_runner.title_paragraph_arena_checkpoint();
        out.original_dos_observed = false;
        out.observer_api_advanced = false;
        runner = std::move(staged_runner);
        result.accepted = true;
        return result;
    }
    out.title_library_segment = large_allocation.allocation->segment;
    out.title_library_paragraphs = paragraphs;
    out.calls[out.completed_call_count++] = {
        0x1b64,0x1b66,static_cast<std::uint16_t>(0x4800U
            | (paragraphs & 0x00ffU)),paragraphs,0x0004,0,title_segment,0,
        out.title_library_segment,paragraphs,0,0,0x0202,false,false};
    out.memory_writes.push_back({title_segment,0x0e48,out.title_library_segment});

    const auto one_paragraph = staged_runner.allocate_title_paragraphs(1);
    std::uint16_t one_ax = 0;
    std::uint16_t one_bx = 1;
    bool one_carry = false;
    if (one_paragraph.allocation) {
        one_ax = one_paragraph.allocation->segment;
    } else {
        staged_runner.record_automatic_operation();
        one_ax = 0x0008;
        one_bx = staged_runner.remaining_title_paragraphs();
        one_carry = true;
    }
    out.calls[out.completed_call_count++] = {
        0x1b74,0x1b76,static_cast<std::uint16_t>(0x4800U
            | (out.title_library_segment & 0x00ffU)),1,0x0004,0,title_segment,0,
        one_ax,one_bx,0,0,static_cast<std::uint16_t>(one_carry ? 0x0203 : 0x0202),
        one_carry,true};
    out.memory_writes.push_back({title_segment,0x1a9e,one_ax});
    out.memory_writes.push_back({title_segment,0x1a9c,one_ax});

    const auto scratch = staged_runner.allocate_title_paragraphs(0xfa00);
    if (scratch.allocation)
        return fail("Eon DOS arena unexpectedly satisfied the hash-bound oversized scratch request");
    staged_runner.record_automatic_operation();
    const auto max_block = staged_runner.remaining_title_paragraphs();
    constexpr std::uint16_t out_of_memory_ax = 0x0008;
    out.calls[out.completed_call_count++] = {
        0x1bca,0x1bcc,static_cast<std::uint16_t>(0x4800U | (one_ax & 0x00ffU)),
        0xfa00,0x0004,0,title_segment,0,
        out_of_memory_ax,max_block,0,0,0x0203,true,true};
    out.memory_writes.push_back({title_segment,0x1aa4,max_block});
    staged_runner.record_automatic_operation();
    out.calls[out.completed_call_count++] = {
        0x1bd5,0x1bd7,0x4908,max_block,0,0,0,out_of_memory_ax,
        0x0009,max_block,0,0,0x0203,true,true};

    staged_runner.record_automatic_operation();
    out.calls[out.completed_call_count++] = {
        0x0549,0x054b,0x3d02,0,0,0x0e4e,title_segment,0,
        eon_handle,0,0,0,0x0202,false,false};
    out.memory_writes.push_back({title_segment,0x19c6,eon_handle});
    out.next_read_boundary = MillenniumDosTitleFileEonReadBoundary{
        0x057c,0x057e,0x3f00,eon_handle,0x8000,
        out.title_library_segment,0,0, out.verified_library_size,
        std::string(library_sha)};
    out.runner_last_sequence = staged_runner.next_sequence() - 1U;
    out.title_arena_after = staged_runner.title_paragraph_arena_checkpoint();
    out.original_dos_observed = false;
    out.observer_api_advanced = false;
    runner = std::move(staged_runner);
    result.accepted = true;
    return result;
}

} // namespace eon
