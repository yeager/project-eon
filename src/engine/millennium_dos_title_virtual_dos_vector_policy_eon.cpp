#include "engine/millennium_dos_title_virtual_dos_vector_policy_eon.hpp"

#include "data/sha256.hpp"

#include <algorithm>
#include <string_view>

namespace eon {
namespace {

constexpr std::string_view title_sha =
    "3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6";
constexpr std::string_view handler_sha =
    "d224a2b11c7f7ab9a156c622b00ec0de019dc5b127ea9ab73b868e6ac341d67e";
constexpr std::string_view vector0_return_sha =
    "2b274ecea07db05da2e4f091e648ba5bbec8132d34d60668d47fd57681ae854b";
constexpr std::string_view vector4_request_sha =
    "918d021be641065df0e5519ec984e3d556fb7300e6db321a79cc6b591a54c933";
constexpr std::string_view vector4_return_sha =
    "b78f3be0ba4b6067faaf00309ac1bf821468fae7ef2ec46e43c575de8f95860e";
constexpr std::string_view local_return_sha =
    "f32140aa070695a63e56de66fdcdb32c78b2d378318715dc2d8da83a349f0787";
constexpr std::string_view bios_caller_sha =
    "dde8877e040d76e87057c69f7b6532402cbaf90ba3d34cb440ee4e70e14689b7";

bool hash_span(const std::span<const std::uint8_t> bytes,
    const std::size_t offset, const std::size_t length,
    const std::string_view expected) {
    return offset <= bytes.size() && length <= bytes.size() - offset
        && to_hex(sha256(bytes.subspan(offset, length))) == expected;
}

std::optional<std::uint16_t> read_word(const NativeRuntimeMemory& memory,
    const std::uint16_t segment, const std::uint16_t offset) {
    const auto lo = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
        segment, offset});
    const auto hi = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
        segment, static_cast<std::uint16_t>(offset + 1U)});
    if (!lo && !hi) return std::nullopt;
    if (!lo || !hi) return std::uint16_t{0xffff};
    return static_cast<std::uint16_t>(*lo
        | (static_cast<std::uint16_t>(*hi) << 8U));
}

} // namespace

