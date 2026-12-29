#include "engine/deuteros_amiga_title_initializer_eon_compatibility_service.hpp"
#include "engine/deuteros_amiga_graphics_eon_compatibility_service.hpp"
#include "engine/deuteros_amiga_selected_research_none_copy_eon.hpp"
#include "engine/deuteros_amiga_selected_research_control_copy_eon.hpp"
#include "engine/deuteros_amiga_research_after_none_marker_eon.hpp"
#include "engine/deuteros_amiga_research_marker_progress_eon.hpp"
#include "engine/deuteros_amiga_planet_selector_eon.hpp"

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

// Only these two resident command streams have the verified 14-byte body.
// The opcode address remains the first opcode throughout the local steps.
[[nodiscard]] std::uint32_t title_command_stream(
    const DeuterosAmigaTitleInitializerEonCheckpoint& candidate) {
    if (candidate.command_stream_bytes != 14 || candidate.command_opcode != 0x11
        || candidate.command_opcode_address != candidate.command_stream_address
        || candidate.command_stream_sha256 !=
            "1bb8a19fd070dac741690775d84b202d24ab418433b235e2a44d90f97792a869")
        return 0;
    if (candidate.command_stream_address == 0x1d807
        || candidate.command_stream_address == 0x1d7bb
        || candidate.command_stream_address == 0x1d6b7)
        return candidate.command_stream_address;
    return 0;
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
        // Hover $3fbf8 sets bit two before the click's OR at $22364.
        // A prior completed action can leave the low four flags set.
        || (title_pre_dispatch.flags_before != 0 && title_pre_dispatch.flags_before != 4
            && title_pre_dispatch.flags_before != 0x0f)
        || title_pre_dispatch.flags_after != (title_pre_dispatch.flags_before | 0x000cU)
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

bool DeuterosAmigaTitleInitializerEonCompatibilityService::transfer_outer_dispatch_word(
    const std::uint64_t generation, const DeuterosAmigaTitleInitializerEonCheckpoint& checkpoint,
    const NativeRuntimeMemory& source, NativeRuntimeMemory& destination) {
    constexpr auto selected_hash = "a0e97c769a9280a892bf809b69765cfa76a5d8f1527f450861a0337987df0ceb";
    constexpr auto initial_hash = "184e3ca30b9465af20315d48b2482d28746b2dc750dc48fedb38c579f94082e2";
    if (!generation || checkpoint.generation != generation || !checkpoint.eon_command_candidate
        || !checkpoint.eon_branch_only || checkpoint.merged_into_observed_guest_state) return false;
    const bool english = checkpoint.command_stream_address == 0x1d6b7;
    if (!english && checkpoint.command_stream_address != 0x1d807) return false;
    const auto expected_word_hash = english ? initial_hash : selected_hash;
    const auto word = source.read_linear_range(0x1c5da, 2);
    const auto previous = destination.read_linear_range(0x1c5da, 2);
    if (!word || to_hex(sha256(*word)) != expected_word_hash || !previous) return false;
    const auto previous_hash = to_hex(sha256(*previous));
    if (previous_hash != expected_word_hash && previous_hash != initial_hash) return false;
    // The selected table entry addresses the copied language data. Preserve
    // the corresponding stream from the same owned read buffer as the word.
    const auto stream = source.read_linear_range(english ? 0x1d0b5U : 0x2a262U, 14);
    const auto stream_destination = english ? 0x1d0b5U : 0x1d1a4U;
    const auto old_stream = destination.read_linear_range(stream_destination, 14);
    constexpr auto stream_hash = "0759c155d502195c74bef8b0ab33f630d38fbcd5b94fb9e5e6a63e36068d007f";
    constexpr auto initial_stream_hash = "7dca3d88e52ea1d2f1522d7565510fa15013c88a6ebe2e02d233ef37b1f563d2";
    if (!stream || to_hex(sha256(*stream)) != stream_hash || !old_stream) return false;
    const auto old_stream_hash = to_hex(sha256(*old_stream));
    if (old_stream_hash != stream_hash && (english || old_stream_hash != initial_stream_hash)) return false;
    if (previous_hash == expected_word_hash && old_stream_hash == stream_hash) return true;
    NativeRuntimeEffectBatch batch{"deuteros-amiga-outer-dispatch-word-"
        + std::to_string(generation), true, {}};
    for (std::size_t i = 0; i < word->size(); ++i)
        batch.effects.push_back({i + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1c5daU + i},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, (*word)[i]});
    for (std::size_t i = 0; i < stream->size(); ++i)
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, stream_destination + i},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, (*stream)[i]});
    return destination.apply(batch).accepted;
}

