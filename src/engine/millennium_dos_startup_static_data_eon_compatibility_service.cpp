#include "engine/millennium_dos_startup_static_data_eon_compatibility_service.hpp"

#include "data/sha256.hpp"

#include <algorithm>

namespace eon {
namespace {

constexpr std::string_view game_sha256 =
    "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57";
constexpr std::string_view data_sha256 =
    "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d";
constexpr std::string_view helper_sha256 =
    "41c565c5d5d9ae18b2692a02db5f9fff552fb66b1bb6144404899135f4d85013";

bool matches(const std::span<const std::uint8_t> bytes, const std::size_t offset,
    const std::size_t length, const std::string_view expected) {
    return offset <= bytes.size() && length <= bytes.size() - offset
        && to_hex(sha256(bytes.subspan(offset, length))) == expected;
}

} // namespace

MillenniumDosStartupStaticDataEonResult
MillenniumDosStartupStaticDataEonCompatibilityService::execute(
    const std::span<const std::uint8_t> exact_game_bytes,
    const std::span<const std::uint8_t> exact_static_data_bytes,
    const MillenniumDosStartupMemoryEonCheckpoint& previous,
    MillenniumDosCompatibilityRunner& runner) const {
    MillenniumDosStartupStaticDataEonResult result;
    const auto fail = [&](const char* reason) {
        result.error = reason;
        return result;
    };

    constexpr std::size_t load_bias = 0x100;
    if (exact_game_bytes.size() != 54'391
        || to_hex(sha256(exact_game_bytes)) != game_sha256
        || exact_static_data_bytes.size() != 12'494
        || to_hex(sha256(exact_static_data_bytes)) != data_sha256
        || !matches(exact_game_bytes, 0xd1d1 - load_bias, 41, helper_sha256)
        || previous.executable_sha256 != game_sha256
        || previous.process_segment == 0 || !previous.eon_owned_compatibility_semantics
        || previous.historical_dos_equivalence_claimed
        || previous.next_open.interrupt_instruction_address != 0xd1d4
        || previous.next_open.ah != 0x3d || previous.next_open.al != 0
        || previous.next_open.ds != previous.process_segment
        || previous.next_open.dx != 0x100d
        || previous.next_open.filename != "2200AD4.BIN"
        || previous.next_open.file_bytes_read
        || runner.code_segment() == 0) {
        return fail("Eon static-data size probe is detached from the exact game open boundary");
    }

    MillenniumDosStaticDataLoadEvidence source_evidence;
    try {
        source_evidence = parse_millennium_dos_static_data_load_evidence(exact_game_bytes);
    } catch (const std::exception&) {
        return fail("Eon static-data size probe lacks the hash-locked loader callsite");
    }
    if (source_evidence.source_name_address != 0x100d
        || source_evidence.loader_entry_address != 0x101a
        || source_evidence.caller_call_address != 0xd332
        || source_evidence.caller_target != 0x101a
        || source_evidence.open_call_address != 0x101d
        || source_evidence.read_call_address != 0x102e
        || source_evidence.close_call_address != 0x1036) {
        return fail("Eon static-data loader provenance differs from the admitted route");
    }

    const auto arena = runner.title_paragraph_arena_checkpoint();
    if (arena.generation == 0 || arena.generation != previous.generation
        || arena.next_segment != previous.title_arena_after.next_segment
        || arena.allocations != previous.title_arena_after.allocations
        || previous.title_arena_after.generation != arena.generation
        || previous.small_allocation == std::nullopt
        || previous.small_allocation->generation != arena.generation
        || previous.small_allocation->segment == 0) {
        return fail("Eon static-data size probe requires the previous owned arena state");
    }

    auto staged_runner = runner;
    auto& out = result.checkpoint;
    out.generation = arena.generation;
    out.process_segment = previous.process_segment;
    out.source_size = static_cast<std::uint32_t>(exact_static_data_bytes.size());
    out.executable_sha256 = std::string(game_sha256);
    out.source_sha256 = std::string(data_sha256);
    out.helper_sha256 = std::string(helper_sha256);
    out.source_evidence = source_evidence;
    out.exact_executable_admitted = true;
    out.exact_data_leaf_admitted = true;
    out.calls.reserve(4);

    // The existing title-file compatibility path uses private Eon handle 1.
    // This route uses it only for the open/seek/close size probe; it does not
    // publish a DOS handle or transfer source bytes into guest memory.
    constexpr std::uint16_t eon_handle = 1;
    staged_runner.record_automatic_operation();
    out.calls.push_back({0xd1d4, 0x3d00, 0x0112, 0, 0x100d,
        eon_handle, 0x0112, 0, false, true});

    staged_runner.record_automatic_operation();
    const auto file_size = static_cast<std::uint16_t>(exact_static_data_bytes.size());
    out.calls.push_back({0xd1e4, 0x4202, eon_handle, 0, 0,
        file_size, eon_handle, 0, false, true});

    staged_runner.record_automatic_operation();
    out.calls.push_back({0xd1ed, 0x3e00, eon_handle, 0, 0,
        0, eon_handle, 0, false, true});

    const auto rounded = static_cast<std::uint16_t>(
        (static_cast<std::uint32_t>(file_size) + 15U) >> 4U);
    if (rounded != 0x030d)
        return fail("Eon static-data paragraph calculation differs from the source helper");
    out.rounded_paragraphs = rounded;
    out.rounded_byte_capacity = static_cast<std::uint16_t>(rounded * 16U);

    const auto allocation = staged_runner.allocate_title_paragraphs(rounded);
    if (!allocation.allocation)
        return fail("Eon arena cannot allocate the source-sized static-data buffer");
    out.destination_allocation = *allocation.allocation;
    const auto allocation_ax = allocation.allocation->segment;
    constexpr std::uint16_t allocation_request_ax = 0x480d;
    const auto next_request_ax = static_cast<std::uint16_t>(0x4800U
        | (allocation_ax & 0x00ffU));
    out.calls.push_back({0xd232, allocation_request_ax, rounded, 0, 0,
        allocation_ax, rounded, 0, false, true});
    out.memory_writes.push_back({previous.process_segment, 0x0116, allocation_ax});
    out.next_dos_request.ax = next_request_ax;
    out.title_arena_after = staged_runner.title_paragraph_arena_checkpoint();
    out.source_bytes_copied = false;
    out.dos_read_performed = false;
    out.original_dos_observed = false;
    runner = std::move(staged_runner);
    result.accepted = true;
    return result;
}

} // namespace eon
