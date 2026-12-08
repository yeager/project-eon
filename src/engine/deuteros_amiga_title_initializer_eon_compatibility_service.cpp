#include "engine/deuteros_amiga_title_initializer_eon_compatibility_service.hpp"

#include "data/sha256.hpp"

#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace eon {
namespace {

[[nodiscard]] std::uint16_t read_be16(const std::span<const std::uint8_t> bytes,
    const std::size_t offset) {
    if (offset > bytes.size() || 2U > bytes.size() - offset)
        throw std::runtime_error("Deuteros initializer word is outside the verified title image");
    return static_cast<std::uint16_t>((static_cast<std::uint16_t>(bytes[offset]) << 8U)
        | bytes[offset + 1U]);
}

[[nodiscard]] std::uint32_t read_be32(const std::span<const std::uint8_t> bytes,
    const std::size_t offset) {
    if (offset > bytes.size() || 4U > bytes.size() - offset)
        throw std::runtime_error("Deuteros initializer longword is outside the verified title image");
    return (static_cast<std::uint32_t>(bytes[offset]) << 24U)
        | (static_cast<std::uint32_t>(bytes[offset + 1U]) << 16U)
        | (static_cast<std::uint32_t>(bytes[offset + 2U]) << 8U)
        | bytes[offset + 3U];
}

} // namespace

DeuterosAmigaTitleInitializerEonCompatibilityService::
DeuterosAmigaTitleInitializerEonCompatibilityService(
    const std::uint64_t generation,
    const DeuterosAmigaTitlePostAdjustedCallerIndirectPlan& caller,
    const std::span<const std::uint8_t> original_stage_bytes,
    const NativeRuntimeMemory& memory) {
    constexpr std::string_view expected_caller_prefix_hash =
        "58b17754e42e00bee2c320083fbe09c0fe79b0bda626b71f98fc043598033752";

    if (caller.entry_address != 0x40536
        || caller.pointer_literal != 0x20cfe
        || caller.call_address != 0x4053c || caller.call_target != 0x20cfe
        || caller.return_address != 0x4053e
        || caller.prefix_sha256 != expected_caller_prefix_hash) {
        throw std::runtime_error("Deuteros Eon initializer does not match the owned call and title image");
    }
    initialize_prefix(generation, caller.entry_address, caller.call_address,
        "bounded-initializer-prefix",
        original_stage_bytes, memory);
}