void DeuterosAmigaTitleInitializerEonCompatibilityService::
advance_first_command_candidate(
    DeuterosAmigaTitleInitializerEonCheckpoint& candidate,
    const DeuterosAmigaTrackdiskEonCheckpoint& load,
    const NativeRuntimeMemory& active_memory,
    NativeRuntimeMemory& eon_branch_memory) {
    const bool english = load.title_load_selector_value == 1U;
    const bool french = load.title_load_selector_value == 2U;
    const std::uint32_t stream_address = english ? 0x1d6b7U : french ? 0x1d7bbU : 0x1d807U;
    constexpr std::size_t stream_size = 14;
    constexpr std::string_view stream_sha =
        "1bb8a19fd070dac741690775d84b202d24ab418433b235e2a44d90f97792a869";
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
        || load.title_load_media_sha256 !=
            "9e8a1946d3c5e9ebb42c66f409669d55fd15cbb2f2c2ed17fd2cff59b89c47d0"
        || load.title_load_original_doio_payload_observed
        || (!load.title_load_selector_observed && !load.title_load_selector_eon_read)
        || (!english && !french && load.title_load_selector_value != 3U)
        || load.title_load_original_copy_observed || load.original_command_bytes_observed) {
        throw std::runtime_error(
            "Deuteros first command candidate lacks the exact Eon-selected Disk 1 stream");
    }

    if (english) {
        // Selector 1 uses the resident workspace. No copy or trackdisk command
        // observation is implied by its source-checked private branch transfer.
        const auto workspace = active_memory.read_linear_range(0x1c482, 0x2880);
        const auto word = active_memory.read_linear_range(0x1c674, 2);
        if (load.title_load_copy_staged_by_eon || load.title_load_copy_source_address
            || load.title_load_copy_destination_address || load.title_load_copy_bytes
            || !load.title_load_copy_sha256.empty() || load.eon_command_stream_loaded
            || !workspace || to_hex(sha256(*workspace)) !=
                "d4e326ca31eb31ddeebbae80aa3e4c8e42cc1b2419f68846760daa796d048d2b"
            || !word || read_be16(*word, 0) != 0x1235
            || to_hex(sha256(*word)) !=
                "9a6479a9fba8499a864820c0ec67734994e4a2926eda30b8fdcca05da345d009") {
            throw std::runtime_error("Deuteros English first command lacks its resident source");
        }
    } else if (!load.title_load_copy_staged_by_eon
        || load.title_load_copy_source_address != (french ? 0x26cc0U : 0x29540U)
        || load.title_load_copy_destination_address != 0x1c482
        || load.title_load_copy_bytes != 0x2880
        || load.title_load_copy_sha256 != (french
            ? "8a52f3c9e825611e2e62d7c441942c9834eafb756521a35972b30e56f680df93"
            : "b6885b91b1d9b55a7ad3484afc1ab655b9efe49a74a72d55f2edb86be9065626")
        || load.active_dispatch_table_base != 0x1c482
        || load.active_dispatch_table_word != std::optional<std::uint16_t>{
            static_cast<std::uint16_t>(french ? 0x1339U : 0x1385U)}
        || load.active_dispatch_table_word_sha256
            != (french ? "ee082885e341ac6cd28ca56f973baf314a075f1035e23af9c2ed1de155b12b25"
                       : "c0a360462766174c6427bf3858f5fd1648b1cc1d67ccd4b691b8d7fa85effce7")
        || load.active_dispatch_table_target != stream_address
        || !load.eon_command_stream_loaded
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
        || (*active_stream)[0] != 0x11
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
    // The dispatcher table word is part of the same selected Eon copy. Keep
    // its provenance in this detached branch alongside the command stream.
    const auto selected_word = active_memory.read_linear_range(0x1c674, 2);
    if (!selected_word || to_hex(sha256(*selected_word)) != (english
        ? std::string_view{"9a6479a9fba8499a864820c0ec67734994e4a2926eda30b8fdcca05da345d009"}
        : std::string_view{load.active_dispatch_table_word_sha256}))
        throw std::runtime_error("Deuteros Eon selected table word is not owned");
    for (std::size_t index = 0; index < selected_word->size(); ++index) {
        stream_copy.effects.push_back({stream_copy.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1c674U + index},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian,
            (*selected_word)[index]});
    }
    // The later outer dispatcher uses index $ac in the same selected
    // $2880-byte copy. Preserve that live word alongside the first word;
    // the initial title image contains a different table at this address.
    const auto outer_word = active_memory.read_linear_range(0x1c5da, 2);
    if (!outer_word || to_hex(sha256(*outer_word)) != (english
        ? "184e3ca30b9465af20315d48b2482d28746b2dc750dc48fedb38c579f94082e2"
        : french ? "b669f1eb3408b4c95222011b39c647d66cca62304c8b6819f165a56310cf152c"
                 : "a0e97c769a9280a892bf809b69765cfa76a5d8f1527f450861a0337987df0ceb"))
        throw std::runtime_error("Deuteros Eon selected outer dispatch word is not owned");
    for (std::size_t index = 0; index < outer_word->size(); ++index) {
        stream_copy.effects.push_back({stream_copy.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1c5daU + index},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian,
            (*outer_word)[index]});
    }
    if (!english) {
        // The selected title workspace contains the packed Earth entry
        // at offset $2558. Preserve it in the detached branch before the
        // source buffer is reused, just as for the selected streams below.
        const auto earth = active_memory.read_linear_range(0x1e9daU, 4);
        const auto old_earth = eon_branch_memory.read_linear_range(0x1e9da, 4);
        constexpr auto default_earth_hash = "bd4971c53e6d56e2f85e7147bb6d02360c0b018d6862a6e46c2c787ba273c0d5";
        const auto selected_earth_hash = french
            ? "b24bec2147aa0f14b4d0b6f4f10072f5051e84e9425c51f1dc07aed094e79fd0"
            : "77e283c1c169fccaa266bb776f02f20f277782330ed2ed01d290b521c071b7be";
        if (!earth || to_hex(sha256(*earth)) != selected_earth_hash || !old_earth
            || (to_hex(sha256(*old_earth)) != default_earth_hash
                && to_hex(sha256(*old_earth)) != selected_earth_hash))
            throw std::runtime_error("Deuteros selected packed Earth source is not owned");
        for (std::size_t index = 0; index < earth->size(); ++index)
            stream_copy.effects.push_back({stream_copy.effects.size() + 1U,
                {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1e9daU + index},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, (*earth)[index]});
        // $1fbce($c9) uses the selected workspace's signed table word.
        // Preserve only that word and its bounded stream before reuse of the
        // read buffer. This is Eon-owned transfer from the admitted copy.
        // The selected copy remains resident after the disk read buffer is reused.
        const auto source_base = 0x1c482U;
        const auto eta_at = french ? 0x13feU : 0x144dU;
        const auto eta_index = active_memory.read_linear_range(source_base + 2U * 0xfeU, 2);
        const auto eta = active_memory.read_linear_range(source_base + eta_at, 13);
        if (!eta_index || read_be16(*eta_index, 0) != eta_at || !eta
            || to_hex(sha256(*eta)) != (french
                ? "daf59bb771b4ab375b39edd400dd9025be7540f83aca81227bb47f9434cc0629"
                : "3d750ec19e24c6f9cb79df16fb59e0cbd31e26597ee594cd1e28ac2e9abf46fd"))
            throw std::runtime_error("Deuteros selected shuttle ETA stream is not owned");
        for (const auto& [destination, bytes] : {
            std::pair{source_base + 2U * 0xfeU, &*eta_index}, {source_base + eta_at, &*eta}}) {
            for (std::size_t i = 0; i < bytes->size(); ++i)
                stream_copy.effects.push_back({stream_copy.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::linear, std::nullopt, destination + i},
                    MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, (*bytes)[i]});
        }
        const auto cargo_at = french ? 0x103aU : 0x107eU;
        const auto free_at = french ? 0x6cfU : 0x6caU;
        const auto cargo_index = active_memory.read_linear_range(source_base + 2U * 0xcaU, 2);
        const auto free_index = active_memory.read_linear_range(source_base + 2U * 0x50U, 2);
        const auto cargo = active_memory.read_linear_range(source_base + cargo_at, 5U + (french ? 6U : 7U) + 1U);
        const auto free = active_memory.read_linear_range(source_base + free_at, french ? 6U : 5U);
        if (!cargo_index || read_be16(*cargo_index, 0) != cargo_at
            || !free_index || read_be16(*free_index, 0) != free_at
            || !cargo || to_hex(sha256(*cargo)) != (french
                ? "9035e27972cb5b2befd9e210d176606da0f9972729c1110bbcfe45f333e4309d"
                : "315803bda547eb97d2fbf85431504e1e375e2cea370209cbca4e3073315f2cd0")
            || !free || to_hex(sha256(*free)) != (french
                ? "8157099f486ecc550d62566c831b07aa30e6415cd63f592997e0324ffdafe928"
                : "d0d1498949149cddbff475dc4d05bb7a946709286299b3bdf110213d495fe81a"))
            throw std::runtime_error("Deuteros selected shuttle cargo stream is not owned");
        for (const auto& [destination, bytes] : {
            std::pair{source_base + 2U * 0xcaU, &*cargo_index},
            {source_base + 2U * 0x50U, &*free_index},
            {source_base + cargo_at, &*cargo},
            {source_base + free_at, &*free}}) {
            for (std::size_t i = 0; i < bytes->size(); ++i)
                stream_copy.effects.push_back({stream_copy.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::linear, std::nullopt, destination + i},
                    MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, (*bytes)[i]});
        }
        const auto table = active_memory.read_linear_range(source_base + 0x192U, 2);
        const auto stream = active_memory.read_linear_range(
            source_base + (french ? 0xfe6U : 0x1037U), french ? 20U : 22U);
        const auto crew = active_memory.read_linear_range(source_base + (french ? 0xffaU : 0x104dU),
            french ? 20U : 16U);
        const auto status_word = active_memory.read_linear_range(source_base + 2U * 0xcdU, 2);
        const auto status_prefix = active_memory.read_linear_range(source_base + (french ? 0x100eU : 0x105dU),
            french ? 21U : 20U);
        const auto status = active_memory.read_linear_range(source_base + (french ? 0x10baU : 0x1104U),
            french ? 15U : 17U);
        const auto indexed = active_memory.read_linear_range(source_base + (french ? 0xfd4U : 0x1025U), 8);
        const auto ground_table = active_memory.read_linear_range(source_base + 0x1a0U, 2);
        const auto ground = active_memory.read_linear_range(source_base + (french ? 0x10e3U : 0x1131U), 15);
        const auto old_table = eon_branch_memory.read_linear_range(0x1c614, 2);
        if (!table || read_be16(*table, 0) != (french ? 0xfd4U : 0x1025U))
            throw std::runtime_error("Deuteros selected shuttle index word is not owned");
        if (!indexed || to_hex(sha256(*indexed)) != "22246318966600a6643e399e492919d38947303d65b057c47492085db5dcc06d")
            throw std::runtime_error("Deuteros selected shuttle indexed stream is not owned");
        if (!ground_table || read_be16(*ground_table, 0) != (french ? 0x10e3U : 0x1131U))
            throw std::runtime_error("Deuteros selected shuttle ground index is not owned");
        if (!ground || to_hex(sha256(*ground)) != (french
                ? "f2132c69e06525f2ae8a5000b9011d406242a5a1eca10373666f3fa1a9aa35fa"
                : "6a97f16c8b00523e0183c207e111b08374462a6d8e3bb20021bde30b8f299fc6"))
            throw std::runtime_error("Deuteros selected shuttle ground stream is not owned");
        if (!crew || to_hex(sha256(*crew)) != (french
                ? "04fb4224472528df96124b5d5d3e7bebda8db6b653f504c61099237e7c69715e"
                : "47d3dfc3e21b80c89f0db47051c464fa1bd9ca6a0cf0ef5ef1726cee54dc2812"))
            throw std::runtime_error("Deuteros selected shuttle crew stream is not owned");
        if (!status_word || read_be16(*status_word, 0) != (french ? 0x10baU : 0x1104U))
            throw std::runtime_error("Deuteros selected shuttle engine index is not owned");
        if (!status_prefix || to_hex(sha256(*status_prefix)) != (french
                ? "ccf8022356bd3eac5529c430f7dd91d4a86e8646a941cc604132c6b0e0e633f7"
                : "449fd7700e8d95ec1d619eb31bc2e850c0a631a8bf80582029aab2de6a79a783"))
            throw std::runtime_error("Deuteros selected shuttle engine prefix is not owned");
        if (!status || to_hex(sha256(*status)) != (french
                ? "fb1afe522fe0bdb2adbead463dfbcd508cec302e5f62f1b70ed0105c0db352aa"
                : "2808e7fb530f8ee6acd0475cac1a4ee6d173b36a7b2426afda7bb26c1ac04338"))
            throw std::runtime_error("Deuteros selected shuttle engine status is not owned");
        if (!stream || to_hex(sha256(*stream)) != (french
                ? "6f19b85ec3855ec3cb6c2a423cf06726756728bf456e3ecb8efee6f653cd608d"
                : "d1f7116c9ec95d14880b733f63423a94ee1e95cbeff5cca5c2848408a097e369"))
            throw std::runtime_error("Deuteros selected shuttle fuel stream is not owned");
        if (!old_table || (read_be16(*old_table, 0) != 0xee8U
                && read_be16(*old_table, 0) != (french ? 0xfd4U : 0x1025U)))
            throw std::runtime_error("Deuteros destination shuttle index is not owned");
        for (std::size_t i = 0; i < table->size(); ++i)
            stream_copy.effects.push_back({stream_copy.effects.size() + 1U,
                {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1c614U + i},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, (*table)[i]});
        for (std::size_t i = 0; i < ground_table->size(); ++i)
            stream_copy.effects.push_back({stream_copy.effects.size() + 1U,
                {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1c622U + i},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, (*ground_table)[i]});
        for (std::size_t i = 0; i < indexed->size(); ++i)
            stream_copy.effects.push_back({stream_copy.effects.size() + 1U,
                {NativeRuntimeAddressSpace::linear, std::nullopt, (french ? 0x1d456U : 0x1d4a7U) + i},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, (*indexed)[i]});
        for (std::size_t i = 0; i < ground->size(); ++i)
            stream_copy.effects.push_back({stream_copy.effects.size() + 1U,
                {NativeRuntimeAddressSpace::linear, std::nullopt, (french ? 0x1d565U : 0x1d5b3U) + i},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, (*ground)[i]});
        for (std::size_t i = 0; i < stream->size(); ++i)
            stream_copy.effects.push_back({stream_copy.effects.size() + 1U,
                {NativeRuntimeAddressSpace::linear, std::nullopt, (french ? 0x1d468U : 0x1d4b9U) + i},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, (*stream)[i]});
        for (std::size_t i = 0; i < crew->size(); ++i)
            stream_copy.effects.push_back({stream_copy.effects.size() + 1U,
                {NativeRuntimeAddressSpace::linear, std::nullopt, (french ? 0x1d47cU : 0x1d4cfU) + i},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, (*crew)[i]});
        for (const auto& [destination, bytes] : {
            std::pair{0x1c482U + 2U * 0xcdU, &*status_word},
            {french ? 0x1d490U : 0x1d4dfU, &*status_prefix},
            {french ? 0x1d53cU : 0x1d586U, &*status}}) {
            for (std::size_t i = 0; i < bytes->size(); ++i)
                stream_copy.effects.push_back({stream_copy.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::linear, std::nullopt, destination + i},
                    MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, (*bytes)[i]});
        }
    }
    if (!english && !french) {
        // The selected German title copy supplies the packed Moon entry
        // beside Earth. Preserve its bounded destination before the read
        // buffer is reused. The default destination contains English text.
        const auto moon = active_memory.read_linear_range(0x2ba9c, 3);
        const auto old_moon = eon_branch_memory.read_linear_range(0x1e9de, 3);
        constexpr auto moon_hash = "375dbf72e359a6cde19cb4dc60a806aae2ec4dda4e6764ae3db7f411fd7f7be4";
        constexpr auto default_hash = "7e07822246393e18ec33bc8bf14026b1cf7125d8286833c2492cb134e52ab527";
        if (!moon || to_hex(sha256(*moon)) != moon_hash || !old_moon
            || (to_hex(sha256(*old_moon)) != default_hash && to_hex(sha256(*old_moon)) != moon_hash))
            throw std::runtime_error("Deuteros selected packed Moon source is not owned");
        for (std::size_t index = 0; index < moon->size(); ++index)
            stream_copy.effects.push_back({stream_copy.effects.size() + 1U,
                {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1e9deU + index},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, (*moon)[index]});
        // The selected language copy contains the $100 entry and its
        // terminator. The detached branch otherwise retains the resident
        // English bytes at the selected target. Transfer just this verified
        // entry before the title workspace is reused.
        const auto table = active_memory.read_linear_range(0x1c682, 2);
        const auto label = active_memory.read_linear_range(0x1d8e5, 5);
        const auto previous = eon_branch_memory.read_linear_range(0x1d8e5, 5);
        constexpr auto label_hash = "c286a4dd086e42f77d1efa666667ac79d8ecd8b8e01ab87506e295afd38ef68a";
        constexpr auto previous_hash = "3731a9dcb5715032760e7871e60896f138c9c0f2ad82ae73a0fa0ab9ff59f03c";
        if (!table || read_be16(*table, 0) != 0x1463
            || !label || to_hex(sha256(*label)) != label_hash || !previous
            || (to_hex(sha256(*previous)) != previous_hash && to_hex(sha256(*previous)) != label_hash))
            throw std::runtime_error("Deuteros selected empty-status source is not owned");
        for (std::size_t index = 0; index < table->size(); ++index)
            stream_copy.effects.push_back({stream_copy.effects.size() + 1U,
                {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1c682U + index},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, (*table)[index]});
        for (std::size_t index = 0; index < label->size(); ++index)
            stream_copy.effects.push_back({stream_copy.effects.size() + 1U,
                {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1d8e5U + index},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, (*label)[index]});
    }
    if (!english && !french && !transfer_deuteros_research_none_german(load.generation, active_memory, eon_branch_memory))
        throw std::runtime_error("Deuteros selected German Research None source is not owned");
    if (!french && !transfer_deuteros_research_zero_control(load.generation, english, active_memory, eon_branch_memory))
        throw std::runtime_error("Deuteros selected Research zero control source is not owned");
    if (!french && !transfer_deuteros_research_after_none_marker(load.generation, english, active_memory, eon_branch_memory))
        throw std::runtime_error("Deuteros selected Research marker source is not owned");
    if (!french && !transfer_deuteros_research_marker_suffix(load.generation, english, active_memory, eon_branch_memory))
        throw std::runtime_error("Deuteros selected Research marker suffix is not owned");
    const auto copied = eon_branch_memory.apply(stream_copy);
    if (!copied.accepted) throw std::runtime_error(copied.error);
    const auto owned_stream = eon_branch_memory.read_linear_range(stream_address, stream_size);
    if (!owned_stream || to_hex(sha256(*owned_stream)) != stream_sha
        || (*owned_stream)[0] != 0x11) {
        throw std::runtime_error("Deuteros Eon command candidate copy failed its source hash");
    }

    // Opcode $11 consumes one operand and calls $1f9d2 at $1fa3c.
    // Preserve the selected stream without executing the helper.
    candidate.stop_before_address = 0x1fa3c;
    candidate.unresolved_call_target = 0x1f9d2;
    candidate.command_stream_address = stream_address;
    candidate.command_stream_bytes = stream_size;
    candidate.command_stream_sha256 = std::string(stream_sha);
    candidate.command_opcode = 0x11;
    candidate.command_opcode_address = stream_address;
    candidate.command_call_address = 0x1fa3c;
    candidate.command_call_target = 0x1f9d2;
    candidate.evidence_scope = "title-hit-selected-command-opcode-candidate";
    candidate.provenance = "eon-native-deuteros-title-command-candidate";
    candidate.eon_command_candidate = true;
    candidate.original_command_bytes_observed = false;
}

