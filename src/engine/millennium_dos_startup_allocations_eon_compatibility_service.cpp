#include "engine/millennium_dos_startup_allocations_eon_compatibility_service.hpp"

#include "data/sha256.hpp"

#include <algorithm>
#include <array>
#include <initializer_list>

namespace eon {
namespace {

constexpr std::string_view game_sha256 =
    "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57";
constexpr std::string_view gx_sha256 =
    "093f8416de6d23837d2faf82360ef79777c2c2bf146619aafad87626c61ab6fb";
constexpr std::string_view helper_sha256 =
    "41c565c5d5d9ae18b2692a02db5f9fff552fb66b1bb6144404899135f4d85013";
constexpr std::string_view mode_file_sha256 =
    "063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20";
constexpr std::string_view mode_file_loader_sha256 =
    "43602988796d7856f841b6697c09d3f6e34af8a204919a8b5ae841d66bfca467";
constexpr std::string_view startup_span_sha256 =
    "d361a5a813e180f806bbfee814c8812e75ef2e9f106a3da4d93c80e6bfef3e1e";

bool matches(const std::span<const std::uint8_t> bytes, const std::size_t offset,
    const std::size_t length, const std::string_view expected) {
    return offset <= bytes.size() && length <= bytes.size() - offset
        && to_hex(sha256(bytes.subspan(offset, length))) == expected;
}

} // namespace

MillenniumDosStartupAllocationsEonResult
MillenniumDosStartupAllocationsEonCompatibilityService::read_selected_mode_file(
    const std::span<const std::uint8_t> exact_game_bytes,
    const std::span<const std::uint8_t> exact_mode_file_bytes,
    const MillenniumDosStartupAllocationsEonCheckpoint& previous) const {
    MillenniumDosStartupAllocationsEonResult result;
    const auto fail = [&](const char* reason) {
        result.error = reason;
        return result;
    };
    constexpr std::size_t load_bias = 0x100;
    constexpr std::size_t loader_offset = 0x1184 - load_bias;
    constexpr std::size_t loader_length = 32;
    const bool ega = previous.mode_byte_value == 4
        && previous.next_open.filename == "EG6TXT.BIN" && previous.next_open.dx == 0x1149
        && exact_mode_file_bytes.size() == 2040
        && to_hex(sha256(exact_mode_file_bytes)) == mode_file_sha256;
    const bool vga = previous.mode_byte_value == 1
        && previous.next_open.filename == "VGATXT.BIN" && previous.next_open.dx == 0x1131
        && exact_mode_file_bytes.size() == 1024
        && to_hex(sha256(exact_mode_file_bytes))
            == "c31cb760d5f62a21b3baf9c09a6be413514780bd88eeac0273620e81b5d69318";
    if (exact_game_bytes.size() != 54'391
        || to_hex(sha256(exact_game_bytes)) != game_sha256
        || (!ega && !vga)
        || !matches(exact_game_bytes, loader_offset, loader_length, mode_file_loader_sha256)
        || !previous.exact_executable_admitted || !previous.exact_gx_leaf_admitted
        || !previous.mode_byte_eon_owned
        || previous.next_open.instruction_address != 0x054d
        || previous.next_open.request_ax != 0x3d02
        || previous.next_open.ds != previous.process_segment
        || previous.next_open.file_bytes_read
        || previous.original_dos_observed || previous.historical_dos_equivalence_claimed
        || previous.allocations.empty() || previous.allocations.front().paragraph_count != 0x00c0
        || exact_game_bytes[0x011a - load_bias] != 0
        || exact_game_bytes[0x011b - load_bias] != 0) {
        return fail("Eon mode-file read is detached from the hash-locked EG6TXT open path");
    }

    auto& out = result.checkpoint;
    out = previous;
    out.mode_file_destination_segment = previous.allocations.front().segment;
    out.mode_file_eon_handle = 1;
    out.mode_file_bytes_read = static_cast<std::uint32_t>(exact_mode_file_bytes.size());
    out.mode_file_sha256 = to_hex(sha256(exact_mode_file_bytes));
    out.next_local_call_address = 0x1194;
    out.next_local_call_target = 0x0596;
    out.mode_file_payload_copied_to_eon_memory = true;
    out.mode_file_eon_handle_open = true;
    out.next_open.file_bytes_read = false;
    out.original_dos_observed = false;
    out.historical_dos_equivalence_claimed = false;
    result.accepted = true;
    return result;
}

MillenniumDosStartupAllocationsEonResult
MillenniumDosStartupAllocationsEonCompatibilityService::close_selected_mode_file(
    const std::span<const std::uint8_t> exact_game_bytes,
    const MillenniumDosStartupAllocationsEonCheckpoint& previous) const {
    MillenniumDosStartupAllocationsEonResult result;
    const auto fail = [&](const char* reason) {
        result.error = reason;
        return result;
    };
    constexpr std::size_t load_bias = 0x100;
    const auto has_span_hash = [&](const std::uint16_t address, const std::size_t length,
        const std::string_view expected) {
        const auto offset = static_cast<std::size_t>(address) - load_bias;
        return offset <= exact_game_bytes.size()
            && length <= exact_game_bytes.size() - offset
            && to_hex(sha256(exact_game_bytes.subspan(offset, length))) == expected;
    };
    const bool ega = previous.mode_byte_value == 4 && previous.next_open.filename == "EG6TXT.BIN"
        && previous.mode_file_bytes_read == 2040 && previous.mode_file_sha256 == mode_file_sha256;
    const bool vga = previous.mode_byte_value == 1 && previous.next_open.filename == "VGATXT.BIN"
        && previous.mode_file_bytes_read == 1024 && previous.mode_file_sha256
            == "c31cb760d5f62a21b3baf9c09a6be413514780bd88eeac0273620e81b5d69318";
    if (exact_game_bytes.size() != 54'391
        || to_hex(sha256(exact_game_bytes)) != game_sha256
        || !has_span_hash(0x0596, 17, "8712682ec8f2dbf97317a58b797aeddd3e747be914a84836cfb89daa1ac22017")
        || !has_span_hash(0x1194, 15, "267fe9cec714a3ce68b620fadb94804d26408e0c98a4b2087027543ae54f0f7e")
        || !has_span_hash(0x4259, 9, "2da4e50f1aabbd4badaf88a5e463f0695f6bac8dddb8c9d3eb7747c94a3b9683")
        || !previous.exact_executable_admitted || !previous.exact_gx_leaf_admitted
        || !previous.mode_byte_eon_owned || (!ega && !vga)
        || previous.mode_file_destination_segment == 0
        || previous.mode_file_eon_handle != 1 || !previous.mode_file_eon_handle_open
        || previous.mode_file_eon_handle_closed
        || !previous.mode_file_payload_copied_to_eon_memory
        || previous.original_dos_observed || previous.historical_dos_equivalence_claimed) {
        return fail("Eon mode-file close is detached from the exact successful EG6 read path");
    }

    auto& out = result.checkpoint;
    out = previous;
    // This is the Eon read-only backend's handle lifecycle and success policy.
    // It does not report a DOS AX/CF result or claim DOS equivalence.
    out.mode_file_eon_handle_open = false;
    out.mode_file_eon_handle_closed = true;
    out.mode_file_eon_close_succeeded = true;
    out.next_eon_continuation_address = 0x4259;
    out.next_dos_interrupt_address = 0x4260;
    out.next_dos_ax = 0x3593;
    out.next_dos_interrupt_number = 0x21;
    out.original_dos_observed = false;
    out.historical_dos_equivalence_claimed = false;
    result.accepted = true;
    return result;
}

MillenniumDosStartupAllocationsEonResult
MillenniumDosStartupAllocationsEonCompatibilityService::install_mode_file_int93_vector(
    const std::span<const std::uint8_t> exact_game_bytes,
    const MillenniumDosStartupAllocationsEonCheckpoint& previous) const {
    MillenniumDosStartupAllocationsEonResult result;
    const auto fail = [&](const char* reason) {
        result.error = reason;
        return result;
    };
    constexpr std::size_t load_bias = 0x100;
    constexpr std::size_t offset = 0x4259 - load_bias;
    constexpr std::size_t install_size = 31;
    const auto buffer_segment_cell = std::find_if(previous.memory_writes.begin(),
        previous.memory_writes.end(), [&](const auto& write) {
            return write.segment == previous.process_segment && write.offset == 0x011c
                && write.value == previous.mode_file_destination_segment;
        });
    const bool admitted_mode_file =
        (previous.mode_byte_value == 4 && previous.next_open.filename == "EG6TXT.BIN"
            && previous.mode_file_bytes_read == 2040 && previous.mode_file_sha256 == mode_file_sha256)
        || (previous.mode_byte_value == 1 && previous.next_open.filename == "VGATXT.BIN"
            && previous.mode_file_bytes_read == 1024 && previous.mode_file_sha256
                == "c31cb760d5f62a21b3baf9c09a6be413514780bd88eeac0273620e81b5d69318");
    if (exact_game_bytes.size() != 54'391
        || to_hex(sha256(exact_game_bytes)) != game_sha256
        || offset > exact_game_bytes.size()
        || install_size > exact_game_bytes.size() - offset
        || to_hex(sha256(exact_game_bytes.subspan(offset, install_size)))
            != "01b6e0ec85598c5ad91f563f656f589214ae97d004d555967435e76418b49f36"
        || !previous.exact_executable_admitted || !previous.exact_gx_leaf_admitted
        || !previous.mode_byte_eon_owned || !admitted_mode_file
        || !previous.mode_file_payload_copied_to_eon_memory
        || !previous.mode_file_eon_handle_closed
        || !previous.mode_file_eon_close_succeeded
        || previous.mode_file_destination_segment == 0
        || buffer_segment_cell == previous.memory_writes.end()
        || previous.next_dos_interrupt_address != 0x4260
        || previous.next_dos_ax != 0x3593
        || previous.original_dos_observed || previous.historical_dos_equivalence_claimed) {
        return fail("Eon INT 93h installation is detached from the exact loaded EG6TXT path");
    }

    auto& out = result.checkpoint;
    out = previous;
    out.mode_file_int93_vector_installed_by_eon = true;
    out.mode_file_previous_int93_vector_known = false;
    out.mode_file_int93_handler_offset = 0;
    out.mode_file_int93_handler_segment = previous.mode_file_destination_segment;
    out.next_eon_continuation_address = 0x11a3;
    out.next_dos_interrupt_address = 0;
    out.next_dos_ax = 0;
    out.next_dos_interrupt_number = 0;
    out.original_dos_observed = false;
    out.historical_dos_equivalence_claimed = false;
    result.accepted = true;
    return result;
}

MillenniumDosStartupAllocationsEonResult
MillenniumDosStartupAllocationsEonCompatibilityService::decode_startup_tail_mode(
    const std::span<const std::uint8_t> exact_game_bytes,
    const MillenniumDosStartupAllocationsEonCheckpoint& previous,
    const std::uint8_t observed_psp_byte) const {
    MillenniumDosStartupAllocationsEonResult result;
    const auto fail = [&](const char* reason) {
        result.error = reason;
        return result;
    };
    try {
        const auto continuation = parse_millennium_dos_startup_zero_continuation_boundary(
            exact_game_bytes);
        if (exact_game_bytes.size() != 54'391
            || !previous.mode_file_int93_vector_installed_by_eon
            || previous.mode_file_int93_handler_segment == 0
            || (previous.mode_byte_value != 0x04 && previous.mode_byte_value != 0x01)
            || continuation.continuation_entry_address != 0xd2f8
            || continuation.source_byte_address != 0x0082
            || continuation.source_byte_subtract_immediate != 0x30
            || continuation.decoded_byte_storage_address != 0x0122
            || continuation.first_local_call_address != 0xd305
            || continuation.first_local_call_target != 0xd07a
            || continuation.first_external_interrupt_site != 0xd30d
            || continuation.first_external_service != 0x48
            || continuation.allocation_request_paragraphs != 0xfa00
            || observed_psp_byte != static_cast<std::uint8_t>('0' + *previous.mode_byte_value)) {
            return fail("Eon startup tail decode is detached from the exact English EGA PSP");
        }
        auto& out = result.checkpoint;
        out = previous;
        out.startup_tail_mode_decoded_by_eon = true;
        out.startup_tail_psp_byte = observed_psp_byte;
        out.startup_tail_decoded_mode = static_cast<std::uint8_t>(observed_psp_byte - 0x30U);
        out.next_eon_continuation_address = continuation.first_local_call_address;
        out.next_dos_interrupt_address = continuation.first_external_interrupt_site;
        out.next_dos_ax.reset();
        out.next_dos_ah = continuation.first_external_service;
        out.next_dos_al_known = false;
        out.next_dos_interrupt_number = continuation.first_external_interrupt;
        out.original_dos_observed = false;
        out.historical_dos_equivalence_claimed = false;
        result.accepted = true;
        return result;
    } catch (const std::exception&) {
        return fail("Eon startup tail decode lacks its exact hash-bound continuation");
    }
}

MillenniumDosStartupAllocationsEonResult
MillenniumDosStartupAllocationsEonCompatibilityService::execute(
    const std::span<const std::uint8_t> exact_game_bytes,
    const std::span<const std::uint8_t> exact_gx_bytes,
    const std::optional<std::uint8_t> eon_mode_byte,
    const MillenniumDosStartupStaticDataEonCheckpoint& previous,
    MillenniumDosCompatibilityRunner& runner) const {
    MillenniumDosStartupAllocationsEonResult result;
    const auto fail = [&](const char* reason) {
        result.error = reason;
        return result;
    };

    constexpr std::size_t load_bias = 0x100;
    if (exact_game_bytes.size() != 54'391
        || to_hex(sha256(exact_game_bytes)) != game_sha256
        || exact_gx_bytes.size() != 46'634
        || to_hex(sha256(exact_gx_bytes)) != gx_sha256
        || !matches(exact_game_bytes, 0xd1d1 - load_bias, 41, helper_sha256)
        || !matches(exact_game_bytes, 0xd23e - load_bias, 0x72, startup_span_sha256)
        || previous.executable_sha256 != game_sha256
        || previous.source_sha256
            != "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
        || previous.process_segment == 0 || !previous.exact_executable_admitted
        || !previous.exact_data_leaf_admitted || previous.historical_dos_equivalence_claimed
        || previous.source_bytes_copied || previous.dos_read_performed
        || previous.calls.size() != 4
        || !previous.destination_allocation
        || previous.next_dos_request.instruction_address != 0xd23e
        || previous.next_dos_request.ah != 0x48 || previous.next_dos_request.bx != 0x00c0
        || runner.code_segment() == 0 || !eon_mode_byte) {
        return fail("Eon startup allocations are detached from the exact $d23e boundary");
    }

    MillenniumDosGxOverlayLoadEvidence gx_evidence;
    try {
        gx_evidence = parse_millennium_dos_gx_overlay_load_evidence(
            exact_game_bytes, exact_gx_bytes);
    } catch (const std::exception&) {
        return fail("Eon startup allocations lack the hash-locked GX loader path");
    }
    if (gx_evidence.source_name_address != 0x11c2
        || gx_evidence.loader_entry_address != 0x11ce
        || gx_evidence.loader_segment_cell_address != 0x0118
        || gx_evidence.caller_call_address != 0xd335
        || gx_evidence.caller_target != 0x11ce) {
        return fail("Eon startup GX provenance differs from the admitted route");
    }

    MillenniumDosStartupZeroPathBoundary zero_path;
    try {
        zero_path = parse_millennium_dos_startup_zero_path_boundary(exact_game_bytes);
    } catch (const std::exception&) {
        return fail("Eon startup allocations lack the hash-locked selector route");
    }
    if (zero_path.zero_path_entry_address != 0xd2f5
        || zero_path.selector_entry_address != 0x1161
        || zero_path.selector_mode_byte_address != 0xda05
        || zero_path.selector_call_address != 0x117c
        || zero_path.selector_call_target != 0x053a
        || zero_path.first_external_interrupt_site != 0x054d
        || zero_path.first_external_interrupt != 0x21
        || zero_path.first_external_service != 0x3d
        || zero_path.first_external_access_mode != 0x02) {
        return fail("Eon startup selector route differs from the exact DOS open boundary");
    }

    const auto arena = runner.title_paragraph_arena_checkpoint();
    if (arena.generation == 0 || arena.generation != previous.generation
        || arena.next_segment != previous.title_arena_after.next_segment
        || arena.allocations != previous.title_arena_after.allocations
        || previous.title_arena_after.generation != arena.generation
        || !previous.destination_allocation
        || previous.destination_allocation->generation != arena.generation) {
        return fail("Eon startup allocations require the prior owned arena checkpoint");
    }

    auto staged_runner = runner;
    auto& out = result.checkpoint;
    out.generation = arena.generation;
    out.process_segment = previous.process_segment;
    out.gx_source_size = static_cast<std::uint32_t>(exact_gx_bytes.size());
    out.executable_sha256 = std::string(game_sha256);
    out.gx_source_sha256 = std::string(gx_sha256);
    out.helper_sha256 = std::string(helper_sha256);
    out.startup_span_sha256 = std::string(startup_span_sha256);
    out.gx_loader_evidence = gx_evidence;
    out.zero_path_evidence = zero_path;
    out.mode_byte_value = eon_mode_byte;
    out.mode_byte_eon_owned = true;
    out.exact_executable_admitted = true;
    out.exact_gx_leaf_admitted = true;
    out.calls.reserve(10);
    out.memory_writes.reserve(9);
    out.allocations.reserve(7);

    const auto write_segment = [&](const std::uint16_t offset,
        const std::uint16_t value) {
        out.memory_writes.push_back({previous.process_segment, offset, value});
    };
    std::string allocation_failure;
    const auto allocate = [&](const std::uint16_t instruction_address,
        const std::uint16_t request_bx, const std::uint16_t request_ax,
        const std::initializer_list<std::uint16_t> store_offsets) -> bool {
        staged_runner.record_automatic_operation();
        const auto allocation = staged_runner.allocate_title_paragraphs(request_bx);
        if (!allocation.allocation) {
            const auto arena = staged_runner.title_paragraph_arena_checkpoint();
            allocation_failure = " request=" + std::to_string(request_bx)
                + " begin=" + std::to_string(arena.begin_segment)
                + " end=" + std::to_string(arena.end_segment_exclusive)
                + " resident=" + std::to_string(arena.resident_segment) + " blocks=";
            for (const auto& block : arena.allocations)
                allocation_failure += std::to_string(block.segment) + "+"
                    + std::to_string(block.paragraph_count) + ",";
            return false;
        }
        const auto segment = allocation.allocation->segment;
        out.allocations.push_back(*allocation.allocation);
        out.calls.push_back({instruction_address, request_ax, request_bx, 0,
            segment, false});
        for (const auto offset : store_offsets)
            write_segment(offset, segment);
        out.returned_ax = segment;
        return true;
    };

    constexpr std::uint16_t eon_handle = 1;
    const auto first_request_ax = static_cast<std::uint16_t>(0x4800U
        | (previous.calls[3].result_ax & 0x00ffU));
    if (!allocate(0xd23e, 0x00c0, first_request_ax, {0x011c}))
        return fail("Eon arena cannot satisfy the source $d23e allocation");

    staged_runner.record_automatic_operation();
    out.calls.push_back({0xd1d4, 0x3d00, 0x0112, 0x11c2,
        eon_handle, false});
    staged_runner.record_automatic_operation();
    const auto file_size = static_cast<std::uint16_t>(exact_gx_bytes.size());
    out.calls.push_back({0xd1e4, 0x4202, eon_handle, 0,
        file_size, false});
    staged_runner.record_automatic_operation();
    out.calls.push_back({0xd1ed, 0x3e00, eon_handle, 0,
        0, false});
    const auto rounded = static_cast<std::uint16_t>(
        (static_cast<std::uint32_t>(file_size) + 15U) >> 4U);
    if (rounded != 0x0b63)
        return fail("GX paragraph calculation differs from the source helper");
    out.gx_rounded_paragraphs = rounded;

    const auto gx_request_ax = static_cast<std::uint16_t>(0x4800U
        | (rounded & 0x00ffU));
    if (!allocate(0xd24f, rounded, gx_request_ax, {0x0118}))
        return fail("Eon arena cannot allocate the source-sized GX destination");

    auto next_ax = out.returned_ax;
    if (!allocate(0xd25d, 0x1000, static_cast<std::uint16_t>(0x4800U | (next_ax & 0xffU)), {0x010c}))
        return fail("Eon arena cannot satisfy the source $d25d allocation");
    next_ax = out.returned_ax;
    if (!allocate(0xd26d, 0x0fa1, static_cast<std::uint16_t>(0x4800U | (next_ax & 0xffU)), {0x0110}))
        return fail("Eon arena cannot satisfy the source $d26d allocation");
    next_ax = out.returned_ax;
    if (!allocate(0xd27d, 0x0fa1, static_cast<std::uint16_t>(0x4800U | (next_ax & 0xffU)), {0x1044, 0x1048}))
        return fail("Eon arena cannot satisfy the source $d27d allocation");
    next_ax = out.returned_ax;
    if (!allocate(0xd294, 0x1000, static_cast<std::uint16_t>(0x4800U | (next_ax & 0xffU)), {0x105a}))
        {
            result.error = "Eon arena cannot satisfy the source $d294 allocation" + allocation_failure;
            return result;
        }
    next_ax = out.returned_ax;
    if (!allocate(0xd2a4, 0x0001, static_cast<std::uint16_t>(0x4800U | (next_ax & 0xffU)), {0xd12a}))
        return fail("Eon arena cannot satisfy the source $d2a4 allocation");

    write_segment(0xd128, out.returned_ax);
    out.returned_dx = 0;
    const auto selector_value = *eon_mode_byte;
    std::size_t selector_index = 3;
    if (selector_value == zero_path.selector_matching_values[0])
        selector_index = 0;
    else if (selector_value == zero_path.selector_matching_values[1])
        selector_index = 1;
    else if (selector_value == zero_path.selector_matching_values[2])
        selector_index = 2;
    out.selected_name_address = zero_path.selector_name_addresses[selector_index];
    const auto name_offset = static_cast<std::size_t>(out.selected_name_address) - load_bias;
    const auto names_begin = exact_game_bytes.begin()
        + static_cast<std::ptrdiff_t>(name_offset);
    const auto terminator = std::find(names_begin, names_begin + 12, std::uint8_t{0});
    if (terminator == names_begin + 12)
        return fail("Eon startup selector name is not bounded by the admitted name table");
    out.next_open.instruction_address = zero_path.first_external_interrupt_site;
    out.next_open.ds = previous.process_segment;
    out.next_open.dx = out.selected_name_address;
    out.next_open.filename.assign(names_begin, terminator);
    out.next_call_address = zero_path.zero_path_entry_address;
    out.next_call_target = zero_path.selector_entry_address;
    out.title_arena_after = staged_runner.title_paragraph_arena_checkpoint();
    out.historical_dos_equivalence_claimed = false;
    out.original_dos_observed = false;
    runner = std::move(staged_runner);
    result.accepted = true;
    return result;
}

} // namespace eon