DeuterosAmigaTitleInitializerEonCompatibilityService::
DeuterosAmigaTitleInitializerEonCompatibilityService(
    const std::uint64_t generation,
    const DeuterosAmigaTitleHitSelectionOutcome& title_selection,
    const DeuterosAmigaTitlePreDispatchOutcome& title_pre_dispatch,
    const DeuterosAmigaTitleActionDispatchProfile& profile,
    const std::span<const std::uint8_t> original_stage_bytes,
    const NativeRuntimeMemory& memory) {
    constexpr std::uint32_t stage_base = 0x13000;
    constexpr std::uint32_t caller_address = 0x22354;
    constexpr std::size_t caller_prefix_size = 58;
    constexpr std::size_t caller_full_size = 60;
    constexpr std::uint32_t dispatch_table_address = 0x212b0;
    constexpr std::size_t dispatch_table_size = 64;
    constexpr std::uint32_t upper_map_address = 0x214d8;
    constexpr std::size_t upper_map_size = 38;
    constexpr std::uint16_t selected_index = 7;
    constexpr std::uint32_t selected_identity = 0x04;
    constexpr std::uint32_t selected_target = 0x20cfe;
    constexpr std::string_view expected_dispatch_table_sha =
        "f71930214971967fe53fa011505e94150ff1f6a733fa73c751cbb366e25fd98e";
    constexpr std::string_view expected_caller_prefix_sha =
        "e543ac987121ca17ae7f082cfe31199278534bdf34558a50d4c9baec16d7f59d";
    constexpr std::string_view expected_caller_full_sha =
        "ab8f55945d7b8474064f58cd67151273d6510f6f124f9cbc8f164994af01659c";
    constexpr std::string_view expected_upper_map_sha =
        "cf578644be98bd6cbbd3e3f3da8053d393b7d3cd111fb9ff02a320aa10821c78";

    if (generation == 0 || title_selection.sequence == 0
        || title_selection.sequence != title_pre_dispatch.sequence
        || title_selection.selector_entry_address != 0x223f0
        || title_selection.branch != DeuterosAmigaTitleHitMapBranch::upper
        || title_selection.map_slot != 6 || !title_selection.map_slot_valid
        || title_selection.selector_index != selected_index
        || title_selection.selector_identity != selected_identity
        || title_selection.dispatch_target != selected_target
        || title_selection.caller_indirect_call_address != 0x2238e
        || title_pre_dispatch.sequence == 0
        || title_pre_dispatch.selector_index != selected_index
        || title_pre_dispatch.selector_identity != selected_identity
        || title_pre_dispatch.action_target != selected_target
        || title_pre_dispatch.selected_row_address != 0x3f93c
        || title_pre_dispatch.mode_word != 4
        || title_pre_dispatch.flags_before != 0
        || title_pre_dispatch.flags_after != 0x000c
        || title_pre_dispatch.stop_before_address != 0x2238e
        || title_pre_dispatch.original_action_call_executed
        || profile.dispatch_call_address != 0x2238e
        || profile.dispatch_table_address != dispatch_table_address
        || profile.upper_hit_map_address != upper_map_address
        || profile.upper_hit_map_sha256 != expected_upper_map_sha
        || profile.caller_sha256 != expected_caller_full_sha
        || profile.dispatch_table_sha256 != expected_dispatch_table_sha
        || profile.target_addresses[selected_index] != selected_target
        || original_stage_bytes.size() != 0x6ca00
        || to_hex(sha256(original_stage_bytes)) != title_stage_sha256) {
        throw std::runtime_error("Deuteros initializer is not bound to the exact title index-7 pre-dispatch");
    }

    const auto caller_offset = static_cast<std::size_t>(caller_address - stage_base);
    const auto table_offset = static_cast<std::size_t>(dispatch_table_address - stage_base);
    const auto upper_map_offset = static_cast<std::size_t>(upper_map_address - stage_base);
    const auto selected_table_offset = table_offset + selected_index * 4U;
    if (caller_offset > original_stage_bytes.size()
        || caller_full_size > original_stage_bytes.size() - caller_offset
        || table_offset > original_stage_bytes.size()
        || dispatch_table_size > original_stage_bytes.size() - table_offset
        || upper_map_offset > original_stage_bytes.size()
        || upper_map_size > original_stage_bytes.size() - upper_map_offset
        || to_hex(sha256(original_stage_bytes.subspan(caller_offset, caller_prefix_size)))
            != expected_caller_prefix_sha
        || to_hex(sha256(original_stage_bytes.subspan(caller_offset, caller_full_size)))
            != expected_caller_full_sha
        || to_hex(sha256(original_stage_bytes.subspan(table_offset, dispatch_table_size)))
            != expected_dispatch_table_sha
        || to_hex(sha256(original_stage_bytes.subspan(upper_map_offset, upper_map_size)))
            != expected_upper_map_sha
        || read_be32(original_stage_bytes, selected_table_offset) != selected_target) {
        throw std::runtime_error("Deuteros title click does not match the hash-bound index-7 caller bytes");
    }

    const auto selector_identity = memory.read_linear_range(0x22292, 4);
    const auto selector_index = memory.read_linear_range(0x2229e, 2);
    const auto flags = memory.read_linear_range(0x3f7be, 2);
    const auto transition = memory.read_linear_range(0x1ffd9, 1);
    if (!selector_identity || read_be32(*selector_identity, 0) != selected_identity
        || !selector_index || read_be16(*selector_index, 0) != selected_index
        || !flags || read_be16(*flags, 0) != title_pre_dispatch.flags_after
        || !transition || (*transition)[0] != 1) {
        throw std::runtime_error("Deuteros index-7 Eon pre-dispatch state is not owned in runtime memory");
    }

    initialize_prefix(generation, 0x22354, 0x2238e,
        "title-hit-selected-initializer-prefix",
        original_stage_bytes, memory);
    checkpoint_.selected_selector_index = selected_index;
    checkpoint_.selected_selector_identity = selected_identity;
    checkpoint_.selected_action_target = selected_target;
    checkpoint_.title_action_candidate = true;
}