bool DeuterosAmigaTitleInitializerEonCompatibilityService::advance_first_mask_selection(
    DeuterosAmigaTitleInitializerEonCheckpoint& candidate, NativeRuntimeMemory& memory) {
    const auto stream_address = title_command_stream(candidate);
    if (!candidate.generation || !candidate.eon_command_candidate
        || !candidate.eon_branch_only || candidate.merged_into_observed_guest_state
        || candidate.eon_first_mask_selection_applied
        || !stream_address
        || candidate.command_call_address != 0x1fa3c || candidate.command_call_target != 0x1f9d2
        || candidate.stop_before_address != 0x1fa3c
        || candidate.unresolved_call_target != 0x1f9d2) return false;
    const auto stream = memory.read_linear_range(stream_address, 14);
    const auto dispatcher = memory.read_linear_range(0x1fa28, 24);
    const auto helper = memory.read_linear_range(0x1f9d2, 26);
    if (!stream || to_hex(sha256(*stream)) !=
            "1bb8a19fd070dac741690775d84b202d24ab418433b235e2a44d90f97792a869"
        || (*stream)[0] != 0x11 || (*stream)[1] != 0 || (*stream)[2] != 0x16
        || !dispatcher || to_hex(sha256(*dispatcher)) !=
            "14e9bf7d7420ba62ce032d75c1bea21f22679de9f2c41a0c4577307a0bce7ec3"
        || !helper || to_hex(sha256(*helper)) !=
            "f488d16abd19300d49deeb62d7d4227c0bdbb1b0d40b7bc305383414f1d195d3")
        return false;

    // $1f9d2 masks the operand to four bits and scales it by eight.
    // Its saved A4 is restored, leaving the stream at the next opcode.
    const auto pointer = 0x1f8ecU + ((*stream)[1] & 15U) * 8U;
    NativeRuntimeEffectBatch batch{"deuteros-amiga-first-mask-selection-"
        + std::to_string(candidate.generation), true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f970},
        MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, pointer}}};
    if (!memory.apply(batch).accepted) return false;
    candidate.eon_first_mask_selection_applied = true;
    candidate.first_mask_pointer_cell = 0x1f970;
    candidate.first_mask_pointer = pointer;
    candidate.next_command_address = stream_address + 2U;
    candidate.next_command_opcode = (*stream)[2];
    candidate.stop_before_address = 0x1fa1c;
    candidate.unresolved_call_target = 0x1fb00;
    return true;
}

