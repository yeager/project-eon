#include "engine/deuteros_atari_bootstrap_session.hpp"

#include "data/sha256.hpp"

#include <stdexcept>

namespace eon {

DeuterosAtariBootstrapCheckpoint DeuterosAtariBootstrapSession::checkpoint() const {
    return {
        first_stage_sha256_,
        second_stage_sha256_,
        first_stage_.entry_offset,
        entry_execution_.dispatcher_entry,
        state1_service_boundary_.xbios_selector,
        state0_raw_load_plan_.requests.size(),
        state0_duplicate_stage_prefix_.byte_count,
        state0_duplicate_stage_prefix_.direct_entry_offset,
        state0_duplicate_stage_prefix_.dispatcher_offset,
        state0_duplicate_stage_prefix_.sha256,
        state1_raw_load_plan_.requests.size(),
        state1_skipped_ascii_block_.branch_relative_offset,
        state1_skipped_ascii_block_.ascii_relative_offset,
        state1_skipped_ascii_block_.ascii_byte_count,
        state1_skipped_ascii_block_.printable_run_count,
        state1_skipped_ascii_block_.ascii_sha256,
        state5_raw_load_plan_.first_read.source_offset,
        state5_raw_load_plan_.second_read.source_offset,
        state5_state1_prefix_.source_offset,
        state5_state1_prefix_.byte_count,
        state5_state1_prefix_.sha256,
        state1_display_service_boundary_.branch_relative_offset,
        state1_display_service_boundary_.service_setup_relative_offset,
        state1_display_service_boundary_.xbios_selector,
        state1_xbios_return_observed_ ? DeuterosAtariBootstrapBoundary::state1_post_xbios_source
                                      : DeuterosAtariBootstrapBoundary::awaiting_state1_xbios,
        state1_display_service_boundary_.first_longword_argument,
        state1_display_service_boundary_.second_longword_argument,
        state1_display_service_boundary_.explicitly_pushed_bytes,
        state1_display_service_boundary_.stack_cleanup_bytes,
        state1_xbios_return_observed_
            ? std::optional<DeuterosAtariState1DisplayContinuation>{state1_display_continuation_}
            : std::nullopt,
    };
}

bool DeuterosAtariBootstrapSession::observe_state1_xbios(const DeuterosAtariXbiosObservation observation) {
    if (state1_xbios_return_observed_ || !observation.returned
        || observation.selector != state1_display_service_boundary_.xbios_selector) return false;
    state1_xbios_return_observed_ = true;
    return true;
}

DeuterosAtariBootstrapSession::DeuterosAtariBootstrapSession(
    std::vector<std::uint8_t> disk_image) {
    constexpr std::string_view expected_disk_sha256 =
        "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee";
    if (to_hex(sha256(disk_image)) != expected_disk_sha256) {
        throw std::runtime_error("Unsupported Deuteros Atari ST boot media");
    }
    DeuterosAtariDisk disk(std::move(disk_image));
    boot_ = disk.boot_profile();
    if (!boot_.has_recovered_first_stage) {
        throw std::runtime_error("Unsupported Deuteros Atari ST boot-stage path");
    }
    const auto first_stage_bytes = disk.read_sectors(boot_.first_stage_track, boot_.first_stage_side,
        boot_.first_stage_sector, boot_.first_stage_sector_count);
    first_stage_sha256_ = to_hex(sha256(first_stage_bytes));
    constexpr std::string_view expected_first_stage_sha256 =
        "dad3594c53375bd8285ef33e2d685bd38a5b38d930f2ea1305d117d63667f168";
    if (first_stage_sha256_ != expected_first_stage_sha256) {
        throw std::runtime_error("Unsupported Deuteros Atari ST first raw stage");
    }
    first_stage_ = parse_deuteros_atari_first_stage(first_stage_bytes);
    first_stage_checksum_branch_ = execute_deuteros_atari_first_stage_checksum_branch(
        first_stage_bytes, first_stage_);
    if (!first_stage_checksum_branch_.matched) {
        throw std::runtime_error("Invalid Deuteros Atari ST first raw-stage checksum");
    }
    const auto second_stage_bytes = disk.read_sectors(first_stage_.next_track, first_stage_.next_side,
        first_stage_.next_sector, first_stage_.next_sector_count);
    second_stage_sha256_ = to_hex(sha256(second_stage_bytes));
    constexpr std::string_view expected_second_stage_sha256 =
        "2489256511e857a4a1b20d413b4f869edaae1f4df7f62ce869e324cad40e81d7";
    if (second_stage_sha256_ != expected_second_stage_sha256) {
        throw std::runtime_error("Unsupported Deuteros Atari ST second raw stage");
    }
    second_stage_ = parse_deuteros_atari_second_stage(second_stage_bytes);
    first_stage_copy_execution_ = execute_deuteros_atari_first_stage_copy_prefix(
        second_stage_bytes, first_stage_, second_stage_);
    entry_execution_ = execute_deuteros_atari_second_stage_entry_prefix(
        second_stage_bytes, second_stage_);
    if (first_stage_copy_execution_.relocated_entry_address != entry_execution_.dispatcher_entry) {
        throw std::runtime_error("Inconsistent Deuteros Atari ST copied dispatcher entry");
    }
    dispatch_ = parse_deuteros_atari_dispatch(second_stage_bytes);
    state1_service_boundary_ = parse_deuteros_atari_state1_service_boundary(
        second_stage_bytes, second_stage_, dispatch_);
    // These are byte-validated static argument paths reached after the
    // second-stage hand-off. Retaining them in the live session prevents the
    // launch path from being less evidence-backed than --inspect, while still
    // not selecting a runtime vector, issuing a raw read, or calling XBIOS.
    state0_raw_load_plan_ = build_deuteros_atari_state0_raw_load_plan(second_stage_, dispatch_);
    state1_raw_load_plan_ = build_deuteros_atari_state1_raw_load_plan(second_stage_, dispatch_);
    state5_raw_load_plan_ = build_deuteros_atari_state5_raw_load_plan(second_stage_, dispatch_);
    // State 0 is not selected or loaded into a native runtime. Its first
    // source interval is nevertheless independently claimed to duplicate the
    // verified second stage, so validate that immutable relationship once and
    // retain only the resulting offsets/hash.
    std::vector<std::uint8_t> state0_bytes;
    state0_bytes.reserve(state0_raw_load_plan_.byte_count);
    for (const auto& request : state0_raw_load_plan_.requests) {
        const auto chunk = disk.read_sectors(request.track, request.side,
            request.first_sector, request.sector_count);
        state0_bytes.insert(state0_bytes.end(), chunk.begin(), chunk.end());
    }
    try {
        state0_duplicate_stage_prefix_ = parse_deuteros_atari_state0_duplicate_stage_prefix(
            state0_bytes, second_stage_bytes);
    } catch (const std::runtime_error& error) {
        throw std::runtime_error("Invalid Deuteros Atari ST state-0 duplicate-stage boundary: "
            + std::string(error.what()));
    }
    // This is a one-shot byte verification over the exact raw requests above.
    // The vector is not selected, the data is not retained, and no XBIOS call
    // is made; the resulting profile is only source offsets/opcodes/hashes.
    std::vector<std::uint8_t> state1_bytes;
    state1_bytes.reserve(state1_raw_load_plan_.byte_count);
    for (const auto& request : state1_raw_load_plan_.requests) {
        const auto chunk = disk.read_sectors(request.track, request.side,
            request.first_sector, request.sector_count);
        state1_bytes.insert(state1_bytes.end(), chunk.begin(), chunk.end());
    }
    try {
        std::vector<std::uint8_t> state5_bytes;
        state5_bytes.reserve(state5_raw_load_plan_.first_read.byte_count
            + state5_raw_load_plan_.second_read.byte_count);
        for (const auto* plan : {&state5_raw_load_plan_.first_read,
                &state5_raw_load_plan_.second_read}) {
            for (const auto& request : plan->requests) {
                const auto chunk = disk.read_sectors(request.track, request.side,
                    request.first_sector, request.sector_count);
                state5_bytes.insert(state5_bytes.end(), chunk.begin(), chunk.end());
            }
        }
        state5_state1_prefix_ = validate_deuteros_atari_state5_state1_prefix(
            state1_raw_load_plan_, state5_raw_load_plan_, state1_bytes, state5_bytes);
        state1_skipped_ascii_block_ = parse_deuteros_atari_state1_skipped_ascii_block(
            state1_bytes, state1_raw_load_plan_);
        state1_display_service_boundary_ = parse_deuteros_atari_state1_display_service_boundary(
            state1_bytes, state1_raw_load_plan_);
        state1_display_continuation_ = parse_deuteros_atari_state1_display_continuation(
            state1_bytes, state1_raw_load_plan_);
    } catch (const std::runtime_error& error) {
        throw std::runtime_error("Invalid Deuteros Atari ST state-1 static boundary: "
            + std::string(error.what()));
    }
    state5_return_ = parse_deuteros_atari_state5_return(second_stage_bytes, second_stage_, dispatch_);
    supervisor_callback_ = parse_deuteros_atari_supervisor_callback(second_stage_bytes, second_stage_);
    supervisor_callback_continuation_ = parse_deuteros_atari_supervisor_callback_continuation(
        second_stage_bytes, second_stage_, supervisor_callback_);
    post_callback_callees_ = parse_deuteros_atari_post_callback_callee_profiles(
        second_stage_bytes, second_stage_, supervisor_callback_continuation_);
    first_callee_continuation_ = parse_deuteros_atari_first_callee_continuation(
        second_stage_bytes, second_stage_, post_callback_callees_);
    second_callee_continuation_ = parse_deuteros_atari_second_callee_continuation(
        second_stage_bytes, second_stage_, post_callback_callees_);
    raw_reader_wrapper_ = parse_deuteros_atari_raw_reader_wrapper(
        second_stage_bytes, second_stage_, post_callback_callees_);
    raw_reader_call_layout_ = parse_deuteros_atari_raw_reader_call_layout(
        second_stage_bytes, second_stage_, raw_reader_wrapper_);
    direct_vector_callees_ = parse_deuteros_atari_direct_vector_callees(
        second_stage_bytes, second_stage_, dispatch_);
    direct_vector_transfer_loop_ = parse_deuteros_atari_direct_vector_transfer_loop(
        second_stage_bytes, second_stage_, direct_vector_callees_);
    direct_vector_transfer_tail_ = parse_deuteros_atari_direct_vector_transfer_tail(
        second_stage_bytes, second_stage_, direct_vector_callees_, direct_vector_transfer_loop_,
        raw_reader_wrapper_, state5_return_);
    state_selection_layout_ = parse_deuteros_atari_state_selection_layout(
        second_stage_bytes, second_stage_, dispatch_);
    state_selection_continuation_ = parse_deuteros_atari_state_selection_continuation(
        second_stage_bytes, second_stage_, state_selection_layout_, raw_reader_wrapper_);
}

} // namespace eon