void DeuterosAmigaTitleInitializerEonCompatibilityService::
advance_first_command_candidate(
    DeuterosAmigaTitleInitializerEonCheckpoint& candidate,
    const DeuterosAmigaTrackdiskEonCheckpoint& load,
    const NativeRuntimeMemory& active_memory,
    NativeRuntimeMemory& eon_branch_memory) {
    constexpr std::uint32_t stream_address = 0x1cc82;
    constexpr std::size_t stream_size = 11;
    constexpr std::string_view stream_sha =
        "4ab1f73ebb6abe3ed3eb4bf093c268c6019bf834fedd00ba19201bd0b9b897f5";
    constexpr std::string_view dispatcher_sha =
        "173ecec3e880b6b6d9022567622548e25629dd23d671f6f8f9e46fe700edcbbb";
    constexpr std::string_view interpreter_sha =
        "9f3ee558ee309d4f8b5f73ee11ac085fa9d11510c7536180ee515f40b01546ef";

    if (candidate.generation == 0 || !candidate.title_action_candidate
        || candidate.selected_selector_index != 7
        || candidate.selected_selector_identity != 0x04
        || candidate.selected_action_target != 0x20cfe
        || candidate.title_action_call_executed || candidate.eon_command_candidate
        || load.generation != candidate.generation
        || load.disk_sha256 != DeuterosAmigaTrackdiskEonCompatibilityService::disk_sha256
        || !load.title_load_media_staged_by_eon
        || load.title_load_original_doio_payload_observed
        || !load.title_load_selector_observed || load.title_load_selector_value <= 2U
        || !load.title_load_copy_staged_by_eon || load.title_load_original_copy_observed
        || load.title_load_copy_source_address != 0x29540
        || load.title_load_copy_destination_address != 0x1c482
        || load.title_load_copy_bytes != 0x2880
        || load.active_dispatch_table_base != 0x1c482
        || load.active_dispatch_table_word != std::optional<std::uint16_t>{0x0800}
        || load.active_dispatch_table_word_sha256
            != "e545d395bb3fd971f91bf9a2b6722831df704efae6c1aa9da0989ed0970b77bb"
        || load.active_dispatch_table_target != stream_address
        || !load.eon_command_stream_loaded || load.original_command_bytes_observed
        || load.eon_command_stream_address != stream_address
        || load.eon_command_stream_bytes != stream_size
        || load.eon_command_stream_sha256 != stream_sha) {
        throw std::runtime_error(
            "Deuteros first command candidate lacks the exact Eon-selected Disk 1 stream");
    }

    const auto active_stream = active_memory.read_linear_range(stream_address, stream_size);
    const auto branch_dispatcher = eon_branch_memory.read_linear_range(0x1fb9a, 24);
    const auto branch_interpreter = eon_branch_memory.read_linear_range(0x1fa00, 236);
    const auto branch_table_base = eon_branch_memory.read_linear_range(0x1f97c, 4);
    const auto branch_initializer = eon_branch_memory.read_linear_range(0x20e18, 0x52);
    if (!active_stream || to_hex(sha256(*active_stream)) != stream_sha
        || (*active_stream)[0] != 0x20
        || !branch_dispatcher || to_hex(sha256(*branch_dispatcher)) != dispatcher_sha
        || !branch_interpreter || to_hex(sha256(*branch_interpreter)) != interpreter_sha
        || !branch_table_base || read_be32(*branch_table_base, 0) != 0x1c482
        || !branch_initializer
        || to_hex(sha256(*branch_initializer)) != local_prefix_sha256) {
        throw std::runtime_error(
            "Deuteros Eon branch does not own the selected dispatcher, interpreter, and command");
    }

    NativeRuntimeEffectBatch stream_copy{
        "deuteros-amiga-title-initializer-eon-command-stream-"
            + std::to_string(candidate.generation), true, {}};
    stream_copy.effects.reserve(stream_size);
    for (std::size_t index = 0; index < stream_size; ++index) {
        stream_copy.effects.push_back({index + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, stream_address + index},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian,
            (*active_stream)[index]});
    }
    const auto copied = eon_branch_memory.apply(stream_copy);
    if (!copied.accepted) throw std::runtime_error(copied.error);
    const auto owned_stream = eon_branch_memory.read_linear_range(stream_address, stream_size);
    if (!owned_stream || to_hex(sha256(*owned_stream)) != stream_sha
        || (*owned_stream)[0] != 0x20) {
        throw std::runtime_error("Deuteros Eon command candidate copy failed its source hash");
    }

    // The verified $1fa00 interpreter maps opcodes $20..$8f to the
    // unresolved local call at $1fac2->$1fbe6. Admit only this exact first
    // opcode and retain the result as a detached candidate; the call is not run.
    candidate.stop_before_address = 0x1fac2;
    candidate.unresolved_call_target = 0x1fbe6;
    candidate.command_stream_address = stream_address;
    candidate.command_stream_bytes = stream_size;
    candidate.command_stream_sha256 = std::string(stream_sha);
    candidate.command_opcode = 0x20;
    candidate.command_opcode_address = stream_address;
    candidate.command_call_address = 0x1fac2;
    candidate.command_call_target = 0x1fbe6;
    candidate.evidence_scope = "title-hit-selected-command-opcode-candidate";
    candidate.provenance = "eon-native-deuteros-title-command-candidate";
    candidate.eon_command_candidate = true;
    candidate.original_command_bytes_observed = false;
}