bool DeuterosAmigaTitleInitializerEonCompatibilityService::advance_first_position(
    DeuterosAmigaTitleInitializerEonCheckpoint& candidate,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    const auto stream_address = title_command_stream(candidate);
    if (!stream_address || !candidate.generation || candidate.generation != graphics.generation
        || !candidate.eon_branch_only || candidate.merged_into_observed_guest_state
        || !candidate.eon_first_mask_selection_applied || candidate.eon_first_position_applied
        || candidate.next_command_address != stream_address + 2U || candidate.next_command_opcode != 0x16
        || candidate.stop_before_address != 0x1fa1c
        || candidate.unresolved_call_target != 0x1fb00
        || !graphics.display_base || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + graphics.display_byte_count
            > 0x1000000ULL) return false;
    const auto stream = memory.read_linear_range(stream_address, 14);
    const auto dispatcher = memory.read_linear_range(0x1fa14, 14);
    const auto helper = memory.read_linear_range(0x1fb00, 0x3a);
    const auto next_dispatch = memory.read_linear_range(0x1fa4c, 12);
    const auto mode = memory.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f98e});
    const auto base = memory.read_linear_range(0x1f168, 4);
    const auto mask = memory.read_linear_range(0x1f970, 4);
    if (!stream || to_hex(sha256(*stream)) !=
            "1bb8a19fd070dac741690775d84b202d24ab418433b235e2a44d90f97792a869"
        || (*stream)[2] != 0x16 || (*stream)[3] != 0x1f || (*stream)[4] != 1
        || (*stream)[5] != 0x12
        || !dispatcher || to_hex(sha256(*dispatcher)) !=
            "55e167aba891ecd417db722449e0b342b07c634031fe4bf4b8a4658005884720"
        || !helper || to_hex(sha256(*helper)) !=
            "617e05e145ee984b224a3e2c58bcc7dfaa0cf66b91dfff98ecda2d7aca94a660"
        || !next_dispatch || to_hex(sha256(*next_dispatch)) !=
            "0da22550ca905c4aaf9cfd5ffaa182ce6b9c02873b600f82959bdaa26342a053"
        || !mode || *mode != 0 || !base || read_be32(*base, 0) != graphics.display_base
        || !mask || read_be32(*mask, 0) != candidate.first_mask_pointer
        || candidate.first_mask_pointer != 0x1f8ec)
        return false;
    // The zero-mode helper computes row * 4 * $28 + column and adds
    // the low word to the display base. ADD.W leaves its upper word intact.
    const auto row = (*stream)[4] < 0x31 ? (*stream)[4] : 0x30U;
    const auto offset = row * 4U * 0x28U + (*stream)[3];
    const auto position = (graphics.display_base & 0xffff0000U)
        | ((graphics.display_base + offset) & 0xffffU);
    if (position < graphics.display_base
        || static_cast<std::uint64_t>(position)
            >= static_cast<std::uint64_t>(graphics.display_base) + graphics.display_byte_count)
        return false;
    NativeRuntimeEffectBatch batch{"deuteros-amiga-first-position-"
        + std::to_string(candidate.generation), true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f974},
        MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, position}}};
    if (!memory.apply(batch).accepted) return false;
    candidate.eon_first_position_applied = true;
    candidate.first_position = position;
    candidate.next_command_address = stream_address + 5U;
    candidate.next_command_opcode = 0x12;
    candidate.stop_before_address = 0x1fa52;
    candidate.unresolved_call_target = 0x1fe3c;
    return true;
}

