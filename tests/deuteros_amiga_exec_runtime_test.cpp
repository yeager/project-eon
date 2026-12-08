#include "engine/runtime_host.hpp"
#include "data/amiga_adf.hpp"
#include "data/deuteros_amiga_loader.hpp"
#include "data/sha256.hpp"
#include "engine/deuteros_amiga_title_hit_selection_eon_compatibility_service.hpp"
#include "engine/deuteros_amiga_title_initializer_eon_compatibility_service.hpp"
#include "engine/deuteros_amiga_trackdisk_eon_compatibility_service.hpp"
#include "platform/game_data.hpp"

#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <filesystem>
#include <unordered_map>
#include <optional>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <vector>

int test_deuteros_amiga_exec_runtime(const std::filesystem::path& root) {
    const auto releases = eon::find_release_archives(root);
    const auto release = std::ranges::find_if(releases, [](const auto& item) {
        return item.game == eon::Game::deuteros
            && item.platform == eon::Platform::amiga
            && item.language == "en";
    });
    assert(release != releases.end());

    eon::LaunchRequest request;
    request.game = release->game;
    request.platform = release->platform;
    request.release_language = release->language;
    request.release_sha256 = release->sha256;
    eon::RuntimeHost host;
    assert(host.launch_direct(request, releases).accepted());

    const auto started = host.advance(1'000);
    assert(started.opening_started && started.opening_active);
    assert(host.advance(1'019).opening.events.empty());
    assert(host.observe_input(eon::RuntimeInputObservation::opening_input_held(true))
        == eon::RuntimeInputDisposition::observed);
    assert(host.advance(1'020).opening.events.size() == 1);

    bool title_handoff = false;
    for (std::uint64_t tick = 0; tick < 128 && !title_handoff; ++tick) {
        title_handoff = host.advance(1'240 + tick * 20U).opening.title_handoff;
    }
    assert(title_handoff);
    assert(host.state() == eon::NativeSessionState::deuteros_amiga_title_program_entry);

    const auto driven = host.drive_deuteros_amiga_session(8);
    assert(driven.accepted && driven.stop_reason
            == eon::DeuterosAmigaSessionStopReason::eon_compatibility_boundary
        && driven.stop_before_address == 0x40400);
    const auto checkpoint = host.deuteros_amiga_title_exec_compatibility_checkpoint();
    assert(checkpoint && checkpoint->runtime_generation != 0
        && checkpoint->context.generation == checkpoint->runtime_generation
        && checkpoint->stop_before_address == 0x4046c
        && checkpoint->context.last_sequence == 2
        && checkpoint->provenance
            == eon::DeuterosAmigaExecCompatibilityProvenance::eon_native_kickstart_13_subset);
    const auto dependency = host.deuteros_amiga_title_dependency_chain_checkpoint();
    const std::array<eon::DeuterosAmigaTitleCustomRegisterShadowIntent, 4> expected_intents{{
        {0x40498, 0xdff000, 0x40, 0x7fff},
        {0x4049e, 0xdff000, 0x42, 0x7fff},
        {0x404a4, 0xdff000, 0x9a, 0xc000},
        {0x404aa, 0xdff000, 0x96, 0x87ff}}};
    assert(dependency && dependency->native_exec_compatibility
        && dependency->native_graphics_compatibility
        && dependency->exec.state
            == eon::DeuterosAmigaTitleExecBoundaryState::awaiting_exec_base_read
        && !dependency->exec.observed_returns[0]
        && !dependency->exec.observed_returns[1]
        && !dependency->open_library
        && dependency->native_graphics_compatibility->generation
            == dependency->native_exec_compatibility->runtime_generation
        && dependency->native_graphics_compatibility->provenance
            == eon::DeuterosAmigaGraphicsEonProvenance::eon_native_graphics_library_subset
        && dependency->native_graphics_compatibility->state
            == eon::DeuterosAmigaGraphicsEonState::stopped_before_custom_chip_boundary
        && dependency->native_graphics_compatibility->stop_before_address == 0x40498
        && dependency->native_graphics_compatibility->library_token != 0
        && dependency->native_graphics_compatibility->display_base
            == dependency->native_graphics_compatibility->allocation_base + 0x100
        && dependency->native_graphics_compatibility->display_byte_count == 0x7d00
        && !dependency->native_graphics_compatibility->title_plane_layout_established
        && !dependency->native_graphics_compatibility->observation_api_mutated
        && dependency->native_title_startup_compatibility
        && dependency->native_title_startup_compatibility->generation
            == dependency->native_graphics_compatibility->generation
        && dependency->native_title_startup_compatibility->provenance
            == eon::DeuterosAmigaTitleStartupEonProvenance::
                eon_native_custom_register_shadow_and_title_local_prefix
        && dependency->native_title_startup_compatibility->state
            == eon::DeuterosAmigaTitleStartupEonState::stopped_before_open_device
        && dependency->native_title_startup_compatibility->port_registered
        && dependency->native_title_startup_compatibility->stop_before_address == 0x1efb0
        && dependency->native_title_startup_compatibility->open_device_call_address == 0x1efb0
        && dependency->native_title_startup_compatibility->open_device_name_address == 0x1edfc
        && dependency->native_title_startup_compatibility->open_device_request_address == 0x1eefa
        && dependency->native_title_startup_compatibility->open_device_exec_vector == -0x1bc
        && dependency->native_title_startup_compatibility->open_device_return_address == 0x1efb4
        && dependency->native_title_startup_compatibility->open_device_d0 == 0
        && dependency->native_title_startup_compatibility->open_device_d1 == 0
        && !dependency->native_title_startup_compatibility->open_device_result_observed
        && !dependency->native_title_startup_compatibility->hardware_written
        && !dependency->native_title_startup_compatibility->observation_boundary_mutated
        && dependency->native_title_startup_compatibility->custom_register_intents
            == expected_intents);
    assert(dependency->native_input_device_compatibility
        && dependency->native_input_device_compatibility->generation
            == dependency->native_title_startup_compatibility->generation
        && dependency->native_input_device_compatibility->provenance
            == eon::DeuterosAmigaInputDeviceEonProvenance::
                eon_native_input_device_compatibility
        && dependency->native_input_device_compatibility->state
            == eon::DeuterosAmigaInputDeviceEonState::handler_registered
        && dependency->native_input_device_compatibility->eon_open_device_succeeded
        && dependency->native_input_device_compatibility->eon_handler_registered
        && !dependency->native_input_device_compatibility->original_open_device_result_observed
        && !dependency->native_input_device_compatibility->original_send_io_result_observed
        && !dependency->native_input_device_compatibility->sdl_event_mapping_installed
        && dependency->native_input_device_compatibility->stop_before_address == 0x1f056);
    assert(dependency->native_response_queue_compatibility
        && dependency->native_response_queue_compatibility->generation
            == dependency->native_title_startup_compatibility->generation
        && dependency->native_response_queue_compatibility->consumed_count == 0
        && dependency->native_response_queue_compatibility->empty_count == 0);
    assert(dependency->native_find_task_compatibility
        && dependency->native_find_task_compatibility->generation
            == dependency->native_title_startup_compatibility->generation
        && dependency->native_find_task_compatibility->task_address >= 0x00800000
        && dependency->native_find_task_compatibility->task_address < 0x01000000
        && dependency->native_find_task_compatibility->task_object_size == 0x20
        && dependency->native_find_task_compatibility->eon_stack_size == 0x100
        && dependency->native_find_task_compatibility->find_task_result
            == dependency->native_find_task_compatibility->task_address
        && dependency->native_find_task_compatibility->stop_before_address == 0x20708
        && !dependency->native_find_task_compatibility->amiga_os_task_layout_claimed
        && !dependency->native_find_task_compatibility->observation_boundary_mutated);
    assert(dependency->native_add_port_compatibility
        && dependency->native_add_port_compatibility->generation
            == dependency->native_find_task_compatibility->generation
        && dependency->native_add_port_compatibility->port_address == 0x2061c
        && dependency->native_add_port_compatibility->task_address
            == dependency->native_find_task_compatibility->task_address
        && dependency->native_add_port_compatibility->eon_private_registry_contains_port
        && dependency->native_add_port_compatibility->eon_message_list_initialized
        && !dependency->native_add_port_compatibility->amiga_exec_public_list_mutated
        && !dependency->native_add_port_compatibility->original_add_port_return_observed
        && !dependency->native_add_port_compatibility->observation_boundary_mutated
        && dependency->native_add_port_compatibility->continuation_address == 0x2072e
        && dependency->native_add_port_compatibility->caller_d0_value == 0
        && dependency->native_add_port_compatibility->caller_d1_value == 0);
    assert(dependency->native_trackdisk_compatibility
        && dependency->native_trackdisk_compatibility->generation
            == dependency->native_add_port_compatibility->generation
        && dependency->native_trackdisk_compatibility->disk_sha256
            == eon::DeuterosAmigaTrackdiskEonCompatibilityService::disk_sha256
        && dependency->native_trackdisk_compatibility->data_disk_sha256
            == eon::DeuterosAmigaTrackdiskEonCompatibilityService::data_disk_sha256
        && dependency->native_trackdisk_compatibility->open_device_call_address == 0x20732
        && dependency->native_trackdisk_compatibility->open_device_request_address == 0x205e4
        && dependency->native_trackdisk_compatibility->eon_open_device_result == 0
        && dependency->native_trackdisk_compatibility->completed_read_count == 0
        && dependency->native_trackdisk_compatibility->opened
        && !dependency->native_trackdisk_compatibility->disk_source_mutated
        && !dependency->native_trackdisk_compatibility->original_open_device_result_observed
        && !dependency->native_trackdisk_compatibility->original_exec_boundary_mutated
        && dependency->native_trackdisk_compatibility->stop_before_address == 0x404ce
        && dependency->native_trackdisk_compatibility->second_open_device_call_address == 0x2079c
        && dependency->native_trackdisk_compatibility->second_open_device_request_address == 0x2063e
        && dependency->native_trackdisk_compatibility->second_open_device_unit == 1
        && dependency->native_trackdisk_compatibility->second_open_device_call_verified
        && dependency->native_trackdisk_compatibility->data_disk_opened
        && dependency->native_trackdisk_compatibility->eon_data_open_device_result == 0
        && dependency->native_trackdisk_compatibility->data_disk_open_result_is_eon_policy
        && !dependency->native_trackdisk_compatibility->original_data_open_device_result_observed
        && dependency->native_add_port_compatibility->eon_private_registry_contains_second_port
        && dependency->native_add_port_compatibility->second_message_list_initialized
        && dependency->native_add_port_compatibility->second_continuation_address == 0x2079c);
    assert(dependency->native_post_exec_graphics_compatibility
        && dependency->native_post_exec_graphics_compatibility->generation
            == dependency->native_trackdisk_compatibility->generation
        && dependency->native_post_exec_graphics_compatibility->call_address == 0x403e0
        && dependency->native_post_exec_graphics_compatibility->palette_target_token == 0x12e12
        && dependency->native_post_exec_graphics_compatibility->palette_source_address == 0x1ed24
        && dependency->native_post_exec_graphics_compatibility->color_count == 20
        && dependency->native_post_exec_graphics_compatibility->palette_source_sha256
            == eon::DeuterosAmigaPostExecGraphicsEonCompatibilityService::palette_sha256
        && dependency->native_post_exec_graphics_compatibility->state_init_entry == 0x20510
        && dependency->native_post_exec_graphics_compatibility->copied_word_source_value == 0
        && dependency->native_post_exec_graphics_compatibility->copied_word_source_file_offset == 0x7b276
        && dependency->native_post_exec_graphics_compatibility->loaded_stage_sha256
            == "48d65260e9b5f5cbf8d8b3675a178c81b8764810b61a6a2539a56dcb40a8de03"
        && dependency->native_post_exec_graphics_compatibility->copied_word_from_hash_bound_title_image
        && dependency->native_post_exec_graphics_compatibility->state_init_return_completed
        && dependency->native_post_exec_graphics_compatibility->return_address == 0x40400
        && dependency->native_post_exec_graphics_compatibility->stop_before_address == 0x40400
        && dependency->native_post_exec_graphics_compatibility->load_rgb4_return_is_void
        && !dependency->native_post_exec_graphics_compatibility->viewport_layout_claimed
        && !dependency->native_post_exec_graphics_compatibility->display_copy_claimed
        && !dependency->native_post_exec_graphics_compatibility->observation_api_mutated);
    const auto memory = host.native_runtime_memory_checkpoint();
    assert(memory);
    std::unordered_map<std::uint32_t, std::uint8_t> linear_memory;
    linear_memory.reserve(memory->initialized_bytes.size());
    for (const auto& cell : memory->initialized_bytes) {
        if (cell.location.address_space == eon::NativeRuntimeAddressSpace::linear
            && !cell.location.segment) {
            linear_memory.emplace(static_cast<std::uint32_t>(cell.location.offset),
                cell.value);
        }
    }
    const auto find_byte = [&](const std::uint32_t address) -> std::optional<std::uint8_t> {
        const auto found = linear_memory.find(address);
        return found == linear_memory.end() ? std::nullopt : std::optional{found->second};
    };
    const auto find_u32 = [&](const std::uint32_t address) -> std::optional<std::uint32_t> {
        const auto first = find_byte(address);
        const auto second = find_byte(address + 1U);
        const auto third = find_byte(address + 2U);
        const auto fourth = find_byte(address + 3U);
        if (!first || !second || !third || !fourth) return std::nullopt;
        return (static_cast<std::uint32_t>(*first) << 24U)
            | (static_cast<std::uint32_t>(*second) << 16U)
            | (static_cast<std::uint32_t>(*third) << 8U)
            | *fourth;
    };
    assert(find_u32(0x12fec)
            == dependency->native_graphics_compatibility->library_token
        && find_u32(0x12ff4)
            == dependency->native_graphics_compatibility->display_base);
    assert(find_byte(0x202c4) == 0 && find_byte(0x202c5) == 0
        && find_byte(0x2027e) == 0xf6 && find_byte(0x2027f) == 0x90
        && find_byte(0x2027c) == 0 && find_byte(0x2027d) == 0
        && find_u32(0x20280) == 1);
    assert(find_u32(0x20630) == 0x20634
        && find_u32(0x20634) == 0
        && find_u32(0x20638) == 0x20630
        && find_u32(0x20698) == 0x205e4
        && find_u32(0x206a0) == 0x205e4
        && find_u32(0x2069c) == 0x2063e
        && find_u32(0x2066e) == 0xffffffffU
        && find_byte(0x2065c) == 0
        && find_u32(0x1f97c) == 0x1c482
        && find_u32(0x205f2) == 0x2061c);
    assert(find_u32(0x20614) == 0xffffffffU
        && find_byte(0x20602) == 0
        && find_byte(0x2067e) == 4 && find_byte(0x2067f) == 0x7f
        && find_u32(0x20680) == 0x206ac
        && find_byte(0x20685) == 1
        && find_u32(0x20686)
            == dependency->native_find_task_compatibility->task_address);
    constexpr std::string_view trackdisk_name = "trackdisk.device";
    for (std::size_t index = 0; index < trackdisk_name.size(); ++index) {
        assert(find_byte(0x206ac + static_cast<std::uint32_t>(index))
            == static_cast<std::uint8_t>(trackdisk_name[index]));
    }
    assert(find_byte(0x206ac + static_cast<std::uint32_t>(trackdisk_name.size())) == 0
        && find_u32(0x205f2) == 0x2061c
        && find_u32(0x205f8) == 0 && find_u32(0x205fc) == 0
        && find_byte(0x20600) == 0 && find_byte(0x20601) == 0
        && find_byte(0x20602) == 0 && find_byte(0x20603) == 0
        && find_byte(0x2072e) == 0x2c && find_byte(0x2072f) == 0x78
        && find_byte(0x20730) == 0 && find_byte(0x20731) == 4
        && find_byte(0x20732) == 0x4e && find_byte(0x20733) == 0xae
        && find_byte(0x20734) == 0xfe && find_byte(0x20735) == 0x44);
    assert(find_u32(0x1ef5e) == 0
        && find_byte(0x1ef62) == 0
        && find_u32(0x1eeec) == 0x1eef0
        && find_u32(0x1eef0) == 0
        && find_u32(0x1eef4) == 0x1eeec
        && find_u32(0x1ef08) == 0x1eed8);
    assert(find_byte(0x20624) == 4 && find_byte(0x20625) == 0x7f
        && find_u32(0x20626) == 0x206ac && find_byte(0x2062b) == 1
        && find_u32(0x2062c)
            == dependency->native_find_task_compatibility->task_address
        && find_u32(dependency->native_find_task_compatibility->saved_d0_address)
            == dependency->native_find_task_compatibility->task_address);
    const auto empty_before = host.native_runtime_memory_checkpoint();
    assert(empty_before);
    const auto empty_call = host.observe_deuteros_amiga_response_queue_call({
        dependency->native_response_queue_compatibility->generation, 1, 0x40638, 0x1f238, 0x4063e,
        std::string(eon::DeuterosAmigaResponseQueueEonCompatibilityService::caller_sha256)});
    const auto empty_after = host.native_runtime_memory_checkpoint();
    assert(empty_call.accepted
        && empty_call.disposition == eon::DeuterosAmigaResponseQueueEonDisposition::returned_empty
        && empty_call.response_low_byte == 0
        && empty_call.pending_count_before == 0 && empty_call.pending_count_after == 0
        && empty_after && empty_after->initialized_bytes == empty_before->initialized_bytes
        && empty_after->applied_batch_count == empty_before->applied_batch_count
        && empty_call.checkpoint.empty_count == 1);
    const auto title_buffer = [&] {
        std::vector<std::uint8_t> bytes;
        bytes.reserve(dependency->native_graphics_compatibility->display_byte_count);
        for (std::uint32_t offset = 0;
             offset < dependency->native_graphics_compatibility->display_byte_count; ++offset) {
            const auto value = find_byte(
                dependency->native_graphics_compatibility->display_base + offset);
            assert(value);
            bytes.push_back(*value);
        }
        return bytes;
    }();
    assert(std::ranges::all_of(title_buffer, [](const auto value) { return value == 0; }));
    const auto mouse_motion = host.observe_deuteros_amiga_sdl_input_event({
        eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_motion,
        0, 0, 0, 32, 24, false});
    assert(mouse_motion.accepted && mouse_motion.selection_checkpoint
        && mouse_motion.title_hit_selection
        && mouse_motion.title_hit_selection->selector_entry_address == 0x223f0
        && mouse_motion.title_hit_selection->selector_index == 1
        && mouse_motion.title_hit_selection->caller_indirect_call_address == 0x2238e
        && mouse_motion.title_hit_selection->stop_before_address == 0x2247e
        && !mouse_motion.title_hit_selection_boundary);
    const auto mouse_click = host.observe_deuteros_amiga_sdl_input_event({
        eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_down,
        0, 1, 0x2000, 32, 64, false});
    assert(mouse_click.accepted && mouse_click.title_hit_selection
        && mouse_click.title_hit_selection->selector_index == 7
        && mouse_click.title_hit_selection->selector_identity == 0x04
        && mouse_click.title_hit_selection->dispatch_target == 0x20cfe
        && mouse_click.title_hit_selection->caller_indirect_call_address == 0x2238e
        && mouse_click.checkpoint.last_event_code == 0x68
        && mouse_click.disposition
            == eon::DeuterosAmigaInputDeviceEonHostEventDisposition::wrote_rawmouse_state
        && mouse_click.title_pre_dispatch
        && mouse_click.title_pre_dispatch->action_target == 0x20cfe
        && mouse_click.title_initializer_eon_candidate
        && mouse_click.title_initializer_eon_candidate->caller_address == 0x22354
        && mouse_click.title_initializer_eon_candidate->call_address == 0x2238e
        && mouse_click.title_initializer_eon_candidate->selected_selector_index == 7
        && mouse_click.title_initializer_eon_candidate->selected_selector_identity == 0x04
        && mouse_click.title_initializer_eon_candidate->selected_action_target == 0x20cfe
        && mouse_click.title_initializer_eon_candidate->evidence_scope
            == "title-hit-selected-initializer-prefix"
        && mouse_click.title_initializer_eon_candidate->stop_before_address == 0x20e6a
        && mouse_click.title_initializer_eon_candidate->unresolved_call_target == 0x1fb9a
        && mouse_click.title_initializer_eon_candidate->title_action_candidate
        && mouse_click.title_initializer_eon_candidate->eon_branch_only
        && !mouse_click.title_initializer_eon_candidate->merged_into_observed_guest_state
        && !mouse_click.title_initializer_eon_candidate->title_action_call_executed
        && !mouse_click.title_initializer_eon_candidate->gameplay_action_selection);

    // Continue only the detached Eon click candidate when the exact original
    // Disk 1 extents and selector-selected copy establish the first command.
    constexpr std::string_view disk_sha =
        "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38";
    const auto disk_asset = eon::extract_verified_release_asset(*release, disk_sha);
    assert(disk_asset && disk_asset->size() == eon::AmigaAdf::standard_size);
    const eon::AmigaAdf original_disk{std::span<const std::uint8_t>(*disk_asset)};
    const auto load_plan = eon::parse_deuteros_amiga_load_plan(original_disk);
    const auto original_stage = original_disk.bytes(
        load_plan.title_stage.disk_offset, load_plan.title_stage.length);
    const auto action_profile = eon::parse_deuteros_amiga_title_action_dispatch_profile(
        original_disk, load_plan);
    eon::NativeRuntimeMemory click_branch;
    eon::NativeRuntimeEffectBatch stage_image{"deuteros-test-original-title-stage", true, {}};
    stage_image.effects.reserve(original_stage.size());
    for (std::size_t index = 0; index < original_stage.size(); ++index) {
        stage_image.effects.push_back({index + 1U,
            {eon::NativeRuntimeAddressSpace::linear, std::nullopt,
                load_plan.title_stage.destination + index},
            eon::MemoryTransferElementWidth::byte, eon::NativeRuntimeByteOrder::big_endian,
            original_stage[index]});
    }
    assert(click_branch.apply(stage_image).accepted);
    assert(click_branch.apply({"deuteros-test-eon-dispatch-table-base", true, {
        {1, {eon::NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f97c},
            eon::MemoryTransferElementWidth::longword, eon::NativeRuntimeByteOrder::big_endian,
            0x1c482}}}).accepted);
    assert(click_branch.apply({"deuteros-test-eon-pointer", true, {
        {1, {eon::NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffc8},
            eon::MemoryTransferElementWidth::word, eon::NativeRuntimeByteOrder::big_endian, 32},
        {2, {eon::NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffce},
            eon::MemoryTransferElementWidth::word, eon::NativeRuntimeByteOrder::big_endian, 64}}}).accepted);
    eon::DeuterosAmigaTitleHitSelectionEonCompatibilityService branch_hit(1);
    const auto branch_selection = branch_hit.advance(1, 0x223f0, action_profile,
        original_stage, load_plan.title_stage.destination, click_branch);
    assert(branch_selection.accepted && branch_selection.outcome
        && branch_selection.outcome->selector_index == 7
        && branch_selection.outcome->selector_identity == 0x04
        && branch_selection.outcome->dispatch_target == 0x20cfe);
    const auto branch_pre_dispatch = branch_hit.advance_pre_dispatch(1,
        *branch_selection.outcome, action_profile, original_stage,
        load_plan.title_stage.destination, click_branch);
    assert(branch_pre_dispatch.accepted && branch_pre_dispatch.outcome);
    eon::DeuterosAmigaTitleInitializerEonCompatibilityService initializer(
        1, *branch_selection.outcome, *branch_pre_dispatch.outcome,
        action_profile, original_stage, click_branch);
    assert(click_branch.apply(initializer.effects()).accepted);
    auto action_candidate = initializer.checkpoint();

    eon::DeuterosAmigaTrackdiskEonCompatibilityService disk_policy(original_disk);
    assert(disk_policy.open_device({0x20732, -0x1bc, 0x206ac,
        "trackdisk.device", 0x205e4, 0, 0, 0x20736}).accepted);
    const auto media = disk_policy.read_title_load_media(0x205e4);
    assert(media.accepted && media.bytes.size() == 0x5800
        && media.source_disk_sha256 == disk_sha && !media.original_doio_payload_observed);
    eon::NativeRuntimeMemory active_memory = click_branch;
    eon::NativeRuntimeEffectBatch media_load{"deuteros-test-eon-disk1-read", true, {}};
    media_load.effects.reserve(media.bytes.size());
    for (std::size_t index = 0; index < media.bytes.size(); ++index) {
        media_load.effects.push_back({index + 1U,
            {eon::NativeRuntimeAddressSpace::linear, std::nullopt,
                media.destination_address + index},
            eon::MemoryTransferElementWidth::byte, eon::NativeRuntimeByteOrder::big_endian,
            media.bytes[index]});
    }
    assert(active_memory.apply(media_load).accepted);
    const auto selected_source = active_memory.read_linear_range(0x29540, 0x2880);
    assert(selected_source);
    eon::NativeRuntimeEffectBatch selected_copy{"deuteros-test-eon-selected-copy", true, {}};
    selected_copy.effects.reserve(selected_source->size());
    for (std::size_t index = 0; index < selected_source->size(); ++index) {
        selected_copy.effects.push_back({index + 1U,
            {eon::NativeRuntimeAddressSpace::linear, std::nullopt, 0x1c482U + index},
            eon::MemoryTransferElementWidth::byte, eon::NativeRuntimeByteOrder::big_endian,
            (*selected_source)[index]});
    }
    assert(active_memory.apply(selected_copy).accepted);
    const auto active_table_word_bytes = active_memory.read_linear_range(0x1c674, 2);
    assert(active_table_word_bytes);
    const auto active_table_word = static_cast<std::uint16_t>(
        (static_cast<std::uint16_t>((*active_table_word_bytes)[0]) << 8U)
        | (*active_table_word_bytes)[1]);
    const auto active_target = static_cast<std::uint32_t>(0x1c482
        + static_cast<std::int16_t>(active_table_word));
    assert(active_target == 0x1cc82);
    const auto command_bytes = active_memory.read_linear_range(active_target, 11);
    assert(command_bytes && eon::to_hex(eon::sha256(*command_bytes))
        == "4ab1f73ebb6abe3ed3eb4bf093c268c6019bf834fedd00ba19201bd0b9b897f5"
        && (*command_bytes)[0] == 0x20);
    eon::DeuterosAmigaTrackdiskEonCheckpoint load_checkpoint;
    load_checkpoint.generation = 1;
    load_checkpoint.disk_sha256 = std::string(disk_sha);
    load_checkpoint.title_load_media_staged_by_eon = true;
    load_checkpoint.title_load_media_bytes = 0x5800;
    load_checkpoint.title_load_media_sha256 = eon::to_hex(eon::sha256(media.bytes));
    load_checkpoint.title_load_selector_observed = true;
    load_checkpoint.title_load_selector_value = 3;
    load_checkpoint.title_load_copy_staged_by_eon = true;
    load_checkpoint.title_load_copy_source_address = 0x29540;
    load_checkpoint.title_load_copy_destination_address = 0x1c482;
    load_checkpoint.title_load_copy_bytes = 0x2880;
    load_checkpoint.active_dispatch_table_base = 0x1c482;
    load_checkpoint.active_dispatch_table_word = active_table_word;
    load_checkpoint.active_dispatch_table_word_sha256 =
        eon::to_hex(eon::sha256(*active_table_word_bytes));
    load_checkpoint.active_dispatch_table_target = active_target;
    load_checkpoint.eon_command_stream_loaded = true;
    load_checkpoint.eon_command_stream_address = active_target;
    load_checkpoint.eon_command_stream_bytes = 11;
    load_checkpoint.eon_command_stream_sha256 = eon::to_hex(eon::sha256(*command_bytes));
    const auto active_checksum = active_memory.diagnostics().checksum;
    const auto branch_checksum_before_command = click_branch.diagnostics().checksum;
    eon::DeuterosAmigaTitleInitializerEonCompatibilityService::
        advance_first_command_candidate(action_candidate, load_checkpoint,
            active_memory, click_branch);
    assert(action_candidate.eon_command_candidate
        && action_candidate.command_stream_address == 0x1cc82
        && action_candidate.command_opcode == 0x20
        && action_candidate.command_opcode_address == 0x1cc82
        && action_candidate.command_call_address == 0x1fac2
        && action_candidate.command_call_target == 0x1fbe6
        && action_candidate.stop_before_address == 0x1fac2
        && action_candidate.unresolved_call_target == 0x1fbe6
        && !action_candidate.original_command_bytes_observed
        && !action_candidate.title_action_call_executed
        && !action_candidate.gameplay_action_selection
        && click_branch.diagnostics().checksum != branch_checksum_before_command
        && active_memory.diagnostics().checksum == active_checksum);
    auto rejected_load = load_checkpoint;
    rejected_load.title_load_selector_observed = false;
    auto invalid_candidate = initializer.checkpoint();
    auto invalid_branch = click_branch;
    const auto invalid_branch_checksum = invalid_branch.diagnostics().checksum;
    bool invalid_load_rejected = false;
    try {
        eon::DeuterosAmigaTitleInitializerEonCompatibilityService::
            advance_first_command_candidate(invalid_candidate, rejected_load,
                active_memory, invalid_branch);
    } catch (const std::runtime_error&) {
        invalid_load_rejected = true;
    }
    assert(invalid_load_rejected && !invalid_candidate.eon_command_candidate
        && invalid_branch.diagnostics().checksum == invalid_branch_checksum
        && active_memory.diagnostics().checksum == active_checksum);
    const auto initializer_candidate = host.observe_deuteros_amiga_sdl_input_event({
        eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_motion,
        0, 0, 0, 32, 64, false});
    assert(initializer_candidate.accepted && initializer_candidate.title_hit_selection
        && initializer_candidate.title_hit_selection->map_slot == 6
        && initializer_candidate.title_hit_selection->selector_identity == 0x04
        && initializer_candidate.title_hit_selection->selector_index == 7
        && initializer_candidate.title_hit_selection->dispatch_target == 0x20cfe);
    const auto unmapped_button = host.observe_deuteros_amiga_sdl_input_event({
        eon::DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_down,
        0, 2, 0, 32, 64, false});
    assert(unmapped_button.accepted && !unmapped_button.title_hit_selection
        && unmapped_button.disposition
            == eon::DeuterosAmigaInputDeviceEonHostEventDisposition::ignored_by_eon_mapping);
    const auto key_down = host.observe_deuteros_amiga_sdl_input_event({
        eon::DeuterosAmigaInputDeviceEonHostEventKind::physical_key_down,
        4, 0, 0, 0, 0, false}); // SDL physical A -> Eon Amiga rawkey $20.
    assert(key_down.accepted && key_down.disposition
        == eon::DeuterosAmigaInputDeviceEonHostEventDisposition::queued_rawkey
        && key_down.checkpoint.sdl_event_mapping_installed
        && key_down.checkpoint.last_event_class == 1
        && key_down.checkpoint.last_event_code == 0x20
        && key_down.queued_byte.has_value()
        && key_down.title_response_loop_step
        && key_down.title_response_loop_step->call_address == 0x40638
        && key_down.title_response_loop_step->response_low_byte == *key_down.queued_byte
        && key_down.title_response_loop_step->next_address == 0x40574
        && key_down.title_response_loop_step->stopped_at_external_boundary
        && !key_down.checkpoint.original_open_device_result_observed
        && !key_down.checkpoint.original_send_io_result_observed);
    const auto queue_generation = key_down.checkpoint.generation;
    const auto after_consume_dependency = host.deuteros_amiga_title_dependency_chain_checkpoint();
    assert(after_consume_dependency && after_consume_dependency->native_input_device_compatibility
        && after_consume_dependency->native_input_device_compatibility->pending_rawkey_count == 0
        && after_consume_dependency->native_response_queue_compatibility
        && after_consume_dependency->native_response_queue_compatibility->consumed_count == 1
        && after_consume_dependency->native_response_queue_compatibility
            ->title_loop_stopped_at_outer_boundary
        && after_consume_dependency->native_response_queue_compatibility
            ->title_loop_next_address == 0x40574);
    const auto rejected_call_before = host.native_runtime_memory_checkpoint();
    const auto rejected_call = host.observe_deuteros_amiga_response_queue_call({
        queue_generation, 2, 0x40663, 0x1f238, 0x40669,
        std::string(eon::DeuterosAmigaResponseQueueEonCompatibilityService::caller_sha256)});
    const auto rejected_call_after = host.native_runtime_memory_checkpoint();
    assert(!rejected_call.accepted && rejected_call_before && rejected_call_after
        && rejected_call_after->initialized_bytes == rejected_call_before->initialized_bytes
        && rejected_call_after->applied_batch_count == rejected_call_before->applied_batch_count);
    constexpr std::array<std::pair<std::uint16_t, std::uint16_t>, 19> physical_rows{{
        {5, 0x35}, {6, 0x33}, {20, 0x10}, {30, 0x01}, {39, 0x0a}, {44, 0x40},
        {53, 0x00}, {45, 0x0b}, {46, 0x0c}, {47, 0x1a}, {48, 0x1b},
        {51, 0x29}, {52, 0x2a}, {42, 0x41}, {43, 0x42},
        {82, 0x4c}, {81, 0x4d}, {80, 0x4f}, {79, 0x4e}}};
    for (const auto& [scancode, rawkey] : physical_rows) {
        const auto row = host.observe_deuteros_amiga_sdl_input_event({
            eon::DeuterosAmigaInputDeviceEonHostEventKind::physical_key_down,
            scancode, 0, 0, 0, 0, false});
        assert(row.accepted && row.disposition
            == eon::DeuterosAmigaInputDeviceEonHostEventDisposition::queued_rawkey
            && row.checkpoint.last_event_code == rawkey
            && row.queued_byte.has_value());
    }
    const auto key_up = host.observe_deuteros_amiga_sdl_input_event({
        eon::DeuterosAmigaInputDeviceEonHostEventKind::physical_key_up,
        4, 0, 0, 0, 0, false});
    assert(key_up.accepted && key_up.disposition
        == eon::DeuterosAmigaInputDeviceEonHostEventDisposition::callback_returned_without_queue
        && key_up.checkpoint.last_event_code == 0xa0
        && key_up.checkpoint.rawkey_queue_write_count == 20);
    const auto fabricated_observation = host.observe_deuteros_amiga_title_open_library_return(
        {3, 0x1ed80, 0x1ed02, 4, 0x1ed8c, -0x228, 0x1ed90,
            dependency->native_graphics_compatibility->library_token, 0x2000});
    assert(!fabricated_observation.accepted);
    const auto rejected_chip_observation = host.observe_deuteros_amiga_title_custom_chip_write(
        {4, 0x40498, 0xdff000, 0x40, 0x7fff});
    assert(!rejected_chip_observation.accepted);
    const auto after_rejection = host.deuteros_amiga_title_dependency_chain_checkpoint();
    assert(after_rejection && !after_rejection->open_library
        && after_rejection->native_graphics_compatibility
        && after_rejection->native_graphics_compatibility->generation
            == dependency->native_graphics_compatibility->generation
        && after_rejection->native_graphics_compatibility->allocation_base
            == dependency->native_graphics_compatibility->allocation_base
        && after_rejection->native_graphics_compatibility->display_base
            == dependency->native_graphics_compatibility->display_base
        && after_rejection->native_title_startup_compatibility
        && after_rejection->native_title_startup_compatibility->custom_register_intents
            == dependency->native_title_startup_compatibility->custom_register_intents
        && after_rejection->observed_custom_chip_write_count == 0);

    host.begin_source_revocation();
    assert(!host.deuteros_amiga_title_exec_compatibility_checkpoint());
    const auto revoked = host.advance_deuteros_amiga_title_exec_compatibility();
    assert(!revoked.accepted && !revoked.error.empty());
    host.finish_source_revocation();
    assert(host.is_menu()
        && !host.deuteros_amiga_title_exec_compatibility_checkpoint()
        && !host.deuteros_amiga_title_dependency_chain_checkpoint());
    return 0;
}