void DeuterosAmigaTitleInitializerEonCompatibilityService::initialize_prefix(
    const std::uint64_t generation, const std::uint32_t caller_address,
    const std::uint32_t call_address, std::string evidence_scope,
    const std::span<const std::uint8_t> original_stage_bytes,
    const NativeRuntimeMemory& memory) {
    constexpr std::uint32_t stage_base = 0x13000;
    constexpr std::uint32_t initializer_address = 0x20cfe;
    constexpr std::size_t initializer_size = 104;
    constexpr std::uint32_t local_entry = 0x20e18;
    constexpr std::size_t local_prefix_size = 0x52;
    constexpr std::uint32_t table_word_address = 0x19646;
    if (generation == 0 || original_stage_bytes.size() != 0x6ca00
        || to_hex(sha256(original_stage_bytes)) != title_stage_sha256) {
        throw std::runtime_error("Deuteros Eon initializer does not match the owned title image");
    }

    const auto initializer_offset = static_cast<std::size_t>(initializer_address - stage_base);
    const auto local_offset = static_cast<std::size_t>(local_entry - stage_base);
    const auto table_offset = static_cast<std::size_t>(table_word_address - stage_base);
    if (initializer_offset > original_stage_bytes.size()
        || initializer_size > original_stage_bytes.size() - initializer_offset
        || local_offset > original_stage_bytes.size()
        || local_prefix_size > original_stage_bytes.size() - local_offset
        || table_offset > original_stage_bytes.size()
        || 2U > original_stage_bytes.size() - table_offset) {
        throw std::runtime_error("Deuteros Eon initializer spans exceed the owned title image");
    }
    const auto initializer = original_stage_bytes.subspan(initializer_offset, initializer_size);
    const auto local_prefix = original_stage_bytes.subspan(local_offset, local_prefix_size);
    if (to_hex(sha256(initializer)) != initializer_prefix_sha256
        || to_hex(sha256(local_prefix)) != local_prefix_sha256) {
        throw std::runtime_error("Deuteros Eon initializer source bytes changed");
    }

    // The verified entry executes MOVEQ #0,D0; BSR.W $20e18. This is the
    // only register input to the local prefix and is sourced from guest code.
    if (initializer[0] != 0x70 || initializer[1] != 0x00
        || initializer[2] != 0x61 || initializer[3] != 0x00
        || initializer[4] != 0x01 || initializer[5] != 0x16) {
        throw std::runtime_error("Deuteros initializer no longer enters $20e18 with D0=0");
    }

    const auto current_initializer = memory.read_linear_range(initializer_address, initializer_size);
    const auto current_local = memory.read_linear_range(local_entry, local_prefix_size);
    const auto current_table_word = memory.read_linear_range(table_word_address, 2);
    if (!current_initializer
        || *current_initializer != std::vector<std::uint8_t>(initializer.begin(), initializer.end())
        || !current_local
        || *current_local != std::vector<std::uint8_t>(local_prefix.begin(), local_prefix.end())
        || !current_table_word
        || *current_table_word != std::vector<std::uint8_t>(
            original_stage_bytes.begin() + static_cast<std::ptrdiff_t>(table_offset),
            original_stage_bytes.begin() + static_cast<std::ptrdiff_t>(table_offset + 2U))) {
        throw std::runtime_error("Deuteros Eon initializer code or lookup word is not owned in runtime memory");
    }

    const auto table_word = read_be16(original_stage_bytes, table_offset);
    checkpoint_.generation = generation;
    checkpoint_.caller_address = caller_address;
    checkpoint_.call_address = call_address;
    checkpoint_.write_values = {{0, 0x13050, 0x13008, 0x13024, table_word, 0x1303a}};
    checkpoint_.initializer_prefix_sha256 = std::string(initializer_prefix_sha256);
    checkpoint_.local_prefix_sha256 = std::string(local_prefix_sha256);
    checkpoint_.evidence_scope = std::move(evidence_scope);
    effects_ = {"deuteros-amiga-title-initializer-eon-"
            + std::to_string(generation), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x13006},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 0},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x13052},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, 0x13050},
        {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1301a},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, 0x13008},
        {4, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x13036},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, 0x13024},
        {5, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x13126},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, table_word},
        {6, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1304c},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, 0x1303a},
    }};
}

} // namespace eon