bool DeuterosAmigaTitleInitializerEonCompatibilityService::advance_first_repeat(
    DeuterosAmigaTitleInitializerEonCheckpoint& candidate,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    const auto stream_address = title_command_stream(candidate);
    if (!stream_address || !candidate.generation || candidate.generation != graphics.generation
        || !candidate.eon_branch_only || candidate.merged_into_observed_guest_state
        || !candidate.eon_first_position_applied || candidate.eon_first_repeat_applied
        || candidate.next_command_address != stream_address + 5U || candidate.next_command_opcode != 0x12
        || candidate.stop_before_address != 0x1fa52 || candidate.unresolved_call_target != 0x1fe3c
        || graphics.display_byte_count != 0x7d00
        || graphics.display_base > 0x1000000U - graphics.display_byte_count) return false;
    const auto matches = [&memory](std::uint32_t address, std::size_t size, std::string_view hash) {
        const auto bytes = memory.read_linear_range(address, size);
        return bytes && to_hex(sha256(*bytes)) == hash;
    };
    const auto stream = memory.read_linear_range(stream_address, 14);
    const auto mode1 = memory.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f98c});
    const auto mode2 = memory.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f98e});
    const auto pointer = memory.read_linear_range(0x1f974, 4);
    const auto base = memory.read_linear_range(0x1f168, 4);
    const auto first = memory.read_linear_range(0x1f970, 4);
    const auto second = memory.read_linear_range(0x1f96c, 4);
    const auto font = memory.read_linear_range(0x1f99c, 4);
    const auto delta = memory.read_linear_range(0x1f9a0, 4);
    if (!stream || to_hex(sha256(*stream)) !=
            "1bb8a19fd070dac741690775d84b202d24ab418433b235e2a44d90f97792a869"
        || (*stream)[5] != 0x12 || (*stream)[6] != 8 || (*stream)[7] != 0x20
        || (*stream)[8] != 0x16
        || !matches(0x1fa4c, 12, "0da22550ca905c4aaf9cfd5ffaa182ce6b9c02873b600f82959bdaa26342a053")
        || !matches(0x1fe3c, 24, "59c2d528a565a523205ce7506fa7e1c7ba8c26a2e6a7246c28ee5b7607f8837e")
        || !matches(0x1fbe6, 0x3c, "cbddd93eb43c498079e7e2175f8f7d6178c357aa6b5241631e717f9037cff414")
        || !matches(0x1fc22, 0xe8, "462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548")
        || !mode1 || *mode1 || !mode2 || *mode2
        || !pointer || read_be32(*pointer, 0) != candidate.first_position
        || !base || read_be32(*base, 0) != graphics.display_base
        || !first || read_be32(*first, 0) != 0x1f8ec
        || !second || read_be32(*second, 0) != 0x1f8ec
        || !font || read_be32(*font, 0) != 0x1f46e
        || !delta || read_be32(*delta, 0) != 1) return false;
    const auto glyph = memory.read_linear_range(0x1f46e, 8);
    const auto masks = memory.read_linear_range(0x1f8ec, 8);
    if (!glyph || !masks) return false;
    for (const auto value : *glyph) if (value) return false;
    for (const auto value : *masks) if (value) return false;

    // $1fe3c repeats the following byte eight times. The space glyph and
    // both selected masks are zero, so each admitted plane write is zero.
    NativeRuntimeEffectBatch batch{"deuteros-amiga-first-repeat-"
        + std::to_string(candidate.generation), true, {}};
    for (std::uint32_t column = 0; column < 8; ++column)
        for (std::uint32_t row = 0; row < 8; ++row)
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto address = static_cast<std::uint64_t>(candidate.first_position)
                    + column + row * 0x28U + plane * 0x1f40U;
                if (address < graphics.display_base
                    || address >= static_cast<std::uint64_t>(graphics.display_base) + graphics.display_byte_count
                    || !memory.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, address}))
                    return false;
                batch.effects.push_back({batch.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::linear, std::nullopt, address},
                    MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0});
            }
    const auto after = candidate.first_position + 8U;
    batch.effects.push_back({batch.effects.size() + 1U,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f974},
        MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, after});
    if (!memory.apply(batch).accepted) return false;
    candidate.eon_first_repeat_applied = true;
    candidate.first_repeat_pointer_after = after;
    candidate.next_command_address = stream_address + 8U;
    candidate.next_command_opcode = 0x16;
    candidate.stop_before_address = 0x1fa1c;
    candidate.unresolved_call_target = 0x1fb00;
    return true;
}

