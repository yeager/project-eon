#include "engine/millennium_dos_title_library_read_eon_compatibility.hpp"

#include "data/sha256.hpp"

#include <algorithm>
#include <array>
#include <string_view>
#include <utility>

namespace eon {
namespace {

constexpr std::string_view title_sha =
    "3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6";
constexpr std::string_view library_sha =
    "6bc6484fbea66a8e4eaf61b53d7eeab62a358b2c76a40897cca9f80c861b7678";
constexpr std::string_view loader_sha =
    "63d5b5a645879a0a79ed0a7c880051e98ddf62b91f07616c0a72d035ee9581cf";
constexpr std::string_view io_helpers_sha =
    "d74f413ecf61f099d786f957f3f7a17e0044a78027bac844912b087e33d27b27";
constexpr std::string_view palette_setup_sha =
    "ae8442b1bbef14712cd11183209f523f1d37b861d0d01ee2c60df7eabfbbef86";
constexpr std::string_view palette_return_sha =
    "82a8f977cb2d26c2699e362afb25e7472edc50abc5359152327a765d54322215";
constexpr std::string_view mode_one_complete_span_sha =
    "06323277c5dc901ffa5fa711f7e85ba1f4b27c71552f84440c5f4ba1f285b91e";
constexpr std::string_view non_mode_one_return_sha =
    "66c5cf6c6a51f92ec93650c960546e562bd382e96d85f93ab15df8b5a82982b0";
constexpr std::string_view palette_bytes_sha =
    "b6dd34314102e429fdd98390b1fda27d3ea94d16bfcefa2983e3e319a2a20eae";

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

std::uint16_t read_word(const std::span<const std::uint8_t> bytes,
    const std::size_t offset) {
    return static_cast<std::uint16_t>(bytes[offset]
        | (static_cast<std::uint16_t>(bytes[offset + 1U]) << 8U));
}

} // namespace

MillenniumDosTitleLibraryReadEonResult
MillenniumDosTitleLibraryReadEonCompatibilityService::execute(
    const std::span<const std::uint8_t> exact_title_bytes,
    const std::span<const std::uint8_t> exact_title_library_bytes,
    const MillenniumDosTitleFileEonCheckpoint& file_chain,
    MillenniumDosCompatibilityRunner& runner) const {
    MillenniumDosTitleLibraryReadEonResult result;
    auto& out = result.checkpoint;
    const auto fail = [&](const char* message) {
        result.error = message;
        return result;
    };

    const auto arena = runner.title_paragraph_arena_checkpoint();
    const auto* library_allocation = find_allocation(arena,
        file_chain.title_library_segment);
    const auto same_arena = arena.generation == file_chain.generation
        && file_chain.title_arena_after.generation == arena.generation
        && file_chain.title_arena_after.allocations.size() == arena.allocations.size()
        && file_chain.title_arena_after.next_segment == arena.next_segment;
    const bool title_admitted = exact_title_bytes.size() == 7022
        && to_hex(sha256(exact_title_bytes)) == title_sha;
    const bool library_admitted = exact_title_library_bytes.size() == 18907
        && to_hex(sha256(exact_title_library_bytes)) == library_sha;
    const bool read_loop_admitted = title_admitted
        && hash_span(exact_title_bytes,0x0d5f,268,loader_sha)
        && hash_span(exact_title_bytes,0x0436,109,io_helpers_sha);
    const bool mode_one_admitted = read_loop_admitted
        && hash_span(exact_title_bytes,0x0e6b,115,palette_setup_sha)
        && hash_span(exact_title_bytes,0x0ec8,22,palette_return_sha)
        && hash_span(exact_title_bytes,0x0e6b,116,mode_one_complete_span_sha);
    const bool other_mode_admitted = read_loop_admitted
        && hash_span(exact_title_bytes,0x0e5d,14,non_mode_one_return_sha);
    const auto expected_mode = file_chain.driver_kind
            == MillenniumDosVideoDriverKind::mcga ? 1U : 4U;
    const bool file_boundary_matches = file_chain.stop
            == MillenniumDosTitleFileEonStop::next_library_read_request
        && file_chain.next_read_boundary
        && file_chain.next_read_boundary->instruction_address == 0x057c
        && file_chain.next_read_boundary->return_address == 0x057e
        && file_chain.next_read_boundary->ax == 0x3f00
        && file_chain.next_read_boundary->bx == file_chain.loader_open_eon_handle
        && file_chain.next_read_boundary->cx == 0x8000
        && file_chain.next_read_boundary->ds == file_chain.title_library_segment
        && file_chain.next_read_boundary->dx == 0
        && file_chain.next_read_boundary->verified_source_size == 18907
        && file_chain.next_read_boundary->source_sha256 == library_sha;
    if (!title_admitted || !library_admitted || !read_loop_admitted
        || !file_boundary_matches || file_chain.generation == 0
        || file_chain.selected_mode != expected_mode
        || (file_chain.selected_mode == 1 && !mode_one_admitted)
        || (file_chain.selected_mode == 4 && !other_mode_admitted)
        || file_chain.title_library_paragraphs != 0x049e
        || file_chain.verified_library_size != exact_title_library_bytes.size()
        || file_chain.completed_call_count != 8
        || !file_chain.input_buffer_owned || !file_chain.eon_handles_only
        || !file_chain.title_library_read_only
        || file_chain.original_dos_observed || file_chain.observer_api_advanced
        || !library_allocation || library_allocation->generation != file_chain.generation
        || library_allocation->paragraph_count != 0x049e
        || !same_arena) {
        return fail("Eon TITLE.LIB reader requires the exact loader, leaf, open handle, and sized owned allocation");
    }

    std::uint16_t entry_count = 0;
    std::uint16_t directory_offset = 0;
    std::uint16_t segment_delta = 0;
    std::uint16_t relocated_directory_offset = 0;
    std::uint16_t relocated_directory_segment = 0;
    std::size_t palette_source = 0;
    if (file_chain.selected_mode == 1) {
        constexpr std::size_t directory = 0x4813;
        if (exact_title_library_bytes[directory] != 6
            || exact_title_library_bytes[directory + 1U] != 0
            || exact_title_library_bytes[directory + 2U] != 0
            || exact_title_library_bytes[directory + 3U] != 0) {
            return fail("Eon mode-one post-load directory pointer is unsupported");
        }
        constexpr std::size_t record = 6;
        const auto palette_delta = read_word(exact_title_library_bytes, record + 0x1aU);
        palette_source = record + palette_delta + 0x1cU;
        if (palette_source != 0x25f9U
            || !hash_span(exact_title_library_bytes,palette_source,0x300,palette_bytes_sha)) {
            return fail("Eon mode-one TITLE.LIB palette source is not the admitted 768-byte range");
        }
    }

    entry_count = read_word(exact_title_library_bytes, 0);
    directory_offset = read_word(exact_title_library_bytes, 2);
    segment_delta = static_cast<std::uint16_t>(
        static_cast<std::uint16_t>(exact_title_library_bytes[4]) << 8U);
    relocated_directory_offset = static_cast<std::uint16_t>(directory_offset & 0x000fU);
    relocated_directory_segment = static_cast<std::uint16_t>(
        file_chain.title_library_segment + segment_delta + (directory_offset >> 4U));

    auto staged_runner = runner;
    out.generation = file_chain.generation;
    out.driver_kind = file_chain.driver_kind;
    out.selected_mode = file_chain.selected_mode;
    out.title_segment = file_chain.title_segment;
    out.title_library_segment = file_chain.title_library_segment;
    out.title_library_paragraphs = file_chain.title_library_paragraphs;
    out.eon_handle = file_chain.loader_open_eon_handle;
    out.source_sha256 = std::string(library_sha);
    out.source_prefix_sha256 = to_hex(sha256(exact_title_library_bytes));
    out.exact_title_loader_hash_admitted = true;
    out.exact_title_library_hash_admitted = true;
    out.exact_title_palette_path_hash_admitted = file_chain.selected_mode == 1;

    constexpr std::array<std::uint16_t,9> segment_add{{
        0,0,0x1000,0x1000,0x2000,0x2000,0x3000,0x3000,0x4000}};
    constexpr std::array<std::uint16_t,9> destination_offset{{
        0,0x8000,0,0x8000,0,0x8000,0,0x8000,0}};
    constexpr std::array<std::uint16_t,9> request_size{{
        0x8000,0x8000,0x8000,0x8000,0x8000,0x8000,0x8000,0x8000,0xa000}};
    const auto capacity = static_cast<std::uint32_t>(file_chain.title_library_paragraphs) * 16U;
    std::uint32_t source_cursor = 0;
    bool destinations_bounded = true;
    for (std::size_t index = 0; index < request_size.size(); ++index) {
        const auto destination_segment = static_cast<std::uint16_t>(
            file_chain.title_library_segment + segment_add[index]);
        const auto request = request_size[index];
        const auto returned = static_cast<std::uint16_t>(std::min<std::uint32_t>(
            request, static_cast<std::uint32_t>(exact_title_library_bytes.size())
                - source_cursor));
        const auto displacement = static_cast<std::uint32_t>(
            destination_segment - file_chain.title_library_segment) * 16U
            + destination_offset[index];
        if (returned > request || source_cursor + returned > exact_title_library_bytes.size()
            || (returned != 0 && (displacement > capacity
                || returned > capacity - displacement))) {
            destinations_bounded = false;
            return fail("Eon TITLE.LIB read would exceed its exact source or allocated destination");
        }
        const auto ax = static_cast<std::uint16_t>(0x3f00);
        staged_runner.record_automatic_operation();
        out.calls[out.completed_call_count++] = {
            0x057c,0x057e,ax,file_chain.loader_open_eon_handle,request,
            destination_offset[index],destination_segment,0,
            returned,file_chain.loader_open_eon_handle,request,
            destination_offset[index],0x0202,false,false};
        for (std::uint32_t byte = 0; byte < returned; ++byte) {
            out.memory_writes.push_back({file_chain.title_library_segment,
                static_cast<std::uint16_t>(displacement + byte),
                exact_title_library_bytes[source_cursor + byte],
                MillenniumDosTitleFileEonWriteWidth::byte});
        }
        source_cursor += returned;
        if (returned == 0) ++out.eof_zero_return_count;
    }
    if (out.completed_call_count != 9 || source_cursor != exact_title_library_bytes.size()
        || out.eof_zero_return_count != 8) {
        return fail("Eon TITLE.LIB fixed nine-read loop did not match the admitted leaf length");
    }
    out.source_bytes_returned = source_cursor;
    out.fixed_nine_read_calls_executed = true;
    out.all_read_destinations_bounded = destinations_bounded;

    staged_runner.record_automatic_operation();
    out.calls[out.completed_call_count++] = {
        0x059e,0x05a0,0x3e00,file_chain.loader_open_eon_handle,0,0,
        file_chain.title_segment,0,0,file_chain.loader_open_eon_handle,
        0,0,0x0202,false,true};
    out.close_return_eon_owned = true;

    out.memory_writes.push_back({file_chain.title_segment,0x0e5d,entry_count});
    out.memory_writes.push_back({file_chain.title_segment,0x0e4a,
        relocated_directory_offset});
    out.memory_writes.push_back({file_chain.title_segment,0x0e4c,
        relocated_directory_segment});
    if (file_chain.selected_mode == 1) {
        constexpr std::uint16_t directory_delta = 6;
        out.memory_writes.push_back({file_chain.title_segment,0x0e59,
            directory_delta});
        out.memory_writes.push_back({file_chain.title_segment,0x0e5b,
            file_chain.title_library_segment});
        for (std::size_t index = 0; index < 0x300; ++index) {
            out.memory_writes.push_back({file_chain.title_segment,
                static_cast<std::uint16_t>(0x014cU + index),
                exact_title_library_bytes[palette_source + index],
                MillenniumDosTitleFileEonWriteWidth::byte});
        }
        out.stop = MillenniumDosTitleLibraryReadEonStop::next_palette_bios_request;
        out.next_boundary = MillenniumDosTitleLibraryReadEonBoundary{
            0x0fd8,0x0fda,0x10,0x1012,0,0x00ff,0x014c,
            file_chain.title_segment,file_chain.title_segment,0};
    } else {
        out.stop = MillenniumDosTitleLibraryReadEonStop::next_opaque_setup_call;
        out.next_boundary = MillenniumDosTitleLibraryReadEonBoundary{
            0x1bef,0x1bf2,0,0,0,0,0,
            file_chain.title_segment,file_chain.title_segment,0x1aac};
    }
    staged_runner.record_automatic_operation();
    out.runner_last_sequence = staged_runner.next_sequence() - 1U;
    out.title_arena_after = staged_runner.title_paragraph_arena_checkpoint();
    out.original_dos_observed = false;
    out.original_bios_observed = false;
    out.observer_api_advanced = false;
    runner = std::move(staged_runner);
    result.accepted = true;
    return result;
}

} // namespace eon