MillenniumDosTitleVirtualDosVectorPolicyEonResult
MillenniumDosTitleVirtualDosVectorPolicyEonService::execute(
    const std::span<const std::uint8_t> exact_title_bytes,
    const std::span<const std::uint8_t> loaded_handler_bytes,
    const MillenniumDosTitleComCompatibilityCheckpoint& process,
    const MillenniumDosTitleDosVectorZeroEonCheckpoint& prefix,
    const NativeRuntimeMemory& memory) const {
    MillenniumDosTitleVirtualDosVectorPolicyEonResult result;
    auto& out = result.checkpoint;
    const auto fail = [&](const char* message) {
        result.error = message;
        return result;
    };

    const bool title_admitted = exact_title_bytes.size() == 7022
        && to_hex(sha256(exact_title_bytes)) == title_sha
        && process.exact_leaf_admitted && process.generation != 0
        && process.cs != 0;
    const bool callers_admitted = hash_span(exact_title_bytes, 0x0ff6, 18,
            vector0_return_sha)
        && hash_span(exact_title_bytes, 0x1008, 5, vector4_request_sha)
        && hash_span(exact_title_bytes, 0x100d, 18, vector4_return_sha)
        && hash_span(exact_title_bytes, 0x101f, 5, local_return_sha)
        && hash_span(exact_title_bytes, 0x19b3, 16, bios_caller_sha);
    const auto ivt0_offset = read_word(memory, 0, 0);
    const auto ivt0_segment = read_word(memory, 0, 2);
    const auto ivt4_offset = read_word(memory, 0, 0x10);
    const auto ivt4_segment = read_word(memory, 0, 0x12);
    const bool ivt_empty = !ivt0_offset && !ivt0_segment
        && !ivt4_offset && !ivt4_segment;
    const bool prefix_matches = prefix.generation == process.generation
        && prefix.title_segment == process.cs
        && process.state == MillenniumDosTitleComCompatibilityState::title_entry_prefix_executed
        && process.ds == process.cs && process.es == process.cs
        && prefix.next_boundary
        && prefix.next_boundary->instruction_address == 0x10f4
        && prefix.next_boundary->return_address == 0x10f6
        && prefix.next_boundary->interrupt_number == 0x21
        && prefix.next_boundary->ah == 0x35 && prefix.next_boundary->al == 0
        && prefix.next_boundary->ax == 0x3500
        && prefix.next_boundary->ds == process.cs
        && prefix.ds_es_restored_from_cs && prefix.direction_flag_cleared
        && ((prefix.driver_kind == MillenniumDosVideoDriverKind::mcga
                && prefix.selected_mode == 1)
            || (prefix.driver_kind == MillenniumDosVideoDriverKind::ega640
                && prefix.selected_mode == 4))
        && !prefix.dos_vector_result_supplied
        && !prefix.original_dos_observed && !prefix.observer_api_advanced;
    if (!title_admitted || !callers_admitted || !prefix_matches || !ivt_empty
        || loaded_handler_bytes.size() != 8
        || to_hex(sha256(loaded_handler_bytes)) != handler_sha
        || !std::equal(loaded_handler_bytes.begin(), loaded_handler_bytes.end(),
            exact_title_bytes.begin() + 0x1024)) {
        return fail("Eon virtual DOS vector policy requires empty owned IVT cells and the exact loaded title handler/callers");
    }

    out.generation = process.generation;
    out.driver_kind = prefix.driver_kind;
    out.selected_mode = prefix.selected_mode;
    out.title_segment = process.cs;
    out.final_ivt0_segment = process.cs;
    out.final_ivt4_segment = process.cs;
    out.exact_handler_sha256 = std::string(handler_sha);
    out.initial_ivt0_was_empty = true;
    out.initial_ivt4_was_empty = true;
    out.exact_handler_loaded_and_hash_bound = true;
    out.vector0_get_result_eon_owned = true;
    out.vector4_get_result_eon_owned = true;
    out.ah25_preserves_bx_eon_contract = true;
    out.handler_invocations_remain_boundary = true;
    out.preceding_eon_setup_boundaries_superseded = true;

    // The policy seeds only the two exact handlers the title itself installs.
    // Separate phases preserve the original instruction order and ensure the
    // same IVT cells are never duplicated within an atomic effect batch.
    for (const auto vector : {std::uint8_t{0}, std::uint8_t{4}}) {
        const auto ivt_offset = static_cast<std::uint16_t>(vector * 4U);
        out.memory_writes.push_back({
            MillenniumDosTitleVirtualVectorWriteKindEon::default_handler_seed,
            0, ivt_offset, 0x1124});
        out.memory_writes.push_back({
            MillenniumDosTitleVirtualVectorWriteKindEon::default_handler_seed,
            0, static_cast<std::uint16_t>(ivt_offset + 2U), process.cs});
    }

    out.calls[0] = {0x10f4,0x10f6,0x3500,0,process.cs,0,0x1124,process.cs,true,false};
    out.calls[1] = {0x1106,0x1108,0x2500,0,process.cs,0x1124,0x1124,process.cs,true,true};
    out.calls[2] = {0x110b,0x110d,0x3504,4,process.cs,0,0x1124,process.cs,true,false};
    out.calls[3] = {0x111d,0x111f,0x2504,4,process.cs,0x1124,0x1124,process.cs,true,true};
    out.completed_call_count = out.calls.size();

    out.memory_writes.push_back({
        MillenniumDosTitleVirtualVectorWriteKindEon::returned_old_pointer_store,
        process.cs,0x10e4,0x1124});
    out.memory_writes.push_back({
        MillenniumDosTitleVirtualVectorWriteKindEon::returned_old_pointer_store,
        process.cs,0x10e6,process.cs});
    out.memory_writes.push_back({
        MillenniumDosTitleVirtualVectorWriteKindEon::set_vector,
        0,0,0x1124});
    out.memory_writes.push_back({
        MillenniumDosTitleVirtualVectorWriteKindEon::set_vector,
        0,2,process.cs});
    out.memory_writes.push_back({
        MillenniumDosTitleVirtualVectorWriteKindEon::returned_old_pointer_store,
        process.cs,0x10e8,0x1124});
    out.memory_writes.push_back({
        MillenniumDosTitleVirtualVectorWriteKindEon::returned_old_pointer_store,
        process.cs,0x10ea,process.cs});
    out.memory_writes.push_back({
        MillenniumDosTitleVirtualVectorWriteKindEon::set_vector,
        0,0x10,0x1124});
    out.memory_writes.push_back({
        MillenniumDosTitleVirtualVectorWriteKindEon::set_vector,
        0,0x12,process.cs});
    out.vector0_set_applied = true;
    out.vector4_set_applied = true;

    out.next_boundary = MillenniumDosTitleVirtualDosBios15BoundaryEon{};
    out.next_boundary->cs = process.cs;
    out.next_boundary->ds = process.cs;
    out.next_boundary->es = process.cs;
    out.original_dos_observed = false;
    out.observer_api_advanced = false;
    out.bios_result_supplied = false;
    result.accepted = true;
    return result;
}

} // namespace eon