bool DeuterosAmigaTitleInitializerEonCompatibilityService::advance_second_position(
    DeuterosAmigaTitleInitializerEonCheckpoint& candidate,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    const auto stream_address = title_command_stream(candidate);
    if (!stream_address || !candidate.generation || candidate.generation != graphics.generation
        || !candidate.eon_branch_only || candidate.merged_into_observed_guest_state
        || !candidate.eon_first_repeat_applied || candidate.eon_second_position_applied
        || candidate.next_command_address != stream_address + 8U || candidate.next_command_opcode != 0x16
        || candidate.stop_before_address != 0x1fa1c || candidate.unresolved_call_target != 0x1fb00
        || graphics.display_byte_count != 0x7d00
        || graphics.display_base > 0x1000000U - graphics.display_byte_count) return false;
    const auto stream = memory.read_linear_range(stream_address, 14);
    const auto helper = memory.read_linear_range(0x1fb00, 0x3a);
    const auto dispatch = memory.read_linear_range(0x1fa14, 14);
    const auto next_dispatch = memory.read_linear_range(0x1fa28, 24);
    const auto base = memory.read_linear_range(0x1f168, 4);
    const auto cursor = memory.read_linear_range(0x1f974, 4);
    const auto mode = memory.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f98e});
    if (!stream || to_hex(sha256(*stream)) !=
            "1bb8a19fd070dac741690775d84b202d24ab418433b235e2a44d90f97792a869"
        || (*stream)[8] != 0x16 || (*stream)[9] != 0x1f || (*stream)[10] != 1
        || (*stream)[11] != 0x10
        || !helper || to_hex(sha256(*helper)) !=
            "617e05e145ee984b224a3e2c58bcc7dfaa0cf66b91dfff98ecda2d7aca94a660"
        || !dispatch || to_hex(sha256(*dispatch)) !=
            "55e167aba891ecd417db722449e0b342b07c634031fe4bf4b8a4658005884720"
        || !next_dispatch || to_hex(sha256(*next_dispatch)) !=
            "14e9bf7d7420ba62ce032d75c1bea21f22679de9f2c41a0c4577307a0bce7ec3"
        || !base || read_be32(*base, 0) != graphics.display_base
        || !cursor || read_be32(*cursor, 0) != candidate.first_repeat_pointer_after
        || candidate.first_repeat_pointer_after != candidate.first_position + 8U
        || !mode || *mode) return false;
    const auto position = (graphics.display_base & 0xffff0000U)
        | ((graphics.display_base + 0xbfU) & 0xffffU);
    if (position != candidate.first_position || position < graphics.display_base
        || static_cast<std::uint64_t>(position) + 7U + 7U * 0x28U + 3U * 0x1f40U
            >= static_cast<std::uint64_t>(graphics.display_base) + graphics.display_byte_count)
        return false;
    // The preceding repeat owns these exact writes. The second $16 resets
    // the cursor to the same row and column using the live display base.
    for (std::uint32_t column = 0; column < 8; ++column)
        for (std::uint32_t row = 0; row < 8; ++row)
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto value = memory.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt,
                    position + column + row * 0x28U + plane * 0x1f40U});
                if (!value || *value) return false;
            }
    NativeRuntimeEffectBatch batch{"deuteros-amiga-second-position-"
        + std::to_string(candidate.generation), true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f974},
        MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, position}}};
    if (!memory.apply(batch).accepted) return false;
    candidate.eon_second_position_applied = true;
    candidate.second_position = position;
    candidate.next_command_address = stream_address + 11U;
    candidate.next_command_opcode = 0x10;
    candidate.stop_before_address = 0x1fa30;
    candidate.unresolved_call_target = 0x1f9b8;
    return true;
}

bool DeuterosAmigaTitleInitializerEonCompatibilityService::advance_second_mask_selection(
    DeuterosAmigaTitleInitializerEonCheckpoint& candidate, NativeRuntimeMemory& memory) {
    const auto stream_address = title_command_stream(candidate);
    if (!stream_address || !candidate.generation || !candidate.eon_branch_only || candidate.merged_into_observed_guest_state
        || !candidate.eon_second_position_applied || candidate.eon_second_mask_selection_applied
        || candidate.next_command_address != stream_address + 11U || candidate.next_command_opcode != 0x10
        || candidate.stop_before_address != 0x1fa30 || candidate.unresolved_call_target != 0x1f9b8)
        return false;
    const auto stream = memory.read_linear_range(stream_address, 14);
    const auto dispatch = memory.read_linear_range(0x1fa28, 24);
    const auto helper = memory.read_linear_range(0x1f9b8, 26);
    const auto end = memory.read_linear_range(0x1fa22, 6);
    const auto cursor = memory.read_linear_range(0x1f974, 4);
    const auto first = memory.read_linear_range(0x1f970, 4);
    const auto previous = memory.read_linear_range(0x1f96c, 4);
    if (!stream || to_hex(sha256(*stream)) !=
            "1bb8a19fd070dac741690775d84b202d24ab418433b235e2a44d90f97792a869"
        || (*stream)[11] != 0x10 || (*stream)[12] != 0x0c || (*stream)[13] != 0
        || !dispatch || to_hex(sha256(*dispatch)) !=
            "14e9bf7d7420ba62ce032d75c1bea21f22679de9f2c41a0c4577307a0bce7ec3"
        || !helper || to_hex(sha256(*helper)) !=
            "d15a4fe158160fd3aee3a439755fa108a403d09bd0d92c72ce0fea3505c1f3e5"
        || !end || to_hex(sha256(*end)) !=
            "55feac07a969da90211649ed8663b9e4429dde6ffd8fa19f9007c7876fdbd43c"
        || !cursor || read_be32(*cursor, 0) != candidate.second_position
        || !first || read_be32(*first, 0) != candidate.first_mask_pointer
        || candidate.first_mask_pointer != 0x1f8ec
        || !previous || (read_be32(*previous, 0) != 0x1f8ec
            && !(candidate.title_action_candidate && candidate.selected_selector_index == 7
                && candidate.selected_selector_identity == 4 && candidate.selected_action_target == 0x20cfe
                && candidate.eon_first_repeat_applied && read_be32(*previous, 0) == 0x1f964))) return false;
    const auto pointer = 0x1f8ecU + ((*stream)[12] & 15U) * 8U;
    NativeRuntimeEffectBatch batch{"deuteros-amiga-second-mask-selection-"
        + std::to_string(candidate.generation), true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f96c},
        MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, pointer}}};
    if (!memory.apply(batch).accepted) return false;
    candidate.eon_second_mask_selection_applied = true;
    candidate.second_mask_pointer = pointer;
    candidate.next_command_address = stream_address + 13U;
    candidate.next_command_opcode = 0;
    candidate.stop_before_address = 0x1fa26;
    candidate.unresolved_call_target = 0;
    return true;
}

bool DeuterosAmigaTitleInitializerEonCompatibilityService::advance_interpreter_return(
    DeuterosAmigaTitleInitializerEonCheckpoint& candidate, const NativeRuntimeMemory& memory) {
    const auto stream_address = title_command_stream(candidate);
    if (!stream_address || !candidate.generation || !candidate.eon_branch_only || candidate.merged_into_observed_guest_state
        || !candidate.eon_second_mask_selection_applied || candidate.eon_interpreter_return_completed
        || candidate.next_command_address != stream_address + 13U || candidate.next_command_opcode != 0
        || candidate.stop_before_address != 0x1fa26 || candidate.unresolved_call_target != 0
        || candidate.local_entry_address != 0x20e18 || candidate.local_return_address != 0x20d04
        || candidate.write_values[0] != 0) return false;
    const auto matches = [&memory](std::uint32_t address, std::size_t size, std::string_view hash) {
        const auto bytes = memory.read_linear_range(address, size);
        return bytes && to_hex(sha256(*bytes)) == hash;
    };
    const auto selector = memory.read_linear_range(0x13006, 2);
    const auto base = memory.read_linear_range(0x1f97c, 4);
    const auto word = memory.read_linear_range(0x1c674, 2);
    const auto first = memory.read_linear_range(0x1f970, 4);
    const auto second = memory.read_linear_range(0x1f96c, 4);
    const bool english = stream_address == 0x1d6b7;
    const bool french = stream_address == 0x1d7bb;
    if (!matches(stream_address, 14, "1bb8a19fd070dac741690775d84b202d24ab418433b235e2a44d90f97792a869")
        || !matches(0x1fa00, 42, "0612ff2c576b5c87364bd5c52c597ccef5575583670e69c9b9bd595b967ba4e2")
        || !matches(0x1fb9a, 24, "173ecec3e880b6b6d9022567622548e25629dd23d671f6f8f9e46fe700edcbbb")
        || !matches(0x20cfe, 6, "55cd6e6c47f0da951f9106ee407f016b66a2960ca6a7c5b32733f366cf25c49c")
        || !matches(0x20e18, 0x52, local_prefix_sha256)
        || !matches(0x20e66, 26, "cc1fbc6e1ad32bfbba90827df243281dbd10a936163356c2d9eb9c1cd62fd6e9")
        || !selector || read_be16(*selector, 0) != 0
        || !base || read_be32(*base, 0) != 0x1c482
        || !word || read_be16(*word, 0) != (english ? 0x1235 : french ? 0x1339 : 0x1385)
        || !first || read_be32(*first, 0) != 0x1f8ec
        || !second || read_be32(*second, 0) != 0x1f94c) return false;
    // The dispatcher saves D0=$f9, the zero terminator returns through
    // $1fbae/$1fbb0, and $20e70 reloads the selector before adding $a0.
    // These are derived control-flow values, not observed CPU registers.
    candidate.eon_interpreter_return_completed = true;
    candidate.restored_dispatch_index = 0xf9;
    candidate.next_initializer_index = 0xa0;
    candidate.stop_before_address = 0x20e7a;
    candidate.unresolved_call_target = 0x1ff08;
    return true;
}

bool DeuterosAmigaTitleInitializerEonCompatibilityService::advance_initializer_dispatch(
    DeuterosAmigaTitleInitializerEonCheckpoint& candidate, const NativeRuntimeMemory& active_memory,
    NativeRuntimeMemory& branch) {
    if (&active_memory == &branch || !candidate.generation || !candidate.eon_branch_only
        || candidate.merged_into_observed_guest_state || !candidate.eon_interpreter_return_completed
        || candidate.eon_initializer_dispatch_completed || candidate.next_initializer_index != 0xa0
        || candidate.stop_before_address != 0x20e7a || candidate.unresolved_call_target != 0x1ff08)
        return false;
    // Selector 1 leaves the original English workspace in place. Select
    // the bounded source by its full hash without claiming a language copy.
    const auto workspace = active_memory.read_linear_range(0x1c482, 0x2880);
    if (!workspace) return false;
    const auto workspace_hash = to_hex(sha256(*workspace));
    const bool english = workspace_hash ==
        "d4e326ca31eb31ddeebbae80aa3e4c8e42cc1b2419f68846760daa796d048d2b";
    const bool french = workspace_hash ==
        "8a52f3c9e825611e2e62d7c441942c9834eafb756521a35972b30e56f680df93";
    if (!english && !french && workspace_hash !=
        "b6885b91b1d9b55a7ad3484afc1ab655b9efe49a74a72d55f2edb86be9065626") return false;
    const std::uint32_t stream_address = english ? 0x1ecb9U : french ? 0x1ecb5U : 0x1ecb6U;
    const auto word = active_memory.read_linear_range(0x1e9c2, 2);
    const auto stream = active_memory.read_linear_range(stream_address, 16);
    const auto cursor = branch.read_linear_range(0x1f974, 4);
    const auto base = branch.read_linear_range(0x1f168, 4);
    const auto first = branch.read_linear_range(0x1f970, 4);
    const auto second = branch.read_linear_range(0x1f96c, 4);
    const auto mode1 = branch.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f98c});
    const auto mode2 = branch.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f98e});
    const auto matches = [&branch](std::uint32_t address, std::size_t size, std::string_view hash) {
        const auto bytes = branch.read_linear_range(address, size);
        return bytes && to_hex(sha256(*bytes)) == hash;
    };
    if (!word || read_be16(*word, 0) != (english ? 0x0437 : french ? 0x0433 : 0x0434)
        || !stream || to_hex(sha256(*stream)) !=
            "0bbe24e4d24946bbd6f801903feff2f98a43ce3b2bb832fb017d9bcd5dd664f0"
        || (*stream)[0] != 0xd1
        || !matches(0x1ff08, 48, "c350ba9939287210c6b0a0d875261584edd03595948154414a0c4521b7884714")
        || !matches(0x1ff38, 40, "25e054690ae42d35208f22865d497ff21c41575bc46ca941b0fcd3691085d759")
        || !matches(0x1fede, 16, "0c83d6d907159b6becdacff3091408f725e8c78da5b53672cb34a7edfb2ab35a")
        || !matches(0x1f60e, 8, "a182998b2d2fba07b7f955472d45ffb1ea77201f453358f9e69ec71710038f56")
        || !matches(0x1fbe6, 0x3c, "cbddd93eb43c498079e7e2175f8f7d6178c357aa6b5241631e717f9037cff414")
        || !base || !cursor || read_be32(*cursor, 0) != candidate.second_position
        || !first || read_be32(*first, 0) != 0x1f8ec
        || !second || read_be32(*second, 0) != 0x1f94c
        || !mode1 || *mode1 || !mode2 || *mode2) return false;
    const auto display_base = read_be32(*base, 0);
    if (!display_base || candidate.second_position !=
        ((display_base & 0xffff0000U) | ((display_base + 0xbfU) & 0xffffU))) return false;
    const auto lookup = branch.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, 0x1fedeU + ((*stream)[0] >> 4U)});
    if (!lookup || *lookup != 0x74) return false;
    const auto glyph = static_cast<std::uint8_t>(*lookup - 0x20U);
    NativeRuntimeEffectBatch batch{"deuteros-amiga-initializer-dispatch-"
        + std::to_string(candidate.generation), true, {}};
    for (const auto& range : {std::pair{0x1e9c2U, &*word}, std::pair{stream_address, &*stream}})
        for (std::size_t i = 0; i < range.second->size(); ++i)
            batch.effects.push_back({batch.effects.size() + 1U,
                {NativeRuntimeAddressSpace::linear, std::nullopt, range.first + i},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, (*range.second)[i]});
    if (!branch.apply(batch).accepted) return false;
    // The compressed byte's high nibble selects the first glyph. Leave the
    // glyph call pending until the complete text has a localization mapping.
    candidate.eon_initializer_dispatch_completed = true;
    candidate.initializer_dispatch_target = stream_address;
    candidate.pending_glyph_source = stream_address;
    candidate.pending_glyph_code = glyph;
    candidate.pending_glyph_destination = candidate.second_position;
    candidate.stop_before_address = 0x1ff50;
    candidate.unresolved_call_target = 0x1fbe6;
    return true;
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
            original_stage_bytes.begin() + static_cast<std::ptrdiff_t>(table_offset + 2U))
        || to_hex(sha256(original_stage_bytes.subspan(table_offset, 20))) !=
            "97e09ef5977b7166ab788a25db535572fc78e5b8972a57eeb8e28c797e0ce653") {
        throw std::runtime_error("Deuteros Eon initializer code or lookup word is not owned in runtime memory");
    }

    // The verified MOVEQ #0,D0 above is the input to $20e18.
    const auto context = resolve_deuteros_amiga_star_context(0, original_stage_bytes.subspan(table_offset, 20));
    if (!context) throw std::runtime_error("Deuteros initial star context is unowned");
    const auto table_word = context->first_ship;
    checkpoint_.generation = generation;
    checkpoint_.caller_address = caller_address;
    checkpoint_.call_address = call_address;
    checkpoint_.write_values = {{context->star_index, 0x13050, context->upper_mask,
        context->lower_mask, table_word, context->star_state}};
    checkpoint_.initializer_prefix_sha256 = std::string(initializer_prefix_sha256);
    checkpoint_.local_prefix_sha256 = std::string(local_prefix_sha256);
    checkpoint_.evidence_scope = std::move(evidence_scope);
    effects_ = {"deuteros-amiga-title-initializer-eon-"
            + std::to_string(generation), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x13006},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, context->star_index},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x13052},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, 0x13050},
        {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1301a},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, context->upper_mask},
        {4, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x13036},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, context->lower_mask},
        {5, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x13126},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, table_word},
        {6, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1304c},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, context->star_state},
    }};
}

} // namespace eon
