#include "engine/release_runtime.hpp"
#include "engine/release_runtime_capability.hpp"
#include "engine/millennium_dos_video_function_31_session.hpp"
#include "engine/millennium_dos_video_function_nineteen_eon_compatibility.hpp"
#include "engine/deuteros_amiga_owned_alternate_renderer.hpp"
#include "engine/deuteros_amiga_owned_commands.hpp"
#include "engine/deuteros_amiga_owned_optional_resource.hpp"

#include "platform/game_data.hpp"
#include "data/reference_trace.hpp"
#include "data/reference_trace_registry.hpp"
#include "data/sha256.hpp"
#include "data/fat12.hpp"
#include "data/function_map.hpp"
#include "data/native_code_image_admission.hpp"
#include "data/m68k_executor.hpp"
#include "data/millennium_dos_bitmap.hpp"
#include "data/millennium_dos_gameplay_screen.hpp"
#include "data/millennium_dos_lib.hpp"
#include "data/millennium_dos_title_presentation.hpp"

#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <limits>
#include <map>
#include <stdexcept>
#include <utility>

namespace eon {

std::string_view release_runtime_admission_label(const ReleaseRuntimeAdmission admission) {
    switch (admission) {
    case ReleaseRuntimeAdmission::unselected: return "NOT SELECTED";
    case ReleaseRuntimeAdmission::active: return "READY";
    case ReleaseRuntimeAdmission::identity_rejected: return "REJECTED: IDENTITY";
    case ReleaseRuntimeAdmission::archive_rejected: return "REJECTED: ARCHIVE HASH";
    case ReleaseRuntimeAdmission::adapter_rejected: return "REJECTED: ADAPTER";
    }
    return "REJECTED: ADAPTER";
}

std::string_view release_runtime_rejection_label(const ReleaseRuntimeRejection rejection) {
    switch (rejection) {
    case ReleaseRuntimeRejection::none: return "NONE";
    case ReleaseRuntimeRejection::launch_identity: return "LAUNCH IDENTITY";
    case ReleaseRuntimeRejection::original_media: return "ORIGINAL MEDIA";
    case ReleaseRuntimeRejection::runtime_capability: return "RUNTIME CAPABILITY";
    case ReleaseRuntimeRejection::adapter_construction: return "ADAPTER CONSTRUCTION";
    case ReleaseRuntimeRejection::input_contract: return "INPUT CONTRACT";
    case ReleaseRuntimeRejection::child_session: return "CHILD SESSION";
    case ReleaseRuntimeRejection::lifecycle_transition: return "LIFECYCLE TRANSITION";
    }
    return "ADAPTER CONSTRUCTION";
}

namespace {

// Some native main-stage waits are represented by lifecycle state before a
// detailed dependency checkpoint receives its next externally observed call.
// Keep their instruction addresses in one audited map so the SDL/front-end
// diagnostic reports a useful boundary without turning it into an emulated
// service or an inferred input event.
[[nodiscard]] std::uint32_t main_stage_external_stop_address(
    const DeuterosAmigaMainStageState state) {
    switch (state) {
    case DeuterosAmigaMainStageState::awaiting_2099e_exec_return: return 0x2099e;
    case DeuterosAmigaMainStageState::awaiting_209ca_exec_return: return 0x209ca;
    case DeuterosAmigaMainStageState::awaiting_209f0_exec_return: return 0x209f0;
    case DeuterosAmigaMainStageState::terminal_209fa_spin: return 0x209fa;
    case DeuterosAmigaMainStageState::awaiting_cia_a_bit_set: return 0x217e4;
    case DeuterosAmigaMainStageState::awaiting_initial_resource_load: return 0x21276;
    case DeuterosAmigaMainStageState::awaiting_initial_loop_service_return: return 0x21310;
    case DeuterosAmigaMainStageState::awaiting_first_loop_graphics_return: return 0x21310;
    case DeuterosAmigaMainStageState::awaiting_second_loop_graphics_return: return 0x2132a;
    case DeuterosAmigaMainStageState::awaiting_loop_request_service: return 0x208b4;
    case DeuterosAmigaMainStageState::awaiting_optional_resource_cia: return 0x22330;
    default: return 0;
    }
}

[[nodiscard]] std::uint32_t main_stage_stop_address(
    const DeuterosAmigaTitleDependencyChainCheckpoint& checkpoint) {
    return checkpoint.stop_before_address != 0
        ? checkpoint.stop_before_address
        : main_stage_external_stop_address(checkpoint.main_stage_state);
}

struct DeuterosCiaPrefixResult {
    std::uint32_t data_register_zero = 0;
    std::uint8_t port_value = 0;
};

[[nodiscard]] DeuterosCiaPrefixResult execute_deuteros_cia_prefix(
    const std::span<const std::uint8_t> code, const std::uint8_t prior_port_value,
    const std::uint16_t source_word, const std::uint32_t initial_d0 = 0) {
    if (code.size() != 14U) {
        throw std::runtime_error("Deuteros CIA prefix source is unavailable");
    }
    std::array<std::uint8_t, 2> source_word_bytes{
        static_cast<std::uint8_t>(source_word >> 8U),
        static_cast<std::uint8_t>(source_word)};
    std::array<std::uint8_t, 1> port_byte{prior_port_value};
    std::array<m68k::MemoryRange, 2> execution_memory{{
        {0x21704, source_word_bytes, false},
        {0xbfe001, port_byte, true}}};
    m68k::MachineState initial;
    initial.pc = 0x217e4;
    initial.data[0] = initial_d0;
    const auto execution = m68k::execute(code, 0x217e4, initial,
        execution_memory, 3U, 0x217f2);
    const auto expected_port = static_cast<std::uint8_t>(prior_port_value | 0x02U);
    auto expected_sr = static_cast<std::uint16_t>(initial.sr & 0xfff0U);
    if ((source_word & 0x8000U) != 0U) expected_sr |= 0x0008U;
    if (source_word == 0U) expected_sr |= 0x0004U;
    if (execution.reason != m68k::StopReason::requested_address
        || execution.instructions_executed != 2U || execution.state.pc != 0x217f2
        || static_cast<std::uint16_t>(execution.state.data[0]) != source_word
        || execution.state.sr != expected_sr || port_byte[0] != expected_port) {
        throw std::runtime_error("Deuteros CIA prefix did not reach the owned call boundary");
    }
    return {execution.state.data[0], port_byte[0]};
}

} // namespace

bool ReleaseRuntimeCoordinator::acquire(const ResolvedLaunchRequest& launch) {
    reset();
    // A launcher card can produce this object only through exact hash
    // resolution, but make that invariant explicit at the runtime boundary
    // too. A stale or forged DTO may never retain a previous source.
    if (!launch.request.game || !launch.request.platform || !launch.request.release_sha256
        || !launch.request.release_language
        || *launch.request.game != launch.release.game
        || *launch.request.platform != launch.release.platform
        || *launch.request.release_sha256 != launch.release.sha256
        || *launch.request.release_language != launch.release.language) {
        admission_ = ReleaseRuntimeAdmission::identity_rejected;
        rejection_ = ReleaseRuntimeRejection::launch_identity;
        return false;
    }
    if (!release_runtime_capability_manifest_is_valid()) {
        admission_ = ReleaseRuntimeAdmission::adapter_rejected;
        rejection_ = ReleaseRuntimeRejection::runtime_capability;
        return false;
    }
    std::optional<VerifiedReleaseMedia> media;
    try {
        media = VerifiedReleaseMedia::open(launch.release);
    } catch (...) {
        admission_ = ReleaseRuntimeAdmission::archive_rejected;
        rejection_ = ReleaseRuntimeRejection::original_media;
        return false;
    }
    if (!verified_release_media_has_declared_profile_ranges(*media)) {
        // A whole-container hash is necessary but not sufficient for an
        // adapter: every parser interval it could report must still name an
        // exact available leaf within the just-admitted media snapshot.
        admission_ = ReleaseRuntimeAdmission::adapter_rejected;
        rejection_ = ReleaseRuntimeRejection::runtime_capability;
        return false;
    }
    if (!function_map_entries_are_attested_by_media(*media)) {
        // The F10/CLI function map is only meaningful when every displayed
        // source-span digest is recomputed from this exact admitted media
        // snapshot. Do not let diagnostics silently outlive a changed parser
        // range or a detached original leaf.
        admission_ = ReleaseRuntimeAdmission::adapter_rejected;
        rejection_ = ReleaseRuntimeRejection::runtime_capability;
        return false;
    }
    const auto capability = release_runtime_capability_for(launch.release);
    if (!capability) {
        admission_ = ReleaseRuntimeAdmission::identity_rejected;
        rejection_ = ReleaseRuntimeRejection::runtime_capability;
        return false;
    }
    // A recognised original is not automatically a runnable target.  This
    // explicit gate retains Spanish Millennium DOS for preservation scans
    // while ensuring no parser, title pixels, input path, or session can be
    // reached through the native runtime by accident.
    if (capability->adapter == ReleaseRuntimeAdapter::preservation_only) {
        admission_ = ReleaseRuntimeAdmission::adapter_rejected;
        rejection_ = ReleaseRuntimeRejection::runtime_capability;
        return false;
    }
    // Construct one typed adapter into local storage before publishing the
    // new identity. A failed leaf/parser admission must not leave a previous
    // adapter or a half-built replacement observable to SDL.
    std::optional<MillenniumDosRuntimeAssets> millennium_dos;
    std::unique_ptr<MillenniumDosSoundSelectionSession> millennium_dos_sound_selection;
    std::unique_ptr<MillenniumDosTitleSession> millennium_dos_title;
    std::optional<MillenniumDosNativeProcessAdmission> millennium_dos_native_process;
    std::unique_ptr<MillenniumAmigaBootstrapSession> millennium_amiga;
    std::optional<MillenniumAmigaBootstrapRelocatorSession> millennium_amiga_relocator;
    NativeRuntimeMemory runtime_memory;
    std::unique_ptr<MillenniumAtariBootstrapSession> millennium_atari;
    std::optional<MillenniumAtariConfigConsumerSession> millennium_atari_config_consumer;
    std::optional<MillenniumAtariPostConfigEntrySession> millennium_atari_post_config_entry;
    std::unique_ptr<DeuterosAmigaOpening> deuteros_amiga;
    std::unique_ptr<DeuterosAmigaPaulaMixer> deuteros_amiga_paula;
    std::unique_ptr<DeuterosAtariBootstrapSession> deuteros_atari;
    std::optional<RuntimeSessionSnapshot> session_snapshot;
    switch (capability->adapter) {
    case ReleaseRuntimeAdapter::millennium_dos:
            millennium_dos = load_millennium_dos_runtime(*media);
            break;
    case ReleaseRuntimeAdapter::millennium_amiga:
            millennium_amiga = load_millennium_amiga_runtime(*media);
            break;
    case ReleaseRuntimeAdapter::millennium_atari:
            millennium_atari = load_millennium_atari_runtime(*media);
            break;
    case ReleaseRuntimeAdapter::deuteros_amiga:
            deuteros_amiga = load_deuteros_amiga_runtime(*media);
            break;
    case ReleaseRuntimeAdapter::deuteros_atari:
            deuteros_atari = load_deuteros_atari_runtime(*media);
            break;
    case ReleaseRuntimeAdapter::preservation_only:
        // Kept for exhaustiveness. The gate above must reject before media
        // adapters are constructed.
        return false;
    }
    if (millennium_dos || millennium_amiga || millennium_atari || deuteros_amiga || deuteros_atari) {
        session_snapshot = make_runtime_session_snapshot(launch, capability->initial_kind);
        // The table is the declared admission contract; a changed generic
        // kind helper must not silently broaden this release's boundary.
        session_snapshot->boundary = capability->initial_boundary;
        session_snapshot->capabilities = capability->initial_capabilities;
    }
    if (millennium_dos && launch.release.game == Game::millennium
        && launch.release.platform == Platform::dos && launch.release.language == "en") {
        const auto game = admit_native_code_image(*media,
            "millennium-dos-2200ad-exe-linear", "millennium-dos-game-flow");
        if (!game.accepted()) {
            admission_ = ReleaseRuntimeAdmission::adapter_rejected;
            rejection_ = ReleaseRuntimeRejection::adapter_construction;
            return false;
        }
        auto prepared = MillenniumDosNativeProcessAdmission::startup(
            launch.release.sha256, game.view->bytes);
        const auto checkpoint = prepared.checkpoint();
        if (!checkpoint || !checkpoint->static_recovery_entry
            || checkpoint->recovery_entry != MillenniumDosNativeRecoveryEntry::startup
            || checkpoint->state
                != MillenniumDosNativeProcessState::startup_first_private_interrupt
            || checkpoint->boundary.kind != MillenniumDosNativeBoundaryKind::private_interrupt
            || checkpoint->boundary.address != 0x0129
            || checkpoint->boundary.interrupt != std::optional<std::uint8_t>{0x91}) {
            admission_ = ReleaseRuntimeAdmission::adapter_rejected;
            rejection_ = ReleaseRuntimeRejection::adapter_construction;
            return false;
        }
        millennium_dos_native_process.emplace(std::move(prepared));
    }
    if (!session_snapshot || (!millennium_dos && !millennium_amiga && !millennium_atari
        && !deuteros_amiga && !deuteros_atari)) {
        admission_ = ReleaseRuntimeAdmission::adapter_rejected;
        rejection_ = ReleaseRuntimeRejection::adapter_construction;
        return false;
    }
    if (deuteros_amiga) {
        try {
            deuteros_amiga_paula = std::make_unique<DeuterosAmigaPaulaMixer>(
                deuteros_amiga->sound_bank());
        } catch (...) {
            admission_ = ReleaseRuntimeAdmission::adapter_rejected;
            rejection_ = ReleaseRuntimeRejection::adapter_construction;
            return false;
        }
    }
    // The release table may narrow presentation/audio facts, but it must
    // never disagree with the separately declared input envelope.
    if (session_snapshot->capabilities.admitted_input
            != runtime_input_contract_admits_host_observation(session_snapshot->input_contract)
        || session_snapshot->input_contract
            != runtime_input_contract_for_session(session_snapshot->kind)) {
        admission_ = ReleaseRuntimeAdmission::adapter_rejected;
        rejection_ = ReleaseRuntimeRejection::input_contract;
        return false;
    }
    try {
        // These two objects stay inside the release-bound coordinator, rather
        // than allowing SDL to manufacture or retain a DOS input state. Their
        // constructors validate the exact parser evidence again.
        if (millennium_dos && millennium_dos->sound_selection && millennium_dos->sound_selection_prompt) {
            millennium_dos_sound_selection = std::make_unique<MillenniumDosSoundSelectionSession>(
                *millennium_dos->sound_selection, millennium_dos->ibm_speaker_driver,
                millennium_dos->sound_blaster_driver,
                millennium_dos->covox_driver);
        } else if (millennium_dos && millennium_dos->title_flow) {
            millennium_dos_title = std::make_unique<MillenniumDosTitleSession>(*millennium_dos->title_flow);
        } else if (millennium_dos && millennium_dos->spanish_title_boundary) {
            millennium_dos_title = std::make_unique<MillenniumDosTitleSession>(
                *millennium_dos->spanish_title_boundary);
        }
    } catch (...) {
        reset();
        admission_ = ReleaseRuntimeAdmission::adapter_rejected;
        rejection_ = ReleaseRuntimeRejection::child_session;
        return false;
    }
    try {
        constexpr std::string_view direct_defjam_release=
            "ec0424445d494809d2661492e289af71b056a429dde13b053a472ccc8347d4dd";
        constexpr std::string_view defjam_adf=
            "8263e19b431b61c3c34363bb282703476145a45259c94132be82b529ec13b53c";
        if(deuteros_amiga){
            // Opening admission is already downstream of the boot-block track
            // read. Retain its six static profile pointers in owned memory.
            // Do not seed mutable bootstrap cells with stale on-disk values.
            const auto& stage=deuteros_amiga->bootstrap_load_stage();
            const auto bytes=deuteros_amiga->bootstrap_load_bytes();
            constexpr std::uint32_t table=0x12a36,count=24;
            if(stage.destination>table||table-stage.destination>bytes.size()
                ||bytes.size()-(table-stage.destination)<count)
                throw std::runtime_error("Deuteros bootstrap profile table is outside loaded track");
            NativeRuntimeEffectBatch batch{"deuteros-amiga-bootstrap-profile-table",true,{}};
            for(std::uint32_t i=0;i<count;++i)
                batch.effects.push_back({i+1,{NativeRuntimeAddressSpace::linear,std::nullopt,table+i},
                    MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::big_endian,
                    bytes[table-stage.destination+i]});
            const auto applied=runtime_memory.apply(batch);
            if(!applied.accepted)throw std::runtime_error(applied.error);
        }
        if(millennium_amiga&&launch.release.sha256==direct_defjam_release){
            const auto disk=media->extract(defjam_adf);
            if(!disk)throw std::runtime_error("Direct Defjam relocator image is unavailable");
            millennium_amiga_relocator.emplace(*disk);
            NativeRuntimeEffectBatch batch{"millennium-amiga-bootstrap-relocator-1-prefix",true,{}};
            batch.effects.reserve(millennium_amiga_relocator->copy_effects().size());
            std::size_t order=1;
            for(const auto& effect:millennium_amiga_relocator->copy_effects())batch.effects.push_back({order++,{NativeRuntimeAddressSpace::linear,std::nullopt,effect.destination_address},MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::big_endian,effect.value});
            const auto applied=runtime_memory.apply(batch);
            if(!applied.accepted)throw std::runtime_error(applied.error);
        }
    } catch (...) {
        reset(); admission_=ReleaseRuntimeAdmission::adapter_rejected;
        rejection_=ReleaseRuntimeRejection::child_session; return false;
    }
    try {
        if (millennium_atari) {
            // Both batches are applied to the unpublished acquisition-local
            // memory. A failure in either leaves no partial Atari generation
            // reachable through the coordinator or RuntimeHost.
            const auto image_applied = runtime_memory.apply(
                make_atari_st_prg_load_effect_batch(
                    millennium_atari->native_prg_image(), "millennium-atari-1-prg"));
            if (!image_applied.accepted) throw std::runtime_error(image_applied.error);
            const auto config_applied = runtime_memory.apply(
                millennium_atari->read_only_gemdos().make_fread_effect_batch(
                    "millennium-atari-1-config"));
            if (!config_applied.accepted) throw std::runtime_error(config_applied.error);
            millennium_atari_config_consumer.emplace(1, runtime_memory,
                millennium_atari->read_only_gemdos().checkpoint(),
                millennium_atari->fread_config_load_address_boundary(),
                millennium_atari->fread_mapped_config_prelude());
            millennium_atari_post_config_entry.emplace(1,
                millennium_atari->post_config_module_entry(),
                millennium_atari->post_config_payload());
        }
    } catch (const std::exception& error) {
        const std::string detail = error.what();
        reset(); admission_ = ReleaseRuntimeAdmission::adapter_rejected;
        rejection_ = ReleaseRuntimeRejection::child_session;
        rejection_detail_ = detail;
        return false;
    } catch (...) {
        reset(); admission_ = ReleaseRuntimeAdmission::adapter_rejected;
        rejection_ = ReleaseRuntimeRejection::child_session;
        rejection_detail_ = "Unknown child-session construction failure";
        return false;
    }
    if (runtime_generation_counter_ == std::numeric_limits<std::uint64_t>::max()) {
        admission_ = ReleaseRuntimeAdmission::adapter_rejected;
        rejection_ = ReleaseRuntimeRejection::lifecycle_transition;
        return false;
    }
    millennium_dos_ = std::move(millennium_dos);
    millennium_dos_sound_selection_ = std::move(millennium_dos_sound_selection);
    millennium_dos_title_ = std::move(millennium_dos_title);
    millennium_dos_native_process_ = std::move(millennium_dos_native_process);
    millennium_amiga_ = std::move(millennium_amiga);
    millennium_amiga_relocator_=std::move(millennium_amiga_relocator);
    millennium_amiga_relocator_generation_=millennium_amiga_relocator_?1:0;
    millennium_atari_ = std::move(millennium_atari);
    millennium_atari_config_consumer_ = std::move(millennium_atari_config_consumer);
    millennium_atari_post_config_entry_ = std::move(millennium_atari_post_config_entry);
    deuteros_amiga_ = std::move(deuteros_amiga);
    deuteros_amiga_paula_ = std::move(deuteros_amiga_paula);
    deuteros_atari_ = std::move(deuteros_atari);
    session_snapshot_ = std::move(session_snapshot);
    active_ = launch;
    active_media_ = std::move(media);
    native_runtime_memory_=std::move(runtime_memory);
    active_runtime_generation_ = ++runtime_generation_counter_;
    admission_ = ReleaseRuntimeAdmission::active;
    rejection_ = ReleaseRuntimeRejection::none;
    rejection_detail_.clear();
    return true;
}

void ReleaseRuntimeCoordinator::reset() {
    active_runtime_generation_ = 0;
    deuteros_amiga_interrupt_worker_last_sequence_ = 0;
    deuteros_amiga_vblank_registration_generation_ = 0;
    deuteros_amiga_vblank_tick_count_ = 0;
    deuteros_amiga_vblank_pending_service_generation_ = 0;
    deuteros_amiga_bootstrap_frame_.reset();
    deuteros_amiga_bootstrap_frame_generation_ = 0;
    deuteros_amiga_main_stage_palette_.reset();
    deuteros_amiga_pending_main_stage_frame_.reset();
    deuteros_amiga_main_stage_frame_.reset();
    deuteros_amiga_main_stage_frame_generation_ = 0;
    deuteros_amiga_title_program_entry_.reset();
    deuteros_amiga_exec_compatibility_.reset();
    deuteros_amiga_graphics_eon_compatibility_.reset();
    deuteros_amiga_post_exec_graphics_eon_compatibility_.reset();
    deuteros_amiga_title_startup_eon_compatibility_.reset();
    deuteros_amiga_title_initializer_eon_memory_.reset();
    deuteros_amiga_title_initializer_eon_checkpoint_.reset();
    deuteros_amiga_input_device_eon_compatibility_.reset();
    deuteros_amiga_input_selection_eon_compatibility_.reset();
    deuteros_amiga_title_action_dispatch_profile_.reset();
    deuteros_amiga_title_hit_selection_eon_compatibility_.reset();
    deuteros_amiga_response_queue_eon_compatibility_.reset();
    deuteros_amiga_find_task_eon_compatibility_.reset();
    deuteros_amiga_add_port_eon_compatibility_.reset();
    deuteros_amiga_trackdisk_eon_compatibility_.reset();
    deuteros_amiga_trackdisk_eon_checkpoint_.reset();
    deuteros_amiga_native_audio_checkpoint_.reset();
    deuteros_amiga_native_audio_mixer_.reset();
    deuteros_amiga_native_audio_generation_=0;
    deuteros_amiga_disk_transition_.reset();
    native_runtime_memory_.reset();
    millennium_atari_config_consumer_.reset();
    millennium_atari_post_config_entry_.reset();
    millennium_dos_title_to_game_.reset();
    millennium_dos_title_to_game_generation_ = 0;
    millennium_dos_title_to_game_last_sequence_ = 0;
    millennium_amiga_relocator_.reset();
    millennium_amiga_relocator_generation_=0;
    millennium_amiga_relocator_overread_sequence_.reset();
    millennium_amiga_relocator_terminal_sequence_.reset();
    millennium_amiga_setup_return_sequence_.reset();
    millennium_amiga_first_read_return_sequence_.reset();
    millennium_amiga_first_stage_entry_sequence_.reset();
    millennium_amiga_first_stage_illegal_sequence_.reset();
    millennium_amiga_second_illegal_sequence_.reset();
    millennium_amiga_first_trace_sequence_.reset();
    millennium_amiga_trace_branch_chain_sequence_.reset();
    millennium_amiga_trace_register_prefix_sequence_.reset();
    millennium_amiga_bus_error_prefix_sequence_.reset();
    millennium_amiga_custom_chip_exec_prefix_sequence_.reset();
    millennium_amiga_exec_transition_sequence_.reset();
    millennium_amiga_open_graphics_sequence_.reset();
    millennium_amiga_allocation_sequence_.reset();
    millennium_amiga_graphics_initialization_sequence_.reset();
    millennium_amiga_view_service_sequence_.reset();
    millennium_amiga_interrupt_control_sequence_.reset();
    deuteros_amiga_title_load_copy_.reset();
    deuteros_amiga_title_load_copy_generation_ = 0;
    deuteros_amiga_title_command_generation_ = 0;
    deuteros_amiga_title_planar_base_.reset();
    deuteros_amiga_title_planar_generation_ = 0;
    deuteros_amiga_title_planar_surface_.reset();
    millennium_dos_handler_completion_.reset();
    millennium_dos_tenth_function_.reset();
    millennium_dos_seventh_function_.reset();
    millennium_dos_sixth_function_.reset();
    millennium_dos_eighth_function_.reset();
    millennium_dos_ninth_function_.reset();
    millennium_dos_ninth_handoff_.reset();
    millennium_dos_fourth_function_.reset();
    millennium_dos_fifth_function_.reset();
    millennium_dos_third_function_.reset();
    millennium_dos_first_function_.reset();
    millennium_dos_second_function_.reset();
    millennium_dos_second_function_callback_.reset();
    millennium_dos_bdf_terminal_transfer_.reset();
    millennium_dos_bdf_mode_two_.reset();
    millennium_dos_bdf_other_mode_.reset();
    millennium_dos_shared_helper_.reset();
    millennium_dos_shared_helper_entry_.reset();
    millennium_dos_shared_helper_return_.reset();
    millennium_dos_special_action_.reset();
    millennium_dos_special_action_return_.reset();
    millennium_dos_second_special_action_return_.reset();
    millennium_dos_gx_adapter_return_.reset();
    millennium_dos_gx_overlay_return_.reset();
    millennium_dos_gx_adapter_entry_.reset();
    millennium_dos_gx_adapter_transfer_.reset();
    millennium_dos_gx_adapter_segment_.reset();
    millennium_dos_gx_adapter_.reset();
    millennium_dos_bdf_service_.reset();
    millennium_dos_second_function_callback_transfer_.reset();
    millennium_dos_gx_startup_.reset();
    millennium_dos_post_overlay_loop_.reset();
    millennium_dos_native_process_.reset();
    millennium_dos_sound_driver_load_.reset();
    millennium_dos_video_driver_load_.reset();
    millennium_dos_video_driver_load_generation_ = 0;
    millennium_dos_video_driver_load_last_sequence_ = 0;
    millennium_dos_video_function_zero_.reset();
    millennium_dos_video_function_zero_eon_compatibility_.reset();
    millennium_dos_video_function_four_eon_compatibility_.reset();
    millennium_dos_video_function_nineteen_eon_compatibility_.reset();
    millennium_dos_virtual_vga_eon_palette_.reset();
    millennium_dos_title_memory_eon_compatibility_.reset();
    millennium_dos_title_file_eon_compatibility_.reset();
    millennium_dos_title_library_read_eon_compatibility_.reset();
    millennium_dos_virtual_vga_eon_palette_block_.reset();
    millennium_dos_title_dos_vector_zero_eon_compatibility_.reset();
    millennium_dos_title_virtual_dos_vector_policy_eon_.reset();
    millennium_dos_title_int15_eon_no_cassette_.reset();
    millennium_dos_virtual_vga_eon_compatibility_.reset();
    millennium_dos_video_function_zero_generation_ = 0;
    millennium_dos_video_function_zero_last_sequence_ = 0;
    millennium_dos_compatibility_runner_.reset();
    millennium_dos_title_exec_entry_.reset();
    millennium_dos_title_child_compatibility_.reset();
    millennium_dos_title_com_compatibility_.reset();
    millennium_dos_video_driver_eon_compatibility_.reset();
    millennium_dos_title_initialization_.reset();
    millennium_dos_title_keyboard_eon_compatibility_.reset();
    millennium_dos_sound_driver_load_generation_ = 0;
    millennium_dos_sound_driver_load_last_sequence_ = 0;
    millennium_dos_sound_selection_.reset();
    millennium_dos_title_.reset();
    millennium_dos_.reset();
    millennium_amiga_.reset();
    millennium_atari_.reset();
    deuteros_amiga_paula_.reset();
    deuteros_amiga_title_display_trace_.reset();
    deuteros_amiga_title_fifth_service_plan_.reset();
    deuteros_amiga_title_fourth_service_plan_.reset();
    deuteros_amiga_title_third_service_plan_.reset();
    deuteros_amiga_title_second_service_plan_.reset();
    deuteros_amiga_title_service_setup_plan_.reset();
    deuteros_amiga_.reset();
    deuteros_amiga_opening_input_held_ = false;
    deuteros_atari_.reset();
    session_snapshot_.reset();
    active_media_.reset();
    active_.reset();
    admission_ = ReleaseRuntimeAdmission::unselected;
    rejection_ = ReleaseRuntimeRejection::none;
    rejection_detail_.clear();
}

MillenniumAmigaBootstrapRelocatorObservationResult
ReleaseRuntimeCoordinator::observe_millennium_amiga_first_stage_entry(
    const MillenniumAmigaFirstStageEntryObservation observation) {
    MillenniumAmigaBootstrapRelocatorObservationResult result;
    if (!millennium_amiga_relocator_ || !native_runtime_memory_
        || !millennium_amiga_first_read_return_sequence_
        || millennium_amiga_first_stage_entry_sequence_
        || observation.sequence <= *millennium_amiga_first_read_return_sequence_) {
        result.error = "First-stage entry requires the later materialized Defjam stage";
        return result;
    }
    try {
        const auto opcode = native_runtime_memory_->read_byte(
            {NativeRuntimeAddressSpace::linear,std::nullopt,0x41000});
        if (!opcode || *opcode != 0x60) {
            result.error = "First-stage entry is detached from owned native memory";
            return result;
        }
        auto next = *millennium_amiga_relocator_;
        const auto execution = next.execute_first_stage_entry(observation.registers);
        NativeRuntimeEffectBatch batch{"millennium-amiga-first-stage-entry-"+
            std::to_string(millennium_amiga_relocator_generation_),true,{}};
        batch.effects.reserve(18);
        for (std::size_t i=0;i<execution.snapshot.size();++i) {
            batch.effects.push_back({batch.effects.size()+1,
                {NativeRuntimeAddressSpace::linear,std::nullopt,
                    execution.snapshot_address+i*4},
                MemoryTransferElementWidth::longword,
                NativeRuntimeByteOrder::big_endian,execution.snapshot[i]});
        }
        batch.effects.push_back({batch.effects.size()+1,
            {NativeRuntimeAddressSpace::linear,std::nullopt,
                execution.transient_stack_address},
            MemoryTransferElementWidth::longword,NativeRuntimeByteOrder::big_endian,
            execution.installed_vector_value});
        batch.effects.push_back({batch.effects.size()+1,
            {NativeRuntimeAddressSpace::linear,std::nullopt,
                execution.installed_vector_address},
            MemoryTransferElementWidth::longword,NativeRuntimeByteOrder::big_endian,
            execution.installed_vector_value});
        auto memory = *native_runtime_memory_;
        const auto applied = memory.apply(batch);
        if (!applied.accepted) { result.error=applied.error; return result; }
        *millennium_amiga_relocator_=std::move(next);
        *native_runtime_memory_=std::move(memory);
        millennium_amiga_first_stage_entry_sequence_=observation.sequence;
        result.accepted=true;
    } catch (const std::exception& error) {
        result.error=std::string("First-stage entry rejected: ")+error.what();
    }
    return result;
}

MillenniumAmigaBootstrapRelocatorObservationResult
ReleaseRuntimeCoordinator::observe_millennium_amiga_allocation(
    const MillenniumAmigaAllocationRuntimeObservation o) {
    MillenniumAmigaBootstrapRelocatorObservationResult result;
    if (!millennium_amiga_relocator_ || !native_runtime_memory_
        || !millennium_amiga_open_graphics_sequence_
        || millennium_amiga_allocation_sequence_
        || o.sequence <= *millennium_amiga_open_graphics_sequence_) {
        result.error = "Allocation requires the opened graphics library";
        return result;
    }
    try {
        auto next = *millennium_amiga_relocator_;
        const auto execution = next.execute_allocation_consumer(o.allocation);
        for(std::uint32_t i=0;i<o.allocation.allocated_size;++i) {
            if(native_runtime_memory_->read_byte({NativeRuntimeAddressSpace::linear,
                    std::nullopt,execution.allocation_begin+i})) {
                result.error="Allocation overlaps owned runtime memory";
                return result;
            }
        }
        NativeRuntimeEffectBatch batch{"millennium-amiga-cleared-allocation-"
            +std::to_string(millennium_amiga_relocator_generation_),true,{}};
        batch.effects.reserve(o.allocation.allocated_size+2U);
        for(std::uint32_t i=0;i<o.allocation.allocated_size;++i)
            batch.effects.push_back({batch.effects.size()+1,
                {NativeRuntimeAddressSpace::linear,std::nullopt,execution.allocation_begin+i},
                MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::big_endian,0});
        batch.effects.push_back({batch.effects.size()+1,
            {NativeRuntimeAddressSpace::linear,std::nullopt,execution.primary_pointer_address},
            MemoryTransferElementWidth::longword,NativeRuntimeByteOrder::big_endian,execution.allocation_begin});
        batch.effects.push_back({batch.effects.size()+1,
            {NativeRuntimeAddressSpace::linear,std::nullopt,execution.secondary_pointer_address},
            MemoryTransferElementWidth::longword,NativeRuntimeByteOrder::big_endian,execution.allocation_begin});
        auto memory=*native_runtime_memory_;const auto applied=memory.apply(batch);
        if(!applied.accepted){result.error=applied.error;return result;}
        *millennium_amiga_relocator_=std::move(next);*native_runtime_memory_=std::move(memory);
        millennium_amiga_allocation_sequence_=o.sequence;result.accepted=true;
    } catch(const std::exception& error){result.error=error.what();}
    return result;
}

MillenniumAmigaBootstrapRelocatorObservationResult
ReleaseRuntimeCoordinator::observe_millennium_amiga_graphics_initialization(
    const MillenniumAmigaGraphicsInitializationRuntimeObservation o) {
    MillenniumAmigaBootstrapRelocatorObservationResult result;
    if(!millennium_amiga_relocator_||!native_runtime_memory_||!millennium_amiga_allocation_sequence_
        ||millennium_amiga_graphics_initialization_sequence_||o.sequence<=*millennium_amiga_allocation_sequence_){
        result.error="Graphics initialization requires the owned allocation";return result;}
    try{
        auto next=*millennium_amiga_relocator_;const auto execution=next.execute_graphics_initialization(o.services);
        NativeRuntimeEffectBatch batch{"millennium-amiga-graphics-initialization-"+std::to_string(millennium_amiga_relocator_generation_),true,{}};
        batch.effects.reserve(execution.effects.size());
        for(const auto& effect:execution.effects){
            const auto width=effect.width==4?MemoryTransferElementWidth::longword:MemoryTransferElementWidth::word;
            batch.effects.push_back({batch.effects.size()+1,{NativeRuntimeAddressSpace::linear,std::nullopt,effect.address},width,NativeRuntimeByteOrder::big_endian,effect.value});
        }
        auto memory=*native_runtime_memory_;const auto applied=memory.apply(batch);
        if(!applied.accepted){result.error=applied.error;return result;}
        *millennium_amiga_relocator_=std::move(next);*native_runtime_memory_=std::move(memory);
        millennium_amiga_graphics_initialization_sequence_=o.sequence;result.accepted=true;
    }catch(const std::exception& error){result.error=error.what();}
    return result;
}

MillenniumAmigaBootstrapRelocatorObservationResult
ReleaseRuntimeCoordinator::observe_millennium_amiga_view_services(
    const MillenniumAmigaViewServiceRuntimeObservation o) {
    MillenniumAmigaBootstrapRelocatorObservationResult result;
    if(!millennium_amiga_relocator_||!native_runtime_memory_
        ||!millennium_amiga_graphics_initialization_sequence_
        ||millennium_amiga_view_service_sequence_
        ||o.sequence<=*millennium_amiga_graphics_initialization_sequence_){
        result.error="View services require graphics initialization";return result;}
    try{
        auto next=*millennium_amiga_relocator_;const auto x=next.execute_view_services(o.services);
        for(std::uint32_t i=0;i<x.allocation_size;++i)
            if(!native_runtime_memory_->read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,x.allocation_begin+i})){
                result.error="View clear lies outside owned allocation";return result;}
        NativeRuntimeEffectBatch b{"millennium-amiga-view-services-"+std::to_string(millennium_amiga_relocator_generation_),true,{}};
        b.effects={{1,{NativeRuntimeAddressSpace::linear,std::nullopt,x.viewport_address+4},MemoryTransferElementWidth::longword,NativeRuntimeByteOrder::big_endian,x.bitmap_address},
            {2,{NativeRuntimeAddressSpace::linear,std::nullopt,0x41958},MemoryTransferElementWidth::word,NativeRuntimeByteOrder::big_endian,0x14},
            {3,{NativeRuntimeAddressSpace::linear,std::nullopt,x.saved_stack_address+4},MemoryTransferElementWidth::longword,NativeRuntimeByteOrder::big_endian,x.saved_stack_value},
            {4,{NativeRuntimeAddressSpace::linear,std::nullopt,x.saved_stack_address},MemoryTransferElementWidth::longword,NativeRuntimeByteOrder::big_endian,x.saved_stack_value},
            {5,{NativeRuntimeAddressSpace::linear,std::nullopt,x.setup_flag_address},MemoryTransferElementWidth::word,NativeRuntimeByteOrder::big_endian,x.setup_flag_value}};
        b.effects.reserve(5U+x.allocation_size);
        for(std::uint32_t i=0;i<x.allocation_size;++i)b.effects.push_back({b.effects.size()+1,{NativeRuntimeAddressSpace::linear,std::nullopt,x.allocation_begin+i},MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::big_endian,0});
        auto memory=*native_runtime_memory_;const auto applied=memory.apply(b);
        if(!applied.accepted){result.error=applied.error;return result;}
        *millennium_amiga_relocator_=std::move(next);*native_runtime_memory_=std::move(memory);
        millennium_amiga_view_service_sequence_=o.sequence;result.accepted=true;
    }catch(const std::exception& error){result.error=error.what();}
    return result;
}

MillenniumAmigaBootstrapRelocatorObservationResult
ReleaseRuntimeCoordinator::observe_millennium_amiga_interrupt_control(
    const MillenniumAmigaInterruptControlRuntimeObservation o) {
    MillenniumAmigaBootstrapRelocatorObservationResult result;
    if (!millennium_amiga_relocator_ || !millennium_amiga_view_service_sequence_
        || millennium_amiga_interrupt_control_sequence_
        || o.sequence <= *millennium_amiga_view_service_sequence_) {
        result.error = "Interrupt control requires the owned view-service continuation";
        return result;
    }
    try {
        auto next = *millennium_amiga_relocator_;
        static_cast<void>(next.execute_interrupt_control(o.control));
        *millennium_amiga_relocator_ = std::move(next);
        millennium_amiga_interrupt_control_sequence_ = o.sequence;
        result.accepted = true;
    } catch (const std::exception& error) {
        result.error = error.what();
    }
    return result;
}

MillenniumAmigaBootstrapRelocatorObservationResult
ReleaseRuntimeCoordinator::observe_millennium_amiga_first_stage_illegal_handler(
    const MillenniumAmigaFirstStageIllegalHandlerObservation observation) {
    MillenniumAmigaBootstrapRelocatorObservationResult result;
    if (!millennium_amiga_relocator_ || !native_runtime_memory_
        || !millennium_amiga_first_stage_entry_sequence_
        || millennium_amiga_first_stage_illegal_sequence_
        || observation.sequence <= *millennium_amiga_first_stage_entry_sequence_) {
        result.error = "ILLEGAL handler requires a later complete exception observation";
        return result;
    }
    try {
        auto next = *millennium_amiga_relocator_;
        const auto execution = next.execute_first_stage_illegal_handler(observation.exception);
        NativeRuntimeEffectBatch batch{"millennium-amiga-first-stage-illegal-"+
            std::to_string(millennium_amiga_relocator_generation_),true,{}};
        batch.effects.reserve(12);
        batch.effects.push_back({1,{NativeRuntimeAddressSpace::linear,std::nullopt,
            execution.exception_frame_address},MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::big_endian,execution.saved_status_register});
        batch.effects.push_back({2,{NativeRuntimeAddressSpace::linear,std::nullopt,
            execution.exception_frame_address+2},MemoryTransferElementWidth::longword,
            NativeRuntimeByteOrder::big_endian,execution.saved_program_counter});
        for (std::size_t i=0;i<execution.snapshot.size();++i) {
            batch.effects.push_back({batch.effects.size()+1,
                {NativeRuntimeAddressSpace::linear,std::nullopt,
                    execution.snapshot_address+i*4},
                MemoryTransferElementWidth::longword,
                NativeRuntimeByteOrder::big_endian,execution.snapshot[i]});
        }
        batch.effects.push_back({batch.effects.size()+1,
            {NativeRuntimeAddressSpace::linear,std::nullopt,0x10},
            MemoryTransferElementWidth::longword,NativeRuntimeByteOrder::big_endian,
            execution.installed_vector_value});
        auto memory=*native_runtime_memory_;
        const auto applied=memory.apply(batch);
        if(!applied.accepted){result.error=applied.error;return result;}
        *millennium_amiga_relocator_=std::move(next);
        *native_runtime_memory_=std::move(memory);
        millennium_amiga_first_stage_illegal_sequence_=observation.sequence;
        result.accepted=true;
    } catch (const std::exception& error) {
        result.error=std::string("First-stage ILLEGAL handler rejected: ")+error.what();
    }
    return result;
}

MillenniumAmigaBootstrapRelocatorObservationResult
ReleaseRuntimeCoordinator::observe_millennium_amiga_second_illegal_handler(
    const MillenniumAmigaSecondIllegalHandlerObservation observation) {
    MillenniumAmigaBootstrapRelocatorObservationResult result;
    if (!millennium_amiga_relocator_ || !native_runtime_memory_
        || !millennium_amiga_first_stage_illegal_sequence_
        || millennium_amiga_second_illegal_sequence_
        || observation.sequence <= *millennium_amiga_first_stage_illegal_sequence_) {
        result.error="Second ILLEGAL handler requires a later complete exception observation";
        return result;
    }
    try {
        auto next=*millennium_amiga_relocator_;
        const auto execution=next.execute_second_illegal_handler(observation.exception);
        NativeRuntimeEffectBatch batch{"millennium-amiga-second-illegal-"+
            std::to_string(millennium_amiga_relocator_generation_),true,{}};
        batch.effects.reserve(11);
        for(std::size_t i=0;i<execution.temporary_stack.size();++i)
            batch.effects.push_back({batch.effects.size()+1,
                {NativeRuntimeAddressSpace::linear,std::nullopt,
                    execution.temporary_stack_address+i*4},
                MemoryTransferElementWidth::longword,NativeRuntimeByteOrder::big_endian,
                execution.temporary_stack[i]});
        batch.effects.push_back({batch.effects.size()+1,
            {NativeRuntimeAddressSpace::linear,std::nullopt,execution.exception_frame_address},
            MemoryTransferElementWidth::word,NativeRuntimeByteOrder::big_endian,
            execution.resulting_saved_status_register});
        batch.effects.push_back({batch.effects.size()+1,
            {NativeRuntimeAddressSpace::linear,std::nullopt,execution.exception_frame_address+2},
            MemoryTransferElementWidth::longword,NativeRuntimeByteOrder::big_endian,
            execution.resulting_saved_program_counter});
        const std::array<std::pair<std::uint32_t,std::uint32_t>,5> writes{{
            {0x20,execution.vector_8_value},{0x24,execution.vector_9_value},
            {execution.cursor_address,execution.cursor_value},
            {execution.saved_ciphertext_address,execution.saved_ciphertext_value},
            {execution.transformed_address,execution.transformed_value}}};
        for(const auto& [address,value]:writes)
            batch.effects.push_back({batch.effects.size()+1,
                {NativeRuntimeAddressSpace::linear,std::nullopt,address},
                MemoryTransferElementWidth::longword,NativeRuntimeByteOrder::big_endian,value});
        auto memory=*native_runtime_memory_;
        const auto applied=memory.apply(batch);
        if(!applied.accepted){result.error=applied.error;return result;}
        *millennium_amiga_relocator_=std::move(next);*native_runtime_memory_=std::move(memory);
        millennium_amiga_second_illegal_sequence_=observation.sequence;result.accepted=true;
    }catch(const std::exception& e){result.error=std::string("Second ILLEGAL handler rejected: ")+e.what();}
    return result;
}

MillenniumAmigaBootstrapRelocatorObservationResult
ReleaseRuntimeCoordinator::observe_millennium_amiga_first_trace_handler(
    const MillenniumAmigaFirstTraceHandlerObservation observation) {
    MillenniumAmigaBootstrapRelocatorObservationResult result;
    if (!millennium_amiga_relocator_ || !native_runtime_memory_
        || !millennium_amiga_second_illegal_sequence_
        || millennium_amiga_first_trace_sequence_
        || observation.sequence <= *millennium_amiga_second_illegal_sequence_) {
        result.error = "First trace handler requires a later complete exception observation";
        return result;
    }
    try {
        auto next = *millennium_amiga_relocator_;
        const auto execution = next.execute_first_trace_handler(observation.exception);
        NativeRuntimeEffectBatch batch{"millennium-amiga-first-trace-"
            + std::to_string(millennium_amiga_relocator_generation_), true, {}};
        batch.effects.reserve(7);
        for (std::size_t i = 0; i < execution.temporary_stack.size(); ++i) {
            batch.effects.push_back({batch.effects.size() + 1,
                {NativeRuntimeAddressSpace::linear, std::nullopt,
                    execution.temporary_stack_address + i * 4},
                MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian,
                execution.temporary_stack[i]});
        }
        const std::array<std::pair<std::uint32_t, std::uint32_t>, 4> writes{{
            {execution.restored_address, execution.restored_value},
            {execution.cursor_address, execution.cursor_value},
            {execution.saved_ciphertext_address, execution.saved_ciphertext_value},
            {execution.transformed_address, execution.transformed_value},
        }};
        for (const auto& [address, value] : writes) {
            batch.effects.push_back({batch.effects.size() + 1,
                {NativeRuntimeAddressSpace::linear, std::nullopt, address},
                MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, value});
        }
        auto memory = *native_runtime_memory_;
        const auto applied = memory.apply(batch);
        if (!applied.accepted) { result.error = applied.error; return result; }
        *millennium_amiga_relocator_ = std::move(next);
        *native_runtime_memory_ = std::move(memory);
        millennium_amiga_first_trace_sequence_ = observation.sequence;
        result.accepted = true;
    } catch (const std::exception& error) {
        result.error = std::string("First trace handler rejected: ") + error.what();
    }
    return result;
}

MillenniumAmigaBootstrapRelocatorObservationResult
ReleaseRuntimeCoordinator::observe_millennium_amiga_trace_branch_chain(
    const MillenniumAmigaTraceBranchChainRuntimeObservation observation) {
    MillenniumAmigaBootstrapRelocatorObservationResult result;
    if(!millennium_amiga_relocator_||!native_runtime_memory_||!millennium_amiga_first_trace_sequence_
        ||millennium_amiga_trace_branch_chain_sequence_
        ||observation.sequence<=*millennium_amiga_first_trace_sequence_){
        result.error="Trace branch chain requires the later decrypted ADDX";return result;
    }
    try{
        auto next=*millennium_amiga_relocator_;
        const auto execution=next.execute_trace_branch_chain(observation.trace);
        NativeRuntimeEffectBatch batch{"millennium-amiga-trace-branch-chain-"+
            std::to_string(millennium_amiga_relocator_generation_),true,{}};
        batch.effects.reserve(execution.decryptions.size()*9);
        for(const auto& e:execution.decryptions){
            batch.effects.push_back({batch.effects.size()+1,{NativeRuntimeAddressSpace::linear,std::nullopt,e.exception_frame_address},MemoryTransferElementWidth::word,NativeRuntimeByteOrder::big_endian,e.saved_status_register});
            batch.effects.push_back({batch.effects.size()+1,{NativeRuntimeAddressSpace::linear,std::nullopt,e.exception_frame_address+2},MemoryTransferElementWidth::longword,NativeRuntimeByteOrder::big_endian,e.saved_program_counter});
            for(std::size_t i=0;i<e.temporary_stack.size();++i)batch.effects.push_back({batch.effects.size()+1,{NativeRuntimeAddressSpace::linear,std::nullopt,e.temporary_stack_address+i*4},MemoryTransferElementWidth::longword,NativeRuntimeByteOrder::big_endian,e.temporary_stack[i]});
            const std::array<std::pair<std::uint32_t,std::uint32_t>,4>w{{{e.restored_address,e.restored_value},{e.cursor_address,e.cursor_value},{e.saved_ciphertext_address,e.saved_ciphertext_value},{e.transformed_address,e.transformed_value}}};
            for(const auto&[address,value]:w)batch.effects.push_back({batch.effects.size()+1,{NativeRuntimeAddressSpace::linear,std::nullopt,address},MemoryTransferElementWidth::longword,NativeRuntimeByteOrder::big_endian,value});
        }
        auto memory=*native_runtime_memory_;const auto applied=memory.apply(batch);
        if(!applied.accepted){result.error=applied.error;return result;}
        *millennium_amiga_relocator_=std::move(next);*native_runtime_memory_=std::move(memory);
        millennium_amiga_trace_branch_chain_sequence_=observation.sequence;result.accepted=true;
    }catch(const std::exception&e){result.error=std::string("Trace branch chain rejected: ")+e.what();}
    return result;
}
MillenniumAmigaBootstrapRelocatorObservationResult ReleaseRuntimeCoordinator::observe_millennium_amiga_trace_register_prefix(const MillenniumAmigaTraceRegisterPrefixRuntimeObservation o){MillenniumAmigaBootstrapRelocatorObservationResult r;if(!millennium_amiga_relocator_||!native_runtime_memory_||!millennium_amiga_trace_branch_chain_sequence_||millennium_amiga_trace_register_prefix_sequence_||o.sequence<=*millennium_amiga_trace_branch_chain_sequence_){r.error="Trace register prefix requires terminal branch trace";return r;}try{auto next=*millennium_amiga_relocator_;const auto x=next.execute_trace_register_prefix(o.trace);NativeRuntimeEffectBatch b{"millennium-amiga-trace-register-prefix-"+std::to_string(millennium_amiga_relocator_generation_),true,{}};b.effects.reserve(72);for(const auto&e:x.decryptions){b.effects.push_back({b.effects.size()+1,{NativeRuntimeAddressSpace::linear,std::nullopt,e.exception_frame_address},MemoryTransferElementWidth::word,NativeRuntimeByteOrder::big_endian,e.saved_status_register});b.effects.push_back({b.effects.size()+1,{NativeRuntimeAddressSpace::linear,std::nullopt,e.exception_frame_address+2},MemoryTransferElementWidth::longword,NativeRuntimeByteOrder::big_endian,e.saved_program_counter});for(std::size_t i=0;i<3;++i)b.effects.push_back({b.effects.size()+1,{NativeRuntimeAddressSpace::linear,std::nullopt,e.temporary_stack_address+i*4},MemoryTransferElementWidth::longword,NativeRuntimeByteOrder::big_endian,e.temporary_stack[i]});for(const auto&[address,value]:std::array<std::pair<std::uint32_t,std::uint32_t>,4>{{{e.restored_address,e.restored_value},{e.cursor_address,e.cursor_value},{e.saved_ciphertext_address,e.saved_ciphertext_value},{e.transformed_address,e.transformed_value}}})b.effects.push_back({b.effects.size()+1,{NativeRuntimeAddressSpace::linear,std::nullopt,address},MemoryTransferElementWidth::longword,NativeRuntimeByteOrder::big_endian,value});}auto m=*native_runtime_memory_;const auto a=m.apply(b);if(!a.accepted){r.error=a.error;return r;}*millennium_amiga_relocator_=std::move(next);*native_runtime_memory_=std::move(m);millennium_amiga_trace_register_prefix_sequence_=o.sequence;r.accepted=true;}catch(const std::exception&e){r.error=e.what();}return r;}

MillenniumAmigaBootstrapRelocatorObservationResult ReleaseRuntimeCoordinator::observe_millennium_amiga_bus_error_prefix(const MillenniumAmigaBusErrorRuntimeObservation o){MillenniumAmigaBootstrapRelocatorObservationResult r;if(!millennium_amiga_relocator_||!native_runtime_memory_||!millennium_amiga_trace_register_prefix_sequence_||millennium_amiga_bus_error_prefix_sequence_||o.sequence<=*millennium_amiga_trace_register_prefix_sequence_){r.error="Bus-error prefix requires the decrypted memory-write boundary";return r;}try{auto next=*millennium_amiga_relocator_;const auto x=next.execute_bus_error_prefix(o.exception);NativeRuntimeEffectBatch b{"millennium-amiga-bus-error-prefix-"+std::to_string(millennium_amiga_relocator_generation_),true,{}};b.effects={
{1,{NativeRuntimeAddressSpace::linear,std::nullopt,o.exception.exception_frame_address},MemoryTransferElementWidth::word,NativeRuntimeByteOrder::big_endian,o.exception.saved_status_register},
{2,{NativeRuntimeAddressSpace::linear,std::nullopt,o.exception.exception_frame_address+2},MemoryTransferElementWidth::longword,NativeRuntimeByteOrder::big_endian,o.exception.saved_program_counter},
{3,{NativeRuntimeAddressSpace::linear,std::nullopt,o.exception.exception_frame_address+6},MemoryTransferElementWidth::word,NativeRuntimeByteOrder::big_endian,o.exception.instruction_register},
{4,{NativeRuntimeAddressSpace::linear,std::nullopt,o.exception.exception_frame_address+8},MemoryTransferElementWidth::longword,NativeRuntimeByteOrder::big_endian,o.exception.fault_address},
{5,{NativeRuntimeAddressSpace::linear,std::nullopt,o.exception.exception_frame_address+12},MemoryTransferElementWidth::word,NativeRuntimeByteOrder::big_endian,o.exception.special_status_word},
{6,{NativeRuntimeAddressSpace::linear,std::nullopt,x.saved_a1_address},MemoryTransferElementWidth::longword,NativeRuntimeByteOrder::big_endian,x.saved_a1_value}};auto m=*native_runtime_memory_;const auto a=m.apply(b);if(!a.accepted){r.error=a.error;return r;}*millennium_amiga_relocator_=std::move(next);*native_runtime_memory_=std::move(m);millennium_amiga_bus_error_prefix_sequence_=o.sequence;r.accepted=true;}catch(const std::exception&e){r.error=e.what();}return r;}

MillenniumAmigaBootstrapRelocatorObservationResult ReleaseRuntimeCoordinator::observe_millennium_amiga_custom_chip_exec_prefix(const MillenniumAmigaCustomChipExecRuntimeObservation o){MillenniumAmigaBootstrapRelocatorObservationResult r;if(!millennium_amiga_relocator_||!native_runtime_memory_||!millennium_amiga_bus_error_prefix_sequence_||millennium_amiga_custom_chip_exec_prefix_sequence_||o.sequence<=*millennium_amiga_bus_error_prefix_sequence_){r.error="Custom-chip/ExecBase prefix requires the bus-error prefix";return r;}try{auto next=*millennium_amiga_relocator_;const auto x=next.execute_custom_chip_exec_prefix(o.hardware_and_exec_base);NativeRuntimeEffectBatch b{"millennium-amiga-custom-chip-exec-prefix-"+std::to_string(millennium_amiga_relocator_generation_),true,{{1,{NativeRuntimeAddressSpace::linear,std::nullopt,x.saved_d0_address},MemoryTransferElementWidth::longword,NativeRuntimeByteOrder::big_endian,x.saved_d0_value},{2,{NativeRuntimeAddressSpace::linear,std::nullopt,x.exec_base_source_address},MemoryTransferElementWidth::longword,NativeRuntimeByteOrder::big_endian,x.resulting_a6}}};auto m=*native_runtime_memory_;const auto a=m.apply(b);if(!a.accepted){r.error=a.error;return r;}*millennium_amiga_relocator_=std::move(next);*native_runtime_memory_=std::move(m);millennium_amiga_custom_chip_exec_prefix_sequence_=o.sequence;r.accepted=true;}catch(const std::exception&e){r.error=e.what();}return r;}

MillenniumAmigaBootstrapRelocatorObservationResult ReleaseRuntimeCoordinator::observe_millennium_amiga_exec_transition(const MillenniumAmigaExecTransitionRuntimeObservation o){MillenniumAmigaBootstrapRelocatorObservationResult r;if(!millennium_amiga_relocator_||!native_runtime_memory_||!millennium_amiga_custom_chip_exec_prefix_sequence_||millennium_amiga_exec_transition_sequence_||o.sequence<=*millennium_amiga_custom_chip_exec_prefix_sequence_){r.error="Exec transition requires the custom-chip/ExecBase prefix";return r;}try{auto next=*millennium_amiga_relocator_;const auto x=next.execute_exec_transition(o.returns);NativeRuntimeEffectBatch b{"millennium-amiga-exec-transition-"+std::to_string(millennium_amiga_relocator_generation_),true,{{1,{NativeRuntimeAddressSpace::linear,std::nullopt,x.saved_a1_address},MemoryTransferElementWidth::longword,NativeRuntimeByteOrder::big_endian,x.saved_a1_value}}};auto m=*native_runtime_memory_;const auto a=m.apply(b);if(!a.accepted){r.error=a.error;return r;}*millennium_amiga_relocator_=std::move(next);*native_runtime_memory_=std::move(m);millennium_amiga_exec_transition_sequence_=o.sequence;r.accepted=true;}catch(const std::exception&e){r.error=e.what();}return r;}

MillenniumAmigaBootstrapRelocatorObservationResult
ReleaseRuntimeCoordinator::observe_millennium_amiga_open_graphics(
    const MillenniumAmigaOpenGraphicsRuntimeObservation o) {
    MillenniumAmigaBootstrapRelocatorObservationResult result;
    if (!millennium_amiga_relocator_ || !native_runtime_memory_
        || !millennium_amiga_exec_transition_sequence_
        || millennium_amiga_open_graphics_sequence_
        || o.sequence <= *millennium_amiga_exec_transition_sequence_) {
        result.error = "Open-graphics service requires the Exec transition";
        return result;
    }
    try {
        auto next = *millennium_amiga_relocator_;
        const auto execution = next.execute_open_graphics(o.service);
        auto memory = *native_runtime_memory_;
        // ADDQ consumes resident state. The original zero in the source image
        // alone cannot prove that a preceding observed service preserved it.
        const auto high = memory.read_byte({NativeRuntimeAddressSpace::linear,
            std::nullopt, execution.open_count_address});
        const auto low = memory.read_byte({NativeRuntimeAddressSpace::linear,
            std::nullopt, execution.open_count_address + 1U});
        if (!high || !low || *high != 0 || *low != 0) {
            result.error = "Open-graphics count contradicts owned runtime memory";
            return result;
        }
        NativeRuntimeEffectBatch batch{
            "millennium-amiga-open-graphics-"
                + std::to_string(millennium_amiga_relocator_generation_), true, {
            {1, {NativeRuntimeAddressSpace::linear, std::nullopt,
                execution.graphics_base_address}, MemoryTransferElementWidth::longword,
                NativeRuntimeByteOrder::big_endian, execution.graphics_base_value},
            {2, {NativeRuntimeAddressSpace::linear, std::nullopt,
                execution.open_count_address}, MemoryTransferElementWidth::word,
                NativeRuntimeByteOrder::big_endian, execution.open_count_value}}};
        const auto applied = memory.apply(batch);
        if (!applied.accepted) {
            result.error = applied.error;
            return result;
        }
        *millennium_amiga_relocator_ = std::move(next);
        *native_runtime_memory_ = std::move(memory);
        millennium_amiga_open_graphics_sequence_ = o.sequence;
        result.accepted = true;
    } catch (const std::exception& error) {
        result.error = error.what();
    }
    return result;
}

MillenniumDosPostOverlayObservationResult ReleaseRuntimeCoordinator::complete_millennium_dos_handler(
    const MillenniumDosHandlerCompletionObservation observation) {
    MillenniumDosPostOverlayObservationResult result;
    if (!active_ || !session_snapshot_ || !millennium_dos_post_overlay_loop_
        || observation.function_key_index >= 10 || observation.dispatch_call_address != 0xd40a
        || observation.return_address != 0xd40d) {
        result.error = "Handler completion requires an active owned dispatch and exact return"; return result;
    }
    bool terminal=false;
    switch(observation.function_key_index) {
    case 0: terminal=millennium_dos_first_function_ && session_snapshot_->kind==RuntimeSessionKind::millennium_dos_first_function && millennium_dos_first_function_->boundary().kind==MillenniumDosFirstFunctionBoundaryKind::local_return && millennium_dos_first_function_->boundary().instruction_address==observation.terminal_instruction_address; break;
    case 1: terminal=millennium_dos_second_function_ && session_snapshot_->kind==RuntimeSessionKind::millennium_dos_second_function && millennium_dos_second_function_->boundary().kind==MillenniumDosSecondFunctionBoundaryKind::local_return && millennium_dos_second_function_->boundary().instruction_address==observation.terminal_instruction_address; break;
    case 2: terminal=millennium_dos_third_function_ && session_snapshot_->kind==RuntimeSessionKind::millennium_dos_third_function && millennium_dos_third_function_->boundary().kind==MillenniumDosThirdFunctionBoundaryKind::local_return && millennium_dos_third_function_->boundary().instruction_address==observation.terminal_instruction_address; break;
    case 3: terminal=millennium_dos_fourth_function_ && session_snapshot_->kind==RuntimeSessionKind::millennium_dos_fourth_function && millennium_dos_fourth_function_->boundary().kind==MillenniumDosFourthFunctionBoundaryKind::local_return && millennium_dos_fourth_function_->boundary().instruction_address==observation.terminal_instruction_address; break;
    case 4: terminal=millennium_dos_fifth_function_ && session_snapshot_->kind==RuntimeSessionKind::millennium_dos_fifth_function && millennium_dos_fifth_function_->boundary().kind==MillenniumDosFifthFunctionBoundaryKind::local_return && millennium_dos_fifth_function_->boundary().instruction_address==observation.terminal_instruction_address; break;
    case 5: terminal=millennium_dos_sixth_function_ && session_snapshot_->kind==RuntimeSessionKind::millennium_dos_sixth_function && millennium_dos_sixth_function_->boundary().kind==MillenniumDosSixthFunctionBoundaryKind::local_return && millennium_dos_sixth_function_->boundary().instruction_address==observation.terminal_instruction_address; break;
    case 6: terminal=millennium_dos_seventh_function_ && session_snapshot_->kind==RuntimeSessionKind::millennium_dos_seventh_function && millennium_dos_seventh_function_->boundary().kind==MillenniumDosSeventhFunctionBoundaryKind::local_return && millennium_dos_seventh_function_->boundary().instruction_address==observation.terminal_instruction_address; break;
    case 7: terminal=millennium_dos_eighth_function_ && session_snapshot_->kind==RuntimeSessionKind::millennium_dos_eighth_function && millennium_dos_eighth_function_->boundary().kind==MillenniumDosEighthFunctionBoundaryKind::local_return && millennium_dos_eighth_function_->boundary().instruction_address==observation.terminal_instruction_address; break;
    case 8: terminal=millennium_dos_ninth_function_ && session_snapshot_->kind==RuntimeSessionKind::millennium_dos_ninth_function && millennium_dos_ninth_function_->boundary().kind==MillenniumDosNinthFunctionBoundaryKind::local_return && millennium_dos_ninth_function_->boundary().instruction_address==observation.terminal_instruction_address; break;
    case 9: terminal=millennium_dos_tenth_function_ && session_snapshot_->kind==RuntimeSessionKind::millennium_dos_tenth_function && millennium_dos_tenth_function_->boundary().kind==MillenniumDosTenthFunctionBoundaryKind::local_return && millennium_dos_tenth_function_->boundary().instruction_address==observation.terminal_instruction_address; break;
    }
    if(!terminal){result.error="Handler completion is not at a proven local RET boundary";return result;}
    try { millennium_dos_post_overlay_loop_->observe_dispatch_return(observation.dispatch_call_address,observation.return_address); }
    catch(const std::exception&e){result.error=e.what();return result;}
    constexpr std::array<std::uint16_t,10> handlers{0x6f9a,0x71ca,0x6faa,0x72f9,0x7597,0x7415,0x7521,0x7306,0x7339,0x7384};
    millennium_dos_handler_completion_=MillenniumDosHandlerCompletionCheckpoint{observation.function_key_index,handlers[observation.function_key_index],observation.terminal_instruction_address,observation.return_address};
    millennium_dos_first_function_.reset(); millennium_dos_second_function_.reset(); millennium_dos_third_function_.reset(); millennium_dos_fourth_function_.reset(); millennium_dos_fifth_function_.reset(); millennium_dos_sixth_function_.reset(); millennium_dos_seventh_function_.reset(); millennium_dos_eighth_function_.reset(); millennium_dos_ninth_function_.reset(); millennium_dos_tenth_function_.reset();
    session_snapshot_=make_runtime_session_snapshot(*active_,RuntimeSessionKind::millennium_dos_post_overlay_loop); result.accepted=true; return result;
}

std::optional<MillenniumDosHandlerCompletionCheckpoint> ReleaseRuntimeCoordinator::millennium_dos_handler_completion_checkpoint() const { if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_dos_post_overlay_loop)return std::nullopt;return millennium_dos_handler_completion_; }

std::optional<MillenniumDosPresentationSnapshot>
ReleaseRuntimeCoordinator::millennium_dos_presentation() const {
    if (!session_snapshot_ || session_snapshot_->kind != RuntimeSessionKind::millennium_dos_title
        || !millennium_dos_) return std::nullopt;
    return MillenniumDosPresentationSnapshot{*millennium_dos_};
}

std::optional<MillenniumDosStartupInputSnapshot>
ReleaseRuntimeCoordinator::millennium_dos_startup_input() const {
    if (!session_snapshot_ || (session_snapshot_->kind != RuntimeSessionKind::millennium_dos_title
            && session_snapshot_->kind != RuntimeSessionKind::millennium_dos_sound_driver_boundary)
        || (!millennium_dos_sound_selection_ && !millennium_dos_title_)) return std::nullopt;
    MillenniumDosStartupInputSnapshot snapshot;
    if (millennium_dos_sound_selection_) {
        snapshot.sound_selection_active = true;
        snapshot.sound_selection_awaiting_choice = millennium_dos_sound_selection_->awaiting_choice();
        if (!snapshot.sound_selection_awaiting_choice) {
            snapshot.selected_original_filename =
                millennium_dos_sound_selection_->selected_original_filename();
            snapshot.selected_driver_is_admitted =
                millennium_dos_sound_selection_->selected_driver_is_admitted();
        }
    }
    if (millennium_dos_title_) {
        snapshot.title_active = true;
        snapshot.title_handed_off = millennium_dos_title_->handed_off();
    }
    return snapshot;
}

MillenniumDosTitleKeyboardEonResult
ReleaseRuntimeCoordinator::observe_millennium_dos_sdl_scan_code(
    const std::uint8_t set1_scan_code, const bool key_down) {
    const auto reject = [](std::string message) {
        return MillenniumDosTitleKeyboardEonResult{false, std::move(message), {}};
    };
    constexpr std::string_view titles_sha =
        "3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6";
    if (!active_ || active_runtime_generation_ == 0 || !session_snapshot_
        || (session_snapshot_->kind != RuntimeSessionKind::millennium_dos_title
            && session_snapshot_->kind
                != RuntimeSessionKind::millennium_dos_title_handoff_boundary)
        || !millennium_dos_title_ || !millennium_dos_title_->handed_off()
        || !millennium_dos_title_initialization_ || !native_runtime_memory_ || !active_media_) {
        return reject("Millennium Eon keyboard input requires the handed-off DOS title");
    }
    const auto initialization = millennium_dos_title_initialization_->checkpoint();
    if (initialization.child_code_segment == 0
        || !initialization.eon_keyboard_vector_policy_applied) {
        return reject("Millennium Eon keyboard handler has not been installed");
    }
    const auto titles = active_media_->borrow(titles_sha);
    if (!titles) return reject("Exact English TITLES.EXE is unavailable for Eon keyboard input");
    try {
        if (!millennium_dos_title_keyboard_eon_compatibility_) {
            millennium_dos_title_keyboard_eon_compatibility_.emplace(
                active_runtime_generation_, initialization.child_code_segment, *titles);
        }
        auto service = *millennium_dos_title_keyboard_eon_compatibility_;
        auto memory = *native_runtime_memory_;
        const auto result = service.submit(active_runtime_generation_,
            initialization.child_code_segment,
            service.checkpoint().last_sequence + 1U, set1_scan_code, key_down,
            *titles, memory);
        if (!result.accepted) return result;
        *native_runtime_memory_ = std::move(memory);
        millennium_dos_title_keyboard_eon_compatibility_ = std::move(service);
        return result;
    } catch (const std::exception& error) {
        return reject(std::string("Millennium Eon keyboard event rejected: ") + error.what());
    }
}

MillenniumDosSoundDriverLoadObservationResult
ReleaseRuntimeCoordinator::begin_millennium_dos_sound_driver_load(
    const std::uint64_t sequence, const std::uint16_t code_segment,
    const MillenniumDosSoundDriverCodeSegmentProvenance provenance) {
    MillenniumDosSoundDriverLoadObservationResult rejected;
    if (!active_ || !session_snapshot_ || !millennium_dos_ || !native_runtime_memory_
        || session_snapshot_->kind != RuntimeSessionKind::millennium_dos_sound_driver_boundary
        || !millennium_dos_sound_selection_) {
        rejected.error = "Sound-driver loading requires the active selected-driver boundary";
        return rejected;
    }
    if (sequence == 0 || sequence <= millennium_dos_sound_driver_load_last_sequence_) {
        rejected.error = "Sound-driver observation sequence is stale or duplicated";
        return rejected;
    }
    if (sequence != 1 || code_segment == 0 || millennium_dos_sound_driver_load_
        || !millennium_dos_sound_selection_->selected_driver_is_admitted()) {
        rejected.error = "Sound-driver entry was already admitted or has no exact selected leaf";
        return rejected;
    }
    try {
            const auto selected = millennium_dos_sound_selection_->selected_driver();
            if (!selected) throw std::runtime_error("Selected driver identity is unavailable");
            if (!active_media_) throw std::runtime_error("Active verified media is unavailable");
            const auto launcher = admit_native_code_image(*active_media_,
                "millennium-dos-mill-com-linear", "millennium-dos-launcher");
            const auto driver = active_media_->borrow(selected->sha256);
            if (!launcher.accepted() || !driver) throw std::runtime_error("Selected driver bytes are unavailable");
            const char selected_character = selected->kind
                    == MillenniumDosSoundDriverKind::ibm_speaker ? '0'
                : selected->kind == MillenniumDosSoundDriverKind::sound_blaster ? '1' : '2';
            MillenniumDosSoundDriverLoadSession next(launcher.view->bytes, *driver,
                selected_character, code_segment);
            NativeRuntimeEffectBatch batch{
                "millennium-dos-sound-driver-" + std::to_string(millennium_dos_sound_driver_load_generation_ + 1) + "-selection",
                true, {}};
            for (std::size_t i=0; i<next.runtime_byte_effects().size(); ++i) {
                const auto& effect=next.runtime_byte_effects()[i];
                batch.effects.push_back({i+1,{NativeRuntimeAddressSpace::linear,std::nullopt,effect.address},MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::little_endian,effect.value});
            }
            auto memory=*native_runtime_memory_;
            const auto applied=memory.apply(batch);
            if(!applied.accepted) throw std::runtime_error(applied.error);
            millennium_dos_sound_driver_load_=std::move(next);
            *native_runtime_memory_=std::move(memory);
            ++millennium_dos_sound_driver_load_generation_;
            millennium_dos_sound_driver_load_last_sequence_=sequence;
            millennium_dos_sound_driver_code_segment_provenance_=provenance;
            millennium_dos_compatibility_runner_.emplace(
                millennium_dos_sound_driver_load_generation_, sequence, code_segment);
            return {true,{}};
    } catch(const std::exception& e) { rejected.error=e.what(); return rejected; }
}

MillenniumDosSoundDriverLoadObservationResult
ReleaseRuntimeCoordinator::observe_millennium_dos_sound_driver_load(
    const MillenniumDosSoundDriverLoadObservation observation) {
    if (const auto* entry = std::get_if<MillenniumDosSoundDriverLoadEntryObservation>(&observation)) {
        return begin_millennium_dos_sound_driver_load(entry->sequence, entry->code_segment,
            MillenniumDosSoundDriverCodeSegmentProvenance::external_observation);
    }
    MillenniumDosSoundDriverLoadObservationResult rejected;
    if (!active_ || !session_snapshot_ || !millennium_dos_ || !native_runtime_memory_
        || session_snapshot_->kind != RuntimeSessionKind::millennium_dos_sound_driver_boundary
        || !millennium_dos_sound_selection_) {
        rejected.error = "Sound-driver loading requires the active selected-driver boundary";
        return rejected;
    }
    const auto sequence = std::visit([](const auto& value) { return value.sequence; }, observation);
    if (sequence == 0 || sequence <= millennium_dos_sound_driver_load_last_sequence_) {
        rejected.error = "Sound-driver observation sequence is stale or duplicated";
        return rejected;
    }
    if (!millennium_dos_sound_driver_load_ || !millennium_dos_compatibility_runner_) {
        rejected.error="Sound-driver entry observation is required first"; return rejected;
    }
    if (!millennium_dos_compatibility_runner_->accepts(sequence)) {
        rejected.error="Compatibility runner requires the exact next observation sequence";
        return rejected;
    }
    if (std::holds_alternative<MillenniumDosSoundDriverOpenObservation>(observation)
        || std::holds_alternative<MillenniumDosSoundDriverSeekObservation>(observation)
        || std::holds_alternative<MillenniumDosSoundDriverAllocationObservation>(observation)
        || std::holds_alternative<MillenniumDosSoundDriverReadObservation>(observation)
        || std::holds_alternative<MillenniumDosSoundDriverCloseObservation>(observation)) {
        rejected.error="Native compatibility service owns deterministic driver file and arena operations";
        return rejected;
    }
    auto next=*millennium_dos_sound_driver_load_;
    auto memory=*native_runtime_memory_;
    auto runner=*millennium_dos_compatibility_runner_;
    const auto before_memory=next.memory_effects().size();
    const auto before_words=next.runtime_word_effects().size();
    try {
        std::visit([&](const auto& value) {
            using T=std::decay_t<decltype(value)>;
            if constexpr(std::is_same_v<T,MillenniumDosSoundDriverOpenObservation>) next.observe_open_result(value.instruction,value.carry,value.ax);
            else if constexpr(std::is_same_v<T,MillenniumDosSoundDriverSeekObservation>) {
                if(next.state()==MillenniumDosSoundDriverLoadState::awaiting_seek_end_result) next.observe_seek_end_result(value.instruction,value.carry,value.bx,value.ax,value.dx);
                else next.observe_seek_start_result(value.instruction,value.carry,value.bx,value.ax,value.dx);
            } else if constexpr(std::is_same_v<T,MillenniumDosSoundDriverAllocationObservation>) next.observe_allocation_result(value.instruction,value.carry,value.ax);
            else if constexpr(std::is_same_v<T,MillenniumDosSoundDriverReadObservation>) next.observe_read_result(value.instruction,value.carry,value.bx,value.ax);
            else if constexpr(std::is_same_v<T,MillenniumDosSoundDriverCloseObservation>) next.observe_close_result(value.instruction,value.carry,value.bx);
            else if constexpr(std::is_same_v<T,MillenniumDosSoundDriverVectorObservation>) next.observe_vector_install(value.instruction,value.ax,value.dx);
            else if constexpr(std::is_same_v<T,MillenniumDosSoundDriverStackObservation>) next.observe_parent_stack(value.instruction,value.address,value.value);
            else if constexpr(std::is_same_v<T,MillenniumDosSoundDriverTitleExecObservation>) next.observe_title_exec_request(value.instruction,value.ax,value.dx,value.parameter_block);
            else throw std::runtime_error("Sound-driver entry observation is valid only before admission");
        },observation);
        if(next.memory_effects().size()!=before_memory){
            NativeRuntimeEffectBatch batch{"millennium-dos-sound-driver-"+std::to_string(millennium_dos_sound_driver_load_generation_)+"-image",true,{}};
            batch.effects.reserve(next.memory_effects().size());
            for(std::size_t i=0;i<next.memory_effects().size();++i){const auto&e=next.memory_effects()[i];batch.effects.push_back({i+1,{NativeRuntimeAddressSpace::dos_segmented,e.segment,e.offset},MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::little_endian,e.value});}
            const auto applied=memory.apply(batch);if(!applied.accepted)throw std::runtime_error(applied.error);
        }
        if(next.runtime_word_effects().size()!=before_words){
            NativeRuntimeEffectBatch batch{"millennium-dos-sound-driver-"+std::to_string(millennium_dos_sound_driver_load_generation_)+"-parent",true,{}};
            for(std::size_t i=0;i<next.runtime_word_effects().size();++i){const auto&e=next.runtime_word_effects()[i];batch.effects.push_back({i+1,{NativeRuntimeAddressSpace::linear,std::nullopt,e.address},MemoryTransferElementWidth::word,NativeRuntimeByteOrder::little_endian,e.value});}
            const auto applied=memory.apply(batch);if(!applied.accepted)throw std::runtime_error(applied.error);
        }
        if(next.state()==MillenniumDosSoundDriverLoadState::title_exec_requested){
            if(!millennium_dos_->title_flow)throw std::runtime_error("English title flow is unavailable");
            constexpr std::string_view mill_sha =
                "4edc491db60d18ba74cda380c7ce99705b262801298829b63b09932f23f8667e";
            constexpr std::string_view titles_sha =
                "3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6";
            if (!active_media_) throw std::runtime_error("Active verified media is unavailable");
            const auto& media=*active_media_;
            const auto mill=media.borrow(mill_sha);
            const auto titles=media.borrow(titles_sha);
            if(!mill||!titles)throw std::runtime_error("Exact TITLES.EXE process media is unavailable");
            millennium_dos_title_exec_entry_.emplace(*mill,*titles);
            millennium_dos_title_=std::make_unique<MillenniumDosTitleSession>(*millennium_dos_->title_flow);
        }
    } catch(const std::exception&e){rejected.error=e.what();return rejected;}
    runner.commit(sequence);
    millennium_dos_sound_driver_load_=std::move(next);*native_runtime_memory_=std::move(memory);
    millennium_dos_compatibility_runner_=std::move(runner);
    millennium_dos_sound_driver_load_last_sequence_=sequence;return {true,{}};
}

std::optional<MillenniumDosSoundDriverLoadCheckpoint>
ReleaseRuntimeCoordinator::millennium_dos_sound_driver_load_checkpoint()const{
    if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_dos_sound_driver_boundary||!millennium_dos_sound_driver_load_)return std::nullopt;
    const auto&s=*millennium_dos_sound_driver_load_;
    const auto code_segment = millennium_dos_compatibility_runner_
        ? millennium_dos_compatibility_runner_->code_segment() : std::uint16_t{0};
    return MillenniumDosSoundDriverLoadCheckpoint{millennium_dos_sound_driver_load_generation_,millennium_dos_sound_driver_load_last_sequence_,s.state(),s.boundary(),s.driver().kind,s.memory_effects().size(),s.file_handle(),s.load_segment(),code_segment,millennium_dos_sound_driver_code_segment_provenance_,s.parent_stack_provenance(),s.runtime_word_effects(),s.runtime_byte_effects()};
}

MillenniumDosVideoDriverLoadObservationResult
ReleaseRuntimeCoordinator::observe_millennium_dos_video_driver_load(
    const MillenniumDosVideoDriverLoadObservation observation) {
    MillenniumDosVideoDriverLoadObservationResult rejected;
    if (!active_ || !session_snapshot_ || !millennium_dos_ || !active_media_
        || !native_runtime_memory_
        || (session_snapshot_->kind != RuntimeSessionKind::millennium_dos_sound_driver_boundary
            && session_snapshot_->kind != RuntimeSessionKind::millennium_dos_title)
        || !millennium_dos_->title_flow || millennium_dos_->language != "en") {
        rejected.error = "Video-driver observations require the active English Millennium DOS boundary";
        return rejected;
    }
    const auto sequence = std::visit([](const auto& value) { return value.sequence; }, observation);
    if (sequence == 0 || sequence <= millennium_dos_video_driver_load_last_sequence_) {
        rejected.error = "Video-driver observation sequence is stale or duplicated";
        return rejected;
    }
    try {
        auto memory = *native_runtime_memory_;
        auto next_session = millennium_dos_video_driver_load_;
        auto next_generation = millennium_dos_video_driver_load_generation_;
        if (const auto* selector = std::get_if<MillenniumDosVideoSelectorObservation>(&observation)) {
            if (next_session || selector->instruction_address != 0x0204)
                throw std::runtime_error("Video-driver loader entry is detached or already admitted");
            std::uint8_t selected = 0;
            if (selector->source == MillenniumDosVideoSelectorSource::command_tail) {
                switch (selector->command) {
                case 'e': case 'E': selected = 1; break;
                case 'm': case 'M': selected = 2; break;
                default: throw std::runtime_error("Unrecognized Millennium DOS video command-tail selector");
                }
            } else if (selector->source == MillenniumDosVideoSelectorSource::hardware_detector) {
                if (selector->raw_detector_result > 2)
                    throw std::runtime_error("Millennium DOS hardware detector result is outside 0..2");
                selected = selector->raw_detector_result == 1 ? 1 : 2;
            } else {
                throw std::runtime_error("Unknown Millennium DOS video selector provenance");
            }
            constexpr std::string_view mill_sha = "4edc491db60d18ba74cda380c7ce99705b262801298829b63b09932f23f8667e";
            constexpr std::string_view titles_sha = "3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6";
            constexpr std::string_view ega_sha = "ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a";
            constexpr std::string_view mcga_sha = "bb5106d7412a9f139b74ffdcacfc4f8dcdf25595aa90565eaec114a4301fb228";
            const auto mill = active_media_->borrow(mill_sha);
            const auto titles = active_media_->borrow(titles_sha);
            const auto driver = active_media_->borrow(selected == 1 ? ega_sha : mcga_sha);
            if (!mill || !titles || !driver) throw std::runtime_error("Exact active video-loader media is unavailable");
            MillenniumDosVideoDriverLoadSession next(*titles, *mill, *driver,
                selected == 1 ? MillenniumDosVideoDriverKind::ega640 : MillenniumDosVideoDriverKind::mcga,
                selector->source, selected, selector->command, selector->raw_detector_result);
            next_session = std::move(next);
            ++next_generation;
        } else {
            if (!next_session)
                throw std::runtime_error("Video-driver selector observation at $0204 is required first");
            auto next = *next_session;
            if (const auto* dos = std::get_if<MillenniumDosVideoDriverDosObservation>(&observation)) {
                switch (next.state()) {
                case MillenniumDosVideoDriverLoadState::awaiting_open_result: next.observe_open_result(dos->instruction,dos->carry,dos->ax); break;
                case MillenniumDosVideoDriverLoadState::awaiting_seek_end_result: next.observe_seek_end_result(dos->instruction,dos->carry,dos->bx,dos->ax,dos->dx); break;
                case MillenniumDosVideoDriverLoadState::awaiting_allocation_result: next.observe_allocation_result(dos->instruction,dos->carry,dos->ax); break;
                case MillenniumDosVideoDriverLoadState::awaiting_seek_start_result: next.observe_seek_start_result(dos->instruction,dos->carry,dos->bx,dos->ax,dos->dx); break;
                case MillenniumDosVideoDriverLoadState::awaiting_read_result: next.observe_read_result(dos->instruction,dos->carry,dos->bx,dos->ax); break;
                case MillenniumDosVideoDriverLoadState::awaiting_close_result: next.observe_close_result(dos->instruction,dos->carry,dos->bx); break;
                default: throw std::runtime_error("Video-driver loader is not awaiting a DOS result");
                }
            } else if (const auto* request = std::get_if<MillenniumDosVideoDriverSetVectorRequestObservation>(&observation)) {
                next.observe_set_vector_request(request->instruction,request->interrupt,request->ax,request->dx);
            } else if (const auto* result = std::get_if<MillenniumDosVideoDriverSetVectorResultObservation>(&observation)) {
                next.observe_set_vector_dos_result(result->instruction,result->carry,result->ax);
            } else if (const auto* ivt = std::get_if<MillenniumDosVideoDriverIvtObservation>(&observation)) {
                next.observe_ivt_vector(ivt->interrupt_number,ivt->offset,ivt->segment);
            }
            if (next.memory_effects().size() != next_session->memory_effects().size()) {
                NativeRuntimeEffectBatch batch{"millennium-dos-video-driver-" + std::to_string(next_generation) + "-image",true,{}};
                batch.effects.reserve(next.memory_effects().size());
                for (std::size_t i=0;i<next.memory_effects().size();++i) {
                    const auto& effect=next.memory_effects()[i];
                    batch.effects.push_back({i+1,{NativeRuntimeAddressSpace::dos_segmented,effect.segment,effect.offset},MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::little_endian,effect.value});
                }
                const auto applied=memory.apply(batch);
                if (!applied.accepted) throw std::runtime_error(applied.error);
            }
            next_session = std::move(next);
        }
        millennium_dos_video_driver_load_ = std::move(next_session);
        millennium_dos_video_driver_load_generation_ = next_generation;
        *native_runtime_memory_ = std::move(memory);
        millennium_dos_video_driver_load_last_sequence_ = sequence;
        return {true,{}};
    } catch (const std::exception& e) { rejected.error = e.what(); return rejected; }
}

std::optional<MillenniumDosVideoDriverLoadCheckpoint>
ReleaseRuntimeCoordinator::millennium_dos_video_driver_load_checkpoint() const {
    if (!session_snapshot_
        || (session_snapshot_->kind != RuntimeSessionKind::millennium_dos_sound_driver_boundary
            && session_snapshot_->kind != RuntimeSessionKind::millennium_dos_title)
        || !millennium_dos_video_driver_load_) return std::nullopt;
    const auto& s = *millennium_dos_video_driver_load_;
    const auto b = s.boundary();
    return MillenniumDosVideoDriverLoadCheckpoint{millennium_dos_video_driver_load_generation_,
        millennium_dos_video_driver_load_last_sequence_,s.state(),b,s.driver().kind,
        s.selector_source(),s.selector(),s.observed_command(),s.raw_detector_result(),
        s.driver().byte_size,s.memory_effects().size(),
        s.file_handle(),s.load_segment(),s.set_vector_carry(),
        s.state()!=MillenniumDosVideoDriverLoadState::set_vector_result_boundary,s.set_vector_ax(),
        s.ivt_observation() ? std::optional<MillenniumDosVideoDriverIvtObservation>{
            MillenniumDosVideoDriverIvtObservation{millennium_dos_video_driver_load_last_sequence_,
                s.ivt_observation()->interrupt_number,s.ivt_observation()->offset,s.ivt_observation()->segment}}
            : std::nullopt,
        s.ivt_observation_matches_loaded_driver()};
}

MillenniumDosVideoFunctionZeroObservationResult
ReleaseRuntimeCoordinator::observe_millennium_dos_video_function_zero_bios_result(
    const MillenniumDosVideoFunctionZeroBiosResult observation) {
    MillenniumDosVideoFunctionZeroObservationResult result;
    if (!active_ || !session_snapshot_ || !active_media_ || !native_runtime_memory_
        || session_snapshot_->kind != RuntimeSessionKind::millennium_dos_title
        || !millennium_dos_title_initialization_
        || millennium_dos_title_initialization_->checkpoint().state
            != MillenniumDosTitleInitializationState::private_interrupt_result_boundary
        || !millennium_dos_video_driver_load_
        || !millennium_dos_video_driver_load_->ivt_observation_matches_loaded_driver()
        || millennium_dos_video_driver_load_->set_vector_carry()) {
        result.error = "Video function-zero BIOS result requires the active title and installed INT 91h video driver";
        return result;
    }
    if (observation.sequence == 0
        || observation.sequence <= millennium_dos_video_function_zero_last_sequence_
        || observation.sequence <= millennium_dos_video_driver_load_last_sequence_
        || observation.sequence
            <= millennium_dos_title_initialization_->checkpoint().last_sequence) {
        result.error = "Video function-zero BIOS result sequence is stale or duplicated";
        return result;
    }
    try {
        const auto& load = *millennium_dos_video_driver_load_;
        const auto kind = load.driver().kind;
        constexpr std::string_view ega_sha =
            "ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a";
        constexpr std::string_view mcga_sha =
            "bb5106d7412a9f139b74ffdcacfc4f8dcdf25595aa90565eaec114a4301fb228";
        const auto source = active_media_->borrow(
            kind == MillenniumDosVideoDriverKind::ega640 ? ega_sha : mcga_sha);
        if (!source) throw std::runtime_error("Exact active video-driver leaf is unavailable");

        auto session = millennium_dos_video_function_zero_;
        auto generation = millennium_dos_video_function_zero_generation_;
        auto memory = *native_runtime_memory_;
        if (!session) {
            const auto cached = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
                load.load_segment(), load.driver().function_zero_cached_mode_address});
            if (!cached) throw std::runtime_error("Video function-zero cache byte is not initialized in owned DOS memory");
            session.emplace(*source, kind, *cached, observation.sequence);
            generation = millennium_dos_video_driver_load_generation_;
        }
        session->observe_bios_result(observation);
        const auto write = session->cache_write();
        if (write) {
            NativeRuntimeEffectBatch batch{
                "millennium-dos-video-function-zero-" + std::to_string(generation)
                    + "-cache-" + std::to_string(observation.sequence), true,
                {{1, {NativeRuntimeAddressSpace::dos_segmented, load.load_segment(),
                    write->driver_local_address}, MemoryTransferElementWidth::byte,
                    NativeRuntimeByteOrder::little_endian, write->value}}};
            const auto applied = memory.apply(batch);
            if (!applied.accepted) throw std::runtime_error(applied.error);
        }
        millennium_dos_video_function_zero_ = std::move(session);
        millennium_dos_video_function_zero_generation_ = generation;
        millennium_dos_video_function_zero_last_sequence_ = observation.sequence;
        *native_runtime_memory_ = std::move(memory);
        result.accepted = true;
    } catch (const std::exception& e) {
        result.error = e.what();
    }
    return result;
}

std::optional<MillenniumDosVideoFunctionZeroCheckpoint>
ReleaseRuntimeCoordinator::millennium_dos_video_function_zero_checkpoint() const {
    if (!active_ || !session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::millennium_dos_title
        || !millennium_dos_video_function_zero_ || !millennium_dos_video_driver_load_
        || !millennium_dos_video_driver_load_->ivt_observation_matches_loaded_driver()) {
        return std::nullopt;
    }
    const auto& session = *millennium_dos_video_function_zero_;
    return MillenniumDosVideoFunctionZeroCheckpoint{
        millennium_dos_video_function_zero_generation_,
        millennium_dos_video_driver_load_->load_segment(),
        millennium_dos_video_driver_load_->driver().kind,
        session.state(), session.boundary(), session.bios_results().size(), session.outcome()};
}

std::optional<MillenniumDosVideoFunction31Outcome>
ReleaseRuntimeCoordinator::millennium_dos_video_function_31_checkpoint() const {
    if (!active_ || !session_snapshot_ || !active_media_ || !native_runtime_memory_
        || (session_snapshot_->kind != RuntimeSessionKind::millennium_dos_sound_driver_boundary
            && session_snapshot_->kind != RuntimeSessionKind::millennium_dos_title)
        || !millennium_dos_video_driver_load_
        || !millennium_dos_video_driver_load_->ivt_observation_matches_loaded_driver()
        || millennium_dos_video_driver_load_->set_vector_carry()) {
        return std::nullopt;
    }
    const auto& load = *millennium_dos_video_driver_load_;
    const auto kind = load.driver().kind;
    const auto state_offset = load.driver().function_thirty_one_state_address;
    const auto value = native_runtime_memory_->read_byte({
        NativeRuntimeAddressSpace::dos_segmented, load.load_segment(), state_offset});
    if (!value) return std::nullopt;

    constexpr std::string_view ega_sha =
        "ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a";
    constexpr std::string_view mcga_sha =
        "bb5106d7412a9f139b74ffdcacfc4f8dcdf25595aa90565eaec114a4301fb228";
    const auto source = active_media_->borrow(
        kind == MillenniumDosVideoDriverKind::ega640 ? ega_sha : mcga_sha);
    if (!source) return std::nullopt;
    MillenniumDosVideoFunction31Session function(*source, kind);
    function.observe_local_state_read({
        millennium_dos_video_driver_load_last_sequence_ + 1,
        load.driver().function_thirty_one_address,
        load.load_segment(), state_offset, *value});
    return function.outcome();
}

std::optional<MillenniumDosCompatibilityRunnerCheckpoint>
ReleaseRuntimeCoordinator::tick_millennium_dos_compatibility_runner() {
  if (active_ && session_snapshot_ &&
      session_snapshot_->kind == RuntimeSessionKind::millennium_dos_title &&
      millennium_dos_title_initialization_ &&
      millennium_dos_compatibility_runner_ && native_runtime_memory_) {
    auto next = *millennium_dos_title_initialization_;
    auto runner = *millennium_dos_compatibility_runner_;
    auto memory = *native_runtime_memory_;
    const auto initial_effects = next.checkpoint().memory_effects.size();
    try {
      runner.synchronize_external_sequence(next.checkpoint().last_sequence);
      constexpr std::string_view library_hash =
          "6bc6484fbea66a8e4eaf61b53d7eeab62a358b2c76a40897cca9f80c861b7678";
      constexpr std::string_view titles_hash =
          "3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6";
      if (!active_media_) throw std::runtime_error("Active verified media is unavailable");
      const auto& media = *active_media_;
      const auto library = media.borrow(library_hash);
      if (!library)
        throw std::runtime_error(
            "Exact TITLE.LIB compatibility source is unavailable");
      const auto titles_executable = media.borrow(titles_hash);
      if (!titles_executable)
        throw std::runtime_error("Exact TITLES.EXE palette source is unavailable");
      while (true) {
        const auto c = next.checkpoint();
        runner.synchronize_external_sequence(c.last_sequence);
        const auto sequence = runner.next_sequence();
        const auto memory_state =
            c.state >= MillenniumDosTitleInitializationState::
                           dos_resize_result_boundary &&
            c.state <= MillenniumDosTitleInitializationState::
                           dos_second_buffer_allocation_result_boundary;
        const auto library_memory =
            c.state == MillenniumDosTitleInitializationState::
                           dos_file_sized_allocation_result_boundary ||
            c.state == MillenniumDosTitleInitializationState::
                           dos_single_paragraph_allocation_result_boundary ||
            c.state == MillenniumDosTitleInitializationState::
                           dos_scratch_allocation_result_boundary ||
            c.state == MillenniumDosTitleInitializationState::
                           dos_scratch_free_result_boundary;
        if (memory_state || library_memory) {
          const bool allocation = c.dos_boundary.service == 0x48;
          bool carry = false;
          std::uint16_t ax = 0, bx = c.dos_boundary.bx;
          if (allocation) {
            const auto allocated =
                runner.allocate_title_paragraphs(c.dos_boundary.bx);
            if (allocated.allocation)
              ax = allocated.allocation->segment;
            else {
              carry = true;
              ax = 8;
              bx = runner.remaining_title_paragraphs();
              runner.record_automatic_operation();
            }
          } else {
            // Both recovered AH=49 calls release ES after the
            // deliberately failed oversized request. There is no
            // arena allocation to release.
            carry = true;
            ax = 9;
            runner.record_automatic_operation();
          }
          next.observe_dos_memory_result(
              {sequence, c.dos_boundary.interrupt_address,
               c.dos_boundary.return_address, carry, ax, bx,
               static_cast<std::uint16_t>(carry ? 0x0203 : 0x0202)});
          continue;
        }
        const bool file_state =
            c.state == MillenniumDosTitleInitializationState::
                           dos_file_open_result_boundary ||
            c.state == MillenniumDosTitleInitializationState::
                           dos_file_seek_result_boundary ||
            c.state == MillenniumDosTitleInitializationState::
                           dos_file_close_result_boundary ||
            c.state == MillenniumDosTitleInitializationState::
                           dos_library_open_result_boundary ||
            c.state == MillenniumDosTitleInitializationState::
                           dos_library_read_result_boundary ||
            c.state == MillenniumDosTitleInitializationState::
                           dos_library_close_result_boundary;
        if (file_state) {
          std::uint16_t ax = 0, cx = c.dos_boundary.cx, dx = c.dos_boundary.dx;
          if (c.dos_boundary.service == 0x3d)
            ax = runner.compatibility_file_handle();
          else if (c.dos_boundary.service == 0x42) {
            ax = static_cast<std::uint16_t>(library->size());
            dx = 0;
          } else if (c.dos_boundary.service == 0x3f) {
            std::size_t consumed = 0;
            for (const auto &receipt : c.dos_file_results)
              if (receipt.interrupt_address == 0x057c && !receipt.carry)
                consumed += receipt.ax;
            ax = consumed >= library->size()
                     ? 0
                     : static_cast<std::uint16_t>(std::min<std::size_t>(
                           cx, library->size() - consumed));
          }
          next.observe_dos_file_result({sequence,
                                        c.dos_boundary.interrupt_address,
                                        c.dos_boundary.return_address, false,
                                        ax, c.dos_boundary.bx, cx, dx, 0x0202},
                                       *library);
          runner.record_automatic_operation();
          const auto reached = next.checkpoint();
          if (reached.state == MillenniumDosTitleInitializationState::
                                   library_relocation_complete) {
            next.execute_post_relocation(runner.next_sequence(), *library);
            runner.record_automatic_operation();
          }
          const auto relocated = next.checkpoint();
          if (relocated.state == MillenniumDosTitleInitializationState::
                                     post_library_setup_call_boundary) {
            next.execute_post_library_setup(runner.next_sequence(), 0x1bef,
                                            0x1aac);
            runner.record_automatic_operation();
          }
          continue;
        }
        const bool palette_state =
            c.state == MillenniumDosTitleInitializationState::bios_palette_interrupt_boundary ||
            c.state == MillenniumDosTitleInitializationState::library_palette_bios_interrupt_boundary;
        if (palette_state) {
          next.execute_native_palette_bios_service(*titles_executable);
          runner.record_automatic_operation();
          if (next.checkpoint().state == MillenniumDosTitleInitializationState::
                  post_library_setup_call_boundary) {
            const auto reached = next.checkpoint();
            next.execute_post_library_setup(reached.last_sequence + 1, 0x1bef, 0x1aac);
          }
          if (next.checkpoint().state == MillenniumDosTitleInitializationState::
                  post_video_setup_call_boundary) {
            const auto reached = next.checkpoint();
            next.execute_post_video_setup(reached.last_sequence + 1, 0x1c0e, 0x135e);
          }
          if (next.checkpoint().state == MillenniumDosTitleInitializationState::
                  post_video_graphics_call_boundary) {
            const auto reached = next.checkpoint();
            next.execute_post_video_graphics_call(reached.last_sequence + 1, 0x1c11, 0x0ff3);
          }
          continue;
        }
        break;
      }
      const auto completed = next.checkpoint();
      // This is one atomic compatibility service, while recovered
      // instructions may revisit a byte.  Normalize to its final byte state
      // before admission: last writer wins exactly as the sequential
      // instruction stream does, and the native-memory batch remains bounded
      // and non-overlapping.
      std::map<NativeRuntimeLocation, std::uint8_t> final_bytes;
      for (std::size_t i = initial_effects; i < completed.memory_effects.size();
           ++i) {
        const auto &e = completed.memory_effects[i];
        const auto location = NativeRuntimeLocation{
            NativeRuntimeAddressSpace::dos_segmented,
            (e.explicit_segment || e.segment != 0) ? e.segment
                                                    : completed.child_code_segment,
            e.offset};
        final_bytes[location] = static_cast<std::uint8_t>(e.value & 0xffU);
        if (e.width == MillenniumDosTitleInitializationEffectWidth::word) {
          auto high = location;
          ++high.offset;
          final_bytes[high] = static_cast<std::uint8_t>(e.value >> 8U);
        }
      }
      if (!final_bytes.empty()) {
        NativeRuntimeEffectBatch batch{
            "millennium-dos-title-compatibility-chain-" +
                std::to_string(completed.last_sequence),
            true,
            {}};
        batch.effects.reserve(final_bytes.size());
        for (const auto &[location, value] : final_bytes) {
          batch.effects.push_back(
              {batch.effects.size() + 1, location,
               MemoryTransferElementWidth::byte,
               NativeRuntimeByteOrder::little_endian, value});
        }
        const auto applied = memory.apply(batch);
        if (!applied.accepted)
          throw std::runtime_error(applied.error);
      }
      millennium_dos_title_initialization_ = std::move(next);
      millennium_dos_compatibility_runner_ = std::move(runner);
      *native_runtime_memory_ = std::move(memory);
      auto out = millennium_dos_compatibility_runner_->checkpoint(
          MillenniumDosSoundDriverLoadState::title_exec_requested, {});
      out.title_state = completed.state;
      out.external_result_required = true;
      return out;
    } catch (const std::exception &e) {
      auto out = millennium_dos_compatibility_runner_->checkpoint(
          MillenniumDosSoundDriverLoadState::title_exec_requested, {},
          e.what());
      out.title_state =
          millennium_dos_title_initialization_->checkpoint().state;
      return out;
    }
  }
  if (!active_ || !session_snapshot_ ||
      session_snapshot_->kind !=
          RuntimeSessionKind::millennium_dos_sound_driver_boundary ||
      !millennium_dos_sound_driver_load_ ||
      !millennium_dos_compatibility_runner_ || !native_runtime_memory_)
    return std::nullopt;
  auto next = *millennium_dos_sound_driver_load_;
  auto runner = *millennium_dos_compatibility_runner_;
  auto memory = *native_runtime_memory_;
  try {
    // These results are properties of the admitted immutable leaf and of
    // Eon's private one-leaf compatibility service. No guest DOS state is
    // inferred. Run until the next operation needs external process state.
    while (true) {
      switch (next.state()) {
      case MillenniumDosSoundDriverLoadState::awaiting_open_result:
        next.observe_open_result(0x02d2, false,
                                 runner.compatibility_file_handle());
        runner.record_automatic_operation();
        continue;
      case MillenniumDosSoundDriverLoadState::awaiting_seek_end_result:
        next.observe_seek_end_result(
            0x02eb, false, runner.compatibility_file_handle(),
            static_cast<std::uint16_t>(next.driver().byte_size), 0);
        runner.record_automatic_operation();
        continue;
      case MillenniumDosSoundDriverLoadState::awaiting_allocation_result: {
        const auto paragraphs =
            static_cast<std::uint32_t>((next.driver().byte_size + 15U) / 16U);
        const auto allocated = runner.allocate_paragraphs(paragraphs);
        if (!allocated.allocation)
          throw std::runtime_error(allocated.error);
        next.observe_allocation_result(0x02fa, false,
                                       allocated.allocation->segment);
        continue;
      }
      case MillenniumDosSoundDriverLoadState::awaiting_seek_start_result:
        next.observe_seek_start_result(
            0x0309, false, runner.compatibility_file_handle(), 0, 0);
        runner.record_automatic_operation();
        continue;
      case MillenniumDosSoundDriverLoadState::awaiting_read_result: {
        next.observe_read_result(
            0x0313, false, runner.compatibility_file_handle(),
            static_cast<std::uint16_t>(next.driver().byte_size));
        NativeRuntimeEffectBatch batch{
            "millennium-dos-sound-driver-" +
                std::to_string(millennium_dos_sound_driver_load_generation_) +
                "-image",
            true,
            {}};
        batch.effects.reserve(next.memory_effects().size());
        for (std::size_t i = 0; i < next.memory_effects().size(); ++i) {
          const auto &e = next.memory_effects()[i];
          batch.effects.push_back(
              {i + 1,
               {NativeRuntimeAddressSpace::dos_segmented, e.segment, e.offset},
               MemoryTransferElementWidth::byte,
               NativeRuntimeByteOrder::little_endian,
               e.value});
        }
        const auto applied = memory.apply(batch);
        if (!applied.accepted)
          throw std::runtime_error(applied.error);
        runner.record_automatic_operation();
        continue;
      }
      case MillenniumDosSoundDriverLoadState::awaiting_close_result:
        next.observe_close_result(0x0319, false,
                                  runner.compatibility_file_handle());
        runner.record_automatic_operation();
        continue;
      case MillenniumDosSoundDriverLoadState::awaiting_vector_install: {
        // The exact loader leaves DS at its owned allocation segment.
        // $0234 clears DX; $0236 selects DOS SetVect for INT $95.
        // This is Eon's process-local vector table, not captured DOS
        // state, and installing the pointer does not invoke the driver.
        const auto allocation = runner.checkpoint(next.state(), next.boundary())
                                    .paragraph_arena.allocations;
        const auto owned = std::find_if(
            allocation.begin(), allocation.end(), [&](const auto &entry) {
              return entry.segment == next.load_segment();
            });
        if (owned == allocation.end())
          throw std::runtime_error(
              "Driver vector requires an owned allocation");
        NativeRuntimeEffectBatch batch{
            "millennium-dos-sound-vector-" +
                std::to_string(millennium_dos_sound_driver_load_generation_),
            true,
            {{1,
              {NativeRuntimeAddressSpace::dos_segmented, std::uint16_t{0},
               0x254},
              MemoryTransferElementWidth::word,
              NativeRuntimeByteOrder::little_endian,
              0},
             {2,
              {NativeRuntimeAddressSpace::dos_segmented, std::uint16_t{0},
               0x256},
              MemoryTransferElementWidth::word,
              NativeRuntimeByteOrder::little_endian,
              next.load_segment()}}};
        const auto applied = memory.apply(batch);
        if (!applied.accepted)
          throw std::runtime_error(applied.error);
        next.observe_vector_install(0x0239, 0x2595, 0);
        runner.record_automatic_operation();
        continue;
      }
      case MillenniumDosSoundDriverLoadState::awaiting_parent_stack:
        // The exact English COM source resets SP to $0100 at entry. Its prior
        // near calls return, and CALL $031c at $0240 leaves one return word
        // active at the $032f store, so this compatibility process has SP
        // $00fe. This is source-derived Eon state, not a captured DOS value.
        next.apply_compatibility_parent_stack();
        runner.record_automatic_operation();
        continue;
      case MillenniumDosSoundDriverLoadState::title_exec_boundary: {
        // This is the parent-side request only. Creating a DOS process and
        // reporting its entry must come from an external observation.
        next.observe_title_exec_request(0x0336, 0x4b00, 0x068f, 0x067a);
        runner.record_automatic_operation();
        continue;
      }
      default:
        millennium_dos_sound_driver_load_ = std::move(next);
        millennium_dos_compatibility_runner_ = std::move(runner);
        *native_runtime_memory_ = std::move(memory);
        auto checkpoint = millennium_dos_compatibility_runner_->checkpoint(
            millennium_dos_sound_driver_load_->state(),
            millennium_dos_sound_driver_load_->boundary());
        if (millennium_dos_title_initialization_) {
          checkpoint.external_result_required = true;
        }
        millennium_dos_sound_driver_load_last_sequence_ =
            checkpoint.last_sequence;
        return checkpoint;
      }
    }
  } catch (const std::exception &e) {
    return millennium_dos_compatibility_runner_->checkpoint(
        millennium_dos_sound_driver_load_->state(),
        millennium_dos_sound_driver_load_->boundary(), e.what());
  }
}

bool ReleaseRuntimeCoordinator::advance_millennium_dos_title_local_continuation(
    std::string& error) {
  if (!session_snapshot_ ||
      (session_snapshot_->kind != RuntimeSessionKind::millennium_dos_title &&
       session_snapshot_->kind != RuntimeSessionKind::millennium_dos_sound_driver_boundary) ||
      !millennium_dos_title_initialization_) {
    return false;
  }
  auto next = *millennium_dos_title_initialization_;
  auto memory = native_runtime_memory_ ? std::optional{*native_runtime_memory_}
                                       : std::nullopt;
  const auto prior_effects = next.checkpoint().memory_effects.size();
  bool memory_effects_applied = false;
  try {
    const auto checkpoint = next.checkpoint();
    const bool graphics_library_read =
        checkpoint.state == MillenniumDosTitleInitializationState::graphics_descriptor_far_read_boundary
        || checkpoint.state == MillenniumDosTitleInitializationState::graphics_record_word_read_boundary
        || checkpoint.state == MillenniumDosTitleInitializationState::graphics_record_second_word_read_boundary
        || checkpoint.state == MillenniumDosTitleInitializationState::graphics_record_third_word_read_boundary
        || checkpoint.state == MillenniumDosTitleInitializationState::graphics_record_byte_read_boundary
        || checkpoint.state == MillenniumDosTitleInitializationState::graphics_record_second_byte_read_boundary
        || checkpoint.state == MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_four_header_byte_boundary
        || checkpoint.state == MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_four_header_second_byte_boundary
        || checkpoint.state == MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_four_header_word_boundary;
    if (graphics_library_read && !next.descriptor_loop_can_drive()) {
      constexpr std::string_view library_sha =
          "6bc6484fbea66a8e4eaf61b53d7eeab62a358b2c76a40897cca9f80c861b7678";
      if (!memory || !active_media_)
        throw std::runtime_error("Graphics descriptor read requires owned memory and verified TITLE.LIB");
      const auto library = active_media_->borrow(library_sha);
      if (!library)
        throw std::runtime_error("Exact TITLE.LIB source is unavailable for graphics descriptor read");
      try {
        next.advance_eon_owned_graphics_far_read(
            checkpoint.last_sequence + 1U, *library, *memory);
      } catch (const std::runtime_error& exception) {
        if (std::string_view(exception.what())
            == "Eon graphics descriptor pointer is outside exact TITLE.LIB bytes") {
          // The caller has reached a far read whose source is not proved to
          // be the admitted library. Leave it as an external observation.
          return false;
        }
        throw;
      }
      // The helper verifies the hash-bound far source and advances the
      // session ledger. Commit its newly derived header fields to the owned
      // runtime image before the next native boundary reads those cells.
    } else if (next.descriptor_loop_can_drive()) {
      constexpr std::string_view library_sha =
          "6bc6484fbea66a8e4eaf61b53d7eeab62a358b2c76a40897cca9f80c861b7678";
      if (!memory || !active_media_)
        throw std::runtime_error("Title loop requires owned memory and verified media");
      const auto library = active_media_->borrow(library_sha);
      if (!library) throw std::runtime_error("Exact TITLE.LIB loop source is unavailable");
      const auto driven = next.drive_descriptor_loop_from_title_library(
          *memory, *library, {checkpoint.last_sequence + 1, 256});
      if (!driven.accepted) { error = driven.error; return false; }
      memory_effects_applied = true;
    } else {
      switch (checkpoint.state) {
      case MillenniumDosTitleInitializationState::descriptor_loop_complete_boundary:
        if (!memory)
          throw std::runtime_error("Title loop caller requires owned native memory");
        next.advance_owned_descriptor_loop_caller(
            checkpoint.last_sequence + 1, *memory);
        break;
      case MillenniumDosTitleInitializationState::selected_local_call_boundary:
        next.execute_selected_callee_start(
            checkpoint.last_sequence + 1, checkpoint.selected_call_address,
            checkpoint.selected_call_target);
        break;
      case MillenniumDosTitleInitializationState::
              selected_callee_private_interrupt_result_boundary:
        if (!millennium_dos_video_function_four_eon_compatibility_)
          return false;
        next.advance_eon_selected_function_four(checkpoint.last_sequence + 1,
            active_runtime_generation_,
            *millennium_dos_video_function_four_eon_compatibility_);
        break;
      case MillenniumDosTitleInitializationState::
              post_video_private_interrupt_result_boundary: {
        if (!millennium_dos_video_driver_eon_compatibility_
            || millennium_dos_video_driver_eon_compatibility_->checkpoint().driver_kind
                != MillenniumDosVideoDriverKind::ega640)
          return false;
        constexpr std::string_view driver_sha =
            "ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a";
        constexpr std::string_view titles_sha =
            "3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6";
        if (!active_media_ || active_runtime_generation_ == 0)
          throw std::runtime_error("Eon EGA function-$0019 path lacks active media generation");
        const auto driver = active_media_->borrow(driver_sha);
        const auto titles = active_media_->borrow(titles_sha);
        if (!driver || !titles)
          throw std::runtime_error("Exact EGA function-$0019 media is unavailable");
        const auto service = MillenniumDosVideoFunctionNineteenEonCompatibilityService{}
            .execute(*driver, *titles,
                millennium_dos_video_driver_eon_compatibility_->checkpoint(),
                active_runtime_generation_, checkpoint.child_code_segment,
                checkpoint.boundary.interrupt_address,
                checkpoint.boundary.function,
                checkpoint.boundary.record_segment,
                checkpoint.boundary.record_offset,
                0x1c11);
        if (!service.accepted) throw std::runtime_error(service.error);
        next.advance_eon_post_video_function_nineteen(
            checkpoint.last_sequence + 1U, service.checkpoint);
        millennium_dos_video_function_nineteen_eon_compatibility_ = service.checkpoint;
        break;
      }
      case MillenniumDosTitleInitializationState::selected_followup_call_boundary:
        next.execute_selected_followup_start(
            checkpoint.last_sequence + 1,
            checkpoint.selected_followup_call_address,
            checkpoint.selected_followup_call_target);
        break;
      case MillenniumDosTitleInitializationState::post_video_followup_call_boundary:
        if (!memory)
          throw std::runtime_error("Post-video descriptor setup requires owned runtime memory");
        next.execute_post_video_followup(
            checkpoint.last_sequence + 1, 0x1c17, 0x1725, *memory);
        break;
      case MillenniumDosTitleInitializationState::post_library_next_setup_call_boundary:
        next.execute_next_setup(checkpoint.last_sequence + 1, 0x1bf2, 0x11a7);
        break;
      case MillenniumDosTitleInitializationState::post_library_followup_call_boundary:
        next.execute_followup_setup(checkpoint.last_sequence + 1, 0x1bf5, 0x114e);
        break;
      case MillenniumDosTitleInitializationState::timer_vector_far_read_boundary: {
        constexpr std::string_view titles_sha =
            "3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6";
        if (!memory || !active_media_)
          throw std::runtime_error("Eon timer-vector policy requires owned title media and memory");
        const auto titles = active_media_->borrow(titles_sha);
        if (!titles)
          throw std::runtime_error("Exact English TITLES.EXE is unavailable for Eon timer-vector policy");
        next.execute_eon_timer_vector_policy(
            checkpoint.last_sequence + 1, *titles, *memory);
        next.execute_video_hook_setup(
            checkpoint.last_sequence + 2, 0x1bf8, 0x12a0);
        memory_effects_applied = true;
        break;
      }
      case MillenniumDosTitleInitializationState::video_vector_far_read_boundary: {
        constexpr std::string_view titles_sha =
            "3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6";
        if (!memory || !active_media_)
          throw std::runtime_error("Eon keyboard-vector policy requires owned title media and memory");
        const auto titles = active_media_->borrow(titles_sha);
        if (!titles)
          throw std::runtime_error("Exact English TITLES.EXE is unavailable for Eon keyboard-vector policy");
        next.execute_eon_keyboard_vector_policy(
            checkpoint.last_sequence + 1, *titles, *memory);
        memory_effects_applied = true;
        break;
      }
      case MillenniumDosTitleInitializationState::graphics_record_payload_codec_boundary: {
        constexpr std::string_view titles_sha =
            "3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6";
        constexpr std::string_view library_sha =
            "6bc6484fbea66a8e4eaf61b53d7eeab62a358b2c76a40897cca9f80c861b7678";
        if (!memory || !active_media_ || !millennium_dos_title_memory_eon_compatibility_
            || !millennium_dos_title_memory_eon_compatibility_->first_buffer_segment
            || !millennium_dos_title_file_eon_compatibility_
            || !millennium_dos_title_library_read_eon_compatibility_
            || millennium_dos_title_file_eon_compatibility_->title_library_segment == 0
            || millennium_dos_title_library_read_eon_compatibility_->title_library_segment
                != millennium_dos_title_file_eon_compatibility_->title_library_segment
            || !millennium_dos_title_library_read_eon_compatibility_->exact_title_library_hash_admitted
            || !millennium_dos_compatibility_runner_
            || !millennium_dos_compatibility_runner_->owns_title_paragraph_segment(
                *millennium_dos_title_memory_eon_compatibility_->first_buffer_segment)) {
          throw std::runtime_error(
              "Eon P00 decoder requires the owned first 64 KiB title buffer");
        }
        const auto titles = active_media_->borrow(titles_sha);
        const auto library = active_media_->borrow(library_sha);
        if (!titles || !library)
          throw std::runtime_error("Exact English P00 decoder media is unavailable");
        next.execute_eon_p00_payload_codec(checkpoint.last_sequence + 1U,
            *titles, *library,
            *millennium_dos_title_memory_eon_compatibility_->first_buffer_segment,
            millennium_dos_title_file_eon_compatibility_->title_library_segment,
            *memory);
        memory_effects_applied = true;
        break;
      }
      case MillenniumDosTitleInitializationState::title_main_allocation_call_boundary:
        next.execute_title_main_allocation_start(
            checkpoint.last_sequence + 1, checkpoint.title_main_call_address,
            checkpoint.title_main_call_target);
        break;
      case MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_source_byte_boundary:
      case MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_first_lookup_byte_boundary:
      case MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_second_source_byte_boundary:
      case MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_second_lookup_byte_boundary: {
        // The mode-two decoder is a native continuation only when its exact
        // current segmented source byte is already owned by this runtime.  A
        // missing byte is an external preservation boundary, not a reason to
        // synthesize memory or make the session scheduler fail.
        if (!memory || checkpoint.far_byte_boundary.source_segment == 0
            || !memory->read_byte({NativeRuntimeAddressSpace::dos_segmented,
                checkpoint.far_byte_boundary.source_segment,
                checkpoint.far_byte_boundary.source_offset}))
          return false;
        const auto driven = next.drive_mode_two_from_owned_memory(*memory,
            {checkpoint.last_sequence + 1, 4});
        if (!driven.accepted) {
          error = driven.error;
          return false;
        }
        memory_effects_applied = true;
        break;
      }
      default:
        return false;
      }
    }
  } catch (const std::exception& exception) {
    error = exception.what();
    return false;
  }
  const auto checkpoint = next.checkpoint();
  if (!memory_effects_applied && checkpoint.memory_effects.size() > prior_effects) {
    if (!memory) {
      error = "Millennium title local continuation requires native memory";
      return false;
    }
    NativeRuntimeEffectBatch batch{
        "millennium-dos-title-local-" +
            std::to_string(millennium_dos_sound_driver_load_generation_) + "-" +
            std::to_string(checkpoint.last_sequence),
        true,
        {}};
    for (std::size_t i = prior_effects; i < checkpoint.memory_effects.size();
         ++i) {
      const auto& effect = checkpoint.memory_effects[i];
      batch.effects.push_back(
          {batch.effects.size() + 1,
           {NativeRuntimeAddressSpace::dos_segmented,
            (effect.explicit_segment || effect.segment != 0)
                ? effect.segment
                : checkpoint.child_code_segment,
            effect.offset},
           effect.width == MillenniumDosTitleInitializationEffectWidth::byte
               ? MemoryTransferElementWidth::byte
               : MemoryTransferElementWidth::word,
           NativeRuntimeByteOrder::little_endian,
           effect.value});
    }
    const auto applied = memory->apply(batch);
    if (!applied.accepted) {
      error = applied.error;
      return false;
    }
  }
  millennium_dos_title_initialization_ = std::move(next);
  if (memory)
    *native_runtime_memory_ = std::move(*memory);
  return true;
}

MillenniumDosSessionDriveResult
ReleaseRuntimeCoordinator::drive_millennium_dos_session(
    const std::uint32_t step_limit) {
  MillenniumDosSessionDriveResult result;
  if (step_limit == 0) {
    result.stop_reason = MillenniumDosSessionStopReason::failed;
    result.error =
        "Millennium deterministic session drive requires a nonzero step limit";
    return result;
  }
  if (!active_ || !session_snapshot_) {
    result.stop_reason = MillenniumDosSessionStopReason::inactive;
    result.error = "Millennium deterministic session drive requires an active session";
    return result;
  }
  if (!millennium_dos_compatibility_runner_) {
    result.stop_reason = MillenniumDosSessionStopReason::inactive;
    result.error = "Millennium deterministic session drive requires admitted sound-driver setup";
    return result;
  }
  const auto is_drivable = [&] {
    return session_snapshot_->kind ==
               RuntimeSessionKind::millennium_dos_sound_driver_boundary ||
           session_snapshot_->kind == RuntimeSessionKind::millennium_dos_title;
  };
  if (!is_drivable()) {
    result.stop_reason = MillenniumDosSessionStopReason::inactive;
    result.error = "Millennium deterministic session drive has no active DOS boundary";
    return result;
  }
  const auto eon_setup_route_advanced = [&] {
    return millennium_dos_title_virtual_dos_vector_policy_eon_
        && millennium_dos_title_virtual_dos_vector_policy_eon_
            ->preceding_eon_setup_boundaries_superseded;
  };
  const auto boundary = [&]() -> std::uint16_t {
    if (!eon_setup_route_advanced() && millennium_dos_title_library_read_eon_compatibility_
        && millennium_dos_title_library_read_eon_compatibility_->next_boundary)
      return millennium_dos_title_library_read_eon_compatibility_->next_boundary
          ->instruction_address;
    if (!eon_setup_route_advanced() && millennium_dos_title_file_eon_compatibility_) {
      const auto& file = *millennium_dos_title_file_eon_compatibility_;
      if (file.next_read_boundary)
        return file.next_read_boundary->instruction_address;
      if (file.stop == MillenniumDosTitleFileEonStop::sized_library_allocation_failure)
        return file.failure_address;
    }
    if (!eon_setup_route_advanced() && millennium_dos_title_memory_eon_compatibility_
        && millennium_dos_title_memory_eon_compatibility_->stop
            == MillenniumDosTitleMemoryEonStop::next_file_open_request
        && millennium_dos_title_memory_eon_compatibility_->next_open_boundary)
      return millennium_dos_title_memory_eon_compatibility_->next_open_boundary
          ->instruction_address;
    if (millennium_dos_title_initialization_) {
      const auto checkpoint = millennium_dos_title_initialization_->checkpoint();
      result.title_state = checkpoint.state;
      result.title_library_segment = checkpoint.title_library_segment;
      result.title_library_cursor = checkpoint.title_library_cursor;
      result.title_library_first_read_count = checkpoint.title_library_first_read_count;
      result.descriptor_selected_mode = checkpoint.descriptor_selected_mode;
      result.descriptor_loop_iteration = checkpoint.descriptor_loop_iteration;
      result.descriptor_loop_owned = checkpoint.descriptor_loop_owned;
      if (checkpoint.state == MillenniumDosTitleInitializationState::
              private_interrupt_result_boundary)
        return checkpoint.boundary.interrupt_address;
      if (checkpoint.continuation_address != 0)
        return checkpoint.continuation_address;
      if (checkpoint.dos_boundary.interrupt_address != 0)
        return checkpoint.dos_boundary.interrupt_address;
      return checkpoint.bios_boundary.interrupt_address;
    }
    if (millennium_dos_sound_driver_load_)
      return millennium_dos_sound_driver_load_->boundary().instruction_address;
    return 0;
  };
  const auto external_requirement = [&]()
      -> std::optional<MillenniumDosTitleExternalObservationRequirement> {
    if (!millennium_dos_title_initialization_)
      return std::nullopt;
    const auto checkpoint = millennium_dos_title_initialization_->checkpoint();
    const auto continuation = checkpoint.continuation_address;
    if (checkpoint.state == MillenniumDosTitleInitializationState::
            private_interrupt_result_boundary) {
      return {{MillenniumDosTitleExternalObservationKind::private_interrupt_result,
          checkpoint.boundary.interrupt_address,
          checkpoint.boundary.record_segment,
          checkpoint.boundary.record_offset, 0}};
    }
    if (checkpoint.state == MillenniumDosTitleInitializationState::
            descriptor_loop_wait_private_interrupt_boundary) {
      if (millennium_dos_video_driver_eon_compatibility_
          && millennium_dos_video_driver_eon_compatibility_->checkpoint().driver_kind
              == MillenniumDosVideoDriverKind::ega640) {
        return std::nullopt;
      }
      return {{MillenniumDosTitleExternalObservationKind::private_interrupt_result,
          checkpoint.boundary.interrupt_address,
          checkpoint.boundary.record_segment,
          checkpoint.boundary.record_offset, 0,
          checkpoint.title_library_segment, checkpoint.title_library_cursor,
          checkpoint.title_library_first_read_count,
          checkpoint.descriptor_selected_mode, checkpoint.descriptor_loop_iteration,
          checkpoint.descriptor_loop_owned}};
    }
    if (checkpoint.state == MillenniumDosTitleInitializationState::
            selected_callee_private_interrupt_result_boundary) {
      return {{MillenniumDosTitleExternalObservationKind::private_interrupt_result,
          checkpoint.selected_callee_boundary.interrupt_address,
          checkpoint.selected_callee_boundary.record_segment,
          checkpoint.selected_callee_boundary.record_offset, 0}};
    }
    if (checkpoint.state == MillenniumDosTitleInitializationState::
            post_video_private_interrupt_result_boundary
        || checkpoint.state == MillenniumDosTitleInitializationState::
            graphics_record_private_interrupt_result_boundary
        || checkpoint.state == MillenniumDosTitleInitializationState::
            post_descriptor_private_interrupt_result_boundary) {
      return {{MillenniumDosTitleExternalObservationKind::private_interrupt_result,
          checkpoint.boundary.interrupt_address,
          checkpoint.boundary.record_segment,
          checkpoint.boundary.record_offset, 0}};
    }
    const auto vector_state = checkpoint.state
        == MillenniumDosTitleInitializationState::dos_get_vector_zero_result_boundary
        || checkpoint.state
            == MillenniumDosTitleInitializationState::dos_set_vector_zero_result_boundary
        || checkpoint.state
            == MillenniumDosTitleInitializationState::dos_get_vector_four_result_boundary
        || checkpoint.state
            == MillenniumDosTitleInitializationState::dos_set_vector_four_result_boundary;
    if (vector_state && continuation == checkpoint.dos_boundary.interrupt_address)
      return {{MillenniumDosTitleExternalObservationKind::dos_vector_result,
          continuation, 0, 0, 0}};
    const auto bios_state = checkpoint.state
        == MillenniumDosTitleInitializationState::bios_int15_first_result_boundary
        || checkpoint.state
            == MillenniumDosTitleInitializationState::bios_int15_second_result_boundary;
    if (bios_state && continuation == checkpoint.setup_bios_boundary.interrupt_address)
      return {{MillenniumDosTitleExternalObservationKind::setup_bios_result,
          continuation, 0, 0, 0}};
    const auto palette_state = checkpoint.state
        == MillenniumDosTitleInitializationState::bios_palette_interrupt_boundary
        || checkpoint.state
            == MillenniumDosTitleInitializationState::library_palette_bios_interrupt_boundary;
    if (palette_state && continuation == checkpoint.bios_boundary.interrupt_address)
      return {{MillenniumDosTitleExternalObservationKind::palette_bios_result,
          continuation, 0, 0, 0}};
    if (continuation == checkpoint.far_byte_boundary.instruction_address
        && continuation != 0)
      return {{MillenniumDosTitleExternalObservationKind::far_byte,
          continuation, checkpoint.far_byte_boundary.source_segment,
          checkpoint.far_byte_boundary.source_offset, 1}};
    if (continuation == checkpoint.far_read_boundary.instruction_address
        && continuation != 0
        && (checkpoint.far_read_boundary.word_count == 1
            || checkpoint.far_read_boundary.word_count == 2))
      return {{checkpoint.far_read_boundary.word_count == 2
              ? MillenniumDosTitleExternalObservationKind::far_words
              : MillenniumDosTitleExternalObservationKind::far_word,
          continuation, checkpoint.far_read_boundary.source_segment,
          checkpoint.far_read_boundary.source_offset,
          checkpoint.far_read_boundary.word_count,
          checkpoint.title_library_segment, checkpoint.title_library_cursor,
          checkpoint.title_library_first_read_count,
          checkpoint.descriptor_selected_mode, checkpoint.descriptor_loop_iteration,
          checkpoint.descriptor_loop_owned}};
    return std::nullopt;
  };
  result.accepted = true;
  for (; result.steps < step_limit; ++result.steps) {
    if (millennium_dos_title_initialization_) {
      const auto checkpoint = millennium_dos_title_initialization_->checkpoint();
      if (checkpoint.eon_p00_payload_decoded) {
        result.eon_p00_codec_output = MillenniumDosSessionDriveResult::P00CodecOutput{
            checkpoint.eon_p00_output_segment, checkpoint.eon_p00_output_offset,
            checkpoint.eon_p00_pixel_count, checkpoint.eon_p00_pixels_sha256};
      }
      if (checkpoint.eon_planar_output_present) {
        result.eon_ega_planar_output = MillenniumDosSessionDriveResult::EgaPlanarOutput{
            checkpoint.eon_planar_output_segment, checkpoint.eon_planar_output_offset,
            checkpoint.eon_planar_transform_width, checkpoint.eon_planar_transform_height,
            checkpoint.eon_planar_plane_stride, checkpoint.eon_planar_output_byte_count,
            checkpoint.eon_planar_descriptor_iteration,
            checkpoint.eon_planar_lookup_file_offset, checkpoint.eon_planar_output_sha256};
      }
      result.eon_ega_planar_outputs.clear();
      result.eon_ega_planar_outputs.reserve(checkpoint.eon_planar_outputs.size());
      for (const auto& planar : checkpoint.eon_planar_outputs) {
        result.eon_ega_planar_outputs.push_back({planar.segment, planar.offset,
            planar.transform_width, planar.transform_height, planar.plane_stride,
            planar.byte_count, planar.descriptor_iteration, planar.lookup_file_offset,
            planar.bytes_sha256});
      }
    }
    const bool eon_setup_route_advanced_now = eon_setup_route_advanced();
    if (millennium_dos_title_virtual_dos_vector_policy_eon_
        && millennium_dos_title_virtual_dos_vector_policy_eon_->next_boundary) {
      const auto& policy = *millennium_dos_title_virtual_dos_vector_policy_eon_;
      if (!millennium_dos_title_int15_eon_no_cassette_
          && policy.next_boundary->instruction_address == 0x1ab9) {
        constexpr std::string_view titles_sha =
            "3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6";
        if (!active_media_) {
          result.accepted = false;
          result.stop_reason = MillenniumDosSessionStopReason::failed;
          result.stop_before_address = 0x1ab9;
          result.error = "Eon no-cassette INT $15 policy requires exact title media";
          return result;
        }
        const auto titles = active_media_->borrow(titles_sha);
        if (!titles) {
          result.accepted = false;
          result.stop_reason = MillenniumDosSessionStopReason::failed;
          result.stop_before_address = 0x1ab9;
          result.error = "Exact TITLES.EXE media is unavailable for Eon INT $15 policy";
          return result;
        }
        const auto policy_result = MillenniumDosTitleInt15EonNoCassetteService{}
            .execute(*titles);
        if (!policy_result.accepted || policy_result.provenance
                != MillenniumDosTitleInt15EonProvenance::eon_absent_cassette_policy
            || policy_result.returned_ip != 0x1bf2
            || policy_result.stop_before_call != 0x1bf2) {
          result.accepted = false;
          result.stop_reason = MillenniumDosSessionStopReason::failed;
          result.stop_before_address = 0x1ab9;
          result.error = policy_result.error.empty()
              ? "Eon INT $15 policy did not reach the hash-bound local RET boundary"
              : policy_result.error;
          return result;
        }
        if (!millennium_dos_title_initialization_) {
          result.accepted = false;
          result.stop_reason = MillenniumDosSessionStopReason::failed;
          result.stop_before_address = 0x1ab9;
          result.error = "Eon no-cassette INT $15 policy requires the owned title initialization session";
          return result;
        }
        auto initialization = *millennium_dos_title_initialization_;
        try {
          initialization.execute_eon_setup_no_cassette_policy(
              millennium_dos_compatibility_runner_->next_sequence(), policy_result, policy);
          millennium_dos_compatibility_runner_->record_automatic_operation();
        } catch (const std::exception& exception) {
          result.accepted = false;
          result.stop_reason = MillenniumDosSessionStopReason::failed;
          result.stop_before_address = 0x1ab9;
          result.error = exception.what();
          return result;
        }
        millennium_dos_title_int15_eon_no_cassette_ = policy_result;
        millennium_dos_title_initialization_ = std::move(initialization);
        continue;
      }
      if (!millennium_dos_title_int15_eon_no_cassette_) {
        result.stop_reason = MillenniumDosSessionStopReason::eon_compatibility_boundary;
        result.stop_before_address = policy.next_boundary->instruction_address;
        return result;
      }
    }
    if (millennium_dos_title_dos_vector_zero_eon_compatibility_
        && !eon_setup_route_advanced_now
        && millennium_dos_title_dos_vector_zero_eon_compatibility_->next_boundary) {
      result.stop_reason = MillenniumDosSessionStopReason::eon_compatibility_boundary;
      result.stop_before_address = millennium_dos_title_dos_vector_zero_eon_compatibility_
          ->next_boundary->instruction_address;
      return result;
    }
    if (!eon_setup_route_advanced_now && millennium_dos_virtual_vga_eon_palette_block_
        && millennium_dos_virtual_vga_eon_palette_block_->local_return_executed) {
      result.stop_reason = MillenniumDosSessionStopReason::eon_compatibility_boundary;
      result.stop_before_address =
          millennium_dos_virtual_vga_eon_palette_block_->next_boundary;
      return result;
    }
    if (!eon_setup_route_advanced_now && millennium_dos_title_library_read_eon_compatibility_
        && millennium_dos_title_library_read_eon_compatibility_->next_boundary) {
      result.stop_reason = MillenniumDosSessionStopReason::eon_compatibility_boundary;
      result.stop_before_address = millennium_dos_title_library_read_eon_compatibility_
          ->next_boundary->instruction_address;
      return result;
    }
    if (!eon_setup_route_advanced_now && millennium_dos_title_file_eon_compatibility_) {
      const auto& file = *millennium_dos_title_file_eon_compatibility_;
      if (file.next_read_boundary
          || file.stop == MillenniumDosTitleFileEonStop::sized_library_allocation_failure) {
        result.stop_reason = MillenniumDosSessionStopReason::eon_compatibility_boundary;
        result.stop_before_address = file.next_read_boundary
            ? file.next_read_boundary->instruction_address : file.failure_address;
        return result;
      }
    }
    if (!eon_setup_route_advanced_now && millennium_dos_title_memory_eon_compatibility_
        && millennium_dos_title_memory_eon_compatibility_->stop
            == MillenniumDosTitleMemoryEonStop::next_file_open_request
        && millennium_dos_title_memory_eon_compatibility_->next_open_boundary) {
      result.stop_reason = MillenniumDosSessionStopReason::eon_compatibility_boundary;
      result.stop_before_address = millennium_dos_title_memory_eon_compatibility_
          ->next_open_boundary->instruction_address;
      return result;
    }
    if (session_snapshot_->kind
            == RuntimeSessionKind::millennium_dos_sound_driver_boundary
        && millennium_dos_sound_driver_load_
        && millennium_dos_sound_driver_load_->state()
            == MillenniumDosSoundDriverLoadState::title_exec_requested
        && !millennium_dos_title_exec_entry_
        && !millennium_dos_title_com_compatibility_) {
      std::string compatibility_error;
      if (!start_millennium_dos_title_eon_compatibility(compatibility_error)) {
        result.accepted = false;
        result.stop_reason = MillenniumDosSessionStopReason::failed;
        result.stop_before_address = boundary();
        result.error = std::move(compatibility_error);
        return result;
      }
      continue;
    }
    std::string local_error;
    if (advance_millennium_dos_title_local_continuation(local_error))
      continue;
    if (!local_error.empty()) {
      result.accepted = false;
      result.stop_reason = MillenniumDosSessionStopReason::failed;
      result.stop_before_address = boundary();
      result.error = std::move(local_error);
      return result;
    }
    const auto before_sequence = millennium_dos_title_initialization_
        ? millennium_dos_title_initialization_->checkpoint().last_sequence
        : millennium_dos_sound_driver_load_last_sequence_;
    const auto advanced = tick_millennium_dos_compatibility_runner();
    if (!advanced) {
      result.stop_before_address = boundary();
      result.external_observation_requirement = external_requirement();
      result.stop_reason = result.external_observation_requirement
          ? MillenniumDosSessionStopReason::external_observation
          : MillenniumDosSessionStopReason::eon_compatibility_boundary;
      result.eon_setup_int15_no_cassette =
          millennium_dos_title_int15_eon_no_cassette_;
      return result;
    }
    if (!advanced->error.empty()) {
      result.accepted = false;
      result.stop_reason = MillenniumDosSessionStopReason::failed;
      result.stop_before_address = boundary();
      result.error = advanced->error;
      return result;
    }
    const auto after_sequence = millennium_dos_title_initialization_
        ? millennium_dos_title_initialization_->checkpoint().last_sequence
        : millennium_dos_sound_driver_load_last_sequence_;
    if (after_sequence == before_sequence) {
      result.stop_before_address = boundary();
      result.external_observation_requirement = external_requirement();
      result.stop_reason = result.external_observation_requirement
          ? MillenniumDosSessionStopReason::external_observation
          : MillenniumDosSessionStopReason::eon_compatibility_boundary;
      result.eon_setup_int15_no_cassette =
          millennium_dos_title_int15_eon_no_cassette_;
      return result;
    }
  }
  result.stop_reason = MillenniumDosSessionStopReason::step_limit;
  result.stop_before_address = boundary();
  return result;
}

MillenniumDosTitleExecEntryObservationResult
ReleaseRuntimeCoordinator::observe_millennium_dos_title_child_process_entry(
    const MillenniumDosTitleExecProcessEntry observation) {
    MillenniumDosTitleExecEntryObservationResult result;
    if(!active_||!session_snapshot_
        ||session_snapshot_->kind!=RuntimeSessionKind::millennium_dos_sound_driver_boundary
        ||!millennium_dos_sound_driver_load_
        ||millennium_dos_sound_driver_load_->state()
            !=MillenniumDosSoundDriverLoadState::title_exec_requested
        || observation.sequence <= millennium_dos_sound_driver_load_last_sequence_){
        result.error="TITLES.EXE child entry requires the exact preceding EXEC request";
        return result;
    }
    try {
        if (!millennium_dos_ || !millennium_dos_->title_flow || !active_media_)
            throw std::runtime_error("English title process media is unavailable");
        constexpr std::string_view mill_sha =
            "4edc491db60d18ba74cda380c7ce99705b262801298829b63b09932f23f8667e";
        constexpr std::string_view titles_sha =
            "3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6";
        const auto mill = active_media_->borrow(mill_sha);
        const auto titles = active_media_->borrow(titles_sha);
        if (!mill || !titles)
            throw std::runtime_error("Exact TITLES.EXE process media is unavailable");
        MillenniumDosTitleExecEntrySession next(*mill, *titles);
        next.observe_child_process_entry(observation);
        millennium_dos_title_exec_entry_ = std::move(next);
    }
    catch(const std::exception& e){result.error=e.what();return result;}
    result.accepted=true;
    return result;
}

MillenniumDosTitleExecEntryObservationResult
ReleaseRuntimeCoordinator::advance_millennium_dos_title_entry_prefix(
    const MillenniumDosTitleExecPrefixObservation observation) {
    MillenniumDosTitleExecEntryObservationResult result;
    if(!active_||!session_snapshot_
        ||session_snapshot_->kind!=RuntimeSessionKind::millennium_dos_sound_driver_boundary
        ||!millennium_dos_title_exec_entry_
        ||millennium_dos_title_exec_entry_->state()
            !=MillenniumDosTitleExecEntryState::entry_prefix_boundary){
        result.error="TITLES.EXE local prefix requires an explicit child-process entry";
        return result;
    }
    if (!active_media_ || !native_runtime_memory_ || !active_)
        { result.error="Verified DOS child media or native memory is unavailable"; return result; }
    try {
        constexpr std::string_view mill_sha =
            "4edc491db60d18ba74cda380c7ce99705b262801298829b63b09932f23f8667e";
        constexpr std::string_view titles_sha =
            "3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6";
        const auto mill = active_media_->borrow(mill_sha);
        const auto titles = active_media_->borrow(titles_sha);
        if (!mill || !titles)
            throw std::runtime_error("Exact Millennium DOS child media is unavailable");

        auto entry = *millennium_dos_title_exec_entry_;
        auto memory = *native_runtime_memory_;
        entry.execute_exact_entry_prefix(observation.sequence,
            observation.prefix_address, observation.jump_address,
            observation.jump_destination);

        // The observed child CS:IP identifies a real DOS process entry. Load
        // only the exact hash-admitted COM image into that observed segment.
        // The entry bytes execute PUSH CS / POP DS / PUSH CS / POP ES / JMP;
        // the final stack word is the instruction-defined value at SS:SP-2.
        NativeRuntimeEffectBatch batch{
            "millennium-dos-titles-child-entry-" +
                std::to_string(millennium_dos_sound_driver_load_generation_) +
                "-" + std::to_string(observation.sequence), true, {}};
        batch.effects.reserve(titles->size() + 1);
        for (std::size_t i = 0; i < titles->size(); ++i) {
            batch.effects.push_back({batch.effects.size() + 1,
                {NativeRuntimeAddressSpace::dos_segmented,
                    entry.checkpoint().child_code_segment, 0x0100U + i},
                MemoryTransferElementWidth::byte,
                NativeRuntimeByteOrder::little_endian, (*titles)[i]});
        }
        const auto entry_checkpoint = entry.checkpoint();
        batch.effects.push_back({batch.effects.size() + 1,
            {NativeRuntimeAddressSpace::dos_segmented,
                entry_checkpoint.initial_stack_segment,
                static_cast<std::uint16_t>(entry_checkpoint.initial_stack_pointer - 2U)},
            MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian,
            entry_checkpoint.child_code_segment});
        const auto applied = memory.apply(batch);
        if (!applied.accepted) throw std::runtime_error(applied.error);

        MillenniumDosTitleInitializationSession initialization(
            *titles, entry_checkpoint.child_code_segment, observation.sequence);
        initialization.execute_exact_startup(observation.sequence + 1,
            0x1b80, 0x1b95, 0x0122, 0x91);

        millennium_dos_title_exec_entry_ = std::move(entry);
        millennium_dos_title_initialization_ = std::move(initialization);
        *native_runtime_memory_ = std::move(memory);
        session_snapshot_ = make_runtime_session_snapshot(
            *active_, RuntimeSessionKind::millennium_dos_title);
        result.accepted = true;
    } catch (const std::exception& e) {
        result.error = e.what();
    }
    return result;
}

std::optional<MillenniumDosTitleExecEntryRuntimeCheckpoint>
ReleaseRuntimeCoordinator::millennium_dos_title_exec_entry_checkpoint() const {
    if(!session_snapshot_||!millennium_dos_title_exec_entry_
        ||(session_snapshot_->kind!=RuntimeSessionKind::millennium_dos_sound_driver_boundary
            &&session_snapshot_->kind!=RuntimeSessionKind::millennium_dos_title))return std::nullopt;
    return MillenniumDosTitleExecEntryRuntimeCheckpoint{
        millennium_dos_sound_driver_load_generation_,
        millennium_dos_title_exec_entry_->checkpoint(),
        millennium_dos_title_child_compatibility_
            ?std::optional{millennium_dos_title_child_compatibility_->checkpoint()}
            :std::nullopt,
        millennium_dos_title_initialization_
            ?std::optional{millennium_dos_title_initialization_->checkpoint()}
            :std::nullopt};
}

std::optional<MillenniumDosTitleCompatibilityRuntimeCheckpoint>
ReleaseRuntimeCoordinator::millennium_dos_title_compatibility_checkpoint() const {
    if (!session_snapshot_ || !millennium_dos_title_com_compatibility_
        || (session_snapshot_->kind != RuntimeSessionKind::millennium_dos_sound_driver_boundary
            && session_snapshot_->kind != RuntimeSessionKind::millennium_dos_title))
        return std::nullopt;
    return MillenniumDosTitleCompatibilityRuntimeCheckpoint{
        millennium_dos_sound_driver_load_generation_,
        millennium_dos_title_com_compatibility_->checkpoint(),
        millennium_dos_title_initialization_
            ? std::optional{millennium_dos_title_initialization_->checkpoint()}
            : std::nullopt,
        millennium_dos_video_driver_eon_compatibility_
            ? std::optional{millennium_dos_video_driver_eon_compatibility_->checkpoint()}
            : std::nullopt,
        millennium_dos_video_function_zero_eon_compatibility_
            ? std::optional{millennium_dos_video_function_zero_eon_compatibility_->checkpoint()}
            : std::nullopt,
        millennium_dos_video_function_four_eon_compatibility_,
        millennium_dos_video_function_nineteen_eon_compatibility_,
        millennium_dos_virtual_vga_eon_palette_,
        millennium_dos_title_memory_eon_compatibility_,
        millennium_dos_title_file_eon_compatibility_,
        millennium_dos_title_library_read_eon_compatibility_,
        millennium_dos_virtual_vga_eon_palette_block_,
        millennium_dos_title_dos_vector_zero_eon_compatibility_,
        millennium_dos_title_virtual_dos_vector_policy_eon_,
        millennium_dos_title_int15_eon_no_cassette_,
        millennium_dos_virtual_vga_eon_compatibility_
            ? std::optional{millennium_dos_virtual_vga_eon_compatibility_->checkpoint()}
            : std::nullopt};
}

bool ReleaseRuntimeCoordinator::start_millennium_dos_title_eon_compatibility(
    std::string& error) {
    if (!active_ || !session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::millennium_dos_sound_driver_boundary
        || !millennium_dos_sound_driver_load_
        || millennium_dos_sound_driver_load_->state()
            != MillenniumDosSoundDriverLoadState::title_exec_requested
        || millennium_dos_title_exec_entry_
        || millennium_dos_title_com_compatibility_
        || millennium_dos_title_initialization_
        || !millennium_dos_compatibility_runner_ || !native_runtime_memory_
        || !active_media_ || !millennium_dos_ || !millennium_dos_->title_flow) {
        error = "Eon TITLES.EXE COM compatibility requires the exact pending EXEC boundary";
        return false;
    }
    try {
        auto title_session = millennium_dos_title_
            ? std::make_unique<MillenniumDosTitleSession>(*millennium_dos_title_)
            : std::make_unique<MillenniumDosTitleSession>(*millennium_dos_->title_flow);
        constexpr std::string_view titles_sha =
            "3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6";
        const auto titles = active_media_->borrow(titles_sha);
        if (!titles) throw std::runtime_error("Exact TITLES.EXE media is unavailable");

        auto runner = *millennium_dos_compatibility_runner_;
        auto memory = *native_runtime_memory_;
        const auto process_allocation = runner.allocate_title_paragraphs(
            MillenniumDosTitleComCompatibilityService::process_paragraphs());
        if (!process_allocation.allocation)
            throw std::runtime_error(process_allocation.error);
        const auto environment_allocation = runner.allocate_title_paragraphs(
            MillenniumDosTitleComCompatibilityService::environment_paragraphs());
        if (!environment_allocation.allocation)
            throw std::runtime_error(environment_allocation.error);

        const auto video_kind = active_->request.dos_video_profile
                == MillenniumDosVideoProfilePreference::ega640
            ? MillenniumDosVideoDriverKind::ega640
            : MillenniumDosVideoDriverKind::mcga;
        constexpr std::string_view ega640_sha =
            "ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a";
        constexpr std::string_view mcga_sha =
            "bb5106d7412a9f139b74ffdcacfc4f8dcdf25595aa90565eaec114a4301fb228";
        const auto video_bytes = active_media_->borrow(
            video_kind == MillenniumDosVideoDriverKind::ega640 ? ega640_sha : mcga_sha);
        if (!video_bytes) throw std::runtime_error("Exact selected video driver is unavailable");
        const auto video_allocation = runner.allocate_title_paragraphs(
            static_cast<std::uint32_t>((video_bytes->size() + 15U) / 16U));
        if (!video_allocation.allocation)
            throw std::runtime_error(video_allocation.error);
        MillenniumDosVideoDriverEonCompatibilityService video_driver(*video_bytes,
            active_->request.dos_video_profile,
            active_->request.dos_video_profile_explicit,
            video_allocation.allocation->segment);

        MillenniumDosTitleComCompatibilityService process(*titles,
            *process_allocation.allocation, *environment_allocation.allocation,
            runner.next_sequence() - 1);
        const auto load_checkpoint = process.checkpoint();
        NativeRuntimeEffectBatch load_batch{
            "millennium-dos-title-eon-com-load-" +
                std::to_string(load_checkpoint.generation), true, {}};
        load_batch.effects.reserve(process.load_effects().size());
        for (const auto& effect : process.load_effects())
            load_batch.effects.push_back({load_batch.effects.size() + 1,
                {NativeRuntimeAddressSpace::dos_segmented, effect.segment,
                    effect.offset}, MemoryTransferElementWidth::byte,
                NativeRuntimeByteOrder::little_endian, effect.value});
        const auto loaded = memory.apply(load_batch);
        if (!loaded.accepted) throw std::runtime_error(loaded.error);

        const auto prefix_sequence = runner.next_sequence();
        process.execute_exact_entry_prefix(prefix_sequence, 0x0100, 0x0104, 0x1b80);
        runner.record_automatic_operation();
        NativeRuntimeEffectBatch prefix_batch{
            "millennium-dos-title-eon-com-prefix-" +
                std::to_string(load_checkpoint.generation), true, {}};
        for (const auto& effect : process.prefix_effects())
            prefix_batch.effects.push_back({prefix_batch.effects.size() + 1,
                {NativeRuntimeAddressSpace::dos_segmented, effect.segment,
                    effect.offset}, MemoryTransferElementWidth::byte,
                NativeRuntimeByteOrder::little_endian, effect.value});
        const auto prefixed = memory.apply(prefix_batch);
        if (!prefixed.accepted) throw std::runtime_error(prefixed.error);

        NativeRuntimeEffectBatch video_batch{
            "millennium-dos-video-eon-compatibility-"
                + std::to_string(load_checkpoint.generation), true, {}};
        video_batch.effects.reserve(video_driver.effects().size());
        for (const auto& effect : video_driver.effects())
            video_batch.effects.push_back({video_batch.effects.size() + 1,
                {NativeRuntimeAddressSpace::dos_segmented, effect.segment, effect.offset},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian,
                effect.value});
        const auto video_loaded = memory.apply(video_batch);
        if (!video_loaded.accepted) throw std::runtime_error(video_loaded.error);

        MillenniumDosVideoFunctionZeroEonCompatibilityService pending_function_zero(
            *video_bytes, video_driver.checkpoint().provenance,
            video_driver.checkpoint().driver_kind, active_runtime_generation_,
            video_driver.checkpoint().load_segment);

        const auto process_checkpoint = process.checkpoint();
        MillenniumDosTitleInitializationSession initialization(*titles,
            process_checkpoint.cs, process_checkpoint.last_sequence);
        const auto startup_sequence = runner.next_sequence();
        initialization.execute_exact_startup(startup_sequence, 0x1b80, 0x1b95,
            0x0122, 0x91);
        runner.record_automatic_operation();

        MillenniumDosVirtualVgaEonCompatibilityService virtual_vga(
            active_runtime_generation_,
            MillenniumDosVirtualVgaEonStartupContract::eon_host_initial_text_mode_03);
        const auto virtual_vga_result = virtual_vga.execute_function_zero(
            *video_bytes, *titles, video_driver.checkpoint(), pending_function_zero.checkpoint());
        if (!virtual_vga_result.accepted || !virtual_vga_result.backend_result) {
            throw std::runtime_error(virtual_vga_result.error.empty()
                ? "Eon virtual VGA did not produce its function-zero result"
                : virtual_vga_result.error);
        }
        if (virtual_vga_result.checkpoint.ega_mode_memory_clear_completed) {
            if (video_driver.checkpoint().driver_kind != MillenniumDosVideoDriverKind::ega640
                || virtual_vga_result.checkpoint.current_mode != 0x0e
                || virtual_vga_result.checkpoint.ega_mode_memory_clear_byte_count
                    != 4U * 16'000U) {
                throw std::runtime_error("Eon EGA mode-set clear is outside the mode-$0e plane contract");
            }
            NativeRuntimeEffectBatch clear_batch{
                "millennium-dos-video-eon-ega-mode-set-clear-"
                    + std::to_string(active_runtime_generation_), true, {}};
            clear_batch.effects.reserve(4U * 16'000U);
            for (std::uint8_t plane = 0; plane < 4U; ++plane) {
                for (std::uint32_t offset = 0; offset < 16'000U; ++offset) {
                    clear_batch.effects.push_back({clear_batch.effects.size() + 1U,
                        {NativeRuntimeAddressSpace::ega_planar, plane, offset},
                        MemoryTransferElementWidth::byte,
                        NativeRuntimeByteOrder::little_endian, 0});
                }
            }
            const auto cleared = memory.apply(clear_batch);
            if (!cleared.accepted) throw std::runtime_error(cleared.error);
        }
        MillenniumDosVideoFunctionZeroEonCompatibilityService video_function_zero(
            *video_bytes, video_driver.checkpoint().provenance,
            video_driver.checkpoint().driver_kind, active_runtime_generation_,
            video_driver.checkpoint().load_segment, virtual_vga_result.backend_result);
        if (const auto& cache_write = video_function_zero.checkpoint().cached_mode_write) {
            NativeRuntimeEffectBatch cache_batch{
                "millennium-dos-video-eon-cached-mode-"
                    + std::to_string(active_runtime_generation_), true, {}};
            cache_batch.effects.push_back({1,
                {NativeRuntimeAddressSpace::dos_segmented, cache_write->segment,
                    cache_write->offset}, MemoryTransferElementWidth::byte,
                NativeRuntimeByteOrder::little_endian, cache_write->value});
            const auto cached = memory.apply(cache_batch);
            if (!cached.accepted) throw std::runtime_error(cached.error);
        }
        const auto& private_return = virtual_vga_result.checkpoint.private_int91_return;
        if (!private_return
            || private_return->provenance
                != MillenniumDosPrivateInt91EonProvenance::eon_virtual_vga_count_one_path
            || private_return->observer_api_advanced
            || private_return->selected_mode_callee == 0) {
            throw std::runtime_error("Eon count-one function-zero return is incomplete");
        }
        NativeRuntimeEffectBatch return_batch{
            "millennium-dos-private-int91-eon-count-one-"
                + std::to_string(active_runtime_generation_), true, {}};
        const auto title_segment = process.checkpoint().cs;
        const auto driver_segment = video_driver.checkpoint().load_segment;
        return_batch.effects = {
            {1, {NativeRuntimeAddressSpace::dos_segmented, driver_segment,
                private_return->driver_store_offset}, MemoryTransferElementWidth::byte,
                NativeRuntimeByteOrder::little_endian, private_return->driver_store_value},
            {2, {NativeRuntimeAddressSpace::dos_segmented, title_segment, 0x1a9c},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian,
                private_return->caller_word_1a9c},
            {3, {NativeRuntimeAddressSpace::dos_segmented, title_segment, 0x1aaa},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian,
                private_return->caller_byte_1aaa},
            {4, {NativeRuntimeAddressSpace::dos_segmented, title_segment, 0x0107},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian,
                private_return->caller_byte_0107},
            {5, {NativeRuntimeAddressSpace::dos_segmented, title_segment, 0x1aa0},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian,
                private_return->caller_word_1aa0},
        };
        if (private_return->second_driver_store) {
            const auto [offset, value] = *private_return->second_driver_store;
            return_batch.effects.push_back({return_batch.effects.size() + 1,
                {NativeRuntimeAddressSpace::dos_segmented, driver_segment, offset},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian,
                value});
        }
        const auto returned = memory.apply(return_batch);
        if (!returned.accepted) throw std::runtime_error(returned.error);
        const auto eon_private_return_sequence = runner.next_sequence();
        initialization.record_eon_virtual_vga_private_int91_return(
            eon_private_return_sequence, active_runtime_generation_,
            video_driver.checkpoint().driver_kind, *private_return);
        runner.record_automatic_operation();

        const auto loaded_record = memory.read_byte({
            NativeRuntimeAddressSpace::dos_segmented, title_segment, 0x1ac5});
        const auto loaded_driver_state = memory.read_byte({
            NativeRuntimeAddressSpace::dos_segmented, driver_segment,
            static_cast<std::uint16_t>(video_driver.checkpoint().driver_kind
                    == MillenniumDosVideoDriverKind::mcga
                ? 0x00af : 0x008d)});
        if (!loaded_record || !loaded_driver_state)
            throw std::runtime_error("Eon function-$0004 prepared request lacks loaded memory bytes");
        MillenniumDosVideoFunctionFourEonCompatibilityService function_four_service;
        const auto function_four = function_four_service.execute(*video_bytes, *titles,
            video_driver.checkpoint(), video_function_zero.checkpoint(),
            virtual_vga.checkpoint(), title_segment, *loaded_record, *loaded_driver_state);
        if (!function_four.accepted || !function_four.checkpoint.first_int10
            || function_four.checkpoint.original_bios_observed
            || function_four.checkpoint.observer_api_advanced) {
            throw std::runtime_error(function_four.error.empty()
                ? "Eon function-$0004 continuation did not reach its bounded INT $10h boundary"
                : function_four.error);
        }
        NativeRuntimeEffectBatch function_four_batch{
            "millennium-dos-video-eon-function-four-"
                + std::to_string(active_runtime_generation_), true, {}};
        function_four_batch.effects.reserve(function_four.checkpoint.memory_effects.size());
        for (const auto& effect : function_four.checkpoint.memory_effects)
            function_four_batch.effects.push_back({function_four_batch.effects.size() + 1,
                {NativeRuntimeAddressSpace::dos_segmented, effect.segment, effect.offset},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian,
                effect.value});
        const auto function_four_applied = memory.apply(function_four_batch);
        if (!function_four_applied.accepted)
            throw std::runtime_error(function_four_applied.error);

        std::array<std::uint8_t, 48> loaded_palette{};
        for (std::size_t index = 0; index < loaded_palette.size(); ++index) {
            const auto value = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
                title_segment, static_cast<std::uint16_t>(0x014cU + index)});
            if (!value) throw std::runtime_error("Eon VGA palette source is not loaded");
            loaded_palette[index] = *value;
        }
        MillenniumDosVirtualVgaEonPaletteService palette_service;
        const auto palette = palette_service.execute(*video_bytes, *titles, loaded_palette,
            video_driver.checkpoint(), video_function_zero.checkpoint(),
            function_four.checkpoint);
        if (!palette.accepted || palette.checkpoint.request_count != 16
            || palette.checkpoint.remaining_loop_iterations_executed != 15
            || !palette.checkpoint.eon_palette_updated
            || palette.checkpoint.sdl_renderer_applied
            || palette.checkpoint.original_bios_observed
            || palette.checkpoint.observer_api_advanced
            || !palette.checkpoint.next_dos_boundary
            || palette.checkpoint.next_dos_boundary->instruction_address != 0x1b26) {
            throw std::runtime_error(palette.error.empty()
                ? "Eon VGA palette did not reach its bounded DOS allocation boundary"
                : palette.error);
        }
        NativeRuntimeEffectBatch palette_batch{
            "millennium-dos-video-eon-palette-"
                + std::to_string(active_runtime_generation_), true, {}};
        palette_batch.effects.reserve(palette.checkpoint.memory_effects.size());
        for (const auto& effect : palette.checkpoint.memory_effects)
            palette_batch.effects.push_back({palette_batch.effects.size() + 1,
                {NativeRuntimeAddressSpace::dos_segmented, effect.segment, effect.offset},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian,
                effect.value});
        const auto palette_applied = memory.apply(palette_batch);
        if (!palette_applied.accepted) throw std::runtime_error(palette_applied.error);

        MillenniumDosTitleMemoryEonCompatibilityService memory_service;
        const auto dos_memory = memory_service.execute(*titles, palette.checkpoint,
            process.checkpoint(), runner);
        if (!dos_memory.accepted || !dos_memory.checkpoint.stop
            || *dos_memory.checkpoint.stop
                != MillenniumDosTitleMemoryEonStop::next_file_open_request
            || !dos_memory.checkpoint.next_open_boundary
            || dos_memory.checkpoint.next_open_boundary->instruction_address != 0x1af9
            || dos_memory.checkpoint.original_dos_observed
            || dos_memory.checkpoint.observer_api_advanced) {
            throw std::runtime_error(dos_memory.error.empty()
                ? "Eon DOS memory chain did not reach its bounded open request"
                : dos_memory.error);
        }
        NativeRuntimeEffectBatch dos_memory_batch{
            "millennium-dos-title-memory-eon-"
                + std::to_string(active_runtime_generation_), true, {}};
        dos_memory_batch.effects.reserve(dos_memory.checkpoint.memory_writes.size());
        for (const auto& effect : dos_memory.checkpoint.memory_writes)
            dos_memory_batch.effects.push_back({dos_memory_batch.effects.size() + 1,
                {NativeRuntimeAddressSpace::dos_segmented, effect.segment, effect.offset},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian,
                effect.value});
        const auto dos_memory_applied = memory.apply(dos_memory_batch);
        if (!dos_memory_applied.accepted)
            throw std::runtime_error(dos_memory_applied.error);

        constexpr std::string_view title_library_sha =
            "6bc6484fbea66a8e4eaf61b53d7eeab62a358b2c76a40897cca9f80c861b7678";
        const auto title_library = active_media_->borrow(title_library_sha);
        if (!title_library)
            throw std::runtime_error("Exact verified English TITLE.LIB is unavailable");
        MillenniumDosTitleFileEonCompatibilityService file_service;
        const auto dos_file = file_service.execute(*titles, *title_library,
            dos_memory.checkpoint, process.checkpoint(), runner);
        if (!dos_file.accepted
            || (dos_file.checkpoint.stop
                    == MillenniumDosTitleFileEonStop::next_library_read_request
                && (!dos_file.checkpoint.next_read_boundary
                    || dos_file.checkpoint.next_read_boundary->instruction_address != 0x057c))
            || dos_file.checkpoint.original_dos_observed
            || dos_file.checkpoint.observer_api_advanced) {
            throw std::runtime_error(dos_file.error.empty()
                ? "Eon TITLE.LIB service did not reach an admitted boundary"
                : dos_file.error);
        }
        NativeRuntimeEffectBatch dos_file_batch{
            "millennium-dos-title-file-eon-"
                + std::to_string(active_runtime_generation_), true, {}};
        dos_file_batch.effects.reserve(dos_file.checkpoint.memory_writes.size());
        for (const auto& effect : dos_file.checkpoint.memory_writes)
            dos_file_batch.effects.push_back({dos_file_batch.effects.size() + 1,
                {NativeRuntimeAddressSpace::dos_segmented, effect.segment, effect.offset},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian,
                effect.value});
        const auto dos_file_applied = memory.apply(dos_file_batch);
        if (!dos_file_applied.accepted)
            throw std::runtime_error(dos_file_applied.error);

        MillenniumDosTitleLibraryReadEonCompatibilityService library_read_service;
        const auto dos_library_read = library_read_service.execute(*titles,
            *title_library, dos_file.checkpoint, runner);
        if (!dos_library_read.accepted || !dos_library_read.checkpoint.next_boundary
            || (dos_library_read.checkpoint.stop
                    == MillenniumDosTitleLibraryReadEonStop::next_palette_bios_request
                && dos_library_read.checkpoint.next_boundary->instruction_address != 0x0fd8)
            || (dos_library_read.checkpoint.stop
                    == MillenniumDosTitleLibraryReadEonStop::next_opaque_setup_call
                && dos_library_read.checkpoint.next_boundary->instruction_address != 0x1bef)
            || dos_library_read.checkpoint.original_dos_observed
            || dos_library_read.checkpoint.original_bios_observed
            || dos_library_read.checkpoint.observer_api_advanced) {
            throw std::runtime_error(dos_library_read.error.empty()
                ? "Eon TITLE.LIB reader did not reach its bounded next boundary"
                : dos_library_read.error);
        }
        NativeRuntimeEffectBatch dos_library_read_batch{
            "millennium-dos-title-library-read-eon-"
                + std::to_string(active_runtime_generation_), true, {}};
        dos_library_read_batch.effects.reserve(
            dos_library_read.checkpoint.memory_writes.size());
        for (const auto& effect : dos_library_read.checkpoint.memory_writes)
            dos_library_read_batch.effects.push_back({dos_library_read_batch.effects.size() + 1,
                {NativeRuntimeAddressSpace::dos_segmented, effect.segment, effect.offset},
                effect.width == MillenniumDosTitleFileEonWriteWidth::byte
                    ? MemoryTransferElementWidth::byte : MemoryTransferElementWidth::word,
                NativeRuntimeByteOrder::little_endian, effect.value});
        const auto dos_library_read_applied = memory.apply(dos_library_read_batch);
        if (!dos_library_read_applied.accepted)
            throw std::runtime_error(dos_library_read_applied.error);

        initialization.record_eon_title_buffer_segments(dos_memory.checkpoint, *titles);
        initialization.record_eon_title_library_allocation(
            dos_library_read.checkpoint, *title_library);

        millennium_dos_title_com_compatibility_ = std::move(process);
        millennium_dos_video_driver_eon_compatibility_ = std::move(video_driver);
        millennium_dos_video_function_zero_eon_compatibility_ =
            std::move(video_function_zero);
        millennium_dos_video_function_four_eon_compatibility_ = function_four.checkpoint;
        millennium_dos_virtual_vga_eon_palette_ = palette.checkpoint;
        millennium_dos_title_memory_eon_compatibility_ = dos_memory.checkpoint;
        millennium_dos_title_file_eon_compatibility_ = dos_file.checkpoint;
        millennium_dos_title_library_read_eon_compatibility_ =
            dos_library_read.checkpoint;
        if (dos_library_read.checkpoint.selected_mode == 1) {
            std::array<std::uint8_t, 0x300> loaded_palette_block{};
            for (std::size_t index = 0; index < loaded_palette_block.size(); ++index) {
                const auto value = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
                    title_segment, static_cast<std::uint16_t>(0x014cU + index)});
                if (!value)
                    throw std::runtime_error("Eon VGA palette block is not loaded in title memory");
                loaded_palette_block[index] = *value;
            }
            MillenniumDosVirtualVgaEonPaletteBlockService palette_block_service;
            const auto palette_block = palette_block_service.execute(*titles,
                loaded_palette_block, dos_library_read.checkpoint,
                virtual_vga.checkpoint());
            if (!palette_block.accepted || palette_block.checkpoint.writes.size() != 255
                || !palette_block.checkpoint.eon_palette_updated
                || !palette_block.checkpoint.local_return_executed
                || palette_block.checkpoint.next_boundary != 0x1bef
                || palette_block.checkpoint.palette[255]
                || palette_block.checkpoint.original_bios_observed
                || palette_block.checkpoint.observer_api_advanced
                || palette_block.checkpoint.sdl_renderer_applied)
                throw std::runtime_error(palette_block.error.empty()
                    ? "Eon virtual VGA palette block did not reach its bounded local return"
                    : palette_block.error);
            millennium_dos_virtual_vga_eon_palette_block_ = palette_block.checkpoint;
        }
        MillenniumDosTitleDosVectorZeroEonCompatibilityService vector_zero_service;
        const auto vector_zero_prefix = vector_zero_service.execute(*titles,
            process.checkpoint(), dos_library_read.checkpoint,
            millennium_dos_virtual_vga_eon_palette_block_);
        if (!vector_zero_prefix.accepted || !vector_zero_prefix.checkpoint.next_boundary
            || vector_zero_prefix.checkpoint.next_boundary->instruction_address != 0x10f4
            || vector_zero_prefix.checkpoint.dos_vector_result_supplied
            || vector_zero_prefix.checkpoint.vector_table_mutated
            || vector_zero_prefix.checkpoint.original_dos_observed
            || vector_zero_prefix.checkpoint.observer_api_advanced)
            throw std::runtime_error(vector_zero_prefix.error.empty()
                ? "Eon DOS vector-zero prefix did not reach its bounded INT $21 request"
                : vector_zero_prefix.error);
        millennium_dos_title_dos_vector_zero_eon_compatibility_ =
            vector_zero_prefix.checkpoint;
        std::array<std::uint8_t, 8> loaded_vector_handler{};
        for (std::size_t index = 0; index < loaded_vector_handler.size(); ++index) {
            const auto value = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
                title_segment, static_cast<std::uint16_t>(0x1124U + index)});
            if (!value)
                throw std::runtime_error("Eon DOS vector handler is not loaded in title memory");
            loaded_vector_handler[index] = *value;
        }
        MillenniumDosTitleVirtualDosVectorPolicyEonService vector_policy_service;
        const auto vector_policy = vector_policy_service.execute(*titles,
            loaded_vector_handler, process.checkpoint(), vector_zero_prefix.checkpoint,
            memory);
        if (!vector_policy.accepted || !vector_policy.checkpoint.next_boundary
            || vector_policy.checkpoint.next_boundary->instruction_address != 0x1ab9
            || vector_policy.checkpoint.completed_call_count != 4
            || !vector_policy.checkpoint.vector0_set_applied
            || !vector_policy.checkpoint.vector4_set_applied
            || !vector_policy.checkpoint.ah25_preserves_bx_eon_contract
            || vector_policy.checkpoint.next_boundary->ax != 0x011b
            || vector_policy.checkpoint.next_boundary->bx != 0x1146
            || vector_policy.checkpoint.original_dos_observed
            || vector_policy.checkpoint.observer_api_advanced
            || vector_policy.checkpoint.bios_result_supplied)
            throw std::runtime_error(vector_policy.error.empty()
                ? "Eon virtual DOS vector policy did not reach the bounded BIOS INT $15 request"
                : vector_policy.error);
        NativeRuntimeEffectBatch vector_seed_batch{
            "millennium-dos-title-virtual-vector-defaults-eon-"
                + std::to_string(active_runtime_generation_), true, {}};
        NativeRuntimeEffectBatch vector_calls_batch{
            "millennium-dos-title-virtual-vector-calls-eon-"
                + std::to_string(active_runtime_generation_), true, {}};
        for (const auto& effect : vector_policy.checkpoint.memory_writes) {
            auto& batch = effect.kind
                    == MillenniumDosTitleVirtualVectorWriteKindEon::default_handler_seed
                ? vector_seed_batch : vector_calls_batch;
            batch.effects.push_back({batch.effects.size() + 1,
                {NativeRuntimeAddressSpace::dos_segmented, effect.segment, effect.offset},
                MemoryTransferElementWidth::word,
                NativeRuntimeByteOrder::little_endian, effect.value});
        }
        const auto seeded = memory.apply(vector_seed_batch);
        if (!seeded.accepted) throw std::runtime_error(seeded.error);
        const auto vector_calls_applied = memory.apply(vector_calls_batch);
        if (!vector_calls_applied.accepted)
            throw std::runtime_error(vector_calls_applied.error);
        millennium_dos_title_virtual_dos_vector_policy_eon_ =
            vector_policy.checkpoint;
        millennium_dos_virtual_vga_eon_compatibility_ = std::move(virtual_vga);
        millennium_dos_title_initialization_ = std::move(initialization);
        millennium_dos_title_ = std::move(title_session);
        millennium_dos_compatibility_runner_ = std::move(runner);
        *native_runtime_memory_ = std::move(memory);
        session_snapshot_ = make_runtime_session_snapshot(
            *active_, RuntimeSessionKind::millennium_dos_title);
        return true;
    } catch (const std::exception& e) {
        error = e.what();
        return false;
    }
}

MillenniumDosTitleInitializationObservationResult
ReleaseRuntimeCoordinator::observe_millennium_dos_title_private_interrupt_result(
    const MillenniumDosTitlePrivateInterruptResultObservation observation) {
    MillenniumDosTitleInitializationObservationResult result;
    if(!active_||!session_snapshot_
        ||session_snapshot_->kind!=RuntimeSessionKind::millennium_dos_title
        ||!millennium_dos_title_initialization_||!native_runtime_memory_){
        result.error="Title private-interrupt result requires the active native title boundary";
        return result;
    }
    if (millennium_dos_title_initialization_->checkpoint().state
            == MillenniumDosTitleInitializationState::private_interrupt_result_boundary
        && (!millennium_dos_video_function_zero_
            || !millennium_dos_video_function_zero_->outcome())) {
        result.error = "Initial INT 91h result requires a matching video function-zero outcome";
        return result;
    }
    auto next=*millennium_dos_title_initialization_;
    auto memory=*native_runtime_memory_;
    const auto prior_effect_count=next.checkpoint().memory_effects.size();
    try {
        next.observe_private_interrupt_result(observation);
        if(next.checkpoint().state==MillenniumDosTitleInitializationState::post_video_followup_call_boundary){
            const auto reached=next.checkpoint();
            next.execute_post_video_followup(reached.last_sequence+1,0x1c17,0x1725,memory);
        }
    }
    catch(const std::exception& e){result.error=e.what();return result;}
    const auto checkpoint=next.checkpoint();
    NativeRuntimeEffectBatch batch{
        "millennium-dos-title-initialization-"
            +std::to_string(millennium_dos_sound_driver_load_generation_)
            +"-"+std::to_string(observation.sequence),true,{}};
    batch.effects.reserve(checkpoint.memory_effects.size()-prior_effect_count);
    for(std::size_t i=prior_effect_count;i<checkpoint.memory_effects.size();++i){
        const auto& effect=checkpoint.memory_effects[i];
        batch.effects.push_back({batch.effects.size()+1,
            {NativeRuntimeAddressSpace::dos_segmented,
                effect.explicit_segment?effect.segment:checkpoint.child_code_segment,effect.offset},
            effect.width==MillenniumDosTitleInitializationEffectWidth::byte
                ?MemoryTransferElementWidth::byte:MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian,effect.value});
    }
    if(!batch.effects.empty()){
        const auto applied=memory.apply(batch);
        if(!applied.accepted){result.error=applied.error;return result;}
    }
    millennium_dos_title_initialization_=std::move(next);
    *native_runtime_memory_=std::move(memory);
    result.accepted=true;
    return result;
}

MillenniumDosTitleEgaRetraceTickResult
ReleaseRuntimeCoordinator::tick_millennium_dos_title_ega_retrace(
    const std::uint64_t expected_generation, const std::uint64_t host_tick) {
    MillenniumDosTitleEgaRetraceTickResult result;
    result.generation = expected_generation;
    result.host_tick = host_tick;
    if (!active_ || !session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::millennium_dos_title
        || !millennium_dos_title_initialization_ || !active_media_
        || !millennium_dos_video_driver_eon_compatibility_
        || !millennium_dos_virtual_vga_eon_compatibility_) {
        result.error = "EGA title retrace tick requires the active DOS title and admitted driver";
        return result;
    }
    if (expected_generation == 0 || expected_generation != active_runtime_generation_
        || host_tick == 0) {
        result.error = "Stale generation or empty host tick for EGA title retrace";
        return result;
    }
    const auto title = millennium_dos_title_initialization_->checkpoint();
    const auto& driver = millennium_dos_video_driver_eon_compatibility_->checkpoint();
    if (title.state != MillenniumDosTitleInitializationState::
            descriptor_loop_wait_private_interrupt_boundary
        || title.boundary.function != 0x0013
        || driver.driver_kind != MillenniumDosVideoDriverKind::ega640
        || !driver.exact_leaf_hash_admitted || !driver.driver_bytes_loaded
        || !driver.eon_owned_vector_installed || driver.load_segment == 0) {
        result.error = "EGA title retrace tick is outside the admitted function-$0013 boundary";
        return result;
    }

    constexpr std::string_view ega_sha =
        "ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a";
    constexpr std::string_view titles_sha =
        "3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6";
    const auto driver_bytes = active_media_->borrow(ega_sha);
    const auto title_bytes = active_media_->borrow(titles_sha);
    if (!driver_bytes || !title_bytes || !native_runtime_memory_) {
        result.error = "Hash-verified English EGA640 title media or owned memory is unavailable";
        return result;
    }
    try {
        MillenniumDosVideoFunction13InterruptSession interrupt(
            *driver_bytes, MillenniumDosVideoDriverKind::ega640,
            driver.load_segment);
        // Eon's PAL host scheduler supplies an explicitly labelled clear/set
        // pair at one eligible 50 Hz display tick. These are virtual status
        // samples, not observations of VGA hardware or original timing.
        constexpr std::uint16_t eon_flags = 0x0202;
        interrupt.observe_interrupt_request({1, 0x0127, 0x0013, 0x0129,
            title.child_code_segment, eon_flags});
        interrupt.observe_port_read({2, 0x0d3a, 0x03da, 0x00});
        interrupt.observe_port_read({3, 0x0d3f, 0x03da, 0x08});
        interrupt.execute_iret(4, 0x0012);
        const auto outcome = interrupt.outcome();
        if (!outcome) throw std::runtime_error("EGA function-$0013 did not return");
        MillenniumDosTitleEgaRetraceEonResult eon_result;
        eon_result.generation = expected_generation;
        eon_result.host_vblank_tick = host_tick;
        eon_result.provenance = MillenniumDosTitleEgaRetraceEonProvenance::host_display_tick;
        eon_result.interrupt = *outcome;
        auto next = *millennium_dos_title_initialization_;
        auto memory = *native_runtime_memory_;
        next.advance_eon_owned_ega_descriptor_retrace(title.last_sequence + 1U,
            expected_generation, eon_result);
        auto virtual_vga = *millennium_dos_virtual_vga_eon_compatibility_;
        const auto rows_before_pass = next.checkpoint().eon_ega_draw_rows.size();
        const auto pass_number = next.checkpoint().eon_draw_outer_pass_count;
        std::uint64_t sequence = title.last_sequence + 2U;
        std::uint16_t row_si = 0x1768;
        std::uint16_t row_cx = 15;
        for (unsigned row = 0; row < 15; ++row) {
            next.advance_eon_owned_ega_draw_caller_iteration(sequence++,
                expected_generation, *title_bytes, *driver_bytes, driver.load_segment,
                row_si, row_cx, row, memory);
            const auto draw_checkpoint = next.checkpoint();
            if (!draw_checkpoint.eon_ega_draw_caller
                || !draw_checkpoint.eon_ega_draw_caller->eon_function_six_prefix_completed) {
                throw std::runtime_error("Eon EGA function-six prefix did not produce its register write");
            }
            const auto graphics_write = virtual_vga.execute_ega_graphics_controller_write(
                *driver_bytes, expected_generation, 0x08ce, 0x03ce,
                draw_checkpoint.eon_ega_draw_caller->eon_function_six_port_value);
            if (!graphics_write.accepted) {
                throw std::runtime_error(graphics_write.error.empty()
                    ? "Eon virtual EGA graphics-controller write was rejected"
                    : graphics_write.error);
            }
            next.advance_eon_owned_ega_graphics_controller_write(sequence++,
                expected_generation, 0x08ce, 0x03ce,
                draw_checkpoint.eon_ega_draw_caller->eon_function_six_port_value);
            next.advance_eon_owned_ega_function_six_address_setup(sequence++,
                expected_generation, *driver_bytes, driver.load_segment, memory);
            const auto setup_checkpoint = next.checkpoint();
            if (!setup_checkpoint.eon_ega_draw_caller
                || !setup_checkpoint.eon_ega_draw_caller
                    ->eon_function_six_aligned_setup_completed) {
                if (!setup_checkpoint.eon_ega_draw_caller
                    || setup_checkpoint.eon_ega_draw_caller
                        ->eon_function_six_next_instruction != 0x0a5dU) {
                    throw std::runtime_error(
                        "Eon EGA function-six reached an unsupported non-aligned route");
                }
                next.advance_eon_owned_ega_unaligned_first_xchg(sequence++,
                    expected_generation, *driver_bytes, virtual_vga, memory);
                next.advance_eon_owned_ega_unaligned_full_byte_xchg(sequence++,
                    expected_generation, *driver_bytes, virtual_vga, memory);
            } else {
                next.advance_eon_owned_ega_planar_copy(sequence++,
                    expected_generation, *driver_bytes, memory);
            }
            next.advance_eon_owned_ega_draw_loop_tail(sequence++,
                expected_generation, *title_bytes, *driver_bytes);
            const auto row_checkpoint = next.checkpoint();
            if (row_checkpoint.eon_ega_draw_rows.size() != rows_before_pass + row + 1U)
                throw std::runtime_error("Eon EGA row checkpoint count diverged from the draw loop");
            const auto& tail = row_checkpoint.eon_ega_draw_rows.back();
            row_si = tail.eon_draw_loop_next_si;
            row_cx = tail.eon_draw_loop_next_cx;
            if (row_cx == 0) {
                if (row != 14U || tail.eon_draw_loop_next_instruction != 0x1930U)
                    throw std::runtime_error("Eon EGA draw loop terminated outside its hash-bound tail");
                break;
            }
            if (row == 14U || tail.eon_draw_loop_next_instruction != 0x191fU)
                throw std::runtime_error("Eon EGA draw loop exceeded its fifteen owned rows");
        }
        if (next.checkpoint().eon_ega_draw_rows.size() != rows_before_pass + 15U
            || next.checkpoint().eon_draw_outer_pass_count != pass_number + 1U) {
            throw std::runtime_error("Eon EGA draw loop ended before its bounded terminal row");
        }
        millennium_dos_title_initialization_ = std::move(next);
        millennium_dos_virtual_vga_eon_compatibility_ = std::move(virtual_vga);
        *native_runtime_memory_ = std::move(memory);
        result.accepted = true;
    } catch (const std::exception& exception) {
        result.error = exception.what();
    }
    return result;
}

MillenniumDosTitleInitializationObservationResult
ReleaseRuntimeCoordinator::observe_millennium_dos_title_selected_callee_result(
    const MillenniumDosTitleSelectedCalleeResultObservation observation) {
    MillenniumDosTitleInitializationObservationResult result;
    if(!session_snapshot_
        ||session_snapshot_->kind!=RuntimeSessionKind::millennium_dos_title
        ||!millennium_dos_title_initialization_||!native_runtime_memory_){
        result.error="Selected title-callee result requires the active native title boundary";
        return result;
    }
    auto next=*millennium_dos_title_initialization_;
    auto memory=*native_runtime_memory_;
    const auto prior_effect_count=next.checkpoint().memory_effects.size();
    try {
        next.observe_selected_callee_private_interrupt_result(observation);
    } catch(const std::exception& e){result.error=e.what();return result;}
    const auto checkpoint=next.checkpoint();
    if(checkpoint.memory_effects.size()>prior_effect_count){
        NativeRuntimeEffectBatch batch{
            "millennium-dos-title-followup-"
                +std::to_string(millennium_dos_sound_driver_load_generation_)
                +"-"+std::to_string(observation.sequence),true,{}};
        for(std::size_t i=prior_effect_count;i<checkpoint.memory_effects.size();++i){
            const auto& effect=checkpoint.memory_effects[i];
            batch.effects.push_back({batch.effects.size()+1,
                {NativeRuntimeAddressSpace::dos_segmented,
                    effect.explicit_segment?effect.segment:checkpoint.child_code_segment,effect.offset},
                effect.width==MillenniumDosTitleInitializationEffectWidth::byte
                    ?MemoryTransferElementWidth::byte:MemoryTransferElementWidth::word,
                NativeRuntimeByteOrder::little_endian,effect.value});
        }
        const auto applied=memory.apply(batch);
        if(!applied.accepted){result.error=applied.error;return result;}
    }
    millennium_dos_title_initialization_=std::move(next);
    *native_runtime_memory_=std::move(memory);
    result.accepted=true;
    return result;
}

MillenniumDosTitleInitializationObservationResult
ReleaseRuntimeCoordinator::observe_millennium_dos_title_bios_result(
    const MillenniumDosTitleBiosResultObservation observation) {
    MillenniumDosTitleInitializationObservationResult result;
    if(!active_||!session_snapshot_
        ||session_snapshot_->kind!=RuntimeSessionKind::millennium_dos_title
        ||!millennium_dos_title_initialization_||!native_runtime_memory_){
        result.error="Title BIOS result requires the active native title boundary";
        return result;
    }
    constexpr std::string_view titles_sha=
        "3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6";
    try {
        if (!active_media_) throw std::runtime_error("Active verified media is unavailable");
        const auto& media=*active_media_;
        const auto titles=media.borrow(titles_sha);
        if(!titles)throw std::runtime_error("Exact TITLES.EXE BIOS source is unavailable");
        auto next=*millennium_dos_title_initialization_;
        auto memory=*native_runtime_memory_;
        const auto prior_effect_count=next.checkpoint().memory_effects.size();
        next.observe_bios_palette_result(observation,*titles);
        if(next.checkpoint().state
            ==MillenniumDosTitleInitializationState::post_library_setup_call_boundary){
            const auto reached=next.checkpoint();
            next.execute_post_library_setup(reached.last_sequence+1,0x1bef,0x1aac);
        }
        if(next.checkpoint().state
            ==MillenniumDosTitleInitializationState::post_video_setup_call_boundary){
            const auto reached=next.checkpoint();
            next.execute_post_video_setup(reached.last_sequence+1,0x1c0e,0x135e);
        }
        if(next.checkpoint().state
            ==MillenniumDosTitleInitializationState::post_video_graphics_call_boundary){
            const auto reached=next.checkpoint();
            next.execute_post_video_graphics_call(reached.last_sequence+1,0x1c11,0x0ff3);
        }
        const auto checkpoint=next.checkpoint();
        if(checkpoint.memory_effects.size()>prior_effect_count){
            NativeRuntimeEffectBatch batch{
                "millennium-dos-title-bios-"
                    +std::to_string(millennium_dos_sound_driver_load_generation_)
                    +"-"+std::to_string(observation.sequence),true,{}};
            for(std::size_t i=prior_effect_count;i<checkpoint.memory_effects.size();++i){
                const auto& effect=checkpoint.memory_effects[i];
                batch.effects.push_back({batch.effects.size()+1,
                    {NativeRuntimeAddressSpace::dos_segmented,
                        effect.explicit_segment?effect.segment:checkpoint.child_code_segment,effect.offset},
                    effect.width==MillenniumDosTitleInitializationEffectWidth::byte
                        ?MemoryTransferElementWidth::byte:MemoryTransferElementWidth::word,
                    NativeRuntimeByteOrder::little_endian,effect.value});
            }
            const auto applied=memory.apply(batch);
            if(!applied.accepted){result.error=applied.error;return result;}
        }
        millennium_dos_title_initialization_=std::move(next);
        *native_runtime_memory_=std::move(memory);
        result.accepted=true;
    } catch(const std::exception& e){result.error=e.what();}
    return result;
}

MillenniumDosTitleInitializationObservationResult
ReleaseRuntimeCoordinator::observe_millennium_dos_title_dos_memory_result(
    const MillenniumDosTitleDosResultObservation observation){
    MillenniumDosTitleInitializationObservationResult result;
    if(!session_snapshot_
        ||session_snapshot_->kind!=RuntimeSessionKind::millennium_dos_title
        ||!millennium_dos_title_initialization_||!native_runtime_memory_){
        result.error="Title DOS-memory result requires the active native title boundary";
        return result;
    }
    auto next=*millennium_dos_title_initialization_;
    auto memory=*native_runtime_memory_;
    const auto prior_effect_count=next.checkpoint().memory_effects.size();
    try {next.observe_dos_memory_result(observation);}
    catch(const std::exception& e){result.error=e.what();return result;}
    const auto checkpoint=next.checkpoint();
    if(checkpoint.memory_effects.size()>prior_effect_count){
        NativeRuntimeEffectBatch batch{
            "millennium-dos-title-memory-service-"
                +std::to_string(millennium_dos_sound_driver_load_generation_)
                +"-"+std::to_string(observation.sequence),true,{}};
        for(std::size_t i=prior_effect_count;i<checkpoint.memory_effects.size();++i){
            const auto& effect=checkpoint.memory_effects[i];
            batch.effects.push_back({batch.effects.size()+1,
                {NativeRuntimeAddressSpace::dos_segmented,
                    effect.explicit_segment?effect.segment:checkpoint.child_code_segment,effect.offset},
                effect.width==MillenniumDosTitleInitializationEffectWidth::byte
                    ?MemoryTransferElementWidth::byte:MemoryTransferElementWidth::word,
                NativeRuntimeByteOrder::little_endian,effect.value});
        }
        const auto applied=memory.apply(batch);
        if(!applied.accepted){result.error=applied.error;return result;}
    }
    millennium_dos_title_initialization_=std::move(next);
    *native_runtime_memory_=std::move(memory);
    result.accepted=true;
    return result;
}

MillenniumDosTitleInitializationObservationResult
ReleaseRuntimeCoordinator::observe_millennium_dos_title_dos_file_result(
    const MillenniumDosTitleDosFileResultObservation observation){
    MillenniumDosTitleInitializationObservationResult result;
    if(!active_||!session_snapshot_
        ||session_snapshot_->kind!=RuntimeSessionKind::millennium_dos_title
        ||!millennium_dos_title_initialization_||!native_runtime_memory_){
        result.error="Title DOS-file result requires the active native title boundary";
        return result;
    }
    auto next=*millennium_dos_title_initialization_;
    auto memory=*native_runtime_memory_;
    const auto prior_effect_count=next.checkpoint().memory_effects.size();
    try {
        constexpr std::string_view title_library_sha=
            "6bc6484fbea66a8e4eaf61b53d7eeab62a358b2c76a40897cca9f80c861b7678";
        if (!active_media_) throw std::runtime_error("Active verified media is unavailable");
        const auto& media=*active_media_;
        const auto title_library=media.borrow(title_library_sha);
        if(!title_library)
            throw std::runtime_error("Exact TITLE.LIB file source is unavailable");
        next.observe_dos_file_result(observation,*title_library);
        const auto reached=next.checkpoint();
        if(reached.state==MillenniumDosTitleInitializationState::library_relocation_complete)
            next.execute_post_relocation(reached.last_sequence+1,*title_library);
        const auto post_relocation=next.checkpoint();
        if(post_relocation.state
            ==MillenniumDosTitleInitializationState::post_library_setup_call_boundary)
            next.execute_post_library_setup(post_relocation.last_sequence+1,0x1bef,0x1aac);
    }
    catch(const std::exception& e){result.error=e.what();return result;}
    const auto checkpoint=next.checkpoint();
    if(checkpoint.memory_effects.size()>prior_effect_count){
        NativeRuntimeEffectBatch batch{
            "millennium-dos-title-file-service-"
                +std::to_string(millennium_dos_sound_driver_load_generation_)
                +"-"+std::to_string(observation.sequence),true,{}};
        // The original palette setup clears and then fills the same bytes.
        // Publish the final sequential byte state as one non-overlapping batch.
        std::map<NativeRuntimeLocation,std::uint8_t> final_bytes;
        for(std::size_t i=prior_effect_count;i<checkpoint.memory_effects.size();++i){
            const auto& effect=checkpoint.memory_effects[i];
            auto location=NativeRuntimeLocation{NativeRuntimeAddressSpace::dos_segmented,
                effect.explicit_segment?effect.segment:checkpoint.child_code_segment,
                effect.offset};
            final_bytes[location]=static_cast<std::uint8_t>(effect.value);
            if(effect.width==MillenniumDosTitleInitializationEffectWidth::word){
                ++location.offset;
                final_bytes[location]=static_cast<std::uint8_t>(effect.value>>8U);
            }
        }
        for(const auto& [location,value]:final_bytes)
            batch.effects.push_back({batch.effects.size()+1,location,
                MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::little_endian,value});
        const auto applied=memory.apply(batch);
        if(!applied.accepted){result.error=applied.error;return result;}
    }
    millennium_dos_title_initialization_=std::move(next);
    *native_runtime_memory_=std::move(memory);
    result.accepted=true;
    return result;
}

MillenniumDosTitleInitializationObservationResult ReleaseRuntimeCoordinator::observe_millennium_dos_title_dos_vector_result(const MillenniumDosTitleDosVectorResultObservation observation){
    MillenniumDosTitleInitializationObservationResult result;
    if(!active_||!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_dos_title||!millennium_dos_title_initialization_||!native_runtime_memory_){result.error="Title DOS-vector result requires the active native title boundary";return result;}
    auto next=*millennium_dos_title_initialization_;auto memory=*native_runtime_memory_;
    const auto prior=next.checkpoint().memory_effects.size();
    try{next.observe_dos_vector_result(observation);}catch(const std::exception& e){result.error=e.what();return result;}
    const auto checkpoint=next.checkpoint();
    if(checkpoint.memory_effects.size()>prior){
        NativeRuntimeEffectBatch batch{"millennium-dos-title-vector-"+std::to_string(observation.sequence),true,{}};
        for(std::size_t i=prior;i<checkpoint.memory_effects.size();++i){const auto& effect=checkpoint.memory_effects[i];batch.effects.push_back({batch.effects.size()+1,{NativeRuntimeAddressSpace::dos_segmented,checkpoint.child_code_segment,effect.offset},MemoryTransferElementWidth::word,NativeRuntimeByteOrder::little_endian,effect.value});}
        const auto applied=memory.apply(batch);if(!applied.accepted){result.error=applied.error;return result;}
    }
    // DOS function 25h installs the caller's exact CS:DX at IVT vector 0 or
    // 4. The hash-bound caller sets DX=$1124 and has already supplied the
    // active child CS. Mirror that committed service effect in owned memory.
    if(observation.interrupt_address==0x1106||observation.interrupt_address==0x111d){
        const auto vector=observation.interrupt_address==0x1106?0U:4U;
        const auto applied=memory.apply({
            "millennium-dos-title-install-vector-"+std::to_string(vector)+"-"+
                std::to_string(observation.sequence),true,{{
                1,{NativeRuntimeAddressSpace::dos_segmented,std::uint16_t{0},vector*4U},
                MemoryTransferElementWidth::word,NativeRuntimeByteOrder::little_endian,0x1124},
                {2,{NativeRuntimeAddressSpace::dos_segmented,std::uint16_t{0},vector*4U+2U},
                MemoryTransferElementWidth::word,NativeRuntimeByteOrder::little_endian,
                checkpoint.child_code_segment}}});
        if(!applied.accepted){result.error=applied.error;return result;}
    }
    millennium_dos_title_initialization_=std::move(next);*native_runtime_memory_=std::move(memory);result.accepted=true;return result;
}
MillenniumDosTitleInitializationObservationResult ReleaseRuntimeCoordinator::observe_millennium_dos_title_setup_bios_result(const MillenniumDosTitleSetupBiosResultObservation observation){
    MillenniumDosTitleInitializationObservationResult result;
    if(!active_||!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_dos_title||!millennium_dos_title_initialization_||!native_runtime_memory_){result.error="Title setup BIOS result requires the active native title boundary";return result;}
    auto next=*millennium_dos_title_initialization_;
    auto memory=*native_runtime_memory_;const auto prior=next.checkpoint().memory_effects.size();
    try{next.observe_setup_bios_result(observation);const auto reached=next.checkpoint();if(reached.state==MillenniumDosTitleInitializationState::post_library_next_setup_call_boundary)next.execute_next_setup(reached.last_sequence+1,0x1bf2,0x11a7);const auto followup=next.checkpoint();if(followup.state==MillenniumDosTitleInitializationState::post_library_followup_call_boundary)next.execute_followup_setup(followup.last_sequence+1,0x1bf5,0x114e);}catch(const std::exception& e){result.error=e.what();return result;}
    const auto checkpoint=next.checkpoint();if(checkpoint.memory_effects.size()>prior){NativeRuntimeEffectBatch batch{"millennium-dos-title-next-setup-"+std::to_string(observation.sequence),true,{}};for(std::size_t i=prior;i<checkpoint.memory_effects.size();++i){const auto& effect=checkpoint.memory_effects[i];batch.effects.push_back({batch.effects.size()+1,{NativeRuntimeAddressSpace::dos_segmented,checkpoint.child_code_segment,effect.offset},effect.width==MillenniumDosTitleInitializationEffectWidth::byte?MemoryTransferElementWidth::byte:MemoryTransferElementWidth::word,NativeRuntimeByteOrder::little_endian,effect.value});}const auto applied=memory.apply(batch);if(!applied.accepted){result.error=applied.error;return result;}}
    millennium_dos_title_initialization_=std::move(next);*native_runtime_memory_=std::move(memory);result.accepted=true;return result;
}
MillenniumDosTitleInitializationObservationResult
ReleaseRuntimeCoordinator::observe_millennium_dos_title_far_words(
    const MillenniumDosTitleFarWordsObservation observation) {
    MillenniumDosTitleInitializationObservationResult result;
    if (!active_ || !session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::millennium_dos_title
        || !millennium_dos_title_initialization_ || !native_runtime_memory_) {
        result.error = "Title far words require the active native title boundary";
        return result;
    }
    auto next = *millennium_dos_title_initialization_;
    auto memory = *native_runtime_memory_;
    const auto prior = next.checkpoint().memory_effects.size();
    try {
        next.observe_far_words(observation);
        auto reached = next.checkpoint();
        if (reached.state == MillenniumDosTitleInitializationState::post_vector_hook_call_boundary) {
            next.execute_video_hook_setup(reached.last_sequence + 1, 0x1bf8, 0x12a0);
            reached = next.checkpoint();
        }
        if (reached.state == MillenniumDosTitleInitializationState::post_video_hook_mode_call_boundary) {
            next.execute_post_video_mode_call(reached.last_sequence + 1,
                reached.selected_mode == 1 ? 0x1c07 : 0x1c02,
                reached.selected_mode == 1 ? 0x1ac6 : 0x1ada);
        }
    } catch (const std::exception& e) {
        result.error = e.what();
        return result;
    }
    const auto checkpoint = next.checkpoint();
    NativeRuntimeEffectBatch batch{
        "millennium-dos-title-vector-hook-" + std::to_string(observation.sequence), true, {}};
    for (std::size_t i = prior; i < checkpoint.memory_effects.size(); ++i) {
        const auto& effect = checkpoint.memory_effects[i];
        batch.effects.push_back({batch.effects.size() + 1,
            {NativeRuntimeAddressSpace::dos_segmented,
                effect.explicit_segment ? effect.segment : checkpoint.child_code_segment,
                effect.offset},
            effect.width == MillenniumDosTitleInitializationEffectWidth::byte
                ? MemoryTransferElementWidth::byte : MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::little_endian, effect.value});
    }
    const auto applied = memory.apply(batch);
    if (!applied.accepted) {
        result.error = applied.error;
        return result;
    }
    millennium_dos_title_initialization_ = std::move(next);
    *native_runtime_memory_ = std::move(memory);
    result.accepted = true;
    return result;
}
MillenniumDosTitleInitializationObservationResult ReleaseRuntimeCoordinator::observe_millennium_dos_title_far_word(const MillenniumDosTitleFarWordObservation observation){MillenniumDosTitleInitializationObservationResult result;if(!active_||!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_dos_title||!millennium_dos_title_initialization_||!native_runtime_memory_){result.error="Title far word requires the active native title boundary";return result;}auto next=*millennium_dos_title_initialization_;auto memory=*native_runtime_memory_;const auto prior=next.checkpoint().memory_effects.size();try{next.observe_far_word(observation);}catch(const std::exception& e){result.error=e.what();return result;}const auto checkpoint=next.checkpoint();NativeRuntimeEffectBatch batch{"millennium-dos-title-record-word-"+std::to_string(observation.sequence),true,{}};for(std::size_t i=prior;i<checkpoint.memory_effects.size();++i){const auto& effect=checkpoint.memory_effects[i];batch.effects.push_back({batch.effects.size()+1,{NativeRuntimeAddressSpace::dos_segmented,effect.explicit_segment?effect.segment:checkpoint.child_code_segment,effect.offset},effect.width==MillenniumDosTitleInitializationEffectWidth::byte?MemoryTransferElementWidth::byte:MemoryTransferElementWidth::word,NativeRuntimeByteOrder::little_endian,effect.value});}if(!batch.effects.empty()){const auto applied=memory.apply(batch);if(!applied.accepted){result.error=applied.error;return result;}}millennium_dos_title_initialization_=std::move(next);*native_runtime_memory_=std::move(memory);result.accepted=true;return result;}
MillenniumDosTitleInitializationObservationResult ReleaseRuntimeCoordinator::observe_millennium_dos_title_far_byte(const MillenniumDosTitleFarByteObservation observation){MillenniumDosTitleInitializationObservationResult result;if(!active_||!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_dos_title||!millennium_dos_title_initialization_||!native_runtime_memory_){result.error="Title far byte requires the active native title boundary";return result;}auto next=*millennium_dos_title_initialization_;auto memory=*native_runtime_memory_;const auto prior=next.checkpoint().memory_effects.size();try{next.observe_far_byte(observation);}catch(const std::exception& e){result.error=e.what();return result;}const auto checkpoint=next.checkpoint();NativeRuntimeEffectBatch batch{"millennium-dos-title-record-byte-"+std::to_string(observation.sequence),true,{}};for(std::size_t i=prior;i<checkpoint.memory_effects.size();++i){const auto& effect=checkpoint.memory_effects[i];batch.effects.push_back({batch.effects.size()+1,{NativeRuntimeAddressSpace::dos_segmented,effect.explicit_segment?effect.segment:checkpoint.child_code_segment,effect.offset},effect.width==MillenniumDosTitleInitializationEffectWidth::byte?MemoryTransferElementWidth::byte:MemoryTransferElementWidth::word,NativeRuntimeByteOrder::little_endian,effect.value});}const auto applied=memory.apply(batch);if(!applied.accepted){result.error=applied.error;return result;}millennium_dos_title_initialization_=std::move(next);*native_runtime_memory_=std::move(memory);result.accepted=true;return result;}

MillenniumDosTitleInitializationObservationResult ReleaseRuntimeCoordinator::observe_millennium_dos_title_continuation(MillenniumDosTitleContinuationObservation observation){
    struct Dispatcher {
        ReleaseRuntimeCoordinator& coordinator;
        MillenniumDosTitleInitializationObservationResult operator()(const MillenniumDosTitleDosVectorResultObservation value) const { return coordinator.observe_millennium_dos_title_dos_vector_result(value); }
        MillenniumDosTitleInitializationObservationResult operator()(const MillenniumDosTitleSetupBiosResultObservation value) const { return coordinator.observe_millennium_dos_title_setup_bios_result(value); }
        MillenniumDosTitleInitializationObservationResult operator()(const MillenniumDosTitleBiosResultObservation value) const { return coordinator.observe_millennium_dos_title_bios_result(value); }
        MillenniumDosTitleInitializationObservationResult operator()(const MillenniumDosTitleFarWordsObservation value) const { return coordinator.observe_millennium_dos_title_far_words(value); }
        MillenniumDosTitleInitializationObservationResult operator()(const MillenniumDosTitleFarWordObservation value) const { return coordinator.observe_millennium_dos_title_far_word(value); }
        MillenniumDosTitleInitializationObservationResult operator()(const MillenniumDosTitleFarByteObservation value) const { return coordinator.observe_millennium_dos_title_far_byte(value); }
    };
    return std::visit(Dispatcher{*this}, observation);
}

MillenniumDosTitleModeTwoDriveResult ReleaseRuntimeCoordinator::drive_millennium_dos_title_mode_two(
    const MillenniumDosTitleModeTwoDriveRequest request) {
    if(!active_||!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_dos_title
        ||!millennium_dos_title_initialization_||!native_runtime_memory_)
        return {false,false,0,"Mode-two drive requires the active native title boundary"};
    auto next=*millennium_dos_title_initialization_;
    auto memory=*native_runtime_memory_;
    auto result=next.drive_mode_two_from_owned_memory(memory,request);
    if(!result.accepted)return result;
    millennium_dos_title_initialization_=std::move(next);
    *native_runtime_memory_=std::move(memory);
    return result;
}

namespace {
MillenniumDosTitleToGameObservationResult title_to_game_rejected(std::string error) {
    return {false, std::move(error)};
}
}

MillenniumDosTitleToGameObservationResult
ReleaseRuntimeCoordinator::observe_millennium_dos_title_to_game_call_return(
    const MillenniumDosTitleToGameCallReturnObservation observation) {
    if (!session_snapshot_ || session_snapshot_->kind != RuntimeSessionKind::millennium_dos_title_handoff_boundary
        || !millennium_dos_title_to_game_ || !native_runtime_memory_
        || observation.sequence <= millennium_dos_title_to_game_last_sequence_)
        return title_to_game_rejected("Title-to-game call return requires the active boundary and a later sequence");
    auto next = *millennium_dos_title_to_game_;
    auto next_memory = *native_runtime_memory_;
    const auto old_effect_count = next.effects().size();
    try { next.observe_call_return(observation.call_address, observation.return_address); }
    catch (const std::exception& e) { return title_to_game_rejected(e.what()); }
    if (next.effects().size() != old_effect_count) {
        if (next.effects().size() != old_effect_count + 1) {
            return title_to_game_rejected("Title-to-game call produced an unexpected effect count");
        }
        const auto& effect = next.effects().back();
        NativeRuntimeEffectBatch batch{
            "millennium-dos-title-to-game-"
                + std::to_string(millennium_dos_title_to_game_generation_) + "-title-flag",
            true,
            {{1,
                {NativeRuntimeAddressSpace::linear, std::nullopt, effect.address},
                MemoryTransferElementWidth::byte,
                NativeRuntimeByteOrder::little_endian,
                effect.value}}};
        const auto applied = next_memory.apply(batch);
        if (!applied.accepted) {
            return title_to_game_rejected("Runtime-memory application rejected: " + applied.error);
        }
    }
    millennium_dos_title_to_game_ = std::move(next);
    *native_runtime_memory_ = std::move(next_memory);
    millennium_dos_title_to_game_last_sequence_ = observation.sequence;
    return {true, {}};
}

MillenniumDosTitleToGameObservationResult
ReleaseRuntimeCoordinator::observe_millennium_dos_title_to_game_stack_word(
    const MillenniumDosTitleToGameStackWordObservation observation) {
    if (!session_snapshot_ || session_snapshot_->kind != RuntimeSessionKind::millennium_dos_title_handoff_boundary
        || !millennium_dos_title_to_game_ || observation.sequence <= millennium_dos_title_to_game_last_sequence_)
        return title_to_game_rejected("Title-to-game stack word requires the active boundary and a later sequence");
    auto next = *millennium_dos_title_to_game_;
    try { next.observe_stack_word(observation.instruction_address, observation.address, observation.value); }
    catch (const std::exception& e) { return title_to_game_rejected(e.what()); }
    millennium_dos_title_to_game_ = std::move(next);
    millennium_dos_title_to_game_last_sequence_ = observation.sequence;
    return {true, {}};
}

MillenniumDosTitleToGameObservationResult
ReleaseRuntimeCoordinator::observe_millennium_dos_title_to_game_title_termination(
    const MillenniumDosTitleToGameInterruptObservation observation) {
    if (!session_snapshot_ || session_snapshot_->kind != RuntimeSessionKind::millennium_dos_title_handoff_boundary
        || !millennium_dos_title_to_game_ || observation.sequence <= millennium_dos_title_to_game_last_sequence_)
        return title_to_game_rejected("Title termination requires the active title-to-game boundary and a later sequence");
    auto next = *millennium_dos_title_to_game_;
    try { next.observe_title_termination(observation.interrupt_address, observation.ax); }
    catch (const std::exception& e) { return title_to_game_rejected(e.what()); }
    millennium_dos_title_to_game_ = std::move(next); millennium_dos_title_to_game_last_sequence_ = observation.sequence;
    return {true, {}};
}

MillenniumDosTitleToGameObservationResult
ReleaseRuntimeCoordinator::observe_millennium_dos_title_to_game_parent_exec_return(
    const MillenniumDosTitleToGameInterruptObservation observation) {
    if (!session_snapshot_ || session_snapshot_->kind != RuntimeSessionKind::millennium_dos_title_handoff_boundary
        || !millennium_dos_title_to_game_ || observation.sequence <= millennium_dos_title_to_game_last_sequence_)
        return title_to_game_rejected("Parent EXEC return requires the active title-to-game boundary and a later sequence");
    auto next = *millennium_dos_title_to_game_;
    try { next.observe_parent_exec_return(observation.interrupt_address, observation.carry); }
    catch (const std::exception& e) { return title_to_game_rejected(e.what()); }
    millennium_dos_title_to_game_ = std::move(next); millennium_dos_title_to_game_last_sequence_ = observation.sequence;
    return {true, {}};
}

MillenniumDosTitleToGameObservationResult
ReleaseRuntimeCoordinator::observe_millennium_dos_title_to_game_child_status(
    const MillenniumDosTitleToGameInterruptObservation observation) {
    if (!session_snapshot_ || session_snapshot_->kind != RuntimeSessionKind::millennium_dos_title_handoff_boundary
        || !millennium_dos_title_to_game_ || observation.sequence <= millennium_dos_title_to_game_last_sequence_)
        return title_to_game_rejected("Child status requires the active title-to-game boundary and a later sequence");
    auto next = *millennium_dos_title_to_game_;
    try { next.observe_child_status(observation.interrupt_address, observation.al, observation.carry); }
    catch (const std::exception& e) { return title_to_game_rejected(e.what()); }
    millennium_dos_title_to_game_ = std::move(next); millennium_dos_title_to_game_last_sequence_ = observation.sequence;
    return {true, {}};
}

MillenniumDosTitleToGameObservationResult
ReleaseRuntimeCoordinator::observe_millennium_dos_title_to_game_exec_request(
    const MillenniumDosTitleToGameExecRequest observation) {
    if (!session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::millennium_dos_title_handoff_boundary
        || !millennium_dos_title_to_game_
        || observation.sequence <= millennium_dos_title_to_game_last_sequence_) {
        return title_to_game_rejected(
            "Game EXEC request requires the active title-to-game boundary and a later sequence");
    }
    auto next = *millennium_dos_title_to_game_;
    try { next.observe_game_exec_request(observation); }
    catch (const std::exception& error) { return title_to_game_rejected(error.what()); }
    millennium_dos_title_to_game_ = std::move(next);
    millennium_dos_title_to_game_last_sequence_ = observation.sequence;
    return {true, {}};
}

MillenniumDosTitleToGameObservationResult
ReleaseRuntimeCoordinator::observe_millennium_dos_title_to_game_process_entry(
    const MillenniumDosTitleToGameProcessEntry observation) {
    if (!session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::millennium_dos_title_handoff_boundary
        || !millennium_dos_title_to_game_
        || !active_ || !millennium_dos_native_process_
        || observation.sequence <= millennium_dos_title_to_game_last_sequence_) {
        return title_to_game_rejected(
            "2200AD.EXE process entry requires the active title-to-game boundary and a later sequence");
    }
    const auto prepared_child = millennium_dos_native_process_->checkpoint();
    if (!prepared_child || !prepared_child->static_recovery_entry
        || prepared_child->recovery_entry != MillenniumDosNativeRecoveryEntry::startup
        || prepared_child->game_executable_sha256
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || prepared_child->release_sha256
            != "e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123") {
        return title_to_game_rejected(
            "2200AD.EXE process entry is detached from the hash-admitted English child image");
    }
    if (!active_media_) {
        return title_to_game_rejected("Verified 2200AD.EXE media is unavailable");
    }
    const auto game = admit_native_code_image(*active_media_,
        "millennium-dos-2200ad-exe-linear", "millennium-dos-game-flow");
    if (!game.accepted()) {
        return title_to_game_rejected("Verified 2200AD.EXE entry image is unavailable");
    }
    std::optional<MillenniumDosVideoFunction31Outcome> eon_function_31_return;
    if (observation.provenance
        == MillenniumDosTitleToGameEntryProvenance::eon_dos_compatibility_service) {
        if (!native_runtime_memory_ || !millennium_dos_video_driver_eon_compatibility_
            || observation.sequence == std::numeric_limits<std::uint64_t>::max()) {
            return title_to_game_rejected(
                "Eon 2200AD.EXE entry has no active video-driver memory or return sequence");
        }
        const auto& driver_checkpoint =
            millennium_dos_video_driver_eon_compatibility_->checkpoint();
        const auto flow = parse_millennium_dos_game_flow(game.view->bytes);
        const auto initial_startup =
            evaluate_millennium_dos_english_startup_prefix(game.view->bytes);
        if (!driver_checkpoint.exact_leaf_hash_admitted
            || !driver_checkpoint.driver_bytes_loaded
            || !driver_checkpoint.eon_owned_vector_installed
            || driver_checkpoint.interrupt_number != 0x91
            || driver_checkpoint.load_segment == 0
            || flow.startup_first_call_address != 0x0124
            || flow.startup_first_call_interrupt != 0x91
            || initial_startup.outcome
                != MillenniumDosEnglishStartupPrefixOutcome::first_private_interrupt_boundary
            || initial_startup.first_private_call_address != 0xd2c5
            || initial_startup.boundary_address != 0x0129) {
            return title_to_game_rejected(
                "Eon first private return is detached from the exact game startup and driver");
        }
        const auto driver_sha = driver_checkpoint.driver_kind
                == MillenniumDosVideoDriverKind::ega640
            ? std::string_view{"ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a"}
            : std::string_view{"bb5106d7412a9f139b74ffdcacfc4f8dcdf25595aa90565eaec114a4301fb228"};
        const auto driver_bytes = active_media_->borrow(driver_sha);
        if (!driver_bytes) {
            return title_to_game_rejected("Exact Eon video-driver bytes are unavailable");
        }
        const auto profile = parse_millennium_dos_video_driver(
            *driver_bytes, driver_checkpoint.driver_kind);
        const auto live_state = native_runtime_memory_->read_byte({
            NativeRuntimeAddressSpace::dos_segmented, driver_checkpoint.load_segment,
            profile.function_thirty_one_state_address});
        if (!live_state) {
            return title_to_game_rejected(
                "Eon first private return lacks the driver's active function-$1f state byte");
        }
        try {
            MillenniumDosVideoFunction31Session function(*driver_bytes,
                driver_checkpoint.driver_kind);
            function.observe_local_state_read({observation.sequence + 1U,
                profile.function_thirty_one_address, driver_checkpoint.load_segment,
                profile.function_thirty_one_state_address, *live_state});
            eon_function_31_return = function.outcome();
        } catch (const std::exception& e) {
            return title_to_game_rejected(
                std::string("Eon function-$1f source path rejected: ") + e.what());
        }
        if (!eon_function_31_return
            || eon_function_31_return->ret_instruction_address
                != static_cast<std::uint16_t>(profile.function_thirty_one_address + 5U)) {
            return title_to_game_rejected("Eon function-$1f did not reach its exact RET boundary");
        }
    }
    auto next = *millennium_dos_title_to_game_;
    try {
        next.observe_game_process_entry(observation);
        next.execute_game_entry_prefix(game.view->bytes);
        next.execute_game_startup_prefix(game.view->bytes);
        millennium_dos_native_process_->observe_child_process_entry(
            observation.sequence, observation.child_code_segment);
        if (eon_function_31_return) {
            millennium_dos_native_process_->observe_private_interrupt_return({
                observation.sequence + 1U, 0x0129, eon_function_31_return->ax});
        }
    }
    catch (const std::exception& e) { return title_to_game_rejected(e.what()); }
    millennium_dos_title_to_game_ = std::move(next);
    millennium_dos_title_to_game_last_sequence_ = observation.sequence
        + static_cast<std::uint64_t>(eon_function_31_return.has_value());
    return {true, {}};
}

MillenniumDosNativeProcessObservationResult
ReleaseRuntimeCoordinator::observe_millennium_dos_native_private_interrupt_return(
    const MillenniumDosNativePrivateInterruptReturnObservation observation) {
    if (admission_ != ReleaseRuntimeAdmission::active || !active_ || !session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::millennium_dos_title_handoff_boundary
        || active_->release.game != Game::millennium
        || active_->release.platform != Platform::dos || active_->release.language != "en"
        || active_->release.sha256
            != "e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123"
        || !millennium_dos_title_to_game_ || !millennium_dos_native_process_) {
        return {false, "Native INT 91h return requires the active English title-to-game continuation"};
    }
    const auto process_checkpoint = millennium_dos_native_process_->checkpoint();
    if (millennium_dos_title_to_game_->state()
            != MillenniumDosTitleToGameState::game_startup_call_boundary
        || !process_checkpoint || !process_checkpoint->static_recovery_entry
        || process_checkpoint->recovery_entry != MillenniumDosNativeRecoveryEntry::startup
        || !process_checkpoint->observed_child_process_entry
        || process_checkpoint->child_entry_sequence
            != millennium_dos_title_to_game_->child_entry_sequence()
        || process_checkpoint->child_code_segment
            != millennium_dos_title_to_game_->child_code_segment()
        || process_checkpoint->boundary.kind != MillenniumDosNativeBoundaryKind::private_interrupt
        || process_checkpoint->boundary.address != observation.interrupt_return_address
        || observation.sequence <= process_checkpoint->last_observation_sequence
        || observation.sequence <= millennium_dos_title_to_game_->child_entry_sequence()) {
        return {false, "Native INT 91h return is detached from the exact first child startup boundary"};
    }
    try {
        millennium_dos_native_process_->observe_private_interrupt_return(observation);
        return {true, {}};
    } catch (const std::exception& error) {
        return {false, std::string("Native INT 91h return rejected: ") + error.what()};
    }
}

MillenniumDosNativeProcessObservationResult
ReleaseRuntimeCoordinator::observe_millennium_dos_native_bios_interrupt_return(
    const MillenniumDosNativeBiosInterruptReturnObservation observation) {
    if (admission_ != ReleaseRuntimeAdmission::active || !active_ || !session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::millennium_dos_title_handoff_boundary
        || active_->release.game != Game::millennium
        || active_->release.platform != Platform::dos || active_->release.language != "en"
        || active_->release.sha256
            != "e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123"
        || !millennium_dos_title_to_game_ || !millennium_dos_native_process_) {
        return {false, "Native BIOS return requires the active English title-to-game continuation"};
    }
    const auto process_checkpoint = millennium_dos_native_process_->checkpoint();
    if (millennium_dos_title_to_game_->state()
            != MillenniumDosTitleToGameState::game_startup_call_boundary
        || !process_checkpoint
        || process_checkpoint->recovery_entry != MillenniumDosNativeRecoveryEntry::startup
        || process_checkpoint->state
            != MillenniumDosNativeProcessState::startup_palette_interrupt_boundary
        || !process_checkpoint->observed_child_process_entry
        || process_checkpoint->child_entry_sequence
            != millennium_dos_title_to_game_->child_entry_sequence()
        || process_checkpoint->child_code_segment
            != millennium_dos_title_to_game_->child_code_segment()
        || process_checkpoint->boundary.kind != MillenniumDosNativeBoundaryKind::bios_interrupt
        || process_checkpoint->boundary.address != observation.interrupt_instruction_address
        || process_checkpoint->boundary.interrupt != observation.interrupt_number
        || observation.return_code_segment != process_checkpoint->child_code_segment
        || observation.return_instruction_pointer != static_cast<std::uint16_t>(
            process_checkpoint->boundary.address + 2U)
        || observation.sequence <= process_checkpoint->last_observation_sequence
        || observation.sequence <= millennium_dos_title_to_game_last_sequence_
        || observation.sequence <= millennium_dos_title_to_game_->child_entry_sequence()) {
        return {false, "Native BIOS return is detached from the exact startup INT $10 boundary"};
    }
    try {
        millennium_dos_native_process_->observe_bios_interrupt_return(observation);
        return {true, {}};
    } catch (const std::exception& error) {
        return {false, std::string("Native BIOS return rejected: ") + error.what()};
    }
}

std::optional<MillenniumDosTitleToGameCheckpoint>
ReleaseRuntimeCoordinator::millennium_dos_title_to_game_checkpoint() const {
    if (!session_snapshot_ || session_snapshot_->kind != RuntimeSessionKind::millennium_dos_title_handoff_boundary
        || !millennium_dos_title_to_game_) return std::nullopt;
    return MillenniumDosTitleToGameCheckpoint{
        millennium_dos_title_to_game_generation_, millennium_dos_title_to_game_last_sequence_,
        millennium_dos_title_to_game_->state(), millennium_dos_title_to_game_->boundary(),
        millennium_dos_title_to_game_->effects(), millennium_dos_title_to_game_->register_effects(),
        millennium_dos_title_to_game_->stack_word_effects(),
        millennium_dos_title_to_game_->restored_stack_pointer(),
        millennium_dos_title_to_game_->child_status_al(),
        millennium_dos_title_to_game_->game_exec_sequence(),
        millennium_dos_title_to_game_->child_entry_sequence(),
        millennium_dos_title_to_game_->child_code_segment(),
        millennium_dos_title_to_game_->initial_stack_segment(),
        millennium_dos_title_to_game_->initial_stack_pointer(),
        millennium_dos_title_to_game_->child_entry_provenance()};
}

std::optional<MillenniumDosStaticDispatchDiagnostics>
ReleaseRuntimeCoordinator::millennium_dos_static_dispatch_diagnostics() const {
    if (!session_snapshot_ || session_snapshot_->kind != RuntimeSessionKind::millennium_dos_title
        || !millennium_dos_ || !millennium_dos_->game_flow) return std::nullopt;
    const auto& flow = *millennium_dos_->game_flow;
    // The parser admits precisely ten records. Keep the public DTO fixed-size
    // so diagnostic consumers cannot mistake an unbounded byte range for an
    // executable game-control mapping.
    if (flow.function_key_count != 10) return std::nullopt;
    constexpr std::string_view release_sha256 =
        "e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123";
    constexpr std::array<std::string_view, 10> handler_ids{{
        "millennium-dos-en-f1-handler", "millennium-dos-en-f2-handler",
        "millennium-dos-en-f3-handler", "millennium-dos-en-f4-handler",
        "millennium-dos-en-f5-handler", "millennium-dos-en-f6-handler",
        "millennium-dos-en-f7-handler", "millennium-dos-en-f8-prefix",
        "millennium-dos-en-f9-handler", "millennium-dos-en-f10-handler",
    }};
    const std::array<std::uint16_t, 10> handler_addresses{{
        flow.first_function_key.handler_address, flow.second_function_key.handler_address,
        flow.third_function_key.handler_address, flow.fourth_function_key.handler_address,
        flow.fifth_function_key.handler_address, flow.sixth_function_key.handler_address,
        flow.seventh_function_key.handler_address, flow.eighth_function_key.handler_address,
        flow.ninth_function_key.handler_address, flow.tenth_function_key.handler_address,
    }};
    for (std::size_t index = 0; index < handler_ids.size(); ++index) {
        const auto mapped = function_map_runtime_address_for(release_sha256, handler_ids[index]);
        if (!mapped || *mapped != handler_addresses[index]) return std::nullopt;
    }
    std::array<MillenniumDosStaticDispatchEntry, 10> handlers;
    for (std::size_t index = 0; index < handlers.size(); ++index) {
        handlers[index] = {
            .function_id = std::string(handler_ids[index]),
            .action = static_cast<std::uint8_t>(flow.function_key_first_action + index),
            .handler_address = handler_addresses[index],
        };
    }
    return MillenniumDosStaticDispatchDiagnostics{
        .action_poll_address = flow.action_poll_address,
        .first_action = flow.function_key_first_action,
        .action_count = flow.function_key_count,
        .table_address = flow.function_key_table_address,
        .table_stride = flow.function_key_table_stride,
        .dispatch_address = flow.function_key_dispatch_address,
        .handler_addresses = handler_addresses,
        .handlers = std::move(handlers),
    };
}

std::optional<MillenniumDosNativeProcessCheckpoint>
ReleaseRuntimeCoordinator::millennium_dos_native_process_checkpoint() const {
    if (admission_ != ReleaseRuntimeAdmission::active || !active_ || !session_snapshot_
        || active_->release.game != Game::millennium
        || active_->release.platform != Platform::dos || active_->release.language != "en"
        || active_->release.sha256
            != "e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123"
        || !millennium_dos_native_process_) return std::nullopt;
    auto checkpoint = millennium_dos_native_process_->checkpoint();
    if (!checkpoint || checkpoint->recovery_entry != MillenniumDosNativeRecoveryEntry::startup) {
        return std::nullopt;
    }
    return checkpoint;
}

MillenniumDosGxStartupTraceAdmission
ReleaseRuntimeCoordinator::admit_millennium_dos_gx_startup_reference_trace(
    const ReferenceTrace& trace) const {
    MillenniumDosGxStartupTraceAdmission rejected;
    constexpr std::string_view game_sha256 =
        "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57";
    constexpr std::string_view gx_overlay_sha256 =
        "093f8416de6d23837d2faf82360ef79777c2c2bf146619aafad87626c61ab6fb";
    const auto* descriptor = reference_trace_adapter_descriptor(trace.adapter);
    if (!descriptor
        || descriptor->runtime_policy != ReferenceTraceRuntimePolicy::transient_call_free_gx_startup
        || trace.source_release.game != descriptor->game
        || trace.source_release.platform != descriptor->platform
        || trace.source_release.language != descriptor->language
        || trace.source_release.sha256 != descriptor->release_sha256) {
        rejected.error = "Reference trace does not name the exact Millennium DOS GX boundary";
        return rejected;
    }
    std::error_code filesystem_error;
    const auto event_size = std::filesystem::file_size(trace.events_path, filesystem_error);
    if (filesystem_error || event_size != trace.event_size
        || event_size > static_cast<std::uint64_t>(std::numeric_limits<std::size_t>::max())) {
        rejected.error = "Reference trace events changed after validation";
        return rejected;
    }
    try {
        std::ifstream stream(trace.events_path, std::ios::binary);
        std::string events(static_cast<std::size_t>(event_size), '\0');
        stream.read(events.data(), static_cast<std::streamsize>(events.size()));
        if (!stream || static_cast<std::size_t>(stream.gcount()) != events.size()) {
            rejected.error = "Reference trace events changed after validation";
            return rejected;
        }
        const std::vector<std::uint8_t> event_bytes(events.begin(), events.end());
        if (to_hex(sha256(event_bytes)) != trace.event_sha256) {
            rejected.error = "Reference trace events changed after validation";
            return rejected;
        }
        const auto media = VerifiedReleaseMedia::open(trace.source_release);
        const auto game = media.extract(game_sha256);
        const auto overlay = media.extract(gx_overlay_sha256);
        if (!game || !overlay) {
            rejected.error = "Verified GX startup leaves are unavailable";
            return rejected;
        }
        return admit_millennium_dos_gx_startup_trace(*game, *overlay, events);
    } catch (...) {
        rejected.error = "Unable to admit the Millennium DOS GX startup boundary";
        return rejected;
    }
}

MillenniumDosTitleHandoffTraceAdmission
ReleaseRuntimeCoordinator::admit_millennium_dos_title_handoff_reference_trace(
    const ReferenceTrace& trace) const {
    MillenniumDosTitleHandoffTraceAdmission rejected;
    constexpr std::string_view mill_sha256 =
        "4edc491db60d18ba74cda380c7ce99705b262801298829b63b09932f23f8667e";
    constexpr std::string_view titles_sha256 =
        "3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6";
    const auto* descriptor = reference_trace_adapter_descriptor(trace.adapter);
    if (!descriptor
        || descriptor->runtime_policy != ReferenceTraceRuntimePolicy::transient_title_handoff
        || trace.source_release.game != descriptor->game
        || trace.source_release.platform != descriptor->platform
        || trace.source_release.language != descriptor->language
        || trace.source_release.sha256 != descriptor->release_sha256) {
        rejected.error = "Reference trace does not name the exact Millennium DOS title-handoff boundary";
        return rejected;
    }
    std::error_code filesystem_error;
    const auto event_size = std::filesystem::file_size(trace.events_path, filesystem_error);
    if (filesystem_error || event_size != trace.event_size
        || event_size > static_cast<std::uint64_t>(std::numeric_limits<std::size_t>::max())) {
        rejected.error = "Reference trace events changed after validation";
        return rejected;
    }
    try {
        std::ifstream stream(trace.events_path, std::ios::binary);
        std::string events(static_cast<std::size_t>(event_size), '\0');
        stream.read(events.data(), static_cast<std::streamsize>(events.size()));
        if (!stream || static_cast<std::size_t>(stream.gcount()) != events.size()) {
            rejected.error = "Reference trace events changed after validation";
            return rejected;
        }
        const std::vector<std::uint8_t> event_bytes(events.begin(), events.end());
        if (to_hex(sha256(event_bytes)) != trace.event_sha256) {
            rejected.error = "Reference trace events changed after validation";
            return rejected;
        }
        const auto media = VerifiedReleaseMedia::open(trace.source_release);
        const auto launcher = media.extract(mill_sha256);
        const auto titles = media.extract(titles_sha256);
        if (!launcher || !titles) {
            rejected.error = "Verified title-handoff leaves are unavailable";
            return rejected;
        }
        return admit_millennium_dos_title_handoff_trace(*launcher, *titles, events);
    } catch (...) {
        rejected.error = "Unable to admit the Millennium DOS title-handoff boundary";
        return rejected;
    }
}

MillenniumDosGxActiveTraceAdmission
ReleaseRuntimeCoordinator::admit_active_millennium_dos_gx_startup_reference_trace(
    const ReferenceTrace& trace) {
    MillenniumDosGxActiveTraceAdmission result;
    constexpr std::string_view release_sha256 =
        "e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123";
    if (admission_ != ReleaseRuntimeAdmission::active || !active_ || !session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::millennium_dos_title_handoff_boundary
        || active_->release.game != Game::millennium || active_->release.platform != Platform::dos
        || active_->release.language != "en" || active_->release.sha256 != release_sha256
        || trace.source_release.game != active_->release.game
        || trace.source_release.platform != active_->release.platform
        || trace.source_release.language != active_->release.language
        || trace.source_release.sha256 != active_->release.sha256
        || trace.source_release.path != active_->release.path
        || trace.source_release.layout != active_->release.layout
        || trace.source_release.containers != active_->release.containers) {
        result.error = "GX startup trace requires the exact active English DOS title-handoff boundary";
        return result;
    }
    auto admitted = admit_millennium_dos_gx_startup_reference_trace(trace);
    if (!admitted.session) {
        result.error = admitted.error;
        return result;
    }
    if (admitted.session->state()
            != MillenniumDosGxStartupSessionState::post_overlay_private_interrupt_boundary
        || !admitted.session->evaluation() || !admitted.session->post_overlay_evaluation()) {
        result.error = "GX startup trace did not produce its exact terminal checkpoint";
        return result;
    }
    // Publish only after every source/event rehash and the complete ordered
    // replay succeeded. A rejection leaves the title-handoff state intact.
    millennium_dos_gx_startup_.emplace(std::move(admitted));
    session_snapshot_ = make_runtime_session_snapshot(
        *active_, RuntimeSessionKind::millennium_dos_gx_startup_boundary);
    result.accepted = true;
    return result;
}

std::optional<MillenniumDosGxStartupCheckpoint>
ReleaseRuntimeCoordinator::millennium_dos_gx_startup_checkpoint() const {
    if (!session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::millennium_dos_gx_startup_boundary
        || !millennium_dos_gx_startup_ || !millennium_dos_gx_startup_->session) {
        return std::nullopt;
    }
    const auto& session = *millennium_dos_gx_startup_->session;
    const auto& overlay = session.evaluation();
    const auto& continuation = session.post_overlay_evaluation();
    if (!overlay || !continuation
        || session.state()
            != MillenniumDosGxStartupSessionState::post_overlay_private_interrupt_boundary
        || overlay->outcome != MillenniumDosGxOverlayStartupOutcome::overlay_return
        || continuation->outcome
            != MillenniumDosPostOverlayContinuationOutcome::private_interrupt_boundary) {
        return std::nullopt;
    }
    return MillenniumDosGxStartupCheckpoint{
        session.state(), session.observed_post_overlay_call_return_count(),
        overlay->boundary_address, continuation->boundary_address, overlay->overlay_writes};
}

MillenniumDosPostOverlayObservationResult
ReleaseRuntimeCoordinator::observe_millennium_dos_post_overlay_private_interrupt_return(
    const MillenniumDosPostOverlayPrivateInterruptReturnObservation observation) {
    MillenniumDosPostOverlayObservationResult result;
    if (!active_ || !session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::millennium_dos_gx_startup_boundary
        || !millennium_dos_gx_startup_ || !millennium_dos_gx_startup_->session
        || !millennium_dos_native_process_) {
        result.error = "Post-overlay INT 91h return requires the active GX startup boundary";
        return result;
    }
    const auto& gx_session = *millennium_dos_gx_startup_->session;
    const auto& continuation = gx_session.post_overlay_evaluation();
    if (!continuation || continuation->outcome
            != MillenniumDosPostOverlayContinuationOutcome::private_interrupt_boundary
        || continuation->boundary_address != observation.interrupt_address
        || !continuation->observed_mode_byte) {
        result.error = "Post-overlay INT 91h return is detached from the admitted GX boundary";
        return result;
    }
    try {
        auto loop = millennium_dos_native_process_->make_post_overlay_loop_session(
            *continuation->observed_mode_byte);
        loop.observe_private_interrupt_return(observation.interrupt_address, observation.ax);
        millennium_dos_post_overlay_loop_.emplace(std::move(loop));
        session_snapshot_ = make_runtime_session_snapshot(
            *active_, RuntimeSessionKind::millennium_dos_post_overlay_loop);
        result.accepted = true;
    } catch (const std::exception& exception) {
        result.error = std::string("Post-overlay INT 91h return rejected: ") + exception.what();
    }
    return result;
}

MillenniumDosPostOverlayObservationResult
ReleaseRuntimeCoordinator::observe_millennium_dos_post_overlay_call_return(
    const MillenniumDosPostOverlayCallReturnObservation observation) {
    MillenniumDosPostOverlayObservationResult result;
    if (!session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::millennium_dos_post_overlay_loop
        || !millennium_dos_post_overlay_loop_) {
        result.error = "Call return requires the active post-overlay loop";
        return result;
    }
    try {
        millennium_dos_post_overlay_loop_->observe_call_return(
            observation.call_address, observation.return_address);
        result.accepted = true;
    } catch (const std::exception& exception) {
        result.error = std::string("Post-overlay call return rejected: ") + exception.what();
    }
    return result;
}

MillenniumDosPostOverlayObservationResult
ReleaseRuntimeCoordinator::observe_millennium_dos_post_overlay_al(
    const MillenniumDosPostOverlayAlObservation observation) {
    MillenniumDosPostOverlayObservationResult result;
    if (!session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::millennium_dos_post_overlay_loop
        || !millennium_dos_post_overlay_loop_) {
        result.error = "AL observation requires the active post-overlay loop";
        return result;
    }
    try {
        millennium_dos_post_overlay_loop_->observe_al(observation.test_address, observation.value);
        result.accepted = true;
    } catch (const std::exception& exception) {
        result.error = std::string("Post-overlay AL observation rejected: ") + exception.what();
    }
    return result;
}

MillenniumDosPostOverlayObservationResult
ReleaseRuntimeCoordinator::observe_millennium_dos_post_overlay_runtime_byte(
    const MillenniumDosPostOverlayRuntimeByteObservation observation) {
    MillenniumDosPostOverlayObservationResult result;
    if (!session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::millennium_dos_post_overlay_loop
        || !millennium_dos_post_overlay_loop_) {
        result.error = "Runtime-byte observation requires the active post-overlay loop";
        return result;
    }
    try {
        millennium_dos_post_overlay_loop_->observe_runtime_byte(
            observation.load_address, observation.runtime_address, observation.value);
        result.accepted = true;
    } catch (const std::exception& exception) {
        result.error = std::string("Post-overlay runtime-byte observation rejected: ")
            + exception.what();
    }
    return result;
}

std::optional<MillenniumDosPostOverlayLoopCheckpoint>
ReleaseRuntimeCoordinator::millennium_dos_post_overlay_loop_checkpoint() const {
    if (!session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::millennium_dos_post_overlay_loop
        || !millennium_dos_post_overlay_loop_) return std::nullopt;
    const auto& loop = *millennium_dos_post_overlay_loop_;
    return MillenniumDosPostOverlayLoopCheckpoint{
        loop.state(), loop.boundary(), loop.completed_call_return_count(),
        loop.action_poll_count(), loop.dispatch_generation(), loop.observed_private_interrupt_ax(),
        loop.observed_action(), loop.function_key_index(), loop.runtime_effects()};
}

MillenniumDosTenthFunctionObservationResult
ReleaseRuntimeCoordinator::observe_millennium_dos_tenth_function_dispatch(
    const MillenniumDosTenthFunctionDispatchObservation observation) {
    MillenniumDosTenthFunctionObservationResult result;
    if (!active_ || !session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::millennium_dos_post_overlay_loop
        || !millennium_dos_post_overlay_loop_ || !millennium_dos_native_process_) {
        result.error = "Tenth-function dispatch requires the active post-overlay loop";
        return result;
    }
    const auto dispatch = millennium_dos_native_process_->admit_function_dispatch(
        *millennium_dos_post_overlay_loop_, {observation.scaled_call_address,
            observation.dispatcher_address, observation.function_key_index,
            observation.handler_address});
    if (observation.function_key_index != 9 || observation.handler_address != 0x7384
        || !dispatch.accepted) {
        result.error = "Tenth-function handler observation is detached from scaled dispatch index 9";
        return result;
    }
    try {
        millennium_dos_tenth_function_.emplace(
            millennium_dos_native_process_->make_tenth_function_session());
        session_snapshot_ = make_runtime_session_snapshot(
            *active_, RuntimeSessionKind::millennium_dos_tenth_function);
        result.accepted = true;
    } catch (const std::exception& exception) {
        result.error = std::string("Tenth-function dispatch rejected: ") + exception.what();
    }
    return result;
}

#define EON_TENTH_FORWARD(method_name, observation_type, call_expression, label) \
MillenniumDosTenthFunctionObservationResult ReleaseRuntimeCoordinator::method_name( \
    const observation_type observation) { \
    MillenniumDosTenthFunctionObservationResult result; \
    if (!session_snapshot_ \
        || session_snapshot_->kind != RuntimeSessionKind::millennium_dos_tenth_function \
        || !millennium_dos_tenth_function_) { \
        result.error = label " requires the active tenth-function session"; \
        return result; \
    } \
    try { \
        millennium_dos_tenth_function_->call_expression; \
        result.accepted = true; \
    } catch (const std::exception& exception) { \
        result.error = std::string(label " rejected: ") + exception.what(); \
    } \
    return result; \
}

EON_TENTH_FORWARD(observe_millennium_dos_tenth_function_word,
    MillenniumDosTenthFunctionWordObservation,
    observe_runtime_word(observation.instruction_address, observation.runtime_address,
        observation.value), "Tenth-function word observation")
EON_TENTH_FORWARD(observe_millennium_dos_tenth_function_byte,
    MillenniumDosTenthFunctionByteObservation,
    observe_runtime_byte(observation.instruction_address, observation.runtime_address,
        observation.value), "Tenth-function byte observation")
EON_TENTH_FORWARD(observe_millennium_dos_tenth_function_call_return,
    MillenniumDosTenthFunctionCallReturnObservation,
    observe_call_return(observation.call_address, observation.return_address),
    "Tenth-function call return")
EON_TENTH_FORWARD(observe_millennium_dos_tenth_function_zero_flag,
    MillenniumDosTenthFunctionZeroFlagObservation,
    observe_zero_flag(observation.branch_address, observation.set),
    "Tenth-function zero flag")
EON_TENTH_FORWARD(observe_millennium_dos_tenth_function_bl,
    MillenniumDosTenthFunctionBlObservation,
    observe_bl(observation.shift_address, observation.value),
    "Tenth-function BL observation")
#undef EON_TENTH_FORWARD

std::optional<MillenniumDosTenthFunctionCheckpoint>
ReleaseRuntimeCoordinator::millennium_dos_tenth_function_checkpoint() const {
    if (!session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::millennium_dos_tenth_function
        || !millennium_dos_tenth_function_) return std::nullopt;
    const auto& session = *millennium_dos_tenth_function_;
    return MillenniumDosTenthFunctionCheckpoint{session.state(), session.boundary(),
        session.limit_loop_count(), session.wait_loop_count(), session.runtime_effects()};
}

MillenniumDosSeventhFunctionObservationResult
ReleaseRuntimeCoordinator::observe_millennium_dos_seventh_function_dispatch(
    const MillenniumDosSeventhFunctionDispatchObservation observation) {
    MillenniumDosSeventhFunctionObservationResult result;
    if (!active_ || !session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::millennium_dos_post_overlay_loop
        || !millennium_dos_post_overlay_loop_ || !millennium_dos_native_process_) {
        result.error = "Seventh-function dispatch requires the active post-overlay loop";
        return result;
    }
    const auto dispatch = millennium_dos_native_process_->admit_function_dispatch(
        *millennium_dos_post_overlay_loop_, {observation.scaled_call_address,
            observation.dispatcher_address, observation.function_key_index,
            observation.handler_address});
    if (observation.function_key_index != 6 || observation.handler_address != 0x7521
        || !dispatch.accepted) {
        result.error = "Seventh-function handler observation is detached from scaled dispatch index 6";
        return result;
    }
    try {
        millennium_dos_seventh_function_.emplace(
            millennium_dos_native_process_->make_seventh_function_session());
        session_snapshot_ = make_runtime_session_snapshot(
            *active_, RuntimeSessionKind::millennium_dos_seventh_function);
        result.accepted = true;
    } catch (const std::exception& exception) {
        result.error = std::string("Seventh-function dispatch rejected: ") + exception.what();
    }
    return result;
}

#define EON_SEVENTH_FORWARD(method_name, observation_type, call_expression, label) \
MillenniumDosSeventhFunctionObservationResult ReleaseRuntimeCoordinator::method_name( \
    const observation_type observation) { \
    MillenniumDosSeventhFunctionObservationResult result; \
    if (!session_snapshot_ \
        || session_snapshot_->kind != RuntimeSessionKind::millennium_dos_seventh_function \
        || !millennium_dos_seventh_function_) { \
        result.error = label " requires the active seventh-function session"; \
        return result; \
    } \
    try { \
        millennium_dos_seventh_function_->call_expression; \
        result.accepted = true; \
    } catch (const std::exception& exception) { \
        result.error = std::string(label " rejected: ") + exception.what(); \
    } \
    return result; \
}
EON_SEVENTH_FORWARD(observe_millennium_dos_seventh_function_word,
    MillenniumDosSeventhFunctionWordObservation,
    observe_runtime_word(observation.instruction_address, observation.runtime_address,
        observation.value), "Seventh-function word observation")
EON_SEVENTH_FORWARD(observe_millennium_dos_seventh_function_byte,
    MillenniumDosSeventhFunctionByteObservation,
    observe_runtime_byte(observation.instruction_address, observation.runtime_address,
        observation.value), "Seventh-function byte observation")
EON_SEVENTH_FORWARD(observe_millennium_dos_seventh_function_call_return,
    MillenniumDosSeventhFunctionCallReturnObservation,
    observe_call_return(observation.call_address, observation.return_address),
    "Seventh-function call return")
EON_SEVENTH_FORWARD(observe_millennium_dos_seventh_function_returned_bx,
    MillenniumDosSeventhFunctionReturnedBxObservation,
    observe_returned_bx(observation.store_address, observation.value),
    "Seventh-function returned BX")
#undef EON_SEVENTH_FORWARD

std::optional<MillenniumDosSeventhFunctionCheckpoint>
ReleaseRuntimeCoordinator::millennium_dos_seventh_function_checkpoint() const {
    if (!session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::millennium_dos_seventh_function
        || !millennium_dos_seventh_function_) return std::nullopt;
    const auto& session = *millennium_dos_seventh_function_;
    return MillenniumDosSeventhFunctionCheckpoint{session.boundary(), session.returned(),
        session.returned_by_guard(), session.runtime_effects()};
}

MillenniumDosSharedHelperObservationResult ReleaseRuntimeCoordinator::observe_millennium_dos_shared_helper_entry(const MillenniumDosSharedHelperEntryObservation o){MillenniumDosSharedHelperObservationResult r;if(!session_snapshot_||(session_snapshot_->kind!=RuntimeSessionKind::millennium_dos_seventh_function&&session_snapshot_->kind!=RuntimeSessionKind::millennium_dos_post_overlay_loop)||!millennium_dos_seventh_function_||!millennium_dos_native_process_||millennium_dos_shared_helper_){r.error="Shared helper entry requires one active F7 call boundary";return r;}const auto b=millennium_dos_seventh_function_->boundary();if(o.sequence==0||o.call_instruction!=0x7537||o.target_address!=0x0666||o.caller_ax!=0x012a||b.kind!=MillenniumDosSeventhFunctionBoundaryKind::call_return||b.instruction_address!=o.call_instruction||b.call_target!=o.target_address||b.known_ax!=o.caller_ax){r.error="Shared helper entry does not match the exact F7 call";return r;}try{millennium_dos_shared_helper_.emplace(millennium_dos_native_process_->make_shared_helper_session(o.caller_ax));millennium_dos_shared_helper_entry_=o;r.accepted=true;}catch(const std::exception&e){r.error=e.what();}return r;}
MillenniumDosSharedHelperObservationResult ReleaseRuntimeCoordinator::observe_millennium_dos_special_action_helper_entry(const MillenniumDosSpecialActionHelperEntryObservation o){MillenniumDosSharedHelperObservationResult r;if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_dos_post_overlay_loop||!millennium_dos_post_overlay_loop_||!millennium_dos_native_process_||millennium_dos_shared_helper_){r.error="Special-action helper requires its active dispatch boundary";return r;}const auto b=millennium_dos_post_overlay_loop_->boundary();if(o.sequence==0||o.dispatch_call!=0xd40e||o.dispatch_target!=0x11a4||o.runtime_address!=0x07f9||o.helper_call!=0x11b7||o.helper_target!=0x0666||b.kind!=MillenniumDosPostOverlayLoopBoundaryKind::dispatch_call||b.instruction_address!=o.dispatch_call||b.call_target!=o.dispatch_target){r.error="Special-action helper entry does not match exact dispatch";return r;}try{auto game=millennium_dos_native_process_->make_game_session();const auto action=game.observe_action({0x0f05,0x0b});const auto prefix=game.observe_first_special_action({o.runtime_address,o.runtime_value});if(prefix.selected_ax_value!=o.caller_ax)throw std::runtime_error("Explicit AX differs from prefix");const auto helper_prefix=game.observe_first_special_action_shared_helper_prefix();(void)action;(void)helper_prefix;millennium_dos_shared_helper_.emplace(millennium_dos_native_process_->make_shared_helper_session(o.caller_ax));millennium_dos_shared_helper_entry_=MillenniumDosSharedHelperEntryObservation{o.helper_call,o.helper_target,o.caller_ax,o.sequence};millennium_dos_special_action_=std::move(game);r.accepted=true;}catch(const std::exception&e){r.error=e.what();}return r;}
#define EON_SHARED_HELPER_FORWARD(name,type,body) MillenniumDosSharedHelperObservationResult ReleaseRuntimeCoordinator::name(const type o){MillenniumDosSharedHelperObservationResult r;if(!session_snapshot_||(session_snapshot_->kind!=RuntimeSessionKind::millennium_dos_seventh_function&&session_snapshot_->kind!=RuntimeSessionKind::millennium_dos_post_overlay_loop)||!millennium_dos_shared_helper_||millennium_dos_shared_helper_return_){r.error="No active shared helper";return r;}try{millennium_dos_shared_helper_->body;r.accepted=true;}catch(const std::exception&e){r.error=e.what();}return r;}
EON_SHARED_HELPER_FORWARD(observe_millennium_dos_shared_helper_word,MillenniumDosSharedHelperWordObservation,observe_runtime_word(o.instruction_address,o.address,o.value))
EON_SHARED_HELPER_FORWARD(observe_millennium_dos_shared_helper_far_word,MillenniumDosSharedHelperFarWordObservation,observe_far_word(o.instruction_address,o.segment,o.offset,o.value))
EON_SHARED_HELPER_FORWARD(observe_millennium_dos_shared_helper_call_return,MillenniumDosSharedHelperCallReturnObservation,observe_call_return(o.call_address,o.return_address))
MillenniumDosSharedHelperObservationResult ReleaseRuntimeCoordinator::observe_millennium_dos_shared_helper_external_return(const MillenniumDosSharedHelperExternalReturnObservation o){MillenniumDosSharedHelperObservationResult r;if(!session_snapshot_||!millennium_dos_shared_helper_||!millennium_dos_shared_helper_entry_||millennium_dos_shared_helper_return_||millennium_dos_shared_helper_->state()!=MillenniumDosSharedHelperState::returned||o.sequence<=millennium_dos_shared_helper_entry_->sequence||o.return_instruction!=0x0681){r.error="Shared helper return does not match entered call";return r;}const bool special=millennium_dos_shared_helper_entry_->call_instruction==0x11b7;const auto destination=std::uint16_t(special?0x11ba:0x753a);if(o.returned_to!=destination){r.error="Shared helper return destination is not exact";return r;}try{if(!special){if(!millennium_dos_seventh_function_)throw std::runtime_error("Missing F7 parent");millennium_dos_seventh_function_->observe_call_return(0x7537,0x753a);}millennium_dos_shared_helper_return_=o;r.accepted=true;}catch(const std::exception&e){r.error=e.what();}return r;}
MillenniumDosSharedHelperObservationResult ReleaseRuntimeCoordinator::observe_millennium_dos_special_action_external_return(const MillenniumDosSharedHelperExternalReturnObservation o){MillenniumDosSharedHelperObservationResult r;if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_dos_post_overlay_loop||!millennium_dos_post_overlay_loop_||!millennium_dos_special_action_||!millennium_dos_shared_helper_return_||millennium_dos_special_action_return_||o.sequence<=millennium_dos_shared_helper_return_->sequence||o.return_instruction!=0x11c1||o.returned_to!=0xd411){r.error="Special-action return does not match exact parent RET";return r;}try{millennium_dos_post_overlay_loop_->observe_dispatch_return(0xd40e,0xd411);millennium_dos_special_action_return_=o;r.accepted=true;}catch(const std::exception&e){r.error=e.what();}return r;}

MillenniumDosGxAdapterObservationResult ReleaseRuntimeCoordinator::observe_millennium_dos_second_special_action_adapter_entry(const MillenniumDosGxAdapterEntryObservation o){MillenniumDosGxAdapterObservationResult r;if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_dos_post_overlay_loop||!millennium_dos_post_overlay_loop_||!millennium_dos_native_process_||millennium_dos_gx_adapter_){r.error="GX adapter requires active post-overlay dispatch";return r;}const auto b=millennium_dos_post_overlay_loop_->boundary();if(o.sequence==0||o.dispatch_call!=0xd3f4||o.dispatch_target!=0xd570||o.runtime_address!=0xda3a||o.runtime_value!=0||o.helper_call!=0xd573||o.helper_target!=0x6c52||o.caller_ax!=0x000d||o.code_segment==0||b.kind!=MillenniumDosPostOverlayLoopBoundaryKind::dispatch_call||b.instruction_address!=o.dispatch_call||b.call_target!=o.dispatch_target){r.error="GX adapter entry does not match exact action-$0c route";return r;}try{auto game=millennium_dos_native_process_->make_game_session();static_cast<void>(game.observe_action({0x0f05,0x0c}));const auto prefix=game.observe_second_special_action({o.runtime_address,o.runtime_value});if(prefix.selected_ax_value!=o.caller_ax||prefix.helper_call_address!=o.helper_call||prefix.helper_address!=o.helper_target)throw std::runtime_error("GX adapter entry differs from verified prefix");millennium_dos_gx_adapter_.emplace(millennium_dos_native_process_->make_gx_overlay_adapter_session(o.caller_ax,0xd576,o.code_segment));millennium_dos_gx_adapter_entry_=o;r.accepted=true;}catch(const std::exception&e){r.error=e.what();}return r;}
MillenniumDosGxAdapterObservationResult ReleaseRuntimeCoordinator::observe_millennium_dos_gx_adapter_segment(const MillenniumDosGxAdapterWordObservation o){MillenniumDosGxAdapterObservationResult r;if(!millennium_dos_gx_adapter_||!millennium_dos_gx_adapter_entry_||millennium_dos_gx_adapter_segment_||o.sequence<=millennium_dos_gx_adapter_entry_->sequence){r.error="No active GX adapter segment boundary";return r;}try{millennium_dos_gx_adapter_->observe_segment(o.instruction_address,o.runtime_address,o.value);millennium_dos_gx_adapter_segment_=o;r.accepted=true;}catch(const std::exception&e){r.error=e.what();}return r;}
MillenniumDosGxAdapterObservationResult ReleaseRuntimeCoordinator::observe_millennium_dos_gx_adapter_transfer(const MillenniumDosGxAdapterTransferObservation o){MillenniumDosGxAdapterObservationResult r;if(!millennium_dos_gx_adapter_||!millennium_dos_gx_adapter_segment_||millennium_dos_gx_adapter_transfer_||o.sequence<=millennium_dos_gx_adapter_segment_->sequence){r.error="No active GX adapter transfer boundary";return r;}try{millennium_dos_gx_adapter_->observe_far_transfer(o.instruction_address,o.segment,o.offset);millennium_dos_gx_adapter_transfer_=o;r.accepted=true;}catch(const std::exception&e){r.error=e.what();}return r;}
MillenniumDosGxAdapterObservationResult ReleaseRuntimeCoordinator::observe_millennium_dos_gx_adapter_overlay_return(const MillenniumDosGxAdapterReturnObservation o){MillenniumDosGxAdapterObservationResult r;if(!millennium_dos_gx_adapter_||!millennium_dos_gx_adapter_transfer_||millennium_dos_gx_overlay_return_||o.sequence<=millennium_dos_gx_adapter_transfer_->sequence){r.error="No active GX overlay return boundary";return r;}try{millennium_dos_gx_adapter_->observe_overlay_return(o.instruction_address,o.segment,o.offset);millennium_dos_gx_overlay_return_=o;r.accepted=true;}catch(const std::exception&e){r.error=e.what();}return r;}
MillenniumDosGxAdapterObservationResult ReleaseRuntimeCoordinator::observe_millennium_dos_gx_adapter_return(const MillenniumDosGxAdapterReturnObservation o){MillenniumDosGxAdapterObservationResult r;if(!millennium_dos_gx_adapter_||!millennium_dos_gx_overlay_return_||millennium_dos_gx_adapter_return_||o.sequence<=millennium_dos_gx_overlay_return_->sequence){r.error="No active GX adapter caller-return boundary";return r;}try{millennium_dos_gx_adapter_->observe_caller_return(o.instruction_address,o.segment,o.offset);millennium_dos_gx_adapter_return_=o;r.accepted=true;}catch(const std::exception&e){r.error=e.what();}return r;}
MillenniumDosGxAdapterObservationResult ReleaseRuntimeCoordinator::observe_millennium_dos_second_special_action_return(const MillenniumDosGxAdapterReturnObservation o){MillenniumDosGxAdapterObservationResult r;if(!millennium_dos_post_overlay_loop_||!millennium_dos_gx_adapter_||millennium_dos_gx_adapter_->state()!=MillenniumDosGxOverlayAdapterState::returned||!millennium_dos_gx_adapter_entry_||!millennium_dos_gx_adapter_return_||millennium_dos_second_special_action_return_||o.sequence<=millennium_dos_gx_adapter_return_->sequence||o.instruction_address!=0xd576||o.segment!=millennium_dos_gx_adapter_entry_->code_segment||o.offset!=0xd3f7){r.error="Second special-action return does not match exact parent RET";return r;}try{millennium_dos_post_overlay_loop_->observe_dispatch_return(0xd3f4,0xd3f7);millennium_dos_second_special_action_return_=o;r.accepted=true;}catch(const std::exception&e){r.error=e.what();}return r;}
std::optional<MillenniumDosGxAdapterCheckpoint> ReleaseRuntimeCoordinator::millennium_dos_gx_adapter_checkpoint()const{if(!millennium_dos_gx_adapter_||!millennium_dos_gx_adapter_entry_||!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_dos_post_overlay_loop)return std::nullopt;return MillenniumDosGxAdapterCheckpoint{millennium_dos_gx_adapter_->state(),millennium_dos_gx_adapter_->boundary(),*millennium_dos_gx_adapter_entry_,millennium_dos_gx_adapter_segment_,millennium_dos_gx_adapter_transfer_,millennium_dos_gx_overlay_return_,millennium_dos_gx_adapter_return_,millennium_dos_second_special_action_return_};}
#undef EON_SHARED_HELPER_FORWARD
std::optional<MillenniumDosSharedHelperCheckpoint>ReleaseRuntimeCoordinator::millennium_dos_shared_helper_checkpoint()const{if(!session_snapshot_||(session_snapshot_->kind!=RuntimeSessionKind::millennium_dos_seventh_function&&session_snapshot_->kind!=RuntimeSessionKind::millennium_dos_post_overlay_loop)||!millennium_dos_shared_helper_||!millennium_dos_shared_helper_entry_)return std::nullopt;const auto&s=*millennium_dos_shared_helper_;return MillenniumDosSharedHelperCheckpoint{s.state(),s.boundary(),s.effects(),s.selected_offset(),*millennium_dos_shared_helper_entry_,millennium_dos_shared_helper_return_,millennium_dos_special_action_return_};}

MillenniumDosSixthFunctionObservationResult
ReleaseRuntimeCoordinator::observe_millennium_dos_sixth_function_dispatch(
    const MillenniumDosSixthFunctionDispatchObservation observation) {
    MillenniumDosSixthFunctionObservationResult result;
    if (!active_ || !session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::millennium_dos_post_overlay_loop
        || !millennium_dos_post_overlay_loop_ || !millennium_dos_native_process_) {
        result.error = "Sixth-function dispatch requires the active post-overlay loop";
        return result;
    }
    const auto dispatch = millennium_dos_native_process_->admit_function_dispatch(
        *millennium_dos_post_overlay_loop_, {observation.scaled_call_address,
            observation.dispatcher_address, observation.function_key_index,
            observation.handler_address});
    if (observation.function_key_index != 5 || observation.handler_address != 0x7415
        || !dispatch.accepted) {
        result.error = "Sixth-function handler observation is detached from scaled dispatch index 5";
        return result;
    }
    try {
        millennium_dos_sixth_function_.emplace(
            millennium_dos_native_process_->make_sixth_function_session());
        session_snapshot_ = make_runtime_session_snapshot(
            *active_, RuntimeSessionKind::millennium_dos_sixth_function);
        result.accepted = true;
    } catch (const std::exception& exception) {
        result.error = std::string("Sixth-function dispatch rejected: ") + exception.what();
    }
    return result;
}

#define EON_SIXTH_FORWARD(method_name, observation_type, call_expression, label) \
MillenniumDosSixthFunctionObservationResult ReleaseRuntimeCoordinator::method_name( \
    const observation_type observation) { \
    MillenniumDosSixthFunctionObservationResult result; \
    if (!session_snapshot_ \
        || session_snapshot_->kind != RuntimeSessionKind::millennium_dos_sixth_function \
        || !millennium_dos_sixth_function_) { \
        result.error = label " requires the active sixth-function session"; \
        return result; \
    } \
    try { \
        millennium_dos_sixth_function_->call_expression; \
        result.accepted = true; \
    } catch (const std::exception& exception) { \
        result.error = std::string(label " rejected: ") + exception.what(); \
    } \
    return result; \
}
EON_SIXTH_FORWARD(observe_millennium_dos_sixth_function_word,
    MillenniumDosSixthFunctionWordObservation,
    observe_runtime_word(observation.instruction_address, observation.runtime_address,
        observation.value), "Sixth-function word observation")
EON_SIXTH_FORWARD(observe_millennium_dos_sixth_function_byte,
    MillenniumDosSixthFunctionByteObservation,
    observe_runtime_byte(observation.instruction_address, observation.runtime_address,
        observation.value), "Sixth-function byte observation")
EON_SIXTH_FORWARD(observe_millennium_dos_sixth_function_call_return,
    MillenniumDosSixthFunctionCallReturnObservation,
    observe_call_return(observation.call_address, observation.return_address),
    "Sixth-function call return")
EON_SIXTH_FORWARD(observe_millennium_dos_sixth_function_bl,
    MillenniumDosSixthFunctionBlObservation,
    observe_bl(observation.shift_address, observation.value),
    "Sixth-function BL observation")
EON_SIXTH_FORWARD(observe_millennium_dos_sixth_function_al,
    MillenniumDosSixthFunctionAlObservation,
    observe_al(observation.instruction_address, observation.value),
    "Sixth-function AL observation")
#undef EON_SIXTH_FORWARD

MillenniumDosSixthFunctionObservationResult
ReleaseRuntimeCoordinator::begin_millennium_dos_sixth_function_restoration() {
    MillenniumDosSixthFunctionObservationResult result;
    if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_dos_sixth_function
        ||!millennium_dos_sixth_function_){result.error="Sixth-function restoration requires the active session";return result;}
    try{millennium_dos_sixth_function_->begin_restoration();result.accepted=true;}
    catch(const std::exception& exception){result.error=std::string("Sixth-function restoration rejected: ")+exception.what();}
    return result;
}

MillenniumDosSixthFunctionObservationResult
ReleaseRuntimeCoordinator::begin_millennium_dos_sixth_function_caller_helper_prefix() {
    MillenniumDosSixthFunctionObservationResult result;
    if (!session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::millennium_dos_sixth_function
        || !millennium_dos_sixth_function_) {
        result.error = "F6 caller-helper prefix requires the active session";
        return result;
    }
    try {
        millennium_dos_sixth_function_->begin_restoration_caller_helper_prefix();
        result.accepted = true;
    } catch (const std::exception& exception) {
        result.error = std::string("F6 caller-helper prefix rejected: ") + exception.what();
    }
    return result;
}

std::optional<MillenniumDosSixthFunctionCheckpoint>
ReleaseRuntimeCoordinator::millennium_dos_sixth_function_checkpoint() const {
    if (!session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::millennium_dos_sixth_function
        || !millennium_dos_sixth_function_) return std::nullopt;
    const auto& session = *millennium_dos_sixth_function_;
    return MillenniumDosSixthFunctionCheckpoint{session.state(), session.boundary(),
        session.effects(), session.shifted_bl_values(),
        session.caller_helper_far_clear_effect(), session.caller_helper_saved_byte(),
        session.caller_helper_state_clear_effect(), session.caller_helper_bulk_effects()};
}

MillenniumDosEighthFunctionObservationResult
ReleaseRuntimeCoordinator::observe_millennium_dos_eighth_function_dispatch(
    const MillenniumDosEighthFunctionDispatchObservation observation) {
    MillenniumDosEighthFunctionObservationResult result;
    if (!active_ || !session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::millennium_dos_post_overlay_loop
        || !millennium_dos_post_overlay_loop_ || !millennium_dos_native_process_) {
        result.error = "Eighth-function dispatch requires the active post-overlay loop";
        return result;
    }
    const auto dispatch = millennium_dos_native_process_->admit_function_dispatch(
        *millennium_dos_post_overlay_loop_, {observation.scaled_call_address,
            observation.dispatcher_address, observation.function_key_index,
            observation.handler_address});
    if (observation.function_key_index != 7 || observation.handler_address != 0x7306
        || !dispatch.accepted) {
        result.error = "Eighth-function handler observation is detached from scaled dispatch index 7";
        return result;
    }
    try {
        millennium_dos_eighth_function_.emplace(
            millennium_dos_native_process_->make_eighth_function_session());
        session_snapshot_ = make_runtime_session_snapshot(
            *active_, RuntimeSessionKind::millennium_dos_eighth_function);
        result.accepted = true;
    } catch (const std::exception& exception) {
        result.error = std::string("Eighth-function dispatch rejected: ") + exception.what();
    }
    return result;
}

#define EON_EIGHTH_FORWARD(method_name, observation_type, expression, label) \
MillenniumDosEighthFunctionObservationResult ReleaseRuntimeCoordinator::method_name( \
    const observation_type observation) { \
    MillenniumDosEighthFunctionObservationResult result; \
    if (!session_snapshot_ \
        || session_snapshot_->kind != RuntimeSessionKind::millennium_dos_eighth_function \
        || !millennium_dos_eighth_function_) { \
        result.error = label " requires the active eighth-function session"; \
        return result; \
    } \
    try { millennium_dos_eighth_function_->expression; result.accepted = true; } \
    catch (const std::exception& exception) { \
        result.error = std::string(label " rejected: ") + exception.what(); \
    } \
    return result; \
}
EON_EIGHTH_FORWARD(observe_millennium_dos_eighth_function_call_return,
    MillenniumDosEighthFunctionCallReturnObservation,
    observe_call_return(observation.call_address, observation.return_address),
    "Eighth-function call return")
EON_EIGHTH_FORWARD(observe_millennium_dos_eighth_function_bl,
    MillenniumDosEighthFunctionBlObservation,
    observe_bl(observation.shift_address, observation.value),
    "Eighth-function BL observation")
#undef EON_EIGHTH_FORWARD

std::optional<MillenniumDosEighthFunctionCheckpoint>
ReleaseRuntimeCoordinator::millennium_dos_eighth_function_checkpoint() const {
    if (!session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::millennium_dos_eighth_function
        || !millennium_dos_eighth_function_) return std::nullopt;
    const auto& session = *millennium_dos_eighth_function_;
    return MillenniumDosEighthFunctionCheckpoint{session.state(), session.boundary(),
        session.effects(), session.shifted_bl_values()};
}

MillenniumDosNinthFunctionObservationResult ReleaseRuntimeCoordinator::observe_millennium_dos_ninth_function_dispatch(const MillenniumDosNinthFunctionDispatchObservation o) {
    MillenniumDosNinthFunctionObservationResult r;
    if(!active_||!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_dos_post_overlay_loop||!millennium_dos_post_overlay_loop_||!millennium_dos_native_process_) { r.error="Ninth-function dispatch requires the active post-overlay loop"; return r; }
    const auto b=millennium_dos_post_overlay_loop_->boundary();
    if(millennium_dos_post_overlay_loop_->state()!=MillenniumDosPostOverlayLoopState::dispatch_call_boundary||b.kind!=MillenniumDosPostOverlayLoopBoundaryKind::dispatch_call||b.instruction_address!=0xd40a||b.call_target!=std::optional<std::uint16_t>{0x76f1}||millennium_dos_post_overlay_loop_->function_key_index()!=std::optional<std::size_t>{8}||o.scaled_call_address!=b.instruction_address||o.dispatcher_address!=*b.call_target||o.function_key_index!=8||o.handler_address!=0x7339) { r.error="Ninth-function handler observation is detached from scaled dispatch index 8"; return r; }
    try { millennium_dos_ninth_function_.emplace(millennium_dos_native_process_->make_ninth_function_session()); session_snapshot_=make_runtime_session_snapshot(*active_,RuntimeSessionKind::millennium_dos_ninth_function); r.accepted=true; } catch(const std::exception& e) { r.error=std::string("Ninth-function dispatch rejected: ")+e.what(); } return r;
}
#define EON_NINTH_FORWARD(name,type,expr,label) MillenniumDosNinthFunctionObservationResult ReleaseRuntimeCoordinator::name(const type o) { MillenniumDosNinthFunctionObservationResult r; if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_dos_ninth_function||!millennium_dos_ninth_function_) { r.error=label " requires the active ninth-function session"; return r; } try { millennium_dos_ninth_function_->expr; r.accepted=true; } catch(const std::exception& e) { r.error=std::string(label " rejected: ")+e.what(); } return r; }
EON_NINTH_FORWARD(observe_millennium_dos_ninth_function_word,MillenniumDosNinthFunctionWordObservation,observe_runtime_word(o.instruction_address,o.runtime_address,o.value),"Ninth-function word observation")
EON_NINTH_FORWARD(observe_millennium_dos_ninth_function_byte,MillenniumDosNinthFunctionByteObservation,observe_runtime_byte(o.instruction_address,o.runtime_address,o.value),"Ninth-function byte observation")
EON_NINTH_FORWARD(observe_millennium_dos_ninth_function_call_return,MillenniumDosNinthFunctionCallReturnObservation,observe_call_return(o.call_address,o.return_address),"Ninth-function call return")
#undef EON_NINTH_FORWARD
std::optional<MillenniumDosNinthFunctionCheckpoint> ReleaseRuntimeCoordinator::millennium_dos_ninth_function_checkpoint() const { if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_dos_ninth_function||!millennium_dos_ninth_function_) return std::nullopt; const auto& s=*millennium_dos_ninth_function_; return MillenniumDosNinthFunctionCheckpoint{s.state(),s.boundary(),s.loop_count(),s.effects()}; }
MillenniumDosNinthHandoffObservationResult ReleaseRuntimeCoordinator::observe_millennium_dos_ninth_handoff_entry(const MillenniumDosNinthHandoffEntryObservation o){MillenniumDosNinthHandoffObservationResult r;if(!active_||!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_dos_ninth_function||!millennium_dos_ninth_function_||!millennium_dos_native_process_||millennium_dos_ninth_function_->boundary().kind!=MillenniumDosNinthFunctionBoundaryKind::jump_handoff){r.error="F9 continuation requires exact active $7381 -> $73cc handoff";return r;}MillenniumDosExternalTransferAdmission transfer(MillenniumDosExternalTransferKind::f9_short_return);if(!transfer.observe_entry({o.sequence,o.instruction_address,o.target_address}).accepted){r.error="F9 continuation entry rejected by external-transfer contract";return r;}try{millennium_dos_ninth_handoff_.emplace(millennium_dos_native_process_->make_ninth_function_handoff_session());session_snapshot_=make_runtime_session_snapshot(*active_,RuntimeSessionKind::millennium_dos_ninth_function_handoff);r.accepted=true;}catch(const std::exception&e){r.error=e.what();}return r;}
#define EON_F9_HANDOFF(name,type,body) MillenniumDosNinthHandoffObservationResult ReleaseRuntimeCoordinator::name(const type o){MillenniumDosNinthHandoffObservationResult r;if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_dos_ninth_function_handoff||!millennium_dos_ninth_handoff_){r.error="No active F9 handoff session";return r;}try{millennium_dos_ninth_handoff_->body;r.accepted=true;}catch(const std::exception&e){r.error=e.what();}return r;}
EON_F9_HANDOFF(observe_millennium_dos_ninth_handoff_byte,MillenniumDosNinthHandoffByteObservation,observe_runtime_byte(o.instruction_address,o.runtime_address,o.value)) EON_F9_HANDOFF(observe_millennium_dos_ninth_handoff_word,MillenniumDosNinthHandoffWordObservation,observe_runtime_word(o.instruction_address,o.runtime_address,o.value)) EON_F9_HANDOFF(observe_millennium_dos_ninth_handoff_call_return,MillenniumDosNinthHandoffCallReturnObservation,observe_call_return(o.call_address,o.return_address)) EON_F9_HANDOFF(observe_millennium_dos_ninth_handoff_zero_flag,MillenniumDosNinthHandoffZeroFlagObservation,observe_zero_flag(o.instruction_address,o.set)) EON_F9_HANDOFF(observe_millennium_dos_ninth_handoff_bl,MillenniumDosNinthHandoffBlObservation,observe_bl(o.instruction_address,o.value))
#undef EON_F9_HANDOFF
std::optional<MillenniumDosNinthHandoffCheckpoint> ReleaseRuntimeCoordinator::millennium_dos_ninth_handoff_checkpoint()const{if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_dos_ninth_function_handoff||!millennium_dos_ninth_handoff_)return std::nullopt;const auto&s=*millennium_dos_ninth_handoff_;return MillenniumDosNinthHandoffCheckpoint{s.state(),s.boundary(),s.effects()};}
MillenniumDosFourthFunctionObservationResult ReleaseRuntimeCoordinator::observe_millennium_dos_fourth_function_dispatch(const MillenniumDosFourthFunctionDispatchObservation o){MillenniumDosFourthFunctionObservationResult r;if(!active_||!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_dos_post_overlay_loop||!millennium_dos_post_overlay_loop_||!millennium_dos_native_process_){r.error="Fourth-function dispatch requires the active post-overlay loop";return r;}auto d=millennium_dos_native_process_->admit_function_dispatch(*millennium_dos_post_overlay_loop_,{o.scaled_call_address,o.dispatcher_address,o.function_key_index,o.handler_address});if(!d.accepted||o.function_key_index!=3||o.handler_address!=0x72f9){r.error="Fourth-function observation is detached from dispatch index 3";return r;}try{millennium_dos_fourth_function_.emplace(millennium_dos_native_process_->make_fourth_function_session());session_snapshot_=make_runtime_session_snapshot(*active_,RuntimeSessionKind::millennium_dos_fourth_function);r.accepted=true;}catch(const std::exception& e){r.error=e.what();}return r;}
#define EON_FOURTH_FORWARD(name,type,expr) MillenniumDosFourthFunctionObservationResult ReleaseRuntimeCoordinator::name(const type o){MillenniumDosFourthFunctionObservationResult r;if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_dos_fourth_function||!millennium_dos_fourth_function_){r.error="Observation requires active fourth-function session";return r;}try{millennium_dos_fourth_function_->expr;r.accepted=true;}catch(const std::exception& e){r.error=e.what();}return r;}
EON_FOURTH_FORWARD(observe_millennium_dos_fourth_function_word,MillenniumDosFourthFunctionWordObservation,observe_runtime_word(o.instruction_address,o.runtime_address,o.value))
EON_FOURTH_FORWARD(observe_millennium_dos_fourth_function_call_return,MillenniumDosFourthFunctionCallReturnObservation,observe_call_return(o.call_address,o.return_address))
#undef EON_FOURTH_FORWARD
std::optional<MillenniumDosFourthFunctionCheckpoint> ReleaseRuntimeCoordinator::millennium_dos_fourth_function_checkpoint() const{if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_dos_fourth_function||!millennium_dos_fourth_function_)return std::nullopt;auto&s=*millennium_dos_fourth_function_;return MillenniumDosFourthFunctionCheckpoint{s.state(),s.boundary(),s.effects()};}
MillenniumDosFifthFunctionObservationResult ReleaseRuntimeCoordinator::observe_millennium_dos_fifth_function_dispatch(MillenniumDosFifthFunctionDispatchObservation o){MillenniumDosFifthFunctionObservationResult r;if(!active_||!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_dos_post_overlay_loop||!millennium_dos_post_overlay_loop_||!millennium_dos_native_process_){r.error="Fifth-function dispatch requires post-overlay loop";return r;}auto d=millennium_dos_native_process_->admit_function_dispatch(*millennium_dos_post_overlay_loop_,{o.scaled_call_address,o.dispatcher_address,o.function_key_index,o.handler_address});if(!d.accepted||o.function_key_index!=4||o.handler_address!=0x7597){r.error="Detached fifth-function dispatch";return r;}millennium_dos_fifth_function_.emplace(millennium_dos_native_process_->make_fifth_function_session());session_snapshot_=make_runtime_session_snapshot(*active_,RuntimeSessionKind::millennium_dos_fifth_function);r.accepted=true;return r;} MillenniumDosFifthFunctionObservationResult ReleaseRuntimeCoordinator::observe_millennium_dos_fifth_function_call_return(MillenniumDosFifthFunctionCallReturnObservation o){MillenniumDosFifthFunctionObservationResult r;if(!millennium_dos_fifth_function_||!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_dos_fifth_function){r.error="No fifth-function session";return r;}try{millennium_dos_fifth_function_->observe_call_return(o.call_address,o.return_address);r.accepted=true;}catch(const std::exception&e){r.error=e.what();}return r;} std::optional<MillenniumDosFifthFunctionCheckpoint> ReleaseRuntimeCoordinator::millennium_dos_fifth_function_checkpoint()const{if(!millennium_dos_fifth_function_||!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_dos_fifth_function)return std::nullopt;return MillenniumDosFifthFunctionCheckpoint{millennium_dos_fifth_function_->state(),millennium_dos_fifth_function_->boundary()};}

MillenniumDosThirdFunctionObservationResult
ReleaseRuntimeCoordinator::observe_millennium_dos_third_function_dispatch(
    const MillenniumDosThirdFunctionDispatchObservation observation) {
    MillenniumDosThirdFunctionObservationResult result;
    if (!active_ || !session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::millennium_dos_post_overlay_loop
        || !millennium_dos_post_overlay_loop_ || !millennium_dos_native_process_) {
        result.error = "Third-function dispatch requires the active post-overlay loop";
        return result;
    }
    const auto admission = millennium_dos_native_process_->admit_function_dispatch(
        *millennium_dos_post_overlay_loop_, {observation.scaled_call_address,
            observation.dispatcher_address, observation.function_key_index,
            observation.handler_address});
    if (!admission.accepted || observation.function_key_index != 2
        || observation.handler_address != 0x6faa) {
        result.error = "Third-function observation is detached from dispatch index 2";
        return result;
    }
    try {
        millennium_dos_third_function_.emplace(
            millennium_dos_native_process_->make_third_function_session());
        session_snapshot_ = make_runtime_session_snapshot(
            *active_, RuntimeSessionKind::millennium_dos_third_function);
        result.accepted = true;
    } catch (const std::exception& exception) { result.error = exception.what(); }
    return result;
}

#define EON_THIRD_FORWARD(name, type, expression) \
MillenniumDosThirdFunctionObservationResult ReleaseRuntimeCoordinator::name( \
    const type observation) { \
    MillenniumDosThirdFunctionObservationResult result; \
    if (!session_snapshot_ \
        || session_snapshot_->kind != RuntimeSessionKind::millennium_dos_third_function \
        || !millennium_dos_third_function_) { \
        result.error = "Observation requires active third-function session"; return result; \
    } \
    try { millennium_dos_third_function_->expression; result.accepted = true; } \
    catch (const std::exception& exception) { result.error = exception.what(); } \
    return result; \
}
EON_THIRD_FORWARD(observe_millennium_dos_third_function_word,
    MillenniumDosThirdFunctionWordObservation,
    observe_runtime_word(observation.instruction_address, observation.runtime_address,
        observation.value))
EON_THIRD_FORWARD(observe_millennium_dos_third_function_call_return,
    MillenniumDosThirdFunctionCallReturnObservation,
    observe_call_return(observation.call_address, observation.return_address))
EON_THIRD_FORWARD(observe_millennium_dos_third_function_bl,
    MillenniumDosThirdFunctionBlObservation,
    observe_bl(observation.instruction_address, observation.value))
#undef EON_THIRD_FORWARD

std::optional<MillenniumDosThirdFunctionCheckpoint>
ReleaseRuntimeCoordinator::millennium_dos_third_function_checkpoint() const {
    if (!session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::millennium_dos_third_function
        || !millennium_dos_third_function_) return std::nullopt;
    const auto& session = *millennium_dos_third_function_;
    return MillenniumDosThirdFunctionCheckpoint{
        session.state(), session.boundary(), session.effects()};
}

MillenniumDosFirstFunctionObservationResult
ReleaseRuntimeCoordinator::observe_millennium_dos_first_function_dispatch(
    const MillenniumDosFirstFunctionDispatchObservation observation) {
    MillenniumDosFirstFunctionObservationResult result;
    if (!active_ || !session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::millennium_dos_post_overlay_loop
        || !millennium_dos_post_overlay_loop_ || !millennium_dos_native_process_) {
        result.error = "First-function dispatch requires the active post-overlay loop";
        return result;
    }
    const auto admission = millennium_dos_native_process_->admit_function_dispatch(
        *millennium_dos_post_overlay_loop_, {observation.scaled_call_address,
            observation.dispatcher_address, observation.function_key_index,
            observation.handler_address});
    if (!admission.accepted || observation.function_key_index != 0
        || observation.handler_address != 0x6f9a) {
        result.error = "First-function observation is detached from dispatch index 0";
        return result;
    }
    try {
        millennium_dos_first_function_.emplace(
            millennium_dos_native_process_->make_first_function_session());
        session_snapshot_ = make_runtime_session_snapshot(
            *active_, RuntimeSessionKind::millennium_dos_first_function);
        result.accepted = true;
    } catch (const std::exception& exception) { result.error = exception.what(); }
    return result;
}

MillenniumDosFirstFunctionObservationResult
ReleaseRuntimeCoordinator::observe_millennium_dos_first_function_call_return(
    const MillenniumDosFirstFunctionCallReturnObservation observation) {
    MillenniumDosFirstFunctionObservationResult result;
    if (!session_snapshot_ || session_snapshot_->kind != RuntimeSessionKind::millennium_dos_first_function
        || !millennium_dos_first_function_) { result.error = "No active first-function session"; return result; }
    try { millennium_dos_first_function_->observe_call_return(
        observation.call_address, observation.return_address); result.accepted = true; }
    catch (const std::exception& exception) { result.error = exception.what(); }
    return result;
}

MillenniumDosFirstFunctionObservationResult
ReleaseRuntimeCoordinator::observe_millennium_dos_first_function_bl(
    const MillenniumDosFirstFunctionBlObservation observation) {
    MillenniumDosFirstFunctionObservationResult result;
    if (!session_snapshot_ || session_snapshot_->kind != RuntimeSessionKind::millennium_dos_first_function
        || !millennium_dos_first_function_) { result.error = "No active first-function session"; return result; }
    try { millennium_dos_first_function_->observe_bl(
        observation.instruction_address, observation.value); result.accepted = true; }
    catch (const std::exception& exception) { result.error = exception.what(); }
    return result;
}

std::optional<MillenniumDosFirstFunctionCheckpoint>
ReleaseRuntimeCoordinator::millennium_dos_first_function_checkpoint() const {
    if (!session_snapshot_ || session_snapshot_->kind != RuntimeSessionKind::millennium_dos_first_function
        || !millennium_dos_first_function_) return std::nullopt;
    const auto& session = *millennium_dos_first_function_;
    return MillenniumDosFirstFunctionCheckpoint{session.state(), session.boundary(), session.effects()};
}

MillenniumDosSecondFunctionObservationResult ReleaseRuntimeCoordinator::observe_millennium_dos_second_function_dispatch(const MillenniumDosSecondFunctionDispatchObservation o){MillenniumDosSecondFunctionObservationResult r;if(!active_||!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_dos_post_overlay_loop||!millennium_dos_post_overlay_loop_||!millennium_dos_native_process_){r.error="Second-function dispatch requires the active post-overlay loop";return r;}const auto a=millennium_dos_native_process_->admit_function_dispatch(*millennium_dos_post_overlay_loop_,{o.scaled_call_address,o.dispatcher_address,o.function_key_index,o.handler_address});if(!a.accepted||o.function_key_index!=1||o.handler_address!=0x71ca){r.error="Second-function observation is detached from dispatch index 1";return r;}try{millennium_dos_second_function_.emplace(millennium_dos_native_process_->make_second_function_session());session_snapshot_=make_runtime_session_snapshot(*active_,RuntimeSessionKind::millennium_dos_second_function);r.accepted=true;}catch(const std::exception& e){r.error=e.what();}return r;}
#define EON_SECOND_FORWARD(name,type,body) MillenniumDosSecondFunctionObservationResult ReleaseRuntimeCoordinator::name(const type o){MillenniumDosSecondFunctionObservationResult r;if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_dos_second_function||!millennium_dos_second_function_){r.error="No active second-function session";return r;}try{millennium_dos_second_function_->body;r.accepted=true;}catch(const std::exception& e){r.error=e.what();}return r;}
EON_SECOND_FORWARD(observe_millennium_dos_second_function_runtime_byte,MillenniumDosSecondFunctionRuntimeByteObservation,observe_runtime_byte(o.instruction_address,o.runtime_address,o.value))
EON_SECOND_FORWARD(observe_millennium_dos_second_function_call_return,MillenniumDosSecondFunctionCallReturnObservation,observe_call_return(o.call_address,o.return_address))
EON_SECOND_FORWARD(observe_millennium_dos_second_function_bl,MillenniumDosSecondFunctionBlObservation,observe_bl(o.instruction_address,o.value))
#undef EON_SECOND_FORWARD
std::optional<MillenniumDosSecondFunctionCheckpoint> ReleaseRuntimeCoordinator::millennium_dos_second_function_checkpoint()const{if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_dos_second_function||!millennium_dos_second_function_)return std::nullopt;const auto& s=*millennium_dos_second_function_;return MillenniumDosSecondFunctionCheckpoint{s.state(),s.boundary(),s.effects()};}
MillenniumDosSecondFunctionCallbackObservationResult ReleaseRuntimeCoordinator::observe_millennium_dos_second_function_callback_entry(const MillenniumDosSecondFunctionCallbackEntryObservation o){MillenniumDosSecondFunctionCallbackObservationResult r;if(!active_||!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_dos_post_overlay_loop||!millennium_dos_native_process_||!millennium_dos_handler_completion_||millennium_dos_handler_completion_->function_key_index!=1||millennium_dos_handler_completion_->handler_address!=0x71ca||millennium_dos_handler_completion_->terminal_instruction_address!=0x7220||millennium_dos_handler_completion_->return_address!=0xd40d||o.entry_address!=0x7221){r.error="F2 callback entry requires exact prior F2 completion and observed $7221 entry";return r;}try{millennium_dos_second_function_callback_.emplace(millennium_dos_native_process_->make_second_function_callback_session());session_snapshot_=make_runtime_session_snapshot(*active_,RuntimeSessionKind::millennium_dos_second_function_callback);r.accepted=true;}catch(const std::exception&e){r.error=e.what();}return r;}
#define EON_F2_CALLBACK_FORWARD(name,type,body) MillenniumDosSecondFunctionCallbackObservationResult ReleaseRuntimeCoordinator::name(const type o){MillenniumDosSecondFunctionCallbackObservationResult r;if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_dos_second_function_callback||!millennium_dos_second_function_callback_){r.error="No active F2 callback session";return r;}try{millennium_dos_second_function_callback_->body;r.accepted=true;}catch(const std::exception&e){r.error=e.what();}return r;}
EON_F2_CALLBACK_FORWARD(observe_millennium_dos_second_function_callback_runtime_byte,MillenniumDosSecondFunctionCallbackRuntimeByteObservation,observe_runtime_byte(o.instruction_address,o.runtime_address,o.value))
EON_F2_CALLBACK_FORWARD(observe_millennium_dos_second_function_callback_runtime_word,MillenniumDosSecondFunctionCallbackRuntimeWordObservation,observe_runtime_word(o.instruction_address,o.runtime_address,o.value))
EON_F2_CALLBACK_FORWARD(observe_millennium_dos_second_function_callback_call_return,MillenniumDosSecondFunctionCallbackCallReturnObservation,observe_call_return(o.call_address,o.return_address))
EON_F2_CALLBACK_FORWARD(observe_millennium_dos_second_function_callback_bl,MillenniumDosSecondFunctionCallbackBlObservation,observe_bl(o.instruction_address,o.value))
#undef EON_F2_CALLBACK_FORWARD
MillenniumDosSecondFunctionCallbackObservationResult ReleaseRuntimeCoordinator::observe_millennium_dos_second_function_callback_jump_entry(const MillenniumDosSecondFunctionCallbackJumpEntryObservation o){MillenniumDosSecondFunctionCallbackObservationResult r;if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_dos_second_function_callback||!millennium_dos_second_function_callback_||millennium_dos_second_function_callback_transfer_){r.error="No active unentered F2 callback transfer";return r;}const bool tail=millennium_dos_second_function_callback_->boundary().kind==MillenniumDosSecondFunctionCallbackBoundaryKind::external_jump&&millennium_dos_second_function_callback_->boundary().instruction_address==0x7253;MillenniumDosExternalTransferAdmission transfer(tail?MillenniumDosExternalTransferKind::f2_tail_active_return:MillenniumDosExternalTransferKind::f2_reset_wrap_return);const auto admitted=transfer.observe_entry({o.sequence,o.instruction_address,o.target_address});if(!admitted.accepted){r.error=admitted.error;return r;}try{if(tail)millennium_dos_bdf_service_.emplace(millennium_dos_native_process_->make_bdf_service_session());else millennium_dos_second_function_callback_->observe_external_jump_entry(o.instruction_address,o.target_address);millennium_dos_second_function_callback_transfer_=std::move(transfer);r.accepted=true;}catch(const std::exception&e){r.error=e.what();}return r;}
MillenniumDosSecondFunctionCallbackObservationResult ReleaseRuntimeCoordinator::observe_millennium_dos_second_function_callback_external_return(const MillenniumDosSecondFunctionCallbackExternalReturnObservation o){MillenniumDosSecondFunctionCallbackObservationResult r;if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_dos_second_function_callback||!millennium_dos_second_function_callback_||!millennium_dos_second_function_callback_transfer_||millennium_dos_second_function_callback_->boundary().kind!=MillenniumDosSecondFunctionCallbackBoundaryKind::local_return){r.error="F2 external return requires the active reset-wrap RET boundary";return r;}const auto admitted=millennium_dos_second_function_callback_transfer_->observe_return({o.sequence,o.return_instruction,o.returned_to});r.accepted=admitted.accepted;r.error=admitted.error;return r;}
std::optional<MillenniumDosSecondFunctionCallbackCheckpoint> ReleaseRuntimeCoordinator::millennium_dos_second_function_callback_checkpoint()const{if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_dos_second_function_callback||!millennium_dos_second_function_callback_)return std::nullopt;const auto&s=*millennium_dos_second_function_callback_;return MillenniumDosSecondFunctionCallbackCheckpoint{s.state(),s.boundary(),s.effects(),millennium_dos_second_function_callback_transfer_?std::optional{millennium_dos_second_function_callback_transfer_->checkpoint()}:std::nullopt};}
#define EON_BDF_FORWARD(name,type,body) MillenniumDosBdfObservationResult ReleaseRuntimeCoordinator::name(const type o){MillenniumDosBdfObservationResult r;if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_dos_second_function_callback||!millennium_dos_bdf_service_){r.error="No active $0bdf continuation";return r;}try{millennium_dos_bdf_service_->body;r.accepted=true;}catch(const std::exception&e){r.error=e.what();}return r;}
EON_BDF_FORWARD(observe_millennium_dos_bdf_byte,MillenniumDosBdfByteObservation,observe_runtime_byte(o.instruction_address,o.runtime_address,o.value)) EON_BDF_FORWARD(observe_millennium_dos_bdf_word,MillenniumDosBdfWordObservation,observe_runtime_word(o.instruction_address,o.runtime_address,o.value)) EON_BDF_FORWARD(observe_millennium_dos_bdf_poll_return,MillenniumDosBdfPollReturnObservation,observe_poll_return(o.call_address,o.return_address,o.cx,o.dx))
EON_BDF_FORWARD(observe_millennium_dos_bdf_mapping_return,MillenniumDosBdfMappingReturnObservation,observe_mapping_return(o.call_address,o.return_address,o.ax))
EON_BDF_FORWARD(observe_millennium_dos_bdf_far_byte,MillenniumDosBdfFarByteObservation,observe_far_memory_byte(o.instruction_address,o.segment,o.offset,o.value))
#undef EON_BDF_FORWARD
MillenniumDosBdfObservationResult ReleaseRuntimeCoordinator::observe_millennium_dos_bdf_external_return(const MillenniumDosBdfExternalReturnObservation o){MillenniumDosBdfObservationResult r;if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_dos_second_function_callback||!millennium_dos_bdf_service_||!millennium_dos_second_function_callback_transfer_||millennium_dos_bdf_service_->boundary().kind!=MillenniumDosBdfServiceBoundaryKind::local_return){r.error="$0bdf external return requires its active local RET boundary";return r;}const auto admitted=millennium_dos_second_function_callback_transfer_->observe_return({o.sequence,o.return_instruction,o.returned_to});r.accepted=admitted.accepted;r.error=admitted.error;return r;}
MillenniumDosBdfObservationResult ReleaseRuntimeCoordinator::observe_millennium_dos_bdf_terminal_jump(const MillenniumDosBdfTerminalJumpObservation o){MillenniumDosBdfObservationResult r;if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_dos_second_function_callback||!millennium_dos_bdf_service_||millennium_dos_bdf_terminal_transfer_){r.error="$0bdf terminal jump requires one active unentered boundary";return r;}const auto boundary=millennium_dos_bdf_service_->boundary();MillenniumDosExternalTransferKind kind;if(boundary.kind!=MillenniumDosBdfServiceBoundaryKind::external_jump){r.error="$0bdf terminal jump requires an external-jump boundary";return r;}if(boundary.instruction_address==0x0c4b&&boundary.call_target==0x11f7)kind=MillenniumDosExternalTransferKind::bdf_mode_two_jump;else if(boundary.instruction_address==0x0c4e&&boundary.call_target==0x0caa)kind=MillenniumDosExternalTransferKind::bdf_other_mode_jump;else{r.error="$0bdf terminal jump is not an owned transfer";return r;}if(!o.entry_di||(kind==MillenniumDosExternalTransferKind::bdf_other_mode_jump&&!o.entry_dl)){r.error="BDF terminal entry requires explicit registers";return r;}MillenniumDosExternalTransferAdmission transfer(kind);const auto admitted=transfer.observe_entry({o.sequence,o.instruction_address,o.target_address});if(!admitted.accepted){r.error=admitted.error;return r;}if(kind==MillenniumDosExternalTransferKind::bdf_mode_two_jump)millennium_dos_bdf_mode_two_.emplace(millennium_dos_native_process_->make_bdf_mode_two_session(*o.entry_di));else millennium_dos_bdf_other_mode_.emplace(millennium_dos_native_process_->make_bdf_other_mode_session(*o.entry_dl,*o.entry_di));millennium_dos_bdf_terminal_transfer_=std::move(transfer);r.accepted=true;return r;}
#define EON_BDF_MODE_TWO_FORWARD(name,type,body) MillenniumDosBdfObservationResult ReleaseRuntimeCoordinator::name(const type o){MillenniumDosBdfObservationResult r;if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_dos_second_function_callback||!millennium_dos_bdf_terminal_transfer_||!millennium_dos_bdf_mode_two_){r.error="No active $11f7 continuation";return r;}try{millennium_dos_bdf_mode_two_->body;r.accepted=true;}catch(const std::exception&e){r.error=e.what();}return r;}
EON_BDF_MODE_TWO_FORWARD(observe_millennium_dos_bdf_mode_two_byte,MillenniumDosBdfByteObservation,observe_runtime_byte(o.instruction_address,o.runtime_address,o.value))
EON_BDF_MODE_TWO_FORWARD(observe_millennium_dos_bdf_mode_two_word,MillenniumDosBdfWordObservation,observe_runtime_word(o.instruction_address,o.runtime_address,o.value))
EON_BDF_MODE_TWO_FORWARD(observe_millennium_dos_bdf_mode_two_far_word,MillenniumDosBdfModeTwoFarWordObservation,observe_far_word(o.instruction_address,o.segment,o.offset,o.value))
EON_BDF_MODE_TWO_FORWARD(observe_millennium_dos_bdf_mode_two_far_byte,MillenniumDosBdfModeTwoFarByteObservation,observe_far_byte(o.instruction_address,o.segment,o.offset,o.value))
#undef EON_BDF_MODE_TWO_FORWARD
MillenniumDosBdfObservationResult ReleaseRuntimeCoordinator::observe_millennium_dos_bdf_mode_two_external_return(
    const MillenniumDosBdfExternalReturnObservation o) {
    MillenniumDosBdfObservationResult result;
    if (!session_snapshot_
        || session_snapshot_->kind!=RuntimeSessionKind::millennium_dos_second_function_callback
        || !millennium_dos_bdf_terminal_transfer_ || !millennium_dos_bdf_mode_two_
        || !native_runtime_memory_
        || millennium_dos_bdf_mode_two_->state()!=MillenniumDosBdfModeTwoState::returned
        || millennium_dos_bdf_mode_two_->boundary().instruction_address!=o.return_instruction) {
        result.error="$11f7 external return requires its active exact RET boundary";
        return result;
    }
    auto next_transfer=*millennium_dos_bdf_terminal_transfer_;
    const auto admitted=next_transfer.observe_return({o.sequence,o.return_instruction,o.returned_to});
    if (!admitted.accepted) { result.error=admitted.error; return result; }

    const auto& session=*millennium_dos_bdf_mode_two_;
    MillenniumDosBdfCheckpoint checkpoint;
    checkpoint.terminal_transfer=next_transfer.checkpoint();
    checkpoint.mode_two=MillenniumDosBdfModeTwoCheckpoint{session.state(),session.boundary(),
        session.far_effects(),session.far_byte_effects(),session.runtime_effects()};
    const auto batch=make_millennium_dos_bdf_effect_batch(checkpoint,
        "millennium-dos-bdf-mode-two-"+std::to_string(
            next_transfer.checkpoint().entry->sequence));
    if (!batch) { result.error="$11f7 returned effects are not fully admitted"; return result; }
    auto next_memory=*native_runtime_memory_;
    const auto applied=next_memory.apply(*batch);
    if (!applied.accepted) { result.error="Runtime-memory application rejected: "+applied.error; return result; }
    *millennium_dos_bdf_terminal_transfer_=std::move(next_transfer);
    *native_runtime_memory_=std::move(next_memory);
    result.accepted=true;
    return result;
}
#define EON_BDF_OTHER_FORWARD(name,type,body) MillenniumDosBdfObservationResult ReleaseRuntimeCoordinator::name(const type o){MillenniumDosBdfObservationResult r;if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_dos_second_function_callback||!millennium_dos_bdf_terminal_transfer_||!millennium_dos_bdf_other_mode_){r.error="No active $0caa continuation";return r;}try{millennium_dos_bdf_other_mode_->body;r.accepted=true;}catch(const std::exception&e){r.error=e.what();}return r;}
EON_BDF_OTHER_FORWARD(observe_millennium_dos_bdf_other_mode_byte,MillenniumDosBdfByteObservation,observe_runtime_byte(o.instruction_address,o.runtime_address,o.value))
EON_BDF_OTHER_FORWARD(observe_millennium_dos_bdf_other_mode_word,MillenniumDosBdfWordObservation,observe_runtime_word(o.instruction_address,o.runtime_address,o.value))
EON_BDF_OTHER_FORWARD(observe_millennium_dos_bdf_other_mode_far_word,MillenniumDosBdfModeTwoFarWordObservation,observe_far_word(o.instruction_address,o.segment,o.offset,o.value))
EON_BDF_OTHER_FORWARD(observe_millennium_dos_bdf_other_mode_far_byte,MillenniumDosBdfModeTwoFarByteObservation,observe_far_byte(o.instruction_address,o.segment,o.offset,o.value))
#undef EON_BDF_OTHER_FORWARD
MillenniumDosBdfObservationResult ReleaseRuntimeCoordinator::observe_millennium_dos_bdf_other_mode_external_return(const MillenniumDosBdfExternalReturnObservation o){MillenniumDosBdfObservationResult r;if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_dos_second_function_callback||!millennium_dos_bdf_terminal_transfer_||!millennium_dos_bdf_other_mode_||millennium_dos_bdf_other_mode_->state()!=MillenniumDosBdfOtherModeState::returned||millennium_dos_bdf_other_mode_->boundary().instruction_address!=o.return_instruction){r.error="$0caa external return requires its active exact RET boundary";return r;}const auto admitted=millennium_dos_bdf_terminal_transfer_->observe_return({o.sequence,o.return_instruction,o.returned_to});r.accepted=admitted.accepted;r.error=admitted.error;return r;}
std::optional<MillenniumDosBdfCheckpoint>ReleaseRuntimeCoordinator::millennium_dos_bdf_checkpoint()const{if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_dos_second_function_callback||!millennium_dos_bdf_service_||!millennium_dos_second_function_callback_transfer_)return std::nullopt;const auto&s=*millennium_dos_bdf_service_;std::optional<MillenniumDosBdfModeTwoCheckpoint>m;if(millennium_dos_bdf_mode_two_){const auto&x=*millennium_dos_bdf_mode_two_;m=MillenniumDosBdfModeTwoCheckpoint{x.state(),x.boundary(),x.far_effects(),x.far_byte_effects(),x.runtime_effects()};}std::optional<MillenniumDosBdfOtherModeCheckpoint>other;if(millennium_dos_bdf_other_mode_){const auto&x=*millennium_dos_bdf_other_mode_;other=MillenniumDosBdfOtherModeCheckpoint{x.state(),x.boundary(),x.far_effects(),x.far_byte_effects(),x.port_effects(),x.runtime_effects(),x.runtime_byte_effects()};}return MillenniumDosBdfCheckpoint{s.state(),s.boundary(),s.effects(),s.far_memory_effects(),millennium_dos_second_function_callback_transfer_->checkpoint(),millennium_dos_bdf_terminal_transfer_?std::optional{millennium_dos_bdf_terminal_transfer_->checkpoint()}:std::nullopt,m,other};}
std::optional<NativeRuntimeMemoryCheckpoint>
ReleaseRuntimeCoordinator::native_runtime_memory_checkpoint() const {
    if (!active_ || !session_snapshot_ || !native_runtime_memory_) return std::nullopt;
    return native_runtime_memory_->checkpoint();
}
std::optional<NativeRuntimeMemoryDiagnostics>
ReleaseRuntimeCoordinator::native_runtime_memory_diagnostics() const {
    if (!active_ || !session_snapshot_ || !native_runtime_memory_) return std::nullopt;
    return native_runtime_memory_->diagnostics();
}

std::optional<MillenniumDosOwnedFunctionDiagnostics>
ReleaseRuntimeCoordinator::millennium_dos_owned_function_diagnostics() const {
    if (!session_snapshot_) return std::nullopt;
    constexpr std::string_view game_sha256 =
        "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57";
    MillenniumDosOwnedFunctionDiagnosticInput input{
        .session = *session_snapshot_,
        .game_executable_sha256 = std::string(game_sha256),
        .function_key_index = 0,
        .handler_address = 0,
        .boundary = {},
    };
    const auto assign = [&input](const auto& boundary,
                            const MillenniumDosOwnedFunctionBoundaryKind kind) {
        input.boundary.kind = kind;
        input.boundary.instruction_address = boundary.instruction_address;
        input.boundary.runtime_address = boundary.runtime_address;
        if (boundary.call_target) input.boundary.call_target = *boundary.call_target;
    };
    switch (session_snapshot_->kind) {
    case RuntimeSessionKind::millennium_dos_second_function_callback: {
        if(!millennium_dos_second_function_callback_)return std::nullopt;
        input.function_key_index=1;input.handler_address=0x71ca;
        const auto boundary=millennium_dos_second_function_callback_->boundary();
        auto kind=MillenniumDosOwnedFunctionBoundaryKind::register_value;
        if(boundary.kind==MillenniumDosSecondFunctionCallbackBoundaryKind::runtime_byte)kind=MillenniumDosOwnedFunctionBoundaryKind::runtime_byte;
        else if(boundary.kind==MillenniumDosSecondFunctionCallbackBoundaryKind::runtime_word)kind=MillenniumDosOwnedFunctionBoundaryKind::runtime_word;
        else if(boundary.kind==MillenniumDosSecondFunctionCallbackBoundaryKind::call_return)kind=MillenniumDosOwnedFunctionBoundaryKind::call_return;
        else if(boundary.kind==MillenniumDosSecondFunctionCallbackBoundaryKind::local_return)kind=MillenniumDosOwnedFunctionBoundaryKind::local_return;
        input.boundary.kind=kind;input.boundary.instruction_address=boundary.instruction_address;input.boundary.runtime_address=boundary.runtime_address;if(boundary.target)input.boundary.call_target=*boundary.target;break;
    }
    case RuntimeSessionKind::millennium_dos_second_function: {
        if (!millennium_dos_second_function_) return std::nullopt;
        input.function_key_index=1; input.handler_address=0x71ca;
        const auto boundary=millennium_dos_second_function_->boundary();
        auto kind=MillenniumDosOwnedFunctionBoundaryKind::local_return;
        if(boundary.kind==MillenniumDosSecondFunctionBoundaryKind::runtime_byte)kind=MillenniumDosOwnedFunctionBoundaryKind::runtime_byte;
        else if(boundary.kind==MillenniumDosSecondFunctionBoundaryKind::call_return)kind=MillenniumDosOwnedFunctionBoundaryKind::call_return;
        else if(boundary.kind==MillenniumDosSecondFunctionBoundaryKind::register_bl)kind=MillenniumDosOwnedFunctionBoundaryKind::register_value;
        assign(boundary,kind);break;
    }
    case RuntimeSessionKind::millennium_dos_first_function: {
        if (!millennium_dos_first_function_) return std::nullopt;
        input.function_key_index = 0; input.handler_address = 0x6f9a;
        const auto boundary = millennium_dos_first_function_->boundary();
        input.boundary.kind = boundary.kind == MillenniumDosFirstFunctionBoundaryKind::call_return
            ? MillenniumDosOwnedFunctionBoundaryKind::call_return
            : boundary.kind == MillenniumDosFirstFunctionBoundaryKind::register_bl
                ? MillenniumDosOwnedFunctionBoundaryKind::register_value
                : MillenniumDosOwnedFunctionBoundaryKind::local_return;
        input.boundary.instruction_address = boundary.instruction_address;
        if (boundary.call_target) input.boundary.call_target = *boundary.call_target;
        break;
    }
    case RuntimeSessionKind::millennium_dos_third_function: {
        if (!millennium_dos_third_function_) return std::nullopt;
        input.function_key_index = 2; input.handler_address = 0x6faa;
        const auto boundary = millennium_dos_third_function_->boundary();
        auto kind = MillenniumDosOwnedFunctionBoundaryKind::local_return;
        if (boundary.kind == MillenniumDosThirdFunctionBoundaryKind::runtime_word)
            kind = MillenniumDosOwnedFunctionBoundaryKind::runtime_word;
        else if (boundary.kind == MillenniumDosThirdFunctionBoundaryKind::call_return)
            kind = MillenniumDosOwnedFunctionBoundaryKind::call_return;
        else if (boundary.kind == MillenniumDosThirdFunctionBoundaryKind::register_bl
            || boundary.kind == MillenniumDosThirdFunctionBoundaryKind::far_pointer)
            kind = MillenniumDosOwnedFunctionBoundaryKind::register_value;
        assign(boundary, kind); break;
    }
    case RuntimeSessionKind::millennium_dos_fifth_function: {
        if (!millennium_dos_fifth_function_) return std::nullopt;
        input.function_key_index = 4; input.handler_address = 0x7597;
        const auto boundary = millennium_dos_fifth_function_->boundary();
        input.boundary.kind = boundary.kind == MillenniumDosFifthFunctionBoundaryKind::call_return
            ? MillenniumDosOwnedFunctionBoundaryKind::call_return
            : MillenniumDosOwnedFunctionBoundaryKind::local_return;
        input.boundary.instruction_address = boundary.instruction_address;
        if (boundary.call_target) input.boundary.call_target = *boundary.call_target;
        break;
    }
    case RuntimeSessionKind::millennium_dos_fourth_function: {
        if (!millennium_dos_fourth_function_) return std::nullopt;
        input.function_key_index = 3; input.handler_address = 0x72f9;
        const auto boundary = millennium_dos_fourth_function_->boundary();
        auto kind = MillenniumDosOwnedFunctionBoundaryKind::local_return;
        if (boundary.kind == MillenniumDosFourthFunctionBoundaryKind::runtime_word)
            kind = MillenniumDosOwnedFunctionBoundaryKind::runtime_word;
        else if (boundary.kind == MillenniumDosFourthFunctionBoundaryKind::call_return)
            kind = MillenniumDosOwnedFunctionBoundaryKind::call_return;
        assign(boundary, kind); break;
    }
    case RuntimeSessionKind::millennium_dos_sixth_function: {
        if (!millennium_dos_sixth_function_) return std::nullopt;
        input.function_key_index = 5; input.handler_address = 0x7415;
        const auto boundary = millennium_dos_sixth_function_->boundary();
        auto kind = MillenniumDosOwnedFunctionBoundaryKind::local_return;
        switch (boundary.kind) {
        case MillenniumDosSixthFunctionBoundaryKind::register_al:
            kind=MillenniumDosOwnedFunctionBoundaryKind::register_value;
            break;
        case MillenniumDosSixthFunctionBoundaryKind::runtime_word: kind=MillenniumDosOwnedFunctionBoundaryKind::runtime_word; break;
        case MillenniumDosSixthFunctionBoundaryKind::runtime_byte: kind=MillenniumDosOwnedFunctionBoundaryKind::runtime_byte; break;
        case MillenniumDosSixthFunctionBoundaryKind::call_return: kind=MillenniumDosOwnedFunctionBoundaryKind::call_return; break;
        case MillenniumDosSixthFunctionBoundaryKind::register_bl: kind=MillenniumDosOwnedFunctionBoundaryKind::register_value; break;
        case MillenniumDosSixthFunctionBoundaryKind::local_return: kind=MillenniumDosOwnedFunctionBoundaryKind::local_return; break;
        case MillenniumDosSixthFunctionBoundaryKind::external_continuation: kind=MillenniumDosOwnedFunctionBoundaryKind::external_continuation; break;
        }
        assign(boundary, kind); break;
    }
    case RuntimeSessionKind::millennium_dos_seventh_function: {
        if (!millennium_dos_seventh_function_) return std::nullopt;
        input.function_key_index = 6; input.handler_address = 0x7521;
        const auto boundary = millennium_dos_seventh_function_->boundary();
        auto kind = MillenniumDosOwnedFunctionBoundaryKind::register_value;
        if (boundary.kind == MillenniumDosSeventhFunctionBoundaryKind::runtime_word) kind=MillenniumDosOwnedFunctionBoundaryKind::runtime_word;
        else if (boundary.kind == MillenniumDosSeventhFunctionBoundaryKind::runtime_byte) kind=MillenniumDosOwnedFunctionBoundaryKind::runtime_byte;
        else if (boundary.kind == MillenniumDosSeventhFunctionBoundaryKind::call_return) kind=MillenniumDosOwnedFunctionBoundaryKind::call_return;
        else if (boundary.kind == MillenniumDosSeventhFunctionBoundaryKind::local_return) kind=MillenniumDosOwnedFunctionBoundaryKind::local_return;
        assign(boundary, kind); break;
    }
    case RuntimeSessionKind::millennium_dos_eighth_function: {
        if (!millennium_dos_eighth_function_) return std::nullopt;
        input.function_key_index = 7; input.handler_address = 0x7306;
        const auto boundary = millennium_dos_eighth_function_->boundary();
        const auto kind = boundary.kind == MillenniumDosEighthFunctionBoundaryKind::call_return
            ? MillenniumDosOwnedFunctionBoundaryKind::call_return
            : boundary.kind == MillenniumDosEighthFunctionBoundaryKind::local_return
                ? MillenniumDosOwnedFunctionBoundaryKind::local_return
                : MillenniumDosOwnedFunctionBoundaryKind::register_value;
        input.boundary.kind=kind; input.boundary.instruction_address=boundary.instruction_address;
        if(boundary.call_target) input.boundary.call_target=*boundary.call_target;
        break;
    }
    case RuntimeSessionKind::millennium_dos_ninth_function: {
        if (!millennium_dos_ninth_function_) return std::nullopt;
        input.function_key_index = 8; input.handler_address = 0x7339;
        const auto boundary = millennium_dos_ninth_function_->boundary();
        auto kind=MillenniumDosOwnedFunctionBoundaryKind::local_return;
        if(boundary.kind==MillenniumDosNinthFunctionBoundaryKind::runtime_word) kind=MillenniumDosOwnedFunctionBoundaryKind::runtime_word;
        else if(boundary.kind==MillenniumDosNinthFunctionBoundaryKind::runtime_byte) kind=MillenniumDosOwnedFunctionBoundaryKind::runtime_byte;
        else if(boundary.kind==MillenniumDosNinthFunctionBoundaryKind::call_return) kind=MillenniumDosOwnedFunctionBoundaryKind::call_return;
        assign(boundary,kind); break;
    }
    case RuntimeSessionKind::millennium_dos_ninth_function_handoff: {
        if (!millennium_dos_ninth_handoff_) return std::nullopt;
        input.function_key_index = 8;
        input.handler_address = 0x7339;
        const auto boundary = millennium_dos_ninth_handoff_->boundary();
        auto kind = MillenniumDosOwnedFunctionBoundaryKind::register_value;
        if (boundary.kind == MillenniumDosNinthHandoffBoundaryKind::runtime_byte) {
            kind = MillenniumDosOwnedFunctionBoundaryKind::runtime_byte;
        } else if (boundary.kind == MillenniumDosNinthHandoffBoundaryKind::runtime_word) {
            kind = MillenniumDosOwnedFunctionBoundaryKind::runtime_word;
        } else if (boundary.kind == MillenniumDosNinthHandoffBoundaryKind::call_return) {
            kind = MillenniumDosOwnedFunctionBoundaryKind::call_return;
        } else if (boundary.kind == MillenniumDosNinthHandoffBoundaryKind::local_return) {
            kind = MillenniumDosOwnedFunctionBoundaryKind::local_return;
        }
        input.boundary.kind = kind;
        input.boundary.instruction_address = boundary.instruction_address;
        input.boundary.runtime_address = boundary.runtime_address;
        if (boundary.call_target) input.boundary.call_target = *boundary.call_target;
        break;
    }
    case RuntimeSessionKind::millennium_dos_tenth_function: {
        if (!millennium_dos_tenth_function_) return std::nullopt;
        input.function_key_index=9; input.handler_address=0x7384;
        const auto boundary=millennium_dos_tenth_function_->boundary();
        auto kind=MillenniumDosOwnedFunctionBoundaryKind::register_value;
        if(boundary.kind==MillenniumDosTenthFunctionBoundaryKind::runtime_word) kind=MillenniumDosOwnedFunctionBoundaryKind::runtime_word;
        else if(boundary.kind==MillenniumDosTenthFunctionBoundaryKind::runtime_byte) kind=MillenniumDosOwnedFunctionBoundaryKind::runtime_byte;
        else if(boundary.kind==MillenniumDosTenthFunctionBoundaryKind::call_return) kind=MillenniumDosOwnedFunctionBoundaryKind::call_return;
        else if(boundary.kind==MillenniumDosTenthFunctionBoundaryKind::local_return) kind=MillenniumDosOwnedFunctionBoundaryKind::local_return;
        assign(boundary,kind); break;
    }
    default: return std::nullopt;
    }
    return make_millennium_dos_owned_function_diagnostics(input);
}

RuntimeInputDisposition ReleaseRuntimeCoordinator::observe_input(
    const RuntimeInputObservation& observation) {
    // Do not accept a generic input event just because a session is active.
    // First gate its value shape through the immutable session contract. This
    // makes the contract used by the CLI/F10 diagnostic authoritative here,
    // while the branches below retain their stricter release/session checks.
    if (!session_snapshot_ || session_snapshot_->input_contract
            != runtime_input_contract_for_session(session_snapshot_->kind)
        || !runtime_input_contract_accepts_observation(session_snapshot_->input_contract,
            observation.kind)) {
        return RuntimeInputDisposition::rejected;
    }
    switch (session_snapshot_->input_contract) {
    case RuntimeInputContract::deuteros_amiga_opening_held_signal:
        if (session_snapshot_->kind != RuntimeSessionKind::deuteros_amiga_opening) {
            return RuntimeInputDisposition::rejected;
        }
        deuteros_amiga_opening_input_held_ = observation.ascii_character != '\0';
        return RuntimeInputDisposition::observed;
    case RuntimeInputContract::millennium_dos_startup_observation:
        break;
    case RuntimeInputContract::none:
        return RuntimeInputDisposition::rejected;
    }
    if (session_snapshot_->kind != RuntimeSessionKind::millennium_dos_title) {
        return RuntimeInputDisposition::rejected;
    }
    if (observation.kind == RuntimeInputObservationKind::ascii_character) {
        if (!millennium_dos_sound_selection_) return RuntimeInputDisposition::rejected;
        if (!millennium_dos_sound_selection_->accept_ascii_character(observation.ascii_character)) {
            return RuntimeInputDisposition::ignored;
        }
        if (!active_) return RuntimeInputDisposition::rejected;
        const auto title_snapshot = *session_snapshot_;
        session_snapshot_ = make_runtime_session_snapshot(*active_,
            RuntimeSessionKind::millennium_dos_sound_driver_boundary);
        // The old route made the visible launcher wait for a test-only host
        // injection of an arbitrary child CS.  This is now explicitly Eon's
        // compatibility-process address, not an original allocation or a
        // captured value. Subsequent DOS results remain typed boundaries;
        // the verified parent SP is derived from exact launcher source, while
        // title-private results remain external boundaries.
        constexpr std::uint16_t compatibility_process_code_segment = 0xe000;
        if (!begin_millennium_dos_sound_driver_load(1,
                compatibility_process_code_segment,
                MillenniumDosSoundDriverCodeSegmentProvenance::eon_compatibility_process)
                .accepted) {
            session_snapshot_ = title_snapshot;
            return RuntimeInputDisposition::rejected;
        }
        return RuntimeInputDisposition::boundary_reached;
    }
    if (!millennium_dos_title_) return RuntimeInputDisposition::rejected;
    if (active_ && active_->release.game == Game::millennium
        && active_->release.platform == Platform::dos
        && active_->release.language == "en"
        && active_->request.dos_video_profile == MillenniumDosVideoProfilePreference::ega640) {
        // The text event stands for DOS AH=06h returning a nonzero character.
        // Keep that continuation at the source's actual poll site: the Eon EGA
        // renderer reaches $1c28 only after the hash-bound descriptor loop and
        // all five initial $1931 retrace/draw passes have completed.
        if (!millennium_dos_title_initialization_) return RuntimeInputDisposition::ignored;
        const auto title = millennium_dos_title_initialization_->checkpoint();
        if (title.state != MillenniumDosTitleInitializationState::descriptor_loop_outer_wait_complete_boundary
            || title.continuation_address != 0x1c28 || !title.descriptor_loop_owned
            || title.descriptor_loop_iteration != 37 || !title.eon_draw_outer_loop_completed) {
            return RuntimeInputDisposition::ignored;
        }
        if (!active_media_ || !native_runtime_memory_
            || title.last_sequence == std::numeric_limits<std::uint64_t>::max()) {
            return RuntimeInputDisposition::rejected;
        }
        constexpr std::string_view titles_sha =
            "3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6";
        const auto titles = active_media_->borrow(titles_sha);
        if (!titles) return RuntimeInputDisposition::rejected;
        auto next = *millennium_dos_title_initialization_;
        try {
            next.advance_eon_owned_ega_post_input_call(title.last_sequence + 1U,
                *titles);
        } catch (...) {
            return RuntimeInputDisposition::rejected;
        }
        millennium_dos_title_initialization_ = std::move(next);
        // The observed DOS poll is followed by $1968's five-pass loading draw.
        // Keep this inside the title session and stop at its $196e return.
        return RuntimeInputDisposition::boundary_reached;
    }
    if (!millennium_dos_title_->poll_console(true)) return RuntimeInputDisposition::ignored;
    if (!active_) return RuntimeInputDisposition::rejected;
    if (active_->release.language == "en"
        && !prepare_millennium_dos_title_to_game_after_handoff()) {
        return RuntimeInputDisposition::rejected;
    }
    session_snapshot_ = make_runtime_session_snapshot(*active_,
        RuntimeSessionKind::millennium_dos_title_handoff_boundary);
    return RuntimeInputDisposition::boundary_reached;
}

bool ReleaseRuntimeCoordinator::prepare_millennium_dos_title_to_game_after_handoff() {
    constexpr std::string_view english_release =
        "e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123";
    if (!active_ || !millennium_dos_title_ || !millennium_dos_title_->handed_off()
        || active_->release.game != Game::millennium
        || active_->release.platform != Platform::dos
        || active_->release.language != "en"
        || active_->release.sha256 != english_release
        || millennium_dos_title_to_game_) return false;
    try {
        if (!active_media_) throw std::runtime_error("Active verified media is unavailable");
        const auto& media = *active_media_;
        const auto launcher = admit_native_code_image(media,
            "millennium-dos-mill-com-linear", "millennium-dos-launcher");
        const auto titles = admit_native_code_image(media,
            "millennium-dos-titles-exe-linear", "millennium-dos-title-flow");
        if (!launcher.accepted() || !titles.accepted()) return false;
        MillenniumDosTitleToGameSession prepared(launcher.view->bytes, titles.view->bytes);
        millennium_dos_title_to_game_ = std::move(prepared);
        ++millennium_dos_title_to_game_generation_;
        millennium_dos_title_to_game_last_sequence_ = 0;
        return true;
    } catch (...) {
        return false;
    }
}

std::optional<DeuterosAmigaVmEvents> ReleaseRuntimeCoordinator::tick_deuteros_amiga_opening() {
    if (!session_snapshot_ || session_snapshot_->kind != RuntimeSessionKind::deuteros_amiga_opening
        || !deuteros_amiga_ || deuteros_amiga_->title_handed_off()) return std::nullopt;
    auto events = deuteros_amiga_->tick(deuteros_amiga_opening_input_held_);
    if (deuteros_amiga_paula_) {
        for (const auto& sound : events.sounds) {
            static_cast<void>(deuteros_amiga_paula_->submit(sound));
        }
    }
    if (events.title_handoff) {
        // The opening object remains owner of the original ADF/title-stage
        // evidence, but the live session has crossed its last recovered VBL
        // frame. Publish the narrower state atomically so diagnostics and
        // input routing cannot describe or tick a completed opening.
        if (!active_ || !deuteros_amiga_->title_stage_session()
            || !native_runtime_memory_) return std::nullopt;
        // The local OpenLibrary helper increments this mutable word before
        // any later recovered writer can reach it. Retain its two bytes from
        // the completed, hash-admitted disk-to-RAM title load so ADDQ can
        // consume owned state instead of consulting the source ADF later.
        const auto& title=*deuteros_amiga_->title_stage_session();
        const auto bytes=title.original_bytes();
        NativeRuntimeEffectBatch batch{"deuteros-amiga-title-profile-one-load",true,{}};
        batch.effects.reserve(bytes.size()+1);
        for(std::size_t index=0;index<bytes.size();++index)
            batch.effects.push_back({batch.effects.size()+1,
                {NativeRuntimeAddressSpace::linear,std::nullopt,title.stage().destination+index},
                MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::big_endian,bytes[index]});
        // The completed bootstrap owns its in-structure request at $12826;
        // $12a4e preserves that A1 through the dispatch and the entry JMP.
        constexpr std::uint32_t controller_pointer=0x12826;
        batch.effects.push_back({batch.effects.size()+1,
            {NativeRuntimeAddressSpace::linear,std::nullopt,0x12822},
            MemoryTransferElementWidth::longword,NativeRuntimeByteOrder::big_endian,
            controller_pointer});
        auto memory=*native_runtime_memory_;
        const auto applied=memory.apply(batch);
        if(!applied.accepted)return std::nullopt;
        constexpr std::size_t entry_size=6;
        if(bytes.size()<entry_size)return std::nullopt;
        const auto entry=bytes.first(entry_size);
        const auto opcode=static_cast<std::uint16_t>((entry[0]<<8U)|entry[1]);
        const auto target=(static_cast<std::uint32_t>(entry[2])<<24U)
            |(static_cast<std::uint32_t>(entry[3])<<16U)
            |(static_cast<std::uint32_t>(entry[4])<<8U)|entry[5];
        if(opcode!=0x4ef9||target!=0x40426)return std::nullopt;
        deuteros_amiga_title_program_entry_=DeuterosAmigaTitleProgramEntrySnapshot{
            1,0x13000,0x40426,controller_pointer,memory.checkpoint().checksum,
            to_hex(sha256(entry))};
        *native_runtime_memory_=std::move(memory);
        session_snapshot_ = make_runtime_session_snapshot(*active_,
            RuntimeSessionKind::deuteros_amiga_title_program_entry);
        deuteros_amiga_opening_input_held_ = false;
        // The title stage has no admitted audio capability.  Drop every
        // opening DMA channel before its boundary becomes visible to SDL.
        deuteros_amiga_paula_.reset();
    }
    return events;
}

DeuterosAmigaMainStageDriveResult
ReleaseRuntimeCoordinator::drive_deuteros_amiga_main_stage(const std::uint32_t step_limit) {
    DeuterosAmigaMainStageDriveResult result;
    if (step_limit == 0) {
        result.error = "Deuteros main-stage drive requires a nonzero step limit";
        return result;
    }
    if (!active_ || !deuteros_amiga_ || !deuteros_amiga_->title_stage_session()
        || !native_runtime_memory_) {
        result.error = "Deuteros main-stage drive requires an active title session";
        return result;
    }
    if(deuteros_amiga_vblank_pending_service_generation_==active_runtime_generation_){
        result.accepted=true;
        result.awaiting_external_observation=true;
        result.stop_before_address=0x20860;
        return result;
    }
    result.accepted = true;
    for (; result.steps < step_limit;) {
        const auto checkpoint = deuteros_amiga_title_dependency_chain_checkpoint();
        if (!checkpoint) {
            result.accepted = false;
            result.error = "Deuteros main-stage checkpoint disappeared during drive";
            return result;
        }
        DeuterosAmigaTitleDependencyObservationResult advanced;
        bool deterministic = true;
        if (checkpoint->main_stage_state == DeuterosAmigaMainStageState::awaiting_20994_entry) {
            advanced = advance_deuteros_amiga_main_stage_20994_exec_entry();
        } else if(checkpoint->main_stage_state==DeuterosAmigaMainStageState::awaiting_first_loop_graphics_return
            &&checkpoint->main_stage_loop_graphics
            &&checkpoint->main_stage_loop_graphics->next_call_address==0x21310){
            advanced=execute_deuteros_amiga_main_stage_first_load_rgb4();
        } else if(checkpoint->main_stage_state==DeuterosAmigaMainStageState::awaiting_loop_request_service
            &&checkpoint->main_stage_loop_graphics
            &&checkpoint->main_stage_loop_graphics->next_call_address==0x208b4){
            advanced=register_deuteros_amiga_main_stage_vblank_server();
        } else if (checkpoint->main_stage_state == DeuterosAmigaMainStageState::awaiting_loop_prepare_body) {
            advanced = advance_deuteros_amiga_main_stage_loop_prepare_body();
        } else if (checkpoint->main_stage_state == DeuterosAmigaMainStageState::awaiting_second_loop_graphics_return
            && checkpoint->main_stage_loop_graphics
            && checkpoint->main_stage_loop_graphics->next_call_address == 0x2132a) {
            advanced = execute_deuteros_amiga_main_stage_load_rgb4();
        } else if (checkpoint->main_stage_state == DeuterosAmigaMainStageState::awaiting_record_loop) {
            advanced = advance_deuteros_amiga_main_stage_record_loop();
        } else if (checkpoint->main_stage_loop_graphics
            && (checkpoint->main_stage_loop_graphics->next_instruction_address == 0x21380
                || checkpoint->main_stage_loop_graphics->next_instruction_address == 0x214aa)) {
            advanced = advance_deuteros_amiga_main_stage_scheduler_pass();
        } else if (checkpoint->main_stage_loop_graphics
            && checkpoint->main_stage_loop_graphics->pending_read_instruction == 0x216d0) {
            advanced = advance_deuteros_amiga_view_selection();
        } else if (checkpoint->main_stage_loop_graphics
            && checkpoint->main_stage_loop_graphics->next_instruction_address == 0x214ee) {
            advanced = advance_deuteros_amiga_command_palette();
        } else if (checkpoint->main_stage_loop_graphics
            && checkpoint->main_stage_loop_graphics->next_call_address == 0x2231e) {
            advanced = advance_deuteros_amiga_fade_buffers();
        } else {
            deterministic = false;
        }
        if (!deterministic) {
            result.awaiting_external_observation = true;
            result.stop_before_address = main_stage_stop_address(*checkpoint);
            return result;
        }
        if (!advanced.accepted) {
            result.accepted = false;
            result.error = advanced.error.empty()
                ? "Deuteros deterministic main-stage transition failed"
                : advanced.error;
            return result;
        }
        ++result.steps;
    }
    result.step_limit_reached = true;
    if (const auto checkpoint = deuteros_amiga_title_dependency_chain_checkpoint()) {
        result.stop_before_address = main_stage_stop_address(*checkpoint);
    }
    return result;
}

DeuterosAmigaSessionDriveResult
ReleaseRuntimeCoordinator::drive_deuteros_amiga_session(const std::uint32_t step_limit) {
    DeuterosAmigaSessionDriveResult result;
    if (step_limit == 0) {
        result.stop_reason = DeuterosAmigaSessionStopReason::failed;
        result.error = "Deuteros deterministic session drive requires a nonzero step limit";
        return result;
    }
    if (!active_ || !session_snapshot_ || !deuteros_amiga_) {
        result.stop_reason = DeuterosAmigaSessionStopReason::inactive;
        result.error = "Deuteros deterministic session drive requires an active session";
        return result;
    }
    result.accepted = true;
    try {
    for (; result.steps < step_limit; ++result.steps) {
        if (const auto compatibility =
                deuteros_amiga_title_exec_compatibility_checkpoint();
            compatibility && deuteros_amiga_->title_stage_session()
                && deuteros_amiga_->title_stage_session()->exec_boundary().state
                    == DeuterosAmigaTitleExecBoundaryState::awaiting_exec_base_read) {
            if (deuteros_amiga_graphics_eon_compatibility_) {
                if (!deuteros_amiga_title_startup_eon_compatibility_) {
                    const auto startup =
                        advance_deuteros_amiga_title_startup_eon_compatibility();
                    if (!startup.accepted) {
                        result.accepted = false;
                        result.stop_reason = DeuterosAmigaSessionStopReason::failed;
                        result.error = startup.error;
                        return result;
                    }
                }
                const auto find_task = advance_deuteros_amiga_find_task_eon_compatibility();
                if (!find_task.accepted) {
                    result.accepted = false;
                    result.stop_reason = DeuterosAmigaSessionStopReason::failed;
                    result.error = find_task.error;
                    return result;
                }
                const auto add_port = advance_deuteros_amiga_add_port_eon_compatibility();
                if (!add_port.accepted) {
                    result.accepted = false;
                    result.stop_reason = DeuterosAmigaSessionStopReason::failed;
                    result.error = add_port.error;
                    return result;
                }
                const auto trackdisk = advance_deuteros_amiga_trackdisk_eon_open_device();
                if (!trackdisk.accepted) {
                    result.accepted = false;
                    result.stop_reason = DeuterosAmigaSessionStopReason::failed;
                    result.error = trackdisk.error;
                    return result;
                }
                const auto post_exec_graphics =
                    advance_deuteros_amiga_post_exec_graphics_eon_compatibility();
                if (!post_exec_graphics.accepted) {
                    result.accepted = false;
                    result.stop_reason = DeuterosAmigaSessionStopReason::failed;
                    result.error = post_exec_graphics.error;
                    return result;
                }
                result.stop_reason = DeuterosAmigaSessionStopReason::eon_compatibility_boundary;
                result.stop_before_address = deuteros_amiga_post_exec_graphics_eon_compatibility_
                    ->checkpoint().stop_before_address;
                return result;
            }
        }
        DeuterosAmigaTitleDependencyObservationResult advanced;
        bool deterministic = true;
        std::uint32_t external_stop_override = 0;
        if (session_snapshot_->kind == RuntimeSessionKind::deuteros_amiga_title_program_entry) {
            advanced = advance_deuteros_amiga_title_program_entry();
        } else if (session_snapshot_->kind == RuntimeSessionKind::deuteros_amiga_title_stage
            && deuteros_amiga_->title_stage_session()) {
            enum class Action { none, local_prefix, exec_compatibility,
                graphics_eon_compatibility, post_open, controller_seed,
                first_dispatch, first_packet, first_decode, first_tail,
                second_dispatch, second_decode, service_prefix, nested_loop,
                selected_stream, descriptor_loop, repeated_nested, caller_indirect,
                tail_subroutine, profile_two };
            Action action = Action::none;
            const auto accepts = [&](auto operation) {
                auto pending = *deuteros_amiga_->title_stage_session();
                return static_cast<bool>(operation(pending));
            };
            const auto& title_stage = *deuteros_amiga_->title_stage_session();
            if (title_stage.local_prefix_executed()
                && title_stage.exec_boundary().state
                    == DeuterosAmigaTitleExecBoundaryState::awaiting_exec_base_read) {
                action = deuteros_amiga_exec_compatibility_
                    ? Action::graphics_eon_compatibility
                    : Action::exec_compatibility;
            } else if (accepts([](auto& p){return p.execute_local_prefix();})) action=Action::local_prefix;
            else if (accepts([](auto& p){return p.advance_post_open_library_local_path();})) action=Action::post_open;
            else if (accepts([](auto& p){return p.advance_controller_pointer_seed();})) action=Action::controller_seed;
            else if (accepts([](auto& p){return p.advance_post_command_first_dispatch();})) action=Action::first_dispatch;
            else if (accepts([](auto& p){return p.advance_post_command_first_dispatch_packet();})) action=Action::first_packet;
            else if (accepts([](auto& p){return p.advance_post_command_first_dispatch_decode();})) action=Action::first_decode;
            else if (accepts([](auto& p){return p.advance_post_command_first_dispatch_caller_tail();})) action=Action::first_tail;
            else if (accepts([](auto& p){return p.advance_post_command_second_dispatch();})) action=Action::second_dispatch;
            else if (accepts([](auto& p){return p.advance_post_command_second_dispatch_decode();})) action=Action::second_decode;
            else if (accepts([](auto& p){return p.advance_post_command_service_route_prefix();})) action=Action::service_prefix;
            else if (accepts([](auto& p){return p.advance_post_command_nested_loop();})) action=Action::nested_loop;
            else if (accepts([](auto& p){return p.advance_post_command_selected_stream();})) action=Action::selected_stream;
            else if (accepts([](auto& p){return p.advance_post_command_descriptor_loop();})) action=Action::descriptor_loop;
            else if (accepts([](auto& p){return p.advance_post_adjusted_repeated_nested_loop();})) action=Action::repeated_nested;
            else if (accepts([](auto& p){return p.advance_post_adjusted_caller_indirect();})) action=Action::caller_indirect;
            else if (accepts([](auto& p){return p.advance_title_tail_subroutine();})) action=Action::tail_subroutine;
            else if (accepts([](auto& p){return p.advance_title_profile_two_bootstrap();})) action=Action::profile_two;
            switch(action) {
            case Action::local_prefix: advanced=advance_deuteros_amiga_title_local_prefix(); break;
            case Action::exec_compatibility: {
                const auto compatibility =
                    advance_deuteros_amiga_title_exec_compatibility();
                advanced.accepted = compatibility.accepted;
                advanced.error = compatibility.error;
                break;
            }
            case Action::graphics_eon_compatibility:
                advanced = advance_deuteros_amiga_title_graphics_eon_compatibility();
                break;
            case Action::post_open: advanced=advance_deuteros_amiga_title_post_open_library_local_path(); break;
            case Action::controller_seed: advanced=advance_deuteros_amiga_title_controller_pointer_seed(); break;
            case Action::first_dispatch: advanced=advance_deuteros_amiga_title_post_command_first_dispatch(); break;
            case Action::first_packet: advanced=advance_deuteros_amiga_title_post_command_first_dispatch_packet(); break;
            case Action::first_decode: advanced=advance_deuteros_amiga_title_post_command_first_dispatch_decode(); break;
            case Action::first_tail: advanced=advance_deuteros_amiga_title_post_command_first_dispatch_caller_tail(); break;
            case Action::second_dispatch: advanced=advance_deuteros_amiga_title_post_command_second_dispatch(); break;
            case Action::second_decode: advanced=advance_deuteros_amiga_title_post_command_second_dispatch_decode(); break;
            case Action::service_prefix: advanced=advance_deuteros_amiga_title_post_command_service_route_prefix(); break;
            case Action::nested_loop: advanced=advance_deuteros_amiga_title_post_command_nested_loop(); break;
            case Action::selected_stream: advanced=advance_deuteros_amiga_title_post_command_selected_stream(); break;
            case Action::descriptor_loop: advanced=advance_deuteros_amiga_title_post_command_descriptor_loop(); break;
            case Action::repeated_nested: advanced=advance_deuteros_amiga_title_post_adjusted_repeated_nested_loop(); break;
            case Action::caller_indirect: advanced=advance_deuteros_amiga_title_post_adjusted_caller_indirect(); break;
            case Action::tail_subroutine: advanced=advance_deuteros_amiga_title_tail_subroutine(); break;
            case Action::profile_two: advanced=advance_deuteros_amiga_title_profile_two_bootstrap(); break;
            case Action::none: {
                const auto main = drive_deuteros_amiga_main_stage(1);
                if (main.steps == 1 && main.accepted) continue;
                if (!main.accepted && !main.error.empty()) {
                    advanced.error = main.error;
                } else {
                    // The coarse title checkpoint is intentionally sparse at
                    // early main-stage service waits. Preserve the native
                    // driver's exact instruction boundary for the outward
                    // diagnostics instead of reporting an ambiguous zero.
                    external_stop_override = main.stop_before_address;
                    deterministic = false;
                }
                break;
            }}
        } else deterministic = false;
        if (!deterministic) {
            result.stop_reason = DeuterosAmigaSessionStopReason::external_observation;
            if (external_stop_override != 0) result.stop_before_address = external_stop_override;
            else if (const auto checkpoint=deuteros_amiga_title_dependency_chain_checkpoint())
                result.stop_before_address=checkpoint->stop_before_address;
            return result;
        }
        if (!advanced.accepted) {
            result.accepted=false;
            result.stop_reason=DeuterosAmigaSessionStopReason::failed;
            result.error=advanced.error;
            return result;
        }
    }
    result.stop_reason=DeuterosAmigaSessionStopReason::step_limit;
    if (const auto checkpoint=deuteros_amiga_title_dependency_chain_checkpoint())
        result.stop_before_address=checkpoint->stop_before_address;
    return result;
    } catch (const std::exception& exception) {
        result.accepted=false;
        result.stop_reason=DeuterosAmigaSessionStopReason::failed;
        result.error=exception.what();
        return result;
    }
}

std::optional<std::uint64_t>
ReleaseRuntimeCoordinator::deuteros_amiga_worker_scenario_generation() const {
    if (active_runtime_generation_ == 0 || !active_ || !active_media_ || !deuteros_amiga_
        || !session_snapshot_ || session_snapshot_->game != Game::deuteros
        || session_snapshot_->platform != Platform::amiga
        || session_snapshot_->release_sha256 != active_->release.sha256
        || active_->release.game != Game::deuteros
        || active_->release.platform != Platform::amiga) {
        return std::nullopt;
    }
    return active_runtime_generation_;
}

DeuterosAmigaWorkerScenarioResult
ReleaseRuntimeCoordinator::evaluate_deuteros_amiga_worker_scenario(
    const std::uint64_t generation, std::string scenario_label,
    const std::uint32_t memory_base_address,
    const std::span<const std::uint8_t> hypothetical_memory) const {
    DeuterosAmigaWorkerScenarioResult result;
    constexpr std::size_t maximum_scenario_bytes = 64U * 1024U;
    const auto current_generation = deuteros_amiga_worker_scenario_generation();
    if (!current_generation || generation != *current_generation) {
        result.error = "Deuteros worker scenario requires the current active runtime generation";
        return result;
    }
    if (scenario_label.empty() || scenario_label.size() > 80
        || !std::all_of(scenario_label.begin(), scenario_label.end(), [](const char value) {
            const auto c = static_cast<unsigned char>(value);
            return c >= 0x20U && c <= 0x7eU;
        })) {
        result.error = "Deuteros worker scenario requires a short printable hypothetical label";
        return result;
    }
    if (hypothetical_memory.empty() || hypothetical_memory.size() > maximum_scenario_bytes) {
        result.error = "Deuteros worker scenario memory is empty or exceeds its 64 KiB bound";
        return result;
    }
    if (static_cast<std::uint64_t>(memory_base_address) + hypothetical_memory.size()
        > (std::uint64_t{1} << 32U)) {
        result.error = "Deuteros worker scenario range exceeds the 32-bit address space";
        return result;
    }
    try {
        const auto worker = deuteros_amiga_->installed_interrupt_worker();
        const auto translated = evaluate_deuteros_amiga_installed_interrupt_worker(
            worker, memory_base_address, hypothetical_memory);
        result.accepted = true;
        result.generation = generation;
        result.scenario_label = std::move(scenario_label);
        result.worker_sha256 = worker.raw_sha256;
        result.memory_base_address = translated.memory_base_address;
        result.register_writes = translated.register_writes;
    } catch (const std::exception& exception) {
        result.error = exception.what();
    }
    return result;
}

DeuterosAmigaInterruptWorkerObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_interrupt_worker(
    DeuterosAmigaInterruptWorkerEntryObservation observation) {
    DeuterosAmigaInterruptWorkerObservationResult result;
    if (!active_ || !active_media_ || !deuteros_amiga_ || !session_snapshot_
        || !native_runtime_memory_ || session_snapshot_->game != Game::deuteros
        || session_snapshot_->platform != Platform::amiga
        || session_snapshot_->release_sha256 != active_->release.sha256
        || active_->release.game != Game::deuteros
        || active_->release.platform != Platform::amiga) {
        result.error = "Deuteros interrupt worker requires the active owned Amiga runtime";
        return result;
    }
    if (observation.generation != active_runtime_generation_
        || observation.trace_sequence == 0
        || observation.trace_sequence <= deuteros_amiga_interrupt_worker_last_sequence_
        || observation.instruction_address != 0x22816
        || (observation.stack_pointer & 1U) != 0) {
        result.error = "Deuteros interrupt worker entry identity or sequence is invalid";
        return result;
    }
    std::uint32_t observed_return_address = 0;
    for (const auto byte : observation.return_address_bytes) {
        observed_return_address = (observed_return_address << 8U) | byte;
    }
    if (observed_return_address != 0x224eeU) {
        result.error = "Deuteros interrupt worker entry lacks its observed nested-BSR return address";
        return result;
    }
    if (observation.stack_pointer > std::numeric_limits<std::uint32_t>::max() - 3U) {
        result.error = "Deuteros interrupt worker stack return slot overflows native memory";
        return result;
    }
    try {
        auto next_memory = *native_runtime_memory_;
        const auto read = [&next_memory](const std::uint32_t address) {
            return next_memory.read_byte(
                {NativeRuntimeAddressSpace::linear, std::nullopt, address});
        };
        for (std::size_t index = 0; index < observation.return_address_bytes.size(); ++index) {
            const auto owned = read(observation.stack_pointer + static_cast<std::uint32_t>(index));
            if (!owned || *owned != observation.return_address_bytes[index]) {
                result.error = "Deuteros interrupt worker return bytes differ from owned stack memory";
                return result;
            }
        }
        const auto vector = next_memory.read_linear_range(0x6c, 4);
        std::uint32_t vector_target = 0;
        if (vector) {
            for (const auto byte : *vector) {
                vector_target = (vector_target << 8U) | byte;
            }
        }
        if (!vector || vector_target != 0x224ccU) {
            result.error = "Deuteros interrupt vector does not point to the admitted $224cc handler";
            return result;
        }

        constexpr std::uint32_t stage_base = 0x20000;
        constexpr std::size_t stage_length = 0x4200;
        constexpr std::string_view worker_call_sha256 =
            "874cf9ebfc8984141de5733d5ad5615ccec7ebd1e60b51776b5b9da8c52c9074";
        const auto stage = deuteros_amiga_->bootstrap_profile_payload(
            stage_base, stage_length, 0x5800);
        if (stage.size() != stage_length
            || to_hex(sha256(stage.subspan(0x24cc, 0x1e)))
                != "67858c74d3f4e217fd0797f2415989c7a309d385479512ac7b57759a557b2663"
            || to_hex(sha256(stage.subspan(0x2816, 0x1d2)))
                != "661854d6976ab520b0398e2545003d3fe59692fc0de54f0f810f379cf25ccaf8"
            || to_hex(sha256(stage.subspan(0x24ea, 4))) != worker_call_sha256) {
            result.error = "Deuteros interrupt handler or worker bytes failed hash-bound admission";
            return result;
        }
        constexpr std::array<std::pair<std::size_t, std::size_t>, 3> resident_code_ranges{{
            {0x24cc, 0x1e}, {0x24ea, 4}, {0x2816, 0x1d2}}};
        for (const auto& [offset, length] : resident_code_ranges) {
            for (std::size_t index = 0; index < length; ++index) {
                const auto current = read(stage_base + static_cast<std::uint32_t>(offset + index));
                if (!current || *current != stage[offset + index]) {
                    result.error = "Deuteros interrupt code is not present in owned runtime memory";
                    return result;
                }
            }
        }

        const auto worker = deuteros_amiga_->installed_interrupt_worker();
        const auto translated = evaluate_deuteros_amiga_installed_interrupt_worker_sparse(
            worker, read);
        if (!translated.memory_writes.empty()) {
            NativeRuntimeEffectBatch batch{
                "deuteros-amiga-interrupt-worker-" + std::to_string(observation.generation)
                    + "-" + std::to_string(observation.trace_sequence), true, {}};
            batch.effects.reserve(translated.memory_writes.size());
            for (const auto& write : translated.memory_writes) {
                batch.effects.push_back({batch.effects.size() + 1,
                    {NativeRuntimeAddressSpace::linear, std::nullopt, write.address},
                    MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian,
                    write.value});
            }
            const auto applied = next_memory.apply(batch);
            if (!applied.accepted) {
                result.error = applied.error;
                return result;
            }
        }
        result.accepted = true;
        result.generation = observation.generation;
        result.trace_sequence = observation.trace_sequence;
        result.worker_sha256 = worker.raw_sha256;
        result.memory_byte_writes = translated.memory_writes.size();
        result.register_writes = translated.register_writes;
        *native_runtime_memory_ = std::move(next_memory);
        deuteros_amiga_interrupt_worker_last_sequence_ = observation.trace_sequence;
    } catch (const std::exception& exception) {
        result.error = exception.what();
    }
    return result;
}

ActiveNativeSessionDriveResult
ReleaseRuntimeCoordinator::drive_active_native_session(const std::uint32_t step_limit) {
    ActiveNativeSessionDriveResult result;
    if (!session_snapshot_) {
        result.error = "Active native session drive requires an admitted session";
        return result;
    }

    switch (session_snapshot_->kind) {
    case RuntimeSessionKind::millennium_dos_sound_driver_boundary:
    case RuntimeSessionKind::millennium_dos_title:
        result.driver = ActiveNativeSessionDriver::millennium_dos;
        result.millennium_dos = drive_millennium_dos_session(step_limit);
        return result;

    case RuntimeSessionKind::deuteros_amiga_title_stage:
    case RuntimeSessionKind::deuteros_amiga_title_program_entry:
        result.driver = ActiveNativeSessionDriver::deuteros_amiga;
        result.deuteros_amiga = drive_deuteros_amiga_session(step_limit);
        return result;

    default:
        result.error = "Active native session has no deterministic driver: "
            + std::string(runtime_session_kind_label(session_snapshot_->kind));
        return result;
    }
}

std::optional<std::vector<float>>
ReleaseRuntimeCoordinator::render_deuteros_amiga_opening_audio(const std::size_t frames) {
    if (!session_snapshot_ || session_snapshot_->kind != RuntimeSessionKind::deuteros_amiga_opening
        || !deuteros_amiga_paula_ || !deuteros_amiga_paula_->has_active_channels()) {
        return std::nullopt;
    }
    return deuteros_amiga_paula_->render(frames);
}

std::optional<DeuterosAmigaNativeAudioCheckpoint>
ReleaseRuntimeCoordinator::deuteros_amiga_native_audio_checkpoint() const {
    if(!active_||!session_snapshot_
        ||session_snapshot_->kind!=RuntimeSessionKind::deuteros_amiga_title_stage)
        return std::nullopt;
    return deuteros_amiga_native_audio_checkpoint_;
}

std::optional<std::vector<float>>
ReleaseRuntimeCoordinator::render_deuteros_amiga_native_audio(const std::size_t frames){
    if(!active_||!session_snapshot_
        ||session_snapshot_->kind!=RuntimeSessionKind::deuteros_amiga_title_stage
        ||!deuteros_amiga_native_audio_checkpoint_||!deuteros_amiga_native_audio_mixer_
        ||!deuteros_amiga_native_audio_mixer_->audible())return std::nullopt;
    auto rendered=deuteros_amiga_native_audio_mixer_->render(frames);
    if(rendered.empty())return std::nullopt;
    return rendered;
}

std::optional<DeuterosAmigaOpeningCheckpoint>
ReleaseRuntimeCoordinator::deuteros_amiga_opening_checkpoint() const {
    if (!session_snapshot_ || session_snapshot_->kind != RuntimeSessionKind::deuteros_amiga_opening
        || !deuteros_amiga_) return std::nullopt;
    return deuteros_amiga_->checkpoint();
}

std::optional<DeuterosAmigaOpeningPresentationSnapshot>
ReleaseRuntimeCoordinator::deuteros_amiga_opening_presentation() const {
    if (!session_snapshot_ || session_snapshot_->kind != RuntimeSessionKind::deuteros_amiga_opening
        || !deuteros_amiga_) return std::nullopt;
    const auto checkpoint = deuteros_amiga_->checkpoint();
    if (!checkpoint) return std::nullopt;
    return DeuterosAmigaOpeningPresentationSnapshot{
        *checkpoint,
        deuteros_amiga_->palette_index(),
        deuteros_amiga_->active_channel_count(),
        deuteros_amiga_->frame_composed_on_last_tick(),
        deuteros_amiga_->rgba_frame(),
        {deuteros_amiga_->admitted_game_text().begin(),
            deuteros_amiga_->admitted_game_text().end()},
    };
}

std::optional<DeuterosAmigaTitleStageBoundarySnapshot>
ReleaseRuntimeCoordinator::deuteros_amiga_title_stage_boundary() const {
    if (!session_snapshot_ || session_snapshot_->kind != RuntimeSessionKind::deuteros_amiga_title_stage
        || !deuteros_amiga_ || !deuteros_amiga_->title_stage_session()) return std::nullopt;
    const auto& title_stage = *deuteros_amiga_->title_stage_session();
    return DeuterosAmigaTitleStageBoundarySnapshot{
        title_stage.stage(),
        title_stage.original_sha256(),
        title_stage.entry_prefix_state(),
        title_stage.exec_prelude(),
        title_stage.local_prefix_executed(),
        title_stage.graphics_setup_palette_evidence(),
        deuteros_amiga_->alternate_renderer_trace(),
        {deuteros_amiga_->admitted_game_text().begin(),
            deuteros_amiga_->admitted_game_text().end()},
    };
}

std::optional<DeuterosAmigaTitleDependencyChainCheckpoint>
ReleaseRuntimeCoordinator::deuteros_amiga_title_dependency_chain_checkpoint() const {
    if (!session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::deuteros_amiga_title_stage
        || !deuteros_amiga_ || !deuteros_amiga_->title_stage_session()) return std::nullopt;
    const auto& title = *deuteros_amiga_->title_stage_session();
    DeuterosAmigaTitleDependencyChainCheckpoint result;
    result.title_stage_sha256 = title.original_sha256();
    result.exec = title.exec_boundary();
    result.native_exec_compatibility =
        deuteros_amiga_title_exec_compatibility_checkpoint();
    if (deuteros_amiga_graphics_eon_compatibility_
        && deuteros_amiga_graphics_eon_compatibility_->checkpoint().generation
            == active_runtime_generation_) {
        result.native_graphics_compatibility =
            deuteros_amiga_graphics_eon_compatibility_->checkpoint();
    }
    if (deuteros_amiga_post_exec_graphics_eon_compatibility_
        && deuteros_amiga_post_exec_graphics_eon_compatibility_->checkpoint().generation
            == active_runtime_generation_) {
        result.native_post_exec_graphics_compatibility =
            deuteros_amiga_post_exec_graphics_eon_compatibility_->checkpoint();
    }
    if (deuteros_amiga_title_startup_eon_compatibility_
        && deuteros_amiga_title_startup_eon_compatibility_->checkpoint().generation
            == active_runtime_generation_) {
        result.native_title_startup_compatibility =
            deuteros_amiga_title_startup_eon_compatibility_->checkpoint();
    }
    if (deuteros_amiga_title_initializer_eon_checkpoint_
        && deuteros_amiga_title_initializer_eon_checkpoint_->generation
            == active_runtime_generation_) {
        result.native_title_initializer_compatibility =
            deuteros_amiga_title_initializer_eon_checkpoint_;
    }
    if (deuteros_amiga_input_device_eon_compatibility_
        && deuteros_amiga_input_device_eon_compatibility_->checkpoint().generation
            == active_runtime_generation_) {
        result.native_input_device_compatibility =
            deuteros_amiga_input_device_eon_compatibility_->checkpoint();
    }
    if (deuteros_amiga_input_selection_eon_compatibility_
        && deuteros_amiga_input_selection_eon_compatibility_->checkpoint().generation
            == active_runtime_generation_) {
        result.native_input_selection_compatibility =
            deuteros_amiga_input_selection_eon_compatibility_->checkpoint();
    }
    if (deuteros_amiga_response_queue_eon_compatibility_
        && deuteros_amiga_response_queue_eon_compatibility_->checkpoint().generation
            == active_runtime_generation_) {
        result.native_response_queue_compatibility =
            deuteros_amiga_response_queue_eon_compatibility_->checkpoint();
    }
    if (deuteros_amiga_find_task_eon_compatibility_
        && deuteros_amiga_find_task_eon_compatibility_->checkpoint().generation
            == active_runtime_generation_) {
        result.native_find_task_compatibility =
            deuteros_amiga_find_task_eon_compatibility_->checkpoint();
    }
    if (deuteros_amiga_add_port_eon_compatibility_
        && deuteros_amiga_add_port_eon_compatibility_->checkpoint().generation
            == active_runtime_generation_) {
        result.native_add_port_compatibility =
            deuteros_amiga_add_port_eon_compatibility_->checkpoint();
    }
    if (deuteros_amiga_trackdisk_eon_checkpoint_
        && deuteros_amiga_trackdisk_eon_checkpoint_->generation == active_runtime_generation_) {
        result.native_trackdisk_compatibility = deuteros_amiga_trackdisk_eon_checkpoint_;
    }
    if (const auto* open = title.open_library_boundary()) result.open_library = *open;
    if (const auto* custom = title.custom_chip_boundary()) {
        result.custom_chip_boundary_present = true;
        result.observed_custom_chip_write_count = custom->observed_write_count();
        result.custom_chip_complete = custom->complete();
        result.callback_exec_return_observed = custom->observed_exec_return().has_value();
        result.stop_before_address = custom->stop_before_address();
    } else if (result.open_library) {
        result.stop_before_address = result.open_library->stop_before_address;
    } else {
        result.stop_before_address = result.exec.stop_before_address;
    }
    result.service_setup_boundary_armed = result.callback_exec_return_observed;
    result.service_setup_local_plan = deuteros_amiga_title_service_setup_plan_;
    result.second_service_local_plan = deuteros_amiga_title_second_service_plan_;
    result.third_service_local_plan = deuteros_amiga_title_third_service_plan_;
    result.fourth_service_local_plan = deuteros_amiga_title_fourth_service_plan_;
    result.fifth_service_local_plan = deuteros_amiga_title_fifth_service_plan_;
    if (result.fifth_service_local_plan) result.stop_before_address=result.fifth_service_local_plan->stop_before_address;
    else if (result.fourth_service_local_plan) result.stop_before_address=result.fourth_service_local_plan->stop_before_address;
    else if (result.third_service_local_plan) {
        result.stop_before_address = result.third_service_local_plan->stop_before_address;
    } else if (result.second_service_local_plan) {
        result.stop_before_address = result.second_service_local_plan->stop_before_address;
    } else if (result.service_setup_local_plan) {
        result.stop_before_address = result.service_setup_local_plan->stop_before_address;
    } else if (result.service_setup_boundary_armed) {
        result.stop_before_address = 0x206d4;
    }
    result.main_stage_loop_prepare=title.main_stage_loop_prepare_body_plan();
    result.main_stage_loop_graphics=title.main_stage_loop_graphics_plan();
    result.main_stage_initial_resource_index=deuteros_amiga_->main_stage_initial_resource_index();
    result.main_stage_state=title.main_stage_state();
    if(result.main_stage_loop_graphics){
        const auto& plan=*result.main_stage_loop_graphics;
        result.stop_before_address=plan.pending_read_instruction!=0
            ?plan.pending_read_instruction:(plan.next_instruction_address!=0
                ?plan.next_instruction_address:plan.next_call_address);
    }else if(result.main_stage_loop_prepare){
        result.stop_before_address=result.main_stage_loop_prepare->next_call_address;
    }
    if (result.native_exec_compatibility
        && result.exec.state == DeuterosAmigaTitleExecBoundaryState::awaiting_exec_base_read) {
        result.stop_before_address =
            result.native_exec_compatibility->stop_before_address;
    }
    if (result.native_graphics_compatibility) {
        result.stop_before_address =
            result.native_graphics_compatibility->stop_before_address;
    }
    if (result.native_title_startup_compatibility) {
        result.stop_before_address =
            result.native_title_startup_compatibility->stop_before_address;
    }
    if (result.native_input_device_compatibility) {
        result.stop_before_address =
            result.native_input_device_compatibility->stop_before_address;
    }
    if (result.native_find_task_compatibility) {
        result.stop_before_address =
            result.native_find_task_compatibility->stop_before_address;
    }
    if (result.native_add_port_compatibility) {
        result.stop_before_address =
            result.native_add_port_compatibility->continuation_address;
    }
    if (result.native_trackdisk_compatibility) {
        result.stop_before_address =
            result.native_trackdisk_compatibility->stop_before_address;
    }
    return result;
}

std::optional<DeuterosAmigaTitleExecCompatibilityCheckpoint>
ReleaseRuntimeCoordinator::deuteros_amiga_title_exec_compatibility_checkpoint() const {
    if (!active_ || active_runtime_generation_ == 0 || !session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::deuteros_amiga_title_stage
        || !deuteros_amiga_exec_compatibility_
        || deuteros_amiga_exec_compatibility_->context().generation
            != active_runtime_generation_) {
        return std::nullopt;
    }
    return DeuterosAmigaTitleExecCompatibilityCheckpoint{
        active_runtime_generation_,
        DeuterosAmigaTitleExecCompatibilityState::stopped_before_open_library,
        0x4046c,
        DeuterosAmigaExecCompatibilityProvenance::eon_native_kickstart_13_subset,
        DeuterosAmigaExecCompatibilityInitialProfile::title_user_mode_entry,
        deuteros_amiga_exec_compatibility_->context()};
}

std::optional<DeuterosAmigaBootstrapFrameSnapshot>
ReleaseRuntimeCoordinator::deuteros_amiga_bootstrap_frame() const {
    if (!active_ || !session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::deuteros_amiga_title_stage) {
        return std::nullopt;
    }
    return deuteros_amiga_bootstrap_frame_;
}

DeuterosAmigaMainStageFrame
ReleaseRuntimeCoordinator::deuteros_amiga_main_stage_frame() const {
    if (!active_ || !session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::deuteros_amiga_title_stage) {
        return {};
    }
    return deuteros_amiga_main_stage_frame_;
}

std::optional<DeuterosAmigaTitleProgramEntrySnapshot>
ReleaseRuntimeCoordinator::deuteros_amiga_title_program_entry() const {
    if (!active_ || !session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::deuteros_amiga_title_program_entry) {
        return std::nullopt;
    }
    return deuteros_amiga_title_program_entry_;
}

DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::advance_deuteros_amiga_title_program_entry() {
    DeuterosAmigaTitleDependencyObservationResult result;
    if (!active_ || !session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::deuteros_amiga_title_program_entry
        || !deuteros_amiga_ || !native_runtime_memory_ || !deuteros_amiga_title_program_entry_) {
        result.error = "Deuteros title program entry requires its active owned boundary";
        return result;
    }
    try {
        auto memory = *native_runtime_memory_;
        const auto profile=deuteros_amiga_title_program_entry_->profile;
        const auto prefix=deuteros_amiga_->prepare_title_stage_program_entry(profile);
        if(!prefix)
            throw std::runtime_error("Deuteros profile-selected title entry was not admitted");
        const auto transaction=prepare_deuteros_amiga_title_program_entry_transaction(
            *deuteros_amiga_title_program_entry_,memory,*prefix);
        if(!transaction.accepted)throw std::runtime_error(transaction.error);
        const auto applied=memory.apply(transaction.batch);
        if(!applied.accepted)throw std::runtime_error(applied.error);

        const auto committed=deuteros_amiga_->commit_title_stage_program_entry(profile);
        if(!committed||*committed!=*prefix)
            throw std::runtime_error("Deuteros profile-selected title entry changed before commit");
        *native_runtime_memory_=std::move(memory);
        deuteros_amiga_title_program_entry_.reset();
        deuteros_amiga_title_load_copy_.reset();
        deuteros_amiga_title_load_copy_generation_=0;
        deuteros_amiga_title_command_generation_=0;
        deuteros_amiga_title_service_setup_plan_.reset();
        deuteros_amiga_title_second_service_plan_.reset();
        deuteros_amiga_title_third_service_plan_.reset();
        deuteros_amiga_title_fourth_service_plan_.reset();
        deuteros_amiga_title_fifth_service_plan_.reset();
        deuteros_amiga_title_planar_base_.reset();
        deuteros_amiga_title_planar_generation_=0;
        deuteros_amiga_title_planar_surface_.reset();
        deuteros_amiga_title_display_trace_.reset();
        session_snapshot_=make_runtime_session_snapshot(*active_,RuntimeSessionKind::deuteros_amiga_title_stage);
        result.accepted=true;
    }catch(const std::exception& e){result.error=e.what();}
    return result;
}

#define EON_DEUTEROS_TITLE_ADVANCE(name, expression) \
DeuterosAmigaTitleDependencyObservationResult ReleaseRuntimeCoordinator::name { \
    DeuterosAmigaTitleDependencyObservationResult result; \
    if (!session_snapshot_ || session_snapshot_->kind != RuntimeSessionKind::deuteros_amiga_title_stage || !deuteros_amiga_) { result.error="Deuteros title observation requires the active title stage"; return result; } \
    try { if (!(expression)) { result.error="Deuteros title observation did not match the next owned boundary"; return result; } result.accepted=true; } \
    catch(const std::exception& e) { result.error=std::string("Deuteros title observation rejected: ")+e.what(); } return result; }
EON_DEUTEROS_TITLE_ADVANCE(advance_deuteros_amiga_title_local_prefix(), deuteros_amiga_->advance_title_local_prefix())
EON_DEUTEROS_TITLE_ADVANCE(observe_deuteros_amiga_title_exec_return(const DeuterosAmigaObservedExecReturn o), deuteros_amiga_->observe_title_exec_return(o))
EON_DEUTEROS_TITLE_ADVANCE(observe_deuteros_amiga_title_open_library_return(const DeuterosAmigaObservedOpenLibraryReturn o), deuteros_amiga_->observe_title_open_library_return(o))
EON_DEUTEROS_TITLE_ADVANCE(observe_deuteros_amiga_title_callback_exec_return(const DeuterosAmigaObservedCallbackExecReturn o), deuteros_amiga_->observe_title_callback_exec_return(o))
#undef EON_DEUTEROS_TITLE_ADVANCE

DeuterosAmigaTitleExecCompatibilityAdvanceResult
ReleaseRuntimeCoordinator::advance_deuteros_amiga_title_exec_compatibility() {
    DeuterosAmigaTitleExecCompatibilityAdvanceResult result;
    const auto fail = [&](const char* message) {
        result.error = message;
        return result;
    };
    if (!active_ || active_runtime_generation_ == 0 || !session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::deuteros_amiga_title_stage
        || !deuteros_amiga_ || !deuteros_amiga_->title_stage_session()) {
        return fail("Deuteros native Exec compatibility requires the active title stage");
    }
    if (deuteros_amiga_exec_compatibility_) {
        result.accepted = true;
        result.checkpoint = deuteros_amiga_title_exec_compatibility_checkpoint();
        return result;
    }

    const auto& title = *deuteros_amiga_->title_stage_session();
    const auto& boundary = title.exec_boundary();
    if (!title.local_prefix_executed()
        || boundary.state != DeuterosAmigaTitleExecBoundaryState::awaiting_exec_base_read
        || boundary.stop_before_address != 0x40456
        || boundary.observed_returns[0] || boundary.observed_returns[1]
        || title.exec_prelude().entry_address != 0x40450
        || title.exec_prelude().stack_pointer_value != 0x40b62) {
        return fail("Deuteros native Exec compatibility requires the admitted local prefix before the first Exec call");
    }

    try {
        // This is a fixed Eon startup profile for the hash-locked title route,
        // not an asserted capture snapshot. User mode is the route admitted by
        // the retained title captures; the exact local prefix supplies A7.
        DeuterosAmigaExecCompatibilityService pending({
            active_runtime_generation_, 0, 0x40b62, std::nullopt, 0x40b62,
            std::nullopt, 0x0010});
        const auto super = pending.execute_super_state(
            {1, 0x4045a, -0x96, 0x4045e, 0});
        if (!super.accepted)
            throw std::runtime_error(super.error);
        const auto user = pending.execute_user_state(
            {2, 0x40468, -0x9c, 0x4046c, 0x7fff0});
        if (!user.accepted)
            throw std::runtime_error(user.error);

        deuteros_amiga_exec_compatibility_ = std::move(pending);
        result.accepted = true;
        result.checkpoint = deuteros_amiga_title_exec_compatibility_checkpoint();
    } catch (const std::exception& error) {
        result.error = std::string("Deuteros native Exec compatibility rejected: ")
            + error.what();
    }
    return result;
}

DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::advance_deuteros_amiga_title_graphics_eon_compatibility() {
    DeuterosAmigaTitleDependencyObservationResult result;
    if (!active_ || active_runtime_generation_ == 0 || !session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::deuteros_amiga_title_stage
        || !deuteros_amiga_ || !deuteros_amiga_->title_stage_session()
        || !native_runtime_memory_ || !deuteros_amiga_exec_compatibility_) {
        result.error = "Deuteros Eon graphics capability requires the active native Exec route";
        return result;
    }
    if (deuteros_amiga_graphics_eon_compatibility_) {
        result.accepted = deuteros_amiga_graphics_eon_compatibility_->checkpoint().generation
            == active_runtime_generation_;
        if (!result.accepted) result.error = "Deuteros Eon graphics capability is stale";
        return result;
    }
    const auto& title = *deuteros_amiga_->title_stage_session();
    const auto& exec = title.exec_boundary();
    if (!title.local_prefix_executed()
        || exec.state != DeuterosAmigaTitleExecBoundaryState::awaiting_exec_base_read
        || exec.stop_before_address != 0x40456
        || exec.observed_returns[0] || exec.observed_returns[1]
        || deuteros_amiga_exec_compatibility_->context().generation
            != active_runtime_generation_
        || deuteros_amiga_exec_compatibility_->context().last_sequence != 2) {
        result.error = "Deuteros Eon graphics capability requires the untouched native Exec boundary";
        return result;
    }
    try {
        DeuterosAmigaGraphicsEonCompatibilityService pending(
            active_runtime_generation_, title.graphics_setup(),
            title.display_clear(), *native_runtime_memory_);
        auto memory = *native_runtime_memory_;
        const auto applied = memory.apply(pending.effects());
        if (!applied.accepted) throw std::runtime_error(applied.error);
        deuteros_amiga_graphics_eon_compatibility_ = std::move(pending);
        *native_runtime_memory_ = std::move(memory);
        result.accepted = true;
    } catch (const std::exception& error) {
        result.error = std::string("Deuteros Eon graphics capability rejected: ")
            + error.what();
    }
    return result;
}

DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::advance_deuteros_amiga_post_exec_graphics_eon_compatibility() {
    DeuterosAmigaTitleDependencyObservationResult result;
    if (!active_ || active_runtime_generation_ == 0 || !session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::deuteros_amiga_title_stage
        || !deuteros_amiga_ || !deuteros_amiga_->title_stage_session()
        || !native_runtime_memory_ || !deuteros_amiga_trackdisk_eon_checkpoint_
        || deuteros_amiga_trackdisk_eon_checkpoint_->generation != active_runtime_generation_
        || !deuteros_amiga_trackdisk_eon_checkpoint_->opened
        || deuteros_amiga_trackdisk_eon_checkpoint_->stop_before_address != 0x404ce) {
        result.error = "Deuteros post-Exec Eon graphics requires the owned startup checkpoint";
        return result;
    }
    if (deuteros_amiga_post_exec_graphics_eon_compatibility_) {
        result.accepted = deuteros_amiga_post_exec_graphics_eon_compatibility_->checkpoint()
            .generation == active_runtime_generation_;
        if (!result.accepted) result.error = "Deuteros post-Exec graphics checkpoint is stale";
        return result;
    }
    try {
        const auto& disk = deuteros_amiga_->system_disk();
        const auto& plan = deuteros_amiga_->load_plan();
        const auto graphics = parse_deuteros_amiga_title_post_exec_graphics_vector_profile(
            disk, plan);
        const auto state_init = parse_deuteros_amiga_title_post_exec_state_init_profile(
            disk, plan);
        DeuterosAmigaPostExecGraphicsEonCompatibilityService pending(
            active_runtime_generation_, graphics, state_init, *native_runtime_memory_);
        auto memory = *native_runtime_memory_;
        const auto applied = memory.apply(pending.effects());
        if (!applied.accepted) throw std::runtime_error(applied.error);
        deuteros_amiga_post_exec_graphics_eon_compatibility_ = std::move(pending);
        *native_runtime_memory_ = std::move(memory);
        result.accepted = true;
    } catch (const std::exception& error) {
        result.error = std::string("Deuteros post-Exec Eon graphics rejected: ")
            + error.what();
    }
    return result;
}

DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::advance_deuteros_amiga_title_startup_eon_compatibility() {
    DeuterosAmigaTitleDependencyObservationResult result;
    if (!active_ || active_runtime_generation_ == 0 || !session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::deuteros_amiga_title_stage
        || !deuteros_amiga_ || !deuteros_amiga_->title_stage_session()
        || !native_runtime_memory_ || !deuteros_amiga_graphics_eon_compatibility_) {
        result.error = "Deuteros Eon title startup requires the active graphics subset";
        return result;
    }
    if (deuteros_amiga_title_startup_eon_compatibility_) {
        result.accepted = deuteros_amiga_title_startup_eon_compatibility_->checkpoint().generation
            == active_runtime_generation_;
        if (!result.accepted) result.error = "Deuteros Eon title startup checkpoint is stale";
        return result;
    }
    const auto& title = *deuteros_amiga_->title_stage_session();
    try {
        DeuterosAmigaTitleStartupEonCompatibilityService pending(
            active_runtime_generation_, deuteros_amiga_graphics_eon_compatibility_->checkpoint(),
            title.original_sha256(), title.profile(), title.callback_registration_profile(),
            *native_runtime_memory_);
        auto memory = *native_runtime_memory_;
        const auto applied = memory.apply(pending.effects());
        if (!applied.accepted) throw std::runtime_error(applied.error);
        const auto add_port = memory.apply(pending.add_port_effects(
            title.callback_registration_profile(), memory));
        if (!add_port.accepted) throw std::runtime_error(add_port.error);
        pending.mark_add_port_committed();
        DeuterosAmigaInputDeviceEonCompatibilityService input_device(
            active_runtime_generation_, title.callback_registration_profile());
        const auto opened = input_device.open_device({
            pending.checkpoint().open_device_call_address,
            pending.checkpoint().open_device_exec_vector,
            pending.checkpoint().open_device_name_address,
            pending.checkpoint().open_device_request_address,
            pending.checkpoint().open_device_d0,
            pending.checkpoint().open_device_d1,
            pending.checkpoint().open_device_return_address});
        if (!opened.accepted) throw std::runtime_error(opened.error);
        const auto handler = input_device.add_handler({
            0x1f04e, -0x1ce, 0x1eefa, 9, 0x1ef48, 0x1f056, 0x1ef40, 127,
            0x1f052});
        if (!handler.accepted) throw std::runtime_error(handler.error);
        DeuterosAmigaInputSelectionEonCompatibilityService selection_service(
            active_runtime_generation_);
        auto action_dispatch_profile = parse_deuteros_amiga_title_action_dispatch_profile(
            deuteros_amiga_->system_disk(), deuteros_amiga_->load_plan());
        DeuterosAmigaTitleHitSelectionEonCompatibilityService hit_selection_service(
            active_runtime_generation_);
        DeuterosAmigaResponseQueueEonCompatibilityService response_queue(
            active_runtime_generation_, title.response_queue_profile());
        deuteros_amiga_title_startup_eon_compatibility_ = std::move(pending);
        deuteros_amiga_input_device_eon_compatibility_ = std::move(input_device);
        deuteros_amiga_input_selection_eon_compatibility_ = std::move(selection_service);
        deuteros_amiga_title_action_dispatch_profile_ = std::move(action_dispatch_profile);
        deuteros_amiga_title_hit_selection_eon_compatibility_ =
            std::move(hit_selection_service);
        deuteros_amiga_response_queue_eon_compatibility_ = std::move(response_queue);
        *native_runtime_memory_ = std::move(memory);
        result.accepted = true;
    } catch (const std::exception& error) {
        result.error = std::string("Deuteros Eon title startup rejected: ") + error.what();
    }
    return result;
}

DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::advance_deuteros_amiga_find_task_eon_compatibility() {
    DeuterosAmigaTitleDependencyObservationResult result;
    if (!active_ || active_runtime_generation_ == 0 || !session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::deuteros_amiga_title_stage
        || !deuteros_amiga_ || !deuteros_amiga_->title_stage_session()
        || !native_runtime_memory_ || !deuteros_amiga_title_startup_eon_compatibility_
        || !deuteros_amiga_input_device_eon_compatibility_
        || deuteros_amiga_title_startup_eon_compatibility_->checkpoint().generation
            != active_runtime_generation_
        || deuteros_amiga_input_device_eon_compatibility_->checkpoint().generation
            != active_runtime_generation_
        || !deuteros_amiga_input_device_eon_compatibility_->checkpoint().eon_handler_registered) {
        result.error = "Deuteros Eon FindTask continuation requires the active Eon title-startup route";
        return result;
    }
    if (deuteros_amiga_find_task_eon_compatibility_) {
        result.accepted = deuteros_amiga_find_task_eon_compatibility_->checkpoint().generation
            == active_runtime_generation_;
        if (!result.accepted) result.error = "Deuteros Eon FindTask checkpoint is stale";
        return result;
    }
    try {
        DeuterosAmigaFindTaskEonCompatibilityService pending(
            active_runtime_generation_, deuteros_amiga_->title_stage_session()->original_sha256(),
            *native_runtime_memory_);
        auto memory = *native_runtime_memory_;
        const auto executed = pending.execute_find_task_null(
            {0x206de, 4, -0x126, 0x206e2, 0}, memory);
        if (!executed.accepted) throw std::runtime_error(executed.error);
        deuteros_amiga_find_task_eon_compatibility_ = std::move(pending);
        *native_runtime_memory_ = std::move(memory);
        result.accepted = true;
    } catch (const std::exception& error) {
        result.error = std::string("Deuteros Eon FindTask continuation rejected: ")
            + error.what();
    }
    return result;
}

DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::advance_deuteros_amiga_add_port_eon_compatibility() {
    DeuterosAmigaTitleDependencyObservationResult result;
    if (!active_ || active_runtime_generation_ == 0 || !session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::deuteros_amiga_title_stage
        || !deuteros_amiga_ || !deuteros_amiga_->title_stage_session()
        || !native_runtime_memory_ || !deuteros_amiga_find_task_eon_compatibility_
        || deuteros_amiga_find_task_eon_compatibility_->checkpoint().generation
            != active_runtime_generation_) {
        result.error = "Deuteros Eon AddPort requires the active Eon FindTask checkpoint";
        return result;
    }
    if (deuteros_amiga_add_port_eon_compatibility_) {
        result.accepted = deuteros_amiga_add_port_eon_compatibility_->checkpoint().generation
            == active_runtime_generation_;
        if (!result.accepted) result.error = "Deuteros Eon AddPort checkpoint is stale";
        return result;
    }
    try {
        DeuterosAmigaAddPortEonCompatibilityService pending(
            active_runtime_generation_, deuteros_amiga_->title_stage_session()->original_sha256(),
            deuteros_amiga_find_task_eon_compatibility_->checkpoint(),
            *native_runtime_memory_);
        auto memory = *native_runtime_memory_;
        const auto executed = pending.execute_add_port(
            {0x2070c, 4, -0x162, 0x20710, 0x2061c}, memory);
        if (!executed.accepted) throw std::runtime_error(executed.error);
        deuteros_amiga_add_port_eon_compatibility_ = std::move(pending);
        *native_runtime_memory_ = std::move(memory);
        result.accepted = true;
    } catch (const std::exception& error) {
        result.error = std::string("Deuteros Eon AddPort continuation rejected: ")
            + error.what();
    }
    return result;
}

DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::advance_deuteros_amiga_trackdisk_eon_open_device() {
    DeuterosAmigaTitleDependencyObservationResult result;
    if (!active_ || active_runtime_generation_ == 0 || !session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::deuteros_amiga_title_stage
        || !deuteros_amiga_ || !deuteros_amiga_->title_stage_session()
        || !native_runtime_memory_ || !deuteros_amiga_add_port_eon_compatibility_
        || deuteros_amiga_add_port_eon_compatibility_->checkpoint().generation
            != active_runtime_generation_
        || deuteros_amiga_add_port_eon_compatibility_->checkpoint().continuation_address
            != 0x2072e) {
        result.error = "Deuteros Eon trackdisk OpenDevice requires the active AddPort checkpoint";
        return result;
    }
    if (deuteros_amiga_trackdisk_eon_checkpoint_) {
        result.accepted = deuteros_amiga_trackdisk_eon_checkpoint_->generation
                == active_runtime_generation_
            && deuteros_amiga_trackdisk_eon_checkpoint_->opened;
        if (!result.accepted) result.error = "Deuteros Eon trackdisk checkpoint is stale";
        return result;
    }

    try {
        constexpr std::string_view call_sha256 =
            "0a982fb16e92100a04d3528d727297363de61d99ac61f8a193c4ee6c55ac4888";
        constexpr std::string_view zero_return_body_sha256 =
            "e5f6841f53d99f63a4c4de84abc98d334f2a376cea4acbf279f5534c4e79b063";
        const auto call = native_runtime_memory_->read_linear_range(0x2072e, 8);
        const auto body = native_runtime_memory_->read_linear_range(0x20736, 64);
        if (!call || to_hex(sha256(*call)) != call_sha256
            || !body || to_hex(sha256(*body)) != zero_return_body_sha256) {
            throw std::runtime_error("Deuteros trackdisk OpenDevice source bytes changed");
        }
        constexpr std::string_view device_name = "trackdisk.device";
        const auto name = native_runtime_memory_->read_linear_range(0x206ac,
            device_name.size() + 1U);
        if (!name || name->size() != device_name.size() + 1U
            || !std::equal(device_name.begin(), device_name.end(), name->begin())
            || name->back() != 0) {
            throw std::runtime_error("Deuteros trackdisk OpenDevice name is not owned");
        }
        const auto request = native_runtime_memory_->read_linear_range(0x205e4, 0x34);
        const auto task = deuteros_amiga_find_task_eon_compatibility_
            ? std::optional{deuteros_amiga_find_task_eon_compatibility_->checkpoint()}
            : std::nullopt;
        const auto saved_task = task
            ? native_runtime_memory_->read_linear_range(task->saved_d0_address, 4)
            : std::optional<std::vector<std::uint8_t>>{};
        if (!request || (*request)[0x0e] != 0 || (*request)[0x0f] != 0x02
            || (*request)[0x10] != 0x06 || (*request)[0x11] != 0x1c
            || (*request)[0x14] != 0 || (*request)[0x15] != 0
            || (*request)[0x16] != 0 || (*request)[0x17] != 0
            || (*request)[0x18] != 0 || (*request)[0x19] != 0
            || (*request)[0x1a] != 0 || (*request)[0x1b] != 0
            || (*request)[0x1c] != 0 || (*request)[0x1d] != 0
            || (*request)[0x1e] != 0 || (*request)[0x1f] != 0
            || !task || task->generation != active_runtime_generation_
            || task->find_task_result == 0 || !saved_task || saved_task->size() != 4
            || (*saved_task)[0] != static_cast<std::uint8_t>(task->task_address >> 24U)
            || (*saved_task)[1] != static_cast<std::uint8_t>(task->task_address >> 16U)
            || (*saved_task)[2] != static_cast<std::uint8_t>(task->task_address >> 8U)
            || (*saved_task)[3] != static_cast<std::uint8_t>(task->task_address)) {
            throw std::runtime_error("Deuteros trackdisk OpenDevice request is unsupported");
        }
        for (const auto& range : std::array<std::pair<std::uint32_t, std::size_t>, 7>{{
                {0x20614, 4}, {0x20602, 1}, {0x2067e, 1}, {0x2067f, 1},
                {0x20680, 4}, {0x20685, 1}, {0x20686, 4}}}) {
            if (!native_runtime_memory_->read_linear_range(range.first, range.second)) {
                throw std::runtime_error("Deuteros trackdisk continuation memory is not owned");
            }
        }

        auto pending_service = deuteros_amiga_trackdisk_eon_compatibility_
            ? *deuteros_amiga_trackdisk_eon_compatibility_
            : DeuterosAmigaTrackdiskEonCompatibilityService(
                deuteros_amiga_->system_disk(), deuteros_amiga_->data_disk());
        const auto opened = pending_service.open_device({
            0x20732, -0x1bc, 0x206ac, device_name, 0x205e4, 0, 0, 0x20736});
        if (!opened.accepted) throw std::runtime_error(opened.error);

        auto memory = *native_runtime_memory_;
        NativeRuntimeEffectBatch batch{
            "deuteros-amiga-trackdisk-eon-open-zero-tail-"
                + std::to_string(active_runtime_generation_), true, {}};
        batch.effects = {
            {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20614},
                MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian,
                0xffffffffU},
            {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20602},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0},
            {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20680},
                MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian,
                0x206ac},
            {4, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x2067f},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0x7f},
            {5, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x2067e},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 4},
            {6, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20685},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 1},
            {7, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20686},
                MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian,
                task->task_address}};
        const auto applied = memory.apply(batch);
        if (!applied.accepted) throw std::runtime_error(applied.error);

        // Continue only through the hash-bound second MsgPort constructor and
        // local caller stores. The following unit-1 OpenDevice has no Eon
        // media/result contract, so stop immediately before that call.
        auto pending_add_port = *deuteros_amiga_add_port_eon_compatibility_;
        const auto second_add_port = pending_add_port.execute_second_add_port(
            {0x2077a, 4, -0x162, 0x2077e, 0x20676}, memory);
        if (!second_add_port.accepted) throw std::runtime_error(second_add_port.error);
        constexpr std::string_view second_call_sha256 =
            "0a982fb16e92100a04d3528d727297363de61d99ac61f8a193c4ee6c55ac4888";
        const auto second_call = memory.read_linear_range(0x2079c, 8);
        const auto second_name = memory.read_linear_range(0x206ac,
            device_name.size() + 1U);
        const auto second_request = memory.read_linear_range(0x2063e, 0x34);
        if (!second_call || to_hex(sha256(*second_call)) != second_call_sha256
            || !second_name || second_name->size() != device_name.size() + 1U
            || !std::equal(device_name.begin(), device_name.end(), second_name->begin())
            || second_name->back() != 0
            || !second_request || (*second_request)[0x0e] != 0
            || (*second_request)[0x0f] != 0x02 || (*second_request)[0x10] != 0x06
            || (*second_request)[0x11] != 0x76
            || (*second_request)[0x14] != 0 || (*second_request)[0x15] != 0
            || (*second_request)[0x16] != 0 || (*second_request)[0x17] != 0
            || (*second_request)[0x18] != 0 || (*second_request)[0x19] != 0
            || (*second_request)[0x1a] != 0 || (*second_request)[0x1b] != 0
            || (*second_request)[0x1c] != 0 || (*second_request)[0x1d] != 0
            || (*second_request)[0x1e] != 0 || (*second_request)[0x1f] != 0) {
            throw std::runtime_error(
                "Deuteros second trackdisk OpenDevice boundary is unsupported");
        }

        // Eon's unit-1 device policy is deliberately limited to exact-media
        // OpenDevice admission. The custom DEU payload remains opaque; no
        // DoIO request or disk bytes are produced here.
        auto data_disk_open = pending_service.open_data_device({
            0x2079c, -0x1bc, 0x206ac, device_name, 0x2063e, 1, 0, 0x207a4});
        if (!data_disk_open.accepted) throw std::runtime_error(data_disk_open.error);
        constexpr std::string_view zero_result_body_sha256 =
            "cdf3332e5b071d102231d45ecf0b05a87728df49a7f08ff27ffc2e92f055e416";
        constexpr std::string_view controller_helper_sha256 =
            "cdcda125af5c05d4d88e7d486f15f50bd87c4641a38e9c8a4e29a9394152317a";
        constexpr std::string_view seed_call_sha256 =
            "a617235dd94a6c0b3f5fb9f9e078652ed8f1e45213e85c80b10ec165a6b7216f";
        constexpr std::string_view seed_helper_sha256 =
            "1e1ccdae97d5849873d3d2e785f5a8be585ffa0e104b5c550ecade6bc37a33a2";
        const auto zero_body = memory.read_linear_range(0x207a4, 40);
        const auto controller_helper = memory.read_linear_range(0x206be, 22);
        const auto seed_call = memory.read_linear_range(0x404c2, 12);
        const auto seed_helper = memory.read_linear_range(0x403e6, 12);
        const auto controller_pointer = memory.read_linear_range(0x20698, 4);
        const auto second_request_pointer = memory.read_linear_range(0x2069c, 4);
        const auto destinations = std::array{
            memory.read_linear_range(0x2065c, 1), memory.read_linear_range(0x2066e, 4),
            memory.read_linear_range(0x206a0, 4), memory.read_linear_range(0x1f97c, 4)};
        if (!zero_body || to_hex(sha256(*zero_body)) != zero_result_body_sha256
            || !controller_helper
            || to_hex(sha256(*controller_helper)) != controller_helper_sha256
            || !seed_call || to_hex(sha256(*seed_call)) != seed_call_sha256
            || !seed_helper || to_hex(sha256(*seed_helper)) != seed_helper_sha256
            || !controller_pointer || *controller_pointer != std::vector<std::uint8_t>{0, 2, 5, 0xe4}
            || !second_request_pointer
            || *second_request_pointer != std::vector<std::uint8_t>{0, 2, 6, 0x3e}
            || std::any_of(destinations.begin(), destinations.end(),
                [](const auto& range) { return !range; })) {
            throw std::runtime_error(
                "Deuteros unit-1 success continuation is outside the hash-bound local profile");
        }
        NativeRuntimeEffectBatch continuation{
            "deuteros-amiga-eon-unit1-open-and-controller-seed-"
                + std::to_string(active_runtime_generation_), true, {
                {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x2066e},
                    MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian,
                    0xffffffffU},
                {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x2065c},
                    MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0},
                {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x206a0},
                    MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian,
                    0x205e4U},
                {4, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f97c},
                    MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian,
                    0x1c482U}}};
        const auto continuation_applied = memory.apply(continuation);
        if (!continuation_applied.accepted) throw std::runtime_error(continuation_applied.error);

        DeuterosAmigaTrackdiskEonCheckpoint checkpoint;
        checkpoint.generation = active_runtime_generation_;
        checkpoint.disk_sha256 = std::string(
            DeuterosAmigaTrackdiskEonCompatibilityService::disk_sha256);
        checkpoint.data_disk_sha256 = std::string(
            DeuterosAmigaTrackdiskEonCompatibilityService::data_disk_sha256);
        checkpoint.eon_open_device_result = 0;
        checkpoint.eon_data_open_device_result = 0;
        checkpoint.data_disk_opened = true;
        checkpoint.data_disk_open_result_is_eon_policy = true;
        checkpoint.stop_before_address = 0x404ce;
        checkpoint.second_open_device_call_address = 0x2079c;
        checkpoint.second_open_device_request_address = 0x2063e;
        checkpoint.second_open_device_unit = 1;
        checkpoint.second_open_device_call_verified = true;
        checkpoint.second_open_device_result_fabricated = false;
        checkpoint.completed_read_count = pending_service.completed_read_count();
        checkpoint.opened = pending_service.opened();
        deuteros_amiga_add_port_eon_compatibility_ = std::move(pending_add_port);
        deuteros_amiga_trackdisk_eon_compatibility_ = std::move(pending_service);
        deuteros_amiga_trackdisk_eon_checkpoint_ = std::move(checkpoint);
        *native_runtime_memory_ = std::move(memory);
        result.accepted = true;
    } catch (const std::exception& error) {
        result.error = std::string("Deuteros Eon trackdisk OpenDevice rejected: ")
            + error.what();
    }
    return result;
}

DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::advance_deuteros_amiga_title_load_eon_media() {
    DeuterosAmigaTitleDependencyObservationResult result;
    if (!active_ || active_runtime_generation_ == 0 || !session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::deuteros_amiga_title_stage
        || !deuteros_amiga_ || !deuteros_amiga_->title_stage_session()
        || !deuteros_amiga_->title_stage_session()->title_load_reads_complete()
        || !native_runtime_memory_ || !deuteros_amiga_trackdisk_eon_compatibility_
        || !deuteros_amiga_trackdisk_eon_checkpoint_
        || deuteros_amiga_trackdisk_eon_checkpoint_->generation != active_runtime_generation_
        || !deuteros_amiga_trackdisk_eon_checkpoint_->opened) {
        result.error = "Deuteros Eon title media requires the completed title read boundary";
        return result;
    }
    auto& checkpoint = *deuteros_amiga_trackdisk_eon_checkpoint_;
    if (checkpoint.title_load_media_staged_by_eon) {
        const auto staged = native_runtime_memory_->read_linear_range(0x26cc0, 0x5800);
        result.accepted = checkpoint.title_load_media_bytes == 0x5800
            && !checkpoint.title_load_original_doio_payload_observed && staged
            && to_hex(sha256(*staged)) == checkpoint.title_load_media_sha256;
        if (!result.accepted) result.error = "Deuteros Eon title media checkpoint is inconsistent";
        return result;
    }

    try {
        constexpr std::string_view load_call_sha256 =
            "1385698c6c854ab133e3e7cd75417c90025916dd0a1dd303347dce0636114bea";
        constexpr std::string_view load_body_sha256 =
            "4400342704c0c26b934dec5db314e8853b0963d6757432f3aad275cab965811d";
        constexpr std::string_view read_loop_sha256 =
            "6bc0de31806f123a36a080c68dae72f50f064f8e52094ddc3f481126f1a0730d";
        constexpr std::string_view read_helper_sha256 =
            "0e1972c887f8c8f010c37f16ca77926e92a839d36f0b7fc741e43832158262a3";
        constexpr std::string_view dispatcher_sha256 =
            "173ecec3e880b6b6d9022567622548e25629dd23d671f6f8f9e46fe700edcbbb";
        constexpr std::string_view parser_sha256 =
            "9f3ee558ee309d4f8b5f73ee11ac085fa9d11510c7536180ee515f40b01546ef";
        const auto call = native_runtime_memory_->read_linear_range(0x404f0, 6);
        const auto body = native_runtime_memory_->read_linear_range(0x389e2, 78);
        const auto loop = native_runtime_memory_->read_linear_range(0x208c0, 42);
        const auto helper = native_runtime_memory_->read_linear_range(0x20902, 100);
        const auto dispatcher = native_runtime_memory_->read_linear_range(0x1fb9a, 24);
        const auto parser = native_runtime_memory_->read_linear_range(0x1fa00, 236);
        const auto request_pointer = native_runtime_memory_->read_linear_range(0x206a0, 4);
        const auto dispatch_table_base = native_runtime_memory_->read_linear_range(0x1f97c, 4);
        if (!call || to_hex(sha256(*call)) != load_call_sha256
            || !body || to_hex(sha256(*body)) != load_body_sha256
            || !loop || to_hex(sha256(*loop)) != read_loop_sha256
            || !helper || to_hex(sha256(*helper)) != read_helper_sha256
            || !dispatcher || to_hex(sha256(*dispatcher)) != dispatcher_sha256
            || !parser || to_hex(sha256(*parser)) != parser_sha256
            || request_pointer != std::optional<std::vector<std::uint8_t>>{
                std::vector<std::uint8_t>{0, 2, 5, 0xe4}}
            || dispatch_table_base != std::optional<std::vector<std::uint8_t>>{
                std::vector<std::uint8_t>{0, 1, 0xc4, 0x82}}) {
            throw std::runtime_error(
                "Deuteros Eon title media source or seeded pointers are not hash-bound");
        }

        auto pending_service = *deuteros_amiga_trackdisk_eon_compatibility_;
        const auto media = pending_service.read_title_load_media(0x205e4);
        if (!media.accepted || media.bytes.size() != 0x5800 || media.request_count != 4
            || media.source_disk_sha256
                != DeuterosAmigaTrackdiskEonCompatibilityService::disk_sha256
            || media.destination_address != 0x26cc0 || media.first_disk_offset != 0x14000
            || media.original_doio_payload_observed) {
            throw std::runtime_error(media.error.empty()
                ? "Deuteros Eon title media result does not match the recovered extent"
                : media.error);
        }

        NativeRuntimeEffectBatch batch{
            "deuteros-amiga-title-load-eon-media-" + std::to_string(active_runtime_generation_),
            true, {}};
        batch.effects.reserve(media.bytes.size());
        for (std::size_t index = 0; index < media.bytes.size(); ++index) {
            batch.effects.push_back({index + 1U,
                {NativeRuntimeAddressSpace::linear, std::nullopt,
                    media.destination_address + index},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian,
                media.bytes[index]});
        }
        auto memory = *native_runtime_memory_;
        const auto applied = memory.apply(batch);
        if (!applied.accepted) throw std::runtime_error(applied.error);

        checkpoint.completed_read_count = pending_service.completed_read_count();
        checkpoint.title_load_media_staged_by_eon = true;
        checkpoint.title_load_original_doio_payload_observed = false;
        checkpoint.title_load_media_sha256 = to_hex(sha256(media.bytes));
        checkpoint.title_load_media_bytes = static_cast<std::uint32_t>(media.bytes.size());
        deuteros_amiga_trackdisk_eon_compatibility_ = std::move(pending_service);
        *native_runtime_memory_ = std::move(memory);
        result.accepted = true;
    } catch (const std::exception& error) {
        result.error = std::string("Deuteros Eon title media staging rejected: ")
            + error.what();
    }
    return result;
}

DeuterosAmigaInputDeviceEonResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_sdl_input_event(
    const DeuterosAmigaInputDeviceEonHostEvent& event) {
    if (!active_ || active_runtime_generation_ == 0 || !session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::deuteros_amiga_title_stage
        || !deuteros_amiga_ || !deuteros_amiga_->title_stage_session()
        || !native_runtime_memory_ || !deuteros_amiga_input_device_eon_compatibility_
        || !deuteros_amiga_input_selection_eon_compatibility_
        || !deuteros_amiga_title_action_dispatch_profile_
        || !deuteros_amiga_title_hit_selection_eon_compatibility_
        || deuteros_amiga_title_hit_selection_eon_compatibility_->generation()
            != active_runtime_generation_
        || deuteros_amiga_input_device_eon_compatibility_->checkpoint().generation
            != active_runtime_generation_
        || deuteros_amiga_input_selection_eon_compatibility_->checkpoint().generation
            != active_runtime_generation_) {
        return {false, "Deuteros Eon input event requires the active registered title handler",
            {}, DeuterosAmigaInputDeviceEonHostEventDisposition::ignored_by_eon_mapping,
            0, std::nullopt, std::nullopt, std::nullopt, std::nullopt,
            std::nullopt, std::nullopt, std::nullopt};
    }
    const auto& title = *deuteros_amiga_->title_stage_session();
    const auto& profile = title.callback_registration_profile();
    const auto original_stage = title.original_bytes();
    if (profile.callback_source_table_address < title.stage().destination) {
        return {false, "Deuteros Eon input table precedes the admitted title stage",
            {}, DeuterosAmigaInputDeviceEonHostEventDisposition::ignored_by_eon_mapping,
            0, std::nullopt, std::nullopt, std::nullopt, std::nullopt,
            std::nullopt, std::nullopt, std::nullopt};
    }
    const auto table_offset = static_cast<std::size_t>(
        profile.callback_source_table_address - title.stage().destination);
    if (table_offset > original_stage.size()
        || profile.callback_source_table_byte_count > original_stage.size() - table_offset) {
        return {false, "Deuteros Eon input table is outside the admitted title stage",
            {}, DeuterosAmigaInputDeviceEonHostEventDisposition::ignored_by_eon_mapping,
            0, std::nullopt, std::nullopt, std::nullopt, std::nullopt,
            std::nullopt, std::nullopt, std::nullopt};
    }
    const auto table = original_stage.subspan(table_offset,
        profile.callback_source_table_byte_count);
    auto memory = *native_runtime_memory_;
    auto input_device = *deuteros_amiga_input_device_eon_compatibility_;
    auto result = input_device.submit_host_event(event, table, memory);
    if (!result.accepted) return result;
    std::optional<NativeRuntimeMemory> initializer_branch_memory;
    std::optional<DeuterosAmigaTitleInitializerEonCheckpoint>
        initializer_branch_checkpoint;

    auto selection_service = *deuteros_amiga_input_selection_eon_compatibility_;
    if (result.disposition
            == DeuterosAmigaInputDeviceEonHostEventDisposition::stopped_before_unknown_service
        && result.callback_stop_address == 0x20118
        && event.kind == DeuterosAmigaInputDeviceEonHostEventKind::mouse_motion) {
        auto selection = selection_service.advance_mouse_motion(result,
            original_stage, title.stage().destination, memory);
        if (!selection.accepted) {
            result.accepted = false;
            result.error = "Deuteros Eon mouse selection rejected: " + selection.error;
            return result;
        }
        result.selection_checkpoint = selection.checkpoint;
    }

    const bool pointer_selection_event =
        event.kind == DeuterosAmigaInputDeviceEonHostEventKind::mouse_motion
        || event.kind == DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_down;
    if (pointer_selection_event && !event.repeated
        && result.disposition
            != DeuterosAmigaInputDeviceEonHostEventDisposition::ignored_by_eon_mapping) {
        auto hit_selection = *deuteros_amiga_title_hit_selection_eon_compatibility_;
        if (event.mouse_x >= 320U || event.mouse_y >= 200U) {
            result.title_hit_selection_boundary =
                "SDL pointer is outside the native 320x200 title viewport";
        } else {
            // Eon host policy supplies the absolute game-viewport pointer
            // position consumed by the hash-locked local selector. This is
            // not an observation of the original mouse callback's writes.
            const auto pointer_write = memory.apply({
                "deuteros-amiga-title-pointer-eon-"
                    + std::to_string(active_runtime_generation_) + "-"
                    + std::to_string(input_device.checkpoint().host_event_count),
                true,
                {
                    {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffc8},
                        MemoryTransferElementWidth::word,
                        NativeRuntimeByteOrder::big_endian, event.mouse_x},
                    {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffce},
                        MemoryTransferElementWidth::word,
                        NativeRuntimeByteOrder::big_endian, event.mouse_y},
                }});
            if (!pointer_write.accepted) {
                result.accepted = false;
                result.error = "Deuteros Eon pointer mapping rejected: "
                    + pointer_write.error;
                return result;
            }
            const auto selected = hit_selection.advance(
                hit_selection.last_sequence() + 1U, 0x223f0,
                *deuteros_amiga_title_action_dispatch_profile_, original_stage,
                title.stage().destination, memory);
            if (selected.accepted && selected.outcome) {
                auto selection_outcome = *selected.outcome;
                if (event.kind == DeuterosAmigaInputDeviceEonHostEventKind::mouse_button_down) {
                    const auto pre_dispatch = hit_selection.advance_pre_dispatch(
                        selection_outcome.sequence, selection_outcome,
                        *deuteros_amiga_title_action_dispatch_profile_, original_stage,
                        title.stage().destination, memory);
                    if (pre_dispatch.accepted && pre_dispatch.outcome) {
                        result.title_pre_dispatch = *pre_dispatch.outcome;
                        if (pre_dispatch.outcome->selector_index == 7
                            && pre_dispatch.outcome->selector_identity == 0x04
                            && pre_dispatch.outcome->action_target == 0x20cfe) {
                            if (deuteros_amiga_title_initializer_eon_checkpoint_
                                && deuteros_amiga_title_initializer_eon_checkpoint_->generation
                                    == active_runtime_generation_) {
                                result.title_hit_selection_boundary =
                                    "Deuteros Eon initializer prefix already ran for this generation";
                            } else {
                                try {
                                    auto branch_memory = memory;
                                    DeuterosAmigaTitleInitializerEonCompatibilityService initializer(
                                        active_runtime_generation_, selection_outcome,
                                        *pre_dispatch.outcome,
                                        *deuteros_amiga_title_action_dispatch_profile_,
                                        original_stage, branch_memory);
                                    const auto applied = branch_memory.apply(initializer.effects());
                                    if (!applied.accepted) {
                                        result.title_hit_selection_boundary =
                                            "Deuteros Eon initializer prefix stopped: "
                                            + applied.error;
                                    } else {
                                        auto candidate = initializer.checkpoint();
                                        if (deuteros_amiga_trackdisk_eon_checkpoint_
                                            && deuteros_amiga_trackdisk_eon_checkpoint_->generation
                                                == active_runtime_generation_
                                            && deuteros_amiga_trackdisk_eon_checkpoint_
                                                ->eon_command_stream_loaded) {
                                            try {
                                                DeuterosAmigaTitleInitializerEonCompatibilityService::
                                                    advance_first_command_candidate(candidate,
                                                        *deuteros_amiga_trackdisk_eon_checkpoint_,
                                                        memory, branch_memory);
                                            } catch (const std::exception& error) {
                                                result.title_hit_selection_boundary =
                                                    std::string("Deuteros command candidate stopped: ")
                                                    + error.what();
                                            }
                                        }
                                        result.title_initializer_eon_candidate = candidate;
                                        initializer_branch_memory = std::move(branch_memory);
                                        initializer_branch_checkpoint = std::move(candidate);
                                    }
                                } catch (const std::exception& error) {
                                    result.title_hit_selection_boundary =
                                        std::string("Deuteros Eon initializer prefix stopped: ")
                                        + error.what();
                                }
                            }
                        }
                    } else {
                        result.title_hit_selection_boundary =
                            "Deuteros Eon title pre-dispatch stopped: " + pre_dispatch.error;
                    }
                }
                result.title_hit_selection = std::move(selection_outcome);
                deuteros_amiga_title_hit_selection_eon_compatibility_ =
                    std::move(hit_selection);
            } else {
                result.title_hit_selection_boundary = selected.error;
            }
        }
    }

    if (result.disposition == DeuterosAmigaInputDeviceEonHostEventDisposition::queued_rawkey
        && deuteros_amiga_response_queue_eon_compatibility_
        && deuteros_amiga_response_queue_eon_compatibility_->checkpoint().generation
            == active_runtime_generation_) {
        auto response_queue = *deuteros_amiga_response_queue_eon_compatibility_;
        if (!response_queue.checkpoint().title_loop_stopped_at_outer_boundary) {
            const auto sequence = response_queue.checkpoint().last_trace_sequence + 1U;
            auto continued = response_queue.consume_title_loop_step(sequence,
                original_stage, title.stage().destination, memory);
            if (!continued.accepted) {
                result.accepted = false;
                result.error = "Deuteros Eon title response-loop continuation rejected: "
                    + continued.error;
                return result;
            }
            result.title_response_loop_step = continued.title_loop_step;
            input_device.record_pending_queue_count(continued.pending_count_after);
            result.checkpoint = input_device.checkpoint();
            result.checkpoint.pending_rawkey_count = continued.pending_count_after;
            if (continued.title_loop_step
                && continued.title_loop_step->custom_register_write
                && deuteros_amiga_main_stage_palette_) {
                auto palette = *deuteros_amiga_main_stage_palette_;
                palette[0] = continued.title_loop_step->custom_register_write->second;
                std::optional<DeuterosAmigaMainStageFrameSnapshot> recolored_pending;
                std::optional<DeuterosAmigaMainStageFrameSnapshot> recolored_displayed;
                std::shared_ptr<const DeuterosAmigaMainStageFrameSnapshot>
                    recolored_displayed_shared;
                if (deuteros_amiga_pending_main_stage_frame_) {
                    recolored_pending = recolor_deuteros_amiga_main_stage_frame(
                        *deuteros_amiga_pending_main_stage_frame_, palette,
                        deuteros_amiga_pending_main_stage_frame_->generation);
                    if (!recolored_pending) {
                        result.accepted = false;
                        result.error = "Deuteros COLOR00 pending-frame update was rejected";
                        return result;
                    }
                    recolored_pending->runtime_memory_revision = memory.revision();
                }
                if (deuteros_amiga_main_stage_frame_) {
                    recolored_displayed = recolor_deuteros_amiga_main_stage_frame(
                        *deuteros_amiga_main_stage_frame_, palette,
                        deuteros_amiga_main_stage_frame_->generation);
                    if (!recolored_displayed) {
                        result.accepted = false;
                        result.error = "Deuteros COLOR00 displayed-frame update was rejected";
                        return result;
                    }
                    recolored_displayed->runtime_memory_revision = memory.revision();
                    recolored_displayed_shared =
                        std::make_shared<const DeuterosAmigaMainStageFrameSnapshot>(
                            *recolored_displayed);
                }
                deuteros_amiga_main_stage_palette_ = palette;
                if (recolored_pending)
                    deuteros_amiga_pending_main_stage_frame_ = std::move(*recolored_pending);
                if (recolored_displayed_shared)
                    deuteros_amiga_main_stage_frame_ = std::move(recolored_displayed_shared);
            }
            deuteros_amiga_response_queue_eon_compatibility_ = std::move(response_queue);
        }
    }
    *native_runtime_memory_ = std::move(memory);
    if (initializer_branch_memory && initializer_branch_checkpoint) {
        deuteros_amiga_title_initializer_eon_memory_ =
            std::move(initializer_branch_memory);
        deuteros_amiga_title_initializer_eon_checkpoint_ =
            std::move(initializer_branch_checkpoint);
    }
    deuteros_amiga_input_device_eon_compatibility_ = std::move(input_device);
    deuteros_amiga_input_selection_eon_compatibility_ = std::move(selection_service);
    return result;
}

DeuterosAmigaResponseQueueEonResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_response_queue_call(
    const DeuterosAmigaResponseQueueCallEvidence& call) {
    if (!active_ || active_runtime_generation_ == 0 || !session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::deuteros_amiga_title_stage
        || !deuteros_amiga_ || !deuteros_amiga_->title_stage_session()
        || !native_runtime_memory_ || !deuteros_amiga_response_queue_eon_compatibility_
        || deuteros_amiga_response_queue_eon_compatibility_->checkpoint().generation
            != active_runtime_generation_) {
        return {false, "Deuteros response queue call requires the active title-stage session",
            {}, DeuterosAmigaResponseQueueEonDisposition::returned_empty,
            0, 0, 0, 0, std::nullopt};
    }
    return deuteros_amiga_response_queue_eon_compatibility_->consume(
        call, *native_runtime_memory_);
}

DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_display_base(
    const DeuterosAmigaObservedDisplayBaseRead o){
    DeuterosAmigaTitleDependencyObservationResult result;
    if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::deuteros_amiga_title_stage
        ||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()||!native_runtime_memory_){
        result.error="Deuteros display setup requires active owned memory";return result;
    }
    try{
        auto pending=*deuteros_amiga_->title_stage_session();
        const auto plan=pending.observe_display_base_and_advance(o);
        if(!plan){result.error="Deuteros display setup did not match boundary";return result;}
        if(o.observed_value==0||(o.observed_value&1U)!=0
            ||plan->clear_write_width!=4||plan->clear_byte_count!=0x7d00
            ||o.observed_value>0x1000000U-plan->clear_byte_count)
            throw std::runtime_error("Deuteros display clear is outside aligned native memory");
        auto memory=*native_runtime_memory_;
        for(std::uint32_t i=0;i<4;++i){
            const auto existing=memory.read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,o.source_address+i});
            if(existing&&*existing!=((o.observed_value>>(24U-i*8U))&0xffU))
                throw std::runtime_error("Deuteros display-base observation contradicts owned memory");
        }
        NativeRuntimeEffectBatch batch{"deuteros-amiga-title-display-setup",true,{}};
        batch.effects.reserve(30U+plan->clear_byte_count/4U);
        const auto add=[&](std::uint32_t address,MemoryTransferElementWidth width,std::uint32_t value){
            batch.effects.push_back({batch.effects.size()+1,
                {NativeRuntimeAddressSpace::linear,std::nullopt,address},width,
                NativeRuntimeByteOrder::big_endian,value});
        };
        // The source cell is admitted by the exact read observation; all
        // remaining writes below are the hash-verified local instructions.
        add(o.source_address,MemoryTransferElementWidth::longword,o.observed_value);
        for(const auto address:plan->base_pointer_destinations)
            add(address,MemoryTransferElementWidth::longword,o.observed_value);
        add(plan->palette_count_address,MemoryTransferElementWidth::word,
            plan->palette_count);
        add(plan->palette_pointer_address,MemoryTransferElementWidth::longword,
            plan->palette_destination_address);
        for(std::size_t i=0;i<plan->palette_words.size();++i)
            add(plan->palette_destination_address+static_cast<std::uint32_t>(i)*2U,
                MemoryTransferElementWidth::word,plan->palette_words[i]);
        add(plan->derived_pointer_destination_address,MemoryTransferElementWidth::longword,
            plan->derived_pointer_value);
        add(plan->cleared_word_address,MemoryTransferElementWidth::word,0);
        for(const auto address:plan->caller_pointer_copy_destinations)
            add(address,MemoryTransferElementWidth::longword,o.observed_value);
        for(std::uint32_t i=0;i<plan->clear_byte_count;i+=4)
            add(plan->clear_destination+i,MemoryTransferElementWidth::longword,0);
        const auto applied=memory.apply(batch);
        if(!applied.accepted){result.error=applied.error;return result;}
        if(!deuteros_amiga_->observe_title_display_base(o)){
            result.error="Deuteros display setup disappeared before commit";return result;
        }
        *native_runtime_memory_=std::move(memory);result.accepted=true;
    }catch(const std::exception&e){result.error=e.what();}
    return result;
}
DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::advance_deuteros_amiga_title_post_open_library_local_path(){
    DeuterosAmigaTitleDependencyObservationResult result;
    if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::deuteros_amiga_title_stage
        ||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()||!native_runtime_memory_){
        result.error="Deuteros post-OpenLibrary path requires active title memory";return result;
    }
    try{
        auto pending=*deuteros_amiga_->title_stage_session();
        const auto plan=pending.advance_post_open_library_local_path();
        if(!plan){result.error="Deuteros post-OpenLibrary path did not match boundary";return result;}
        auto memory=*native_runtime_memory_;
        const auto increment_high=memory.read_byte({NativeRuntimeAddressSpace::linear,
            std::nullopt,plan->increment_word_address});
        const auto increment_low=memory.read_byte({NativeRuntimeAddressSpace::linear,
            std::nullopt,plan->increment_word_address+1U});
        if(!increment_high||!increment_low)
            throw std::runtime_error("Deuteros graphics setup counter is not owned");
        const auto prior=static_cast<std::uint16_t>(
            (static_cast<std::uint16_t>(*increment_high)<<8U)|*increment_low);
        const auto incremented=static_cast<std::uint16_t>(prior+plan->increment_delta);
        NativeRuntimeEffectBatch batch{"deuteros-amiga-graphics-library-base",true,{{
            1,{NativeRuntimeAddressSpace::linear,std::nullopt,plan->observed_result_store_address},
            MemoryTransferElementWidth::longword,NativeRuntimeByteOrder::big_endian,
            plan->observed_result_store_value},{
            2,{NativeRuntimeAddressSpace::linear,std::nullopt,plan->increment_word_address},
            MemoryTransferElementWidth::word,NativeRuntimeByteOrder::big_endian,incremented}}};
        const auto applied=memory.apply(batch);
        if(!applied.accepted){result.error=applied.error;return result;}
        if(!deuteros_amiga_->advance_title_post_open_library_local_path()){
            result.error="Deuteros post-OpenLibrary path disappeared before commit";return result;
        }
        *native_runtime_memory_=std::move(memory);result.accepted=true;
    }catch(const std::exception&e){result.error=e.what();}
    return result;
}

DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_service_setup_exec_return(
    const DeuterosAmigaObservedServiceSetupExecReturn observation) {
    DeuterosAmigaTitleDependencyObservationResult result;
    if (!session_snapshot_ || session_snapshot_->kind != RuntimeSessionKind::deuteros_amiga_title_stage
        || !deuteros_amiga_ || deuteros_amiga_title_service_setup_plan_) {
        result.error = "Deuteros service-setup observation requires the active title-stage boundary";
        return result;
    }
    try {
        auto plan = deuteros_amiga_->observe_title_service_setup_exec_return(observation);
        if (!plan) { result.error = "Deuteros service-setup observation did not match the next owned boundary"; return result; }
        deuteros_amiga_title_service_setup_plan_ = std::move(*plan);
        result.accepted = true;
    } catch (const std::exception& e) { result.error = std::string("Deuteros service-setup observation rejected: ") + e.what(); }
    return result;
}

DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_second_service_exec_return(
    const DeuterosAmigaObservedServiceSetupExecReturn observation) {
    DeuterosAmigaTitleDependencyObservationResult result;
    if (!session_snapshot_ || session_snapshot_->kind != RuntimeSessionKind::deuteros_amiga_title_stage
        || !deuteros_amiga_ || !deuteros_amiga_title_service_setup_plan_
        || deuteros_amiga_title_second_service_plan_) {
        result.error = "Deuteros second-service observation requires the active service-setup boundary";
        return result;
    }
    try {
        auto plan = deuteros_amiga_->observe_title_second_service_exec_return(observation);
        if (!plan) { result.error = "Deuteros second-service observation did not match the next owned boundary"; return result; }
        deuteros_amiga_title_second_service_plan_ = std::move(*plan);
        result.accepted = true;
    } catch (const std::exception& e) { result.error = std::string("Deuteros second-service observation rejected: ") + e.what(); }
    return result;
}

DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_third_service_exec_return(
    const DeuterosAmigaObservedServiceSetupExecReturn observation) {
    DeuterosAmigaTitleDependencyObservationResult result;
    if (!session_snapshot_ || session_snapshot_->kind != RuntimeSessionKind::deuteros_amiga_title_stage
        || !deuteros_amiga_ || !deuteros_amiga_title_second_service_plan_
        || deuteros_amiga_title_third_service_plan_) {
        result.error = "Deuteros third-service observation requires the active second-service boundary";
        return result;
    }
    try {
        auto plan = deuteros_amiga_->observe_title_third_service_exec_return(observation);
        if (!plan) { result.error = "Deuteros third-service observation did not match the next owned boundary"; return result; }
        deuteros_amiga_title_third_service_plan_ = std::move(*plan);
        result.accepted = true;
    } catch (const std::exception& e) { result.error = std::string("Deuteros third-service observation rejected: ") + e.what(); }
    return result;
}

#define EON_DEUTEROS_LATE_SERVICE(method, prior, stored, opening_method, label) \
DeuterosAmigaTitleDependencyObservationResult ReleaseRuntimeCoordinator::method(const DeuterosAmigaObservedServiceSetupExecReturn observation){DeuterosAmigaTitleDependencyObservationResult result;if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::deuteros_amiga_title_stage||!deuteros_amiga_||!prior||stored){result.error="Deuteros " label " observation requires its active preceding boundary";return result;}try{auto plan=deuteros_amiga_->opening_method(observation);if(!plan){result.error="Deuteros " label " observation did not match the next owned boundary";return result;}stored=std::move(*plan);result.accepted=true;}catch(const std::exception&e){result.error=std::string("Deuteros " label " observation rejected: ")+e.what();}return result;}
EON_DEUTEROS_LATE_SERVICE(observe_deuteros_amiga_title_fourth_service_exec_return,deuteros_amiga_title_third_service_plan_,deuteros_amiga_title_fourth_service_plan_,observe_title_fourth_service_exec_return,"fourth-service")
EON_DEUTEROS_LATE_SERVICE(observe_deuteros_amiga_title_fifth_service_exec_return,deuteros_amiga_title_fourth_service_plan_,deuteros_amiga_title_fifth_service_plan_,observe_title_fifth_service_exec_return,"fifth-service")
#undef EON_DEUTEROS_LATE_SERVICE

#define EON_DEUTEROS_BATCH_FORWARD(method, opening_method, type) \
DeuterosAmigaTitleDependencyObservationResult ReleaseRuntimeCoordinator::method(const type observation){DeuterosAmigaTitleDependencyObservationResult result;if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::deuteros_amiga_title_stage||!deuteros_amiga_||!deuteros_amiga_title_fifth_service_plan_){result.error="Deuteros service-batch observation requires the active fifth-service boundary";return result;}try{if(!deuteros_amiga_->opening_method(observation)){result.error="Deuteros service-batch observation did not match the next owned boundary";return result;}result.accepted=true;}catch(const std::exception&e){result.error=std::string("Deuteros service-batch observation rejected: ")+e.what();}return result;}

DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::advance_deuteros_amiga_title_controller_pointer_seed(){
    DeuterosAmigaTitleDependencyObservationResult result;
    if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::deuteros_amiga_title_stage||!deuteros_amiga_||!deuteros_amiga_title_fifth_service_plan_){result.error="Deuteros controller seed requires the active fifth-service boundary";return result;}
    try{if(!deuteros_amiga_->advance_title_controller_pointer_seed()){result.error="Deuteros controller seed did not match the next owned boundary";return result;}result.accepted=true;}catch(const std::exception&e){result.error=std::string("Deuteros controller seed rejected: ")+e.what();}return result;
}
EON_DEUTEROS_BATCH_FORWARD(observe_deuteros_amiga_title_service_batch_graphics_return,observe_title_service_batch_graphics_return,DeuterosAmigaObservedGraphicsVectorReturn)
EON_DEUTEROS_BATCH_FORWARD(observe_deuteros_amiga_title_graphics_service_first_return,observe_title_graphics_service_first_return,DeuterosAmigaObservedGraphicsVectorReturn)
EON_DEUTEROS_BATCH_FORWARD(observe_deuteros_amiga_title_graphics_service_third_return,observe_title_graphics_service_third_return,DeuterosAmigaObservedGraphicsVectorReturn)
EON_DEUTEROS_BATCH_FORWARD(observe_deuteros_amiga_title_tail_first_graphics_return,observe_title_tail_first_graphics_return,DeuterosAmigaObservedGraphicsVectorReturn)
EON_DEUTEROS_BATCH_FORWARD(observe_deuteros_amiga_title_tail_second_graphics_return,observe_title_tail_second_graphics_return,DeuterosAmigaObservedGraphicsVectorReturn)
EON_DEUTEROS_BATCH_FORWARD(observe_deuteros_amiga_title_tail_repeated_graphics_return,observe_title_tail_repeated_graphics_return,DeuterosAmigaObservedGraphicsVectorReturn)
EON_DEUTEROS_BATCH_FORWARD(observe_deuteros_amiga_title_tail_repeated_wrapper_graphics_return,observe_title_tail_repeated_wrapper_graphics_return,DeuterosAmigaObservedGraphicsVectorReturn)
EON_DEUTEROS_BATCH_FORWARD(observe_deuteros_amiga_title_tail_exec_return,observe_title_tail_exec_return,DeuterosAmigaObservedTailExecReturn)
EON_DEUTEROS_BATCH_FORWARD(observe_deuteros_amiga_title_load_doio_return,observe_title_load_doio_return,DeuterosAmigaObservedTitleLoadDoIoReturn)
EON_DEUTEROS_BATCH_FORWARD(observe_deuteros_amiga_title_load_doio_status,observe_title_load_doio_status,DeuterosAmigaObservedTitleLoadDoIoStatus)
EON_DEUTEROS_BATCH_FORWARD(observe_deuteros_amiga_title_load_service_return,observe_title_load_service_return,DeuterosAmigaObservedLocalCallReturn)
#undef EON_DEUTEROS_BATCH_FORWARD

// These two observations expose values which the original code immediately
// commits into its own address space.  Keep the observation itself external,
// but commit only those proven local effects to Eon's native memory.  Planning
// against a copied session preserves atomicity: a rejected owned-memory batch
// cannot consume an emulator observation or advance the recovered state.
DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_service_batch_runtime_word(
    const DeuterosAmigaObservedServiceWordRead observation) {
    DeuterosAmigaTitleDependencyObservationResult result;
    if (!session_snapshot_ || session_snapshot_->kind != RuntimeSessionKind::deuteros_amiga_title_stage
        || !deuteros_amiga_ || !native_runtime_memory_ || !deuteros_amiga_title_fifth_service_plan_) {
        result.error = "Deuteros service word requires the active fifth-service boundary";
        return result;
    }
    try {
        auto pending = *deuteros_amiga_->title_stage_session();
        const auto plan = pending.observe_service_batch_runtime_word(observation);
        if (!plan) { result.error = "Deuteros service word did not match the next owned boundary"; return result; }
        auto memory = *native_runtime_memory_;
        NativeRuntimeEffectBatch batch{"deuteros-amiga-title-service-word-" + std::to_string(observation.trace_sequence), true,
            {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, plan->destination_address},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian,
                plan->destination_value}}};
        const auto applied = memory.apply(batch);
        if (!applied.accepted) { result.error = "Runtime-memory application rejected: " + applied.error; return result; }
        if (!deuteros_amiga_->observe_title_service_batch_runtime_word(observation)) {
            result.error = "Deuteros service word disappeared before commit";
            return result;
        }
        *native_runtime_memory_ = std::move(memory);
        result.accepted = true;
    } catch (const std::exception& error) { result.error = std::string("Deuteros service word rejected: ") + error.what(); }
    return result;
}

DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_graphics_service_second_return(
    const DeuterosAmigaObservedGraphicsVectorReturn observation) {
    DeuterosAmigaTitleDependencyObservationResult result;
    if (!session_snapshot_ || session_snapshot_->kind != RuntimeSessionKind::deuteros_amiga_title_stage
        || !deuteros_amiga_ || !native_runtime_memory_ || !deuteros_amiga_title_fifth_service_plan_) {
        result.error = "Deuteros second graphics-service return requires the active fifth-service boundary";
        return result;
    }
    try {
        auto pending = *deuteros_amiga_->title_stage_session();
        const auto plan = pending.observe_graphics_service_second_return(observation);
        if (!plan) { result.error = "Deuteros second graphics-service return did not match the next owned boundary"; return result; }
        NativeRuntimeEffectBatch batch{"deuteros-amiga-title-graphics-service-second-" + std::to_string(observation.trace_sequence), true, {
            {1, {NativeRuntimeAddressSpace::linear, std::nullopt, plan->result_byte_destination},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, plan->result_low_byte},
            {2, {NativeRuntimeAddressSpace::linear, std::nullopt, plan->pointer_destination},
                MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, plan->pointer_value},
            {3, {NativeRuntimeAddressSpace::linear, std::nullopt, plan->descriptor_address + plan->descriptor_offsets[0]},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, plan->descriptor_values[0]},
            {4, {NativeRuntimeAddressSpace::linear, std::nullopt, plan->descriptor_address + plan->descriptor_offsets[1]},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, plan->descriptor_values[1]},
            {5, {NativeRuntimeAddressSpace::linear, std::nullopt, plan->descriptor_address + plan->descriptor_offsets[2]},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, plan->descriptor_values[2]},
        }};
        auto memory = *native_runtime_memory_;
        const auto applied = memory.apply(batch);
        if (!applied.accepted) { result.error = "Runtime-memory application rejected: " + applied.error; return result; }
        if (!deuteros_amiga_->observe_title_graphics_service_second_return(observation)) {
            result.error = "Deuteros second graphics-service return disappeared before commit";
            return result;
        }
        *native_runtime_memory_ = std::move(memory);
        result.accepted = true;
    } catch (const std::exception& error) { result.error = std::string("Deuteros second graphics-service return rejected: ") + error.what(); }
    return result;
}

DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_tail_copy_words(
    const DeuterosAmigaObservedTailCopyWords observation) {
    DeuterosAmigaTitleDependencyObservationResult result;
    if (!session_snapshot_ || session_snapshot_->kind != RuntimeSessionKind::deuteros_amiga_title_stage
        || !deuteros_amiga_ || !native_runtime_memory_ || !deuteros_amiga_title_fifth_service_plan_) {
        result.error = "Deuteros tail copy requires the active fifth-service boundary";
        return result;
    }
    try {
        auto pending = *deuteros_amiga_->title_stage_session();
        const auto plan = pending.observe_tail_copy_words(observation);
        if (!plan) { result.error = "Deuteros tail copy did not match the next owned boundary"; return result; }
        NativeRuntimeEffectBatch batch{"deuteros-amiga-title-tail-copy-" + std::to_string(observation.trace_sequence), true, {}};
        batch.effects.reserve(plan->destination_addresses.size() + plan->literal_destination_addresses.size());
        std::size_t order = 1;
        for (std::size_t index = 0; index < plan->destination_addresses.size(); ++index) {
            batch.effects.push_back({order++, {NativeRuntimeAddressSpace::linear, std::nullopt, plan->destination_addresses[index]},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, plan->destination_values[index]});
        }
        for (std::size_t index = 0; index < plan->literal_destination_addresses.size(); ++index) {
            batch.effects.push_back({order++, {NativeRuntimeAddressSpace::linear, std::nullopt, plan->literal_destination_addresses[index]},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, plan->literal_values[index]});
        }
        auto memory = *native_runtime_memory_;
        const auto applied = memory.apply(batch);
        if (!applied.accepted) { result.error = "Runtime-memory application rejected: " + applied.error; return result; }
        if (!deuteros_amiga_->observe_title_tail_copy_words(observation)) {
            result.error = "Deuteros tail copy disappeared before commit";
            return result;
        }
        *native_runtime_memory_ = std::move(memory);
        result.accepted = true;
    } catch (const std::exception& error) { result.error = std::string("Deuteros tail copy rejected: ") + error.what(); }
    return result;
}

#define EON_DEUTEROS_TAIL_SELECTION(method, session_method, opening_method, label) \
DeuterosAmigaTitleDependencyObservationResult ReleaseRuntimeCoordinator::method( \
    const DeuterosAmigaObservedTailSelectionWords observation) { \
    DeuterosAmigaTitleDependencyObservationResult result; \
    if (!session_snapshot_ || session_snapshot_->kind != RuntimeSessionKind::deuteros_amiga_title_stage \
        || !deuteros_amiga_ || !native_runtime_memory_ || !deuteros_amiga_title_fifth_service_plan_) { \
        result.error = "Deuteros " label " requires the active fifth-service boundary"; return result; \
    } \
    try { \
        auto pending = *deuteros_amiga_->title_stage_session(); \
        const auto plan = pending.session_method(observation); \
        if (!plan) { result.error = "Deuteros " label " did not match the next owned boundary"; return result; } \
        NativeRuntimeEffectBatch batch{"deuteros-amiga-title-" label "-" + std::to_string(observation.trace_sequence), true, { \
            {1, {NativeRuntimeAddressSpace::linear, std::nullopt, plan->destination_addresses[0]}, MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, plan->selected_words[0]}, \
            {2, {NativeRuntimeAddressSpace::linear, std::nullopt, plan->destination_addresses[1]}, MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, plan->selected_words[1]}, \
        }}; \
        auto memory = *native_runtime_memory_; \
        const auto applied = memory.apply(batch); \
        if (!applied.accepted) { result.error = "Runtime-memory application rejected: " + applied.error; return result; } \
        if (!deuteros_amiga_->opening_method(observation)) { result.error = "Deuteros " label " disappeared before commit"; return result; } \
        *native_runtime_memory_ = std::move(memory); result.accepted = true; \
    } catch (const std::exception& error) { result.error = std::string("Deuteros " label " rejected: ") + error.what(); } \
    return result; \
}
EON_DEUTEROS_TAIL_SELECTION(observe_deuteros_amiga_title_tail_selection_words, observe_tail_selection_words, observe_title_tail_selection_words, "tail-selection")
EON_DEUTEROS_TAIL_SELECTION(observe_deuteros_amiga_title_tail_repeated_selection_words, observe_tail_repeated_selection_words, observe_title_tail_repeated_selection_words, "repeated-tail-selection")
#undef EON_DEUTEROS_TAIL_SELECTION

DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_tail_source_table(
    const DeuterosAmigaObservedTailSourceTable observation) {
    DeuterosAmigaTitleDependencyObservationResult result;
    if (!session_snapshot_ || session_snapshot_->kind != RuntimeSessionKind::deuteros_amiga_title_stage
        || !deuteros_amiga_ || !native_runtime_memory_ || !deuteros_amiga_title_fifth_service_plan_) {
        result.error = "Deuteros tail source table requires the active fifth-service boundary";
        return result;
    }
    try {
        auto pending = *deuteros_amiga_->title_stage_session();
        const auto plan = pending.observe_tail_source_table(observation);
        if (!plan) { result.error = "Deuteros tail source table did not match the next owned boundary"; return result; }
        NativeRuntimeEffectBatch batch{"deuteros-amiga-title-tail-source-table-" + std::to_string(observation.trace_sequence), true, {
            {1, {NativeRuntimeAddressSpace::linear, std::nullopt, plan->destination_addresses[0]},
                MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, plan->destination_values[0]},
            {2, {NativeRuntimeAddressSpace::linear, std::nullopt, plan->destination_addresses[1]},
                MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, plan->destination_values[1]},
            {3, {NativeRuntimeAddressSpace::linear, std::nullopt, plan->descriptor_address + plan->descriptor_offsets[0]},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, plan->descriptor_values[0]},
            {4, {NativeRuntimeAddressSpace::linear, std::nullopt, plan->descriptor_address + plan->descriptor_offsets[1]},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, plan->descriptor_values[1]},
            {5, {NativeRuntimeAddressSpace::linear, std::nullopt, plan->descriptor_address + plan->descriptor_offsets[2]},
                MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, plan->descriptor_values[2]},
            {6, {NativeRuntimeAddressSpace::linear, std::nullopt, plan->descriptor_address + plan->descriptor_offsets[3]},
                MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, plan->descriptor_values[3]},
        }};
        auto memory = *native_runtime_memory_;
        const auto applied = memory.apply(batch);
        if (!applied.accepted) { result.error = "Runtime-memory application rejected: " + applied.error; return result; }
        if (!deuteros_amiga_->observe_title_tail_source_table(observation)) {
            result.error = "Deuteros tail source table disappeared before commit";
            return result;
        }
        *native_runtime_memory_ = std::move(memory);
        result.accepted = true;
    } catch (const std::exception& error) { result.error = std::string("Deuteros tail source table rejected: ") + error.what(); }
    return result;
}

DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_load_selector(
    const DeuterosAmigaObservedLoadSelector observation) {
    DeuterosAmigaTitleDependencyObservationResult result;
    if (!session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::deuteros_amiga_title_stage
        || !deuteros_amiga_ || !deuteros_amiga_->title_stage_session()
        || deuteros_amiga_title_load_copy_) {
        result.error = "Deuteros load selector requires its active service boundary";
        return result;
    }
    try {
        auto preview_session = *deuteros_amiga_->title_stage_session();
        const auto preview = preview_session.observe_load_selector(observation);
        if (!preview) {
            result.error = "Deuteros load selector did not match the next owned boundary";
            return result;
        }
        if (deuteros_amiga_trackdisk_eon_checkpoint_
            && !deuteros_amiga_trackdisk_eon_checkpoint_->title_load_media_staged_by_eon) {
            const auto media = advance_deuteros_amiga_title_load_eon_media();
            if (!media.accepted) {
                result.error = media.error;
                return result;
            }
        }
        auto memory = *native_runtime_memory_;
        bool eon_copy_staged = false;
        std::string copy_sha256;
        std::uint32_t active_table_base = 0;
        std::optional<std::uint16_t> active_table_word;
        std::string active_table_word_sha256;
        std::uint32_t active_table_target = 0;
        bool eon_command_stream_loaded = false;
        std::uint32_t eon_command_stream_bytes = 0;
        std::string eon_command_stream_sha256;
        if (deuteros_amiga_trackdisk_eon_checkpoint_
            && deuteros_amiga_trackdisk_eon_checkpoint_->title_load_media_staged_by_eon
            && preview->outcome == DeuterosAmigaTitleLoadServiceOutcome::copy_boundary) {
            const auto copy_size = static_cast<std::size_t>(preview->copy_longword_count) * 4U;
            if (preview->copy_destination_address != 0x1c482 || copy_size != 0x2880) {
                result.error = "Deuteros Eon selected copy is outside the recovered span";
                return result;
            }
            const auto source = memory.read_linear_range(preview->copy_source_address, copy_size);
            if (!source) {
                result.error = "Deuteros Eon selected copy source is not fully owned";
                return result;
            }
            NativeRuntimeEffectBatch batch{
                "deuteros-amiga-title-load-eon-copy-"
                    + std::to_string(active_runtime_generation_), true, {}};
            batch.effects.reserve(copy_size);
            for (std::size_t index = 0; index < copy_size; ++index) {
                batch.effects.push_back({index + 1U,
                    {NativeRuntimeAddressSpace::linear, std::nullopt,
                        preview->copy_destination_address + index},
                    MemoryTransferElementWidth::byte,
                    NativeRuntimeByteOrder::big_endian, (*source)[index]});
            }
            const auto applied = memory.apply(batch);
            if (!applied.accepted) {
                result.error = "Deuteros Eon selected copy rejected: " + applied.error;
                return result;
            }
            const auto table_base_bytes = memory.read_linear_range(0x1f97c, 4);
            if (!table_base_bytes) {
                result.error = "Deuteros Eon dispatch table base is not owned after copy";
                return result;
            }
            active_table_base = (static_cast<std::uint32_t>((*table_base_bytes)[0]) << 24U)
                | (static_cast<std::uint32_t>((*table_base_bytes)[1]) << 16U)
                | (static_cast<std::uint32_t>((*table_base_bytes)[2]) << 8U)
                | static_cast<std::uint32_t>((*table_base_bytes)[3]);
            if (active_table_base == preview->copy_destination_address) {
                const auto table_word_address = active_table_base + 0xf9U * 2U;
                const auto table_word = memory.read_linear_range(table_word_address, 2);
                if (!table_word) {
                    result.error = "Deuteros Eon active dispatch word is not owned after copy";
                    return result;
                }
                const auto word_value = static_cast<std::uint16_t>(
                    (static_cast<std::uint16_t>((*table_word)[0]) << 8U)
                    | (*table_word)[1]);
                const auto signed_word = static_cast<std::int16_t>(word_value);
                const auto target = static_cast<std::int64_t>(active_table_base)
                    + static_cast<std::int64_t>(signed_word);
                if (target < 0 || target >= 0x1000000) {
                    result.error = "Deuteros Eon active dispatch target exceeds Amiga address space";
                    return result;
                }
                active_table_word = word_value;
                active_table_word_sha256 = to_hex(sha256(*table_word));
                active_table_target = static_cast<std::uint32_t>(target);
                if (active_table_target == 0x1cc82U) {
                    constexpr std::string_view command_stream_sha256 =
                        "4ab1f73ebb6abe3ed3eb4bf093c268c6019bf834fedd00ba19201bd0b9b897f5";
                    const auto stream = memory.read_linear_range(active_table_target, 11);
                    if (!stream || to_hex(sha256(*stream)) != command_stream_sha256) {
                        result.error =
                            "Deuteros Eon selected command bytes do not match the owned Disk 1 stream";
                        return result;
                    }
                    eon_command_stream_loaded = true;
                    eon_command_stream_bytes = 11;
                    eon_command_stream_sha256 = to_hex(sha256(*stream));
                }
            }
            eon_copy_staged = true;
            copy_sha256 = to_hex(sha256(*source));
        }
        const auto plan = deuteros_amiga_->observe_title_load_selector(observation);
        if (!plan || plan->outcome != preview->outcome
            || plan->copy_source_address != preview->copy_source_address
            || plan->copy_destination_address != preview->copy_destination_address) {
            result.error = "Deuteros load selector disappeared before commit";
            return result;
        }
        if (deuteros_amiga_trackdisk_eon_checkpoint_
            && deuteros_amiga_trackdisk_eon_checkpoint_->title_load_media_staged_by_eon) {
            auto& checkpoint = *deuteros_amiga_trackdisk_eon_checkpoint_;
            checkpoint.title_load_selector_observed = true;
            checkpoint.title_load_selector_value = observation.observed_value;
            if (eon_copy_staged) {
                checkpoint.title_load_copy_staged_by_eon = true;
                checkpoint.title_load_original_copy_observed = false;
                checkpoint.title_load_copy_source_address = plan->copy_source_address;
                checkpoint.title_load_copy_destination_address = plan->copy_destination_address;
                checkpoint.title_load_copy_bytes = static_cast<std::uint32_t>(
                    plan->copy_longword_count * 4U);
                checkpoint.title_load_copy_sha256 = std::move(copy_sha256);
                checkpoint.active_dispatch_table_base = active_table_base;
                checkpoint.active_dispatch_table_word = active_table_word;
                checkpoint.active_dispatch_table_word_sha256 =
                    std::move(active_table_word_sha256);
                checkpoint.active_dispatch_table_target = active_table_target;
                checkpoint.eon_command_stream_loaded = eon_command_stream_loaded;
                checkpoint.original_command_bytes_observed = false;
                checkpoint.eon_command_stream_address = active_table_target;
                checkpoint.eon_command_stream_bytes = eon_command_stream_bytes;
                checkpoint.eon_command_stream_sha256 =
                    std::move(eon_command_stream_sha256);
            }
        }
        *native_runtime_memory_ = std::move(memory);
        if (deuteros_amiga_trackdisk_eon_checkpoint_
            && deuteros_amiga_trackdisk_eon_checkpoint_->generation
                == active_runtime_generation_
            && deuteros_amiga_trackdisk_eon_checkpoint_->eon_command_stream_loaded
            && deuteros_amiga_title_initializer_eon_checkpoint_
            && deuteros_amiga_title_initializer_eon_checkpoint_->generation
                == active_runtime_generation_
            && deuteros_amiga_title_initializer_eon_memory_) {
            auto candidate_memory = *deuteros_amiga_title_initializer_eon_memory_;
            auto candidate_checkpoint = *deuteros_amiga_title_initializer_eon_checkpoint_;
            try {
                DeuterosAmigaTitleInitializerEonCompatibilityService::
                    advance_first_command_candidate(candidate_checkpoint,
                        *deuteros_amiga_trackdisk_eon_checkpoint_,
                        *native_runtime_memory_, candidate_memory);
                deuteros_amiga_title_initializer_eon_memory_ =
                    std::move(candidate_memory);
                deuteros_amiga_title_initializer_eon_checkpoint_ =
                    std::move(candidate_checkpoint);
            } catch (const std::exception&) {
                // Keep the already admitted title prefix and exact selector
                // result; the command boundary stays closed on mismatch.
            }
        }
        if (plan->outcome == DeuterosAmigaTitleLoadServiceOutcome::copy_boundary) {
            deuteros_amiga_title_load_copy_.emplace(BoundedMemoryTransferContract{
                0x38a28, plan->copy_source_address, plan->copy_destination_address,
                4, 4, plan->copy_longword_count, 256,
                MemoryTransferElementWidth::longword, 0x1000000});
            ++deuteros_amiga_title_load_copy_generation_;
        }
        result.accepted = true;
    } catch (const std::exception& error) {
        result.error = std::string("Deuteros load selector rejected: ") + error.what();
    }
    return result;
}

DeuterosAmigaTitleDependencyObservationResult ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_load_copy_chunk(const DeuterosAmigaObservedLoadCopyChunk observation){
    DeuterosAmigaTitleDependencyObservationResult result;
    if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::deuteros_amiga_title_stage||!deuteros_amiga_||!deuteros_amiga_title_load_copy_||!native_runtime_memory_){result.error="Deuteros load-copy chunk requires its active owned copy boundary";return result;}
    try{
        auto next_transfer=*deuteros_amiga_title_load_copy_;
        const auto admitted=next_transfer.observe_chunk({observation.trace_sequence,observation.instruction_address,observation.first_longword_index,observation.source_address,observation.destination_address,observation.observed_longwords});
        if(!admitted.accepted){result.error=admitted.error;return result;}
        auto next_memory=*native_runtime_memory_;
        if(next_transfer.checkpoint().complete){const auto batch=make_bounded_memory_transfer_batch(next_transfer.checkpoint(),"deuteros-amiga-title-load-copy-"+std::to_string(deuteros_amiga_title_load_copy_generation_));if(!batch){result.error="Completed Deuteros load copy did not produce an admitted batch";return result;}const auto applied=next_memory.apply(*batch);if(!applied.accepted){result.error="Runtime-memory application rejected: "+applied.error;return result;}}
        if(!deuteros_amiga_->observe_title_load_copy_chunk(observation)){result.error="Deuteros load-copy chunk did not match the next owned boundary";return result;}
        *deuteros_amiga_title_load_copy_=std::move(next_transfer);
        *native_runtime_memory_=std::move(next_memory);
        result.accepted=true;
    }catch(const std::exception&e){result.error=std::string("Deuteros load-copy chunk rejected: ")+e.what();}
    return result;
}

DeuterosAmigaTitleDependencyObservationResult ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_load_dispatch_table_base(const DeuterosAmigaObservedLoadDispatchTableBase observation){
    DeuterosAmigaTitleDependencyObservationResult result;if(!deuteros_amiga_||!deuteros_amiga_title_load_copy_||!deuteros_amiga_title_load_copy_->checkpoint().complete){result.error="Deuteros dispatch base requires the completed owned load copy";return result;}try{if(!deuteros_amiga_->observe_title_load_dispatch_table_base(observation)){result.error="Deuteros dispatch base did not match the next owned boundary";return result;}result.accepted=true;}catch(const std::exception&e){result.error=std::string("Deuteros dispatch base rejected: ")+e.what();}return result;
}

DeuterosAmigaTitleDependencyObservationResult ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_load_dispatch_table_word(const DeuterosAmigaObservedLoadDispatchTableWord observation){
    DeuterosAmigaTitleDependencyObservationResult result;if(!deuteros_amiga_||!native_runtime_memory_){result.error="Deuteros dispatch word requires the active owned title runtime";return result;}try{auto plan=deuteros_amiga_->observe_title_load_dispatch_table_word(observation);if(!plan){result.error="Deuteros dispatch word did not match the next owned boundary";return result;}NativeRuntimeEffectBatch batch{"deuteros-amiga-title-dispatch-"+std::to_string(deuteros_amiga_title_load_copy_generation_),true,{{1,{NativeRuntimeAddressSpace::linear,std::nullopt,plan->byte_write_address},MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::big_endian,plan->byte_write_value}}};auto next=*native_runtime_memory_;const auto applied=next.apply(batch);if(!applied.accepted){result.error="Runtime-memory application rejected: "+applied.error;return result;}*native_runtime_memory_=std::move(next);result.accepted=true;}catch(const std::exception&e){result.error=std::string("Deuteros dispatch word rejected: ")+e.what();}return result;
}

DeuterosAmigaTitleDependencyObservationResult ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_command_opcode(const DeuterosAmigaObservedTitleCommandOpcode observation){
    DeuterosAmigaTitleDependencyObservationResult result;if(!deuteros_amiga_){result.error="Deuteros command opcode requires the active owned title runtime";return result;}try{if(!deuteros_amiga_->observe_title_command_opcode(observation)){result.error="Deuteros command opcode did not match the next owned boundary";return result;}++deuteros_amiga_title_command_generation_;result.accepted=true;}catch(const std::exception&e){result.error=std::string("Deuteros command opcode rejected: ")+e.what();}return result;
}

#define EON_DEUTEROS_COMMAND_WRITE(method, opening_method, type, width_expr, effects_expr) \
DeuterosAmigaTitleDependencyObservationResult ReleaseRuntimeCoordinator::method(const type observation){DeuterosAmigaTitleDependencyObservationResult result;if(!deuteros_amiga_||!native_runtime_memory_||deuteros_amiga_title_command_generation_==0){result.error="Deuteros command write requires an active owned command generation";return result;}try{auto plan=deuteros_amiga_->opening_method(observation);if(!plan){result.error="Deuteros command write did not match its owned boundary";return result;}NativeRuntimeEffectBatch batch{"deuteros-amiga-title-command-"+std::to_string(deuteros_amiga_title_command_generation_),true,effects_expr};auto next=*native_runtime_memory_;const auto applied=next.apply(batch);if(!applied.accepted){result.error="Runtime-memory application rejected: "+applied.error;return result;}*native_runtime_memory_=std::move(next);result.accepted=true;}catch(const std::exception&e){result.error=std::string("Deuteros command write rejected: ")+e.what();}return result;}
EON_DEUTEROS_COMMAND_WRITE(observe_deuteros_amiga_title_command_operand_byte,observe_title_command_operand_byte,DeuterosAmigaObservedTitleCommandOperandByte,MemoryTransferElementWidth::longword,(std::vector<NativeRuntimeWriteEffect>{{1,{NativeRuntimeAddressSpace::linear,std::nullopt,plan->destination_address},MemoryTransferElementWidth::longword,NativeRuntimeByteOrder::big_endian,plan->destination_value}}))
EON_DEUTEROS_COMMAND_WRITE(observe_deuteros_amiga_title_command_pointer_long,observe_title_command_pointer_long,DeuterosAmigaObservedTitleCommandPointerLong,MemoryTransferElementWidth::longword,(std::vector<NativeRuntimeWriteEffect>{{1,{NativeRuntimeAddressSpace::linear,std::nullopt,plan->destination_address},MemoryTransferElementWidth::longword,NativeRuntimeByteOrder::big_endian,plan->destination_value}}))
#undef EON_DEUTEROS_COMMAND_WRITE

DeuterosAmigaTitleDependencyObservationResult ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_command_eight_pointer(const DeuterosAmigaObservedTitleCommandEightPointer observation){DeuterosAmigaTitleDependencyObservationResult result;if(!deuteros_amiga_){result.error="Deuteros command-eight pointer requires active title runtime";return result;}try{if(!deuteros_amiga_->observe_title_command_eight_pointer(observation)){result.error="Deuteros command-eight pointer did not match boundary";return result;}result.accepted=true;}catch(const std::exception&e){result.error=e.what();}return result;}

#define EON_DEUTEROS_COMMAND_EIGHT_WRITE(method, opening_method, type) \
DeuterosAmigaTitleDependencyObservationResult ReleaseRuntimeCoordinator::method(const type observation){DeuterosAmigaTitleDependencyObservationResult result;if(!deuteros_amiga_||!native_runtime_memory_||deuteros_amiga_title_command_generation_==0){result.error="Deuteros command-eight write requires active generation";return result;}try{auto plan=deuteros_amiga_->opening_method(observation);if(!plan){result.error="Deuteros command-eight write did not match boundary";return result;}if(plan->destination_addresses[0]!=0){NativeRuntimeEffectBatch batch{"deuteros-amiga-title-command-"+std::to_string(deuteros_amiga_title_command_generation_),true,{{1,{NativeRuntimeAddressSpace::linear,std::nullopt,plan->destination_addresses[0]},MemoryTransferElementWidth::longword,NativeRuntimeByteOrder::big_endian,plan->destination_value},{2,{NativeRuntimeAddressSpace::linear,std::nullopt,plan->destination_addresses[1]},MemoryTransferElementWidth::longword,NativeRuntimeByteOrder::big_endian,plan->destination_value}}};auto next=*native_runtime_memory_;const auto applied=next.apply(batch);if(!applied.accepted){result.error="Runtime-memory application rejected: "+applied.error;return result;}*native_runtime_memory_=std::move(next);}result.accepted=true;}catch(const std::exception&e){result.error=std::string("Deuteros command-eight write rejected: ")+e.what();}return result;}
EON_DEUTEROS_COMMAND_EIGHT_WRITE(observe_deuteros_amiga_title_command_eight_mode,observe_title_command_eight_mode,DeuterosAmigaObservedTitleCommandEightMode)
EON_DEUTEROS_COMMAND_EIGHT_WRITE(observe_deuteros_amiga_title_command_eight_scale,observe_title_command_eight_scale,DeuterosAmigaObservedTitleCommandEightScale)
#undef EON_DEUTEROS_COMMAND_EIGHT_WRITE

DeuterosAmigaTitleDependencyObservationResult ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_command_call_return(const DeuterosAmigaObservedTitleCommandCallReturn observation){DeuterosAmigaTitleDependencyObservationResult result;if(!deuteros_amiga_){result.error="Deuteros command call return requires active title runtime";return result;}try{if(!deuteros_amiga_->observe_title_command_call_return(observation)){result.error="Deuteros command call return did not match boundary";return result;}result.accepted=true;}catch(const std::exception&e){result.error=e.what();}return result;}

DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_command_planar_write(
    const DeuterosAmigaObservedTitleCommandPlanarWrite observation) {
    DeuterosAmigaTitleDependencyObservationResult result;
    if (!active_ || !session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::deuteros_amiga_title_stage
        || !deuteros_amiga_ || !native_runtime_memory_
        || deuteros_amiga_title_command_generation_ == 0) {
        result.error = "Deuteros planar command requires an active owned command generation";
        return result;
    }
    try {
        // Validate and derive all effects against a private title-session
        // copy first. The live command state is advanced only after the
        // complete memory copy passes overlap/order/bounds admission.
        if (!deuteros_amiga_->title_stage_session()) {
            result.error = "Deuteros planar command requires the owned title-stage session";
            return result;
        }
        auto preview_session = *deuteros_amiga_->title_stage_session();
        const auto plan = preview_session.observe_command_planar_write(observation);
        if (!plan) {
            result.error = "Deuteros planar command did not match its owned boundary";
            return result;
        }
        NativeRuntimeEffectBatch batch{
            "deuteros-amiga-title-command-planar-"
                + std::to_string(deuteros_amiga_title_command_generation_),
            true,
            {}};
        batch.effects.reserve(plan->destination_addresses.size() + 1U);
        for (std::size_t index = 0; index < plan->destination_addresses.size(); ++index) {
            batch.effects.push_back({index + 1U,
                {NativeRuntimeAddressSpace::linear, std::nullopt,
                    plan->destination_addresses[index]},
                MemoryTransferElementWidth::byte,
                NativeRuntimeByteOrder::big_endian,
                plan->destination_values[index]});
        }
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt,
                plan->destination_pointer_cell_address},
            MemoryTransferElementWidth::longword,
            NativeRuntimeByteOrder::big_endian,
            plan->destination_pointer_value});
        auto next_memory = *native_runtime_memory_;
        const auto applied = next_memory.apply(batch);
        if (!applied.accepted) {
            result.error = "Runtime-memory application rejected: " + applied.error;
            return result;
        }
        auto next_surface = deuteros_amiga_title_planar_surface_.value_or(
            DeuterosAmigaTitlePlanarSurface{});
        const auto surface_applied = next_surface.apply(plan->destination_addresses,
            plan->destination_values, deuteros_amiga_title_command_generation_);
        if (!surface_applied.accepted) {
            result.error = "Native planar-surface application rejected: "
                + surface_applied.error;
            return result;
        }
        // The same observation was fully validated without touching live
        // state. Committing it now is deterministic and allocation-free.
        if (!deuteros_amiga_->observe_title_command_planar_write(observation)) {
            result.error = "Deuteros planar command disappeared before commit";
            return result;
        }
        *native_runtime_memory_ = std::move(next_memory);
        deuteros_amiga_title_planar_surface_ = std::move(next_surface);
        deuteros_amiga_title_planar_base_ = plan->observation.observed_pointer_values[1];
        deuteros_amiga_title_planar_generation_ =
            deuteros_amiga_title_command_generation_;
        result.accepted = true;
    } catch (const std::exception& e) {
        result.error = std::string("Deuteros planar command rejected: ") + e.what();
    }
    return result;
}

DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_command_planar_variant_write(
    const DeuterosAmigaObservedTitleCommandPlanarVariantWrite observation) {
    DeuterosAmigaTitleDependencyObservationResult result;
    if (!active_ || !session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::deuteros_amiga_title_stage
        || !deuteros_amiga_ || !native_runtime_memory_
        || deuteros_amiga_title_command_generation_ == 0) {
        result.error = "Deuteros planar variant requires an active owned command generation";
        return result;
    }
    try {
        if (!deuteros_amiga_->title_stage_session()) {
            result.error = "Deuteros planar variant requires the owned title-stage session";
            return result;
        }
        auto preview_session = *deuteros_amiga_->title_stage_session();
        const auto plan = preview_session.observe_command_planar_variant_write(observation);
        if (!plan) {
            result.error = "Deuteros planar variant did not match its owned boundary";
            return result;
        }
        auto next_memory = *native_runtime_memory_;
        if (plan->variant == DeuterosAmigaTitlePlanarVariant::positive_clear
            || plan->variant == DeuterosAmigaTitlePlanarVariant::positive_set) {
            for (std::size_t index = 0; index < plan->destination_addresses.size(); ++index) {
                const NativeRuntimeLocation location{NativeRuntimeAddressSpace::linear,
                    std::nullopt, plan->destination_addresses[index]};
                const auto known = next_memory.read_byte(location);
                if (known && *known != static_cast<std::uint8_t>(
                        observation.observed_base_values[index])) {
                    result.error = "Deuteros planar destination read contradicts owned runtime memory";
                    return result;
                }
            }
        }
        NativeRuntimeEffectBatch batch{
            "deuteros-amiga-title-command-planar-variant-"
                + std::to_string(deuteros_amiga_title_command_generation_),
            true, {}};
        batch.effects.reserve(plan->destination_addresses.size() + 1U);
        for (std::size_t index = 0; index < plan->destination_addresses.size(); ++index) {
            batch.effects.push_back({index + 1U,
                {NativeRuntimeAddressSpace::linear, std::nullopt,
                    plan->destination_addresses[index]},
                MemoryTransferElementWidth::byte,
                NativeRuntimeByteOrder::big_endian,
                plan->destination_values[index]});
        }
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt,
                plan->destination_pointer_cell_address},
            MemoryTransferElementWidth::longword,
            NativeRuntimeByteOrder::big_endian,
            plan->destination_pointer_value});
        const auto applied = next_memory.apply(batch);
        if (!applied.accepted) {
            result.error = "Runtime-memory application rejected: " + applied.error;
            return result;
        }

        auto next_surface = deuteros_amiga_title_planar_surface_;
        if (plan->recovered_title_surface_layout) {
            auto candidate = next_surface.value_or(DeuterosAmigaTitlePlanarSurface{});
            const auto surface_applied = candidate.apply(plan->destination_addresses,
                plan->destination_values, deuteros_amiga_title_command_generation_);
            if (!surface_applied.accepted) {
                result.error = "Native planar-surface application rejected: "
                    + surface_applied.error;
                return result;
            }
            next_surface = std::move(candidate);
        }
        if (!deuteros_amiga_->observe_title_command_planar_variant_write(observation)) {
            result.error = "Deuteros planar variant disappeared before commit";
            return result;
        }
        *native_runtime_memory_ = std::move(next_memory);
        deuteros_amiga_title_planar_surface_ = std::move(next_surface);
        if (plan->recovered_title_surface_layout) {
            deuteros_amiga_title_planar_base_ = plan->destination_addresses[0];
            deuteros_amiga_title_planar_generation_ =
                deuteros_amiga_title_command_generation_;
        }
        result.accepted = true;
    } catch (const std::exception& e) {
        result.error = std::string("Deuteros planar variant rejected: ") + e.what();
    }
    return result;
}

DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_command_negative_service(
    const DeuterosAmigaObservedTitleCommandNegativeService observation) {
    DeuterosAmigaTitleDependencyObservationResult result;
    if (!active_ || !session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::deuteros_amiga_title_stage
        || !deuteros_amiga_ || deuteros_amiga_title_command_generation_ == 0) {
        result.error = "Deuteros negative service requires an active owned command generation";
        return result;
    }
    try {
        if (!deuteros_amiga_->title_stage_session()) {
            result.error = "Deuteros negative service requires the owned title-stage session";
            return result;
        }
        auto preview_session = *deuteros_amiga_->title_stage_session();
        const auto plan = preview_session.observe_command_negative_service(observation);
        if (!plan) {
            result.error = "Deuteros negative service did not match its owned boundary";
            return result;
        }
        if (!deuteros_amiga_->observe_title_command_negative_service(observation)) {
            result.error = "Deuteros negative service disappeared before commit";
            return result;
        }
        result.accepted = true;
    } catch (const std::exception& e) {
        result.error = std::string("Deuteros negative service rejected: ") + e.what();
    }
    return result;
}

DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_post_command_pointer_route(
    const DeuterosAmigaObservedTitlePostCommandPointerRoute observation) {
    DeuterosAmigaTitleDependencyObservationResult result;
    if (!active_ || !session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::deuteros_amiga_title_stage
        || !deuteros_amiga_ || !native_runtime_memory_) {
        result.error = "Deuteros post-command route requires an active owned title session";
        return result;
    }
    try {
        if (!deuteros_amiga_->title_stage_session()) {
            result.error = "Deuteros post-command route requires the owned title-stage session";
            return result;
        }
        auto preview_session = *deuteros_amiga_->title_stage_session();
        const auto plan = preview_session.observe_post_command_pointer_route(observation);
        if (!plan) {
            result.error = "Deuteros post-command route did not match its owned boundary";
            return result;
        }
        auto next_memory = *native_runtime_memory_;
        NativeRuntimeEffectBatch batch{"deuteros-amiga-title-post-command-pointer-route",
            true,{}};
        for (std::size_t index=0; index<plan->effect_count; ++index) {
            batch.effects.push_back({index+1U,
                {NativeRuntimeAddressSpace::linear,std::nullopt,
                    plan->destination_addresses[index]},
                plan->destination_widths[index],NativeRuntimeByteOrder::big_endian,
                plan->destination_values[index]});
        }
        const auto applied=next_memory.apply(batch);
        if (!applied.accepted) {
            result.error="Runtime-memory application rejected: "+applied.error;
            return result;
        }
        if (!deuteros_amiga_->observe_title_post_command_pointer_route(observation)) {
            result.error="Deuteros post-command route disappeared before commit";
            return result;
        }
        *native_runtime_memory_=std::move(next_memory);
        result.accepted=true;
    } catch(const std::exception& e) {
        result.error=std::string("Deuteros post-command route rejected: ")+e.what();
    }
    return result;
}

DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_post_command_graphics_return(
    const DeuterosAmigaObservedGraphicsVectorReturn observation) {
    DeuterosAmigaTitleDependencyObservationResult result;
    if (!active_ || !session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::deuteros_amiga_title_stage
        || !deuteros_amiga_ || !native_runtime_memory_) {
        result.error="Deuteros post-command graphics return requires an active owned title session";
        return result;
    }
    try {
        if (!deuteros_amiga_->title_stage_session()) {
            result.error="Deuteros post-command graphics return requires the owned title-stage session";
            return result;
        }
        auto preview=*deuteros_amiga_->title_stage_session();
        const auto plan=preview.observe_post_command_graphics_return(observation);
        if (!plan) {
            result.error="Deuteros post-command graphics return did not match its owned boundary";
            return result;
        }
        auto next_memory=*native_runtime_memory_;
        NativeRuntimeEffectBatch batch{"deuteros-amiga-title-post-command-graphics-return",
            true,{{1,{NativeRuntimeAddressSpace::linear,std::nullopt,
                plan->cleared_byte_address},MemoryTransferElementWidth::byte,
                NativeRuntimeByteOrder::big_endian,plan->cleared_byte_value}}};
        const auto applied=next_memory.apply(batch);
        if (!applied.accepted) {
            result.error="Runtime-memory application rejected: "+applied.error;
            return result;
        }
        if (!deuteros_amiga_->observe_title_post_command_graphics_return(observation)) {
            result.error="Deuteros post-command graphics return disappeared before commit";
            return result;
        }
        *native_runtime_memory_=std::move(next_memory);
        result.accepted=true;
    } catch(const std::exception& e) {
        result.error=std::string("Deuteros post-command graphics return rejected: ")+e.what();
    }
    return result;
}

DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::advance_deuteros_amiga_title_post_command_first_dispatch() {
    DeuterosAmigaTitleDependencyObservationResult result;
    if (!active_ || !session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::deuteros_amiga_title_stage
        || !deuteros_amiga_ || !deuteros_amiga_->title_stage_session()) {
        result.error="Deuteros first post-command dispatch requires an active owned title session";
        return result;
    }
    try {
        auto preview=*deuteros_amiga_->title_stage_session();
        if (!preview.advance_post_command_first_dispatch()) {
            result.error="Deuteros first post-command dispatch did not match its owned boundary";
            return result;
        }
        if (!deuteros_amiga_->advance_title_post_command_first_dispatch()) {
            result.error="Deuteros first post-command dispatch disappeared before commit";
            return result;
        }
        result.accepted=true;
    } catch(const std::exception& e) {
        result.error=std::string("Deuteros first post-command dispatch rejected: ")+e.what();
    }
    return result;
}

DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_post_command_first_dispatch_header(
    const DeuterosAmigaObservedTitleFirstDispatchHeader observation) {
    DeuterosAmigaTitleDependencyObservationResult result;
    if (!active_ || !session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::deuteros_amiga_title_stage
        || !deuteros_amiga_ || !native_runtime_memory_
        || !deuteros_amiga_->title_stage_session()) {
        result.error="Deuteros first dispatch header requires an active owned title session";
        return result;
    }
    try {
        auto preview=*deuteros_amiga_->title_stage_session();
        const auto plan=preview.observe_post_command_first_dispatch_header(observation);
        if (!plan) {
            result.error="Deuteros first dispatch header did not match its owned boundary";
            return result;
        }
        auto next_memory=*native_runtime_memory_;
        NativeRuntimeEffectBatch batch{"deuteros-amiga-title-first-dispatch-header",true,{}};
        for(std::size_t i=0;i<2;++i) batch.effects.push_back({i+1U,
            {NativeRuntimeAddressSpace::linear,std::nullopt,plan->destination_addresses[i]},
            MemoryTransferElementWidth::word,NativeRuntimeByteOrder::big_endian,
            plan->destination_values[i]});
        const auto applied=next_memory.apply(batch);
        if(!applied.accepted){result.error="Runtime-memory application rejected: "+applied.error;return result;}
        if(!deuteros_amiga_->observe_title_post_command_first_dispatch_header(observation)){
            result.error="Deuteros first dispatch header disappeared before commit";return result;}
        *native_runtime_memory_=std::move(next_memory);
        result.accepted=true;
    }catch(const std::exception&e){result.error=std::string("Deuteros first dispatch header rejected: ")+e.what();}
    return result;
}

DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::advance_deuteros_amiga_title_post_command_first_dispatch_packet() {
    DeuterosAmigaTitleDependencyObservationResult result;
    if(!active_||!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::deuteros_amiga_title_stage
        ||!deuteros_amiga_||!native_runtime_memory_||!deuteros_amiga_->title_stage_session()){
        result.error="Deuteros first dispatch packet requires an active owned title session";return result;}
    try{
        auto preview=*deuteros_amiga_->title_stage_session();
        const auto plan=preview.advance_post_command_first_dispatch_packet();
        if(!plan){result.error="Deuteros first dispatch packet did not match its owned boundary";return result;}
        auto next_memory=*native_runtime_memory_;
        NativeRuntimeEffectBatch batch{"deuteros-amiga-title-first-dispatch-packet",true,{}};
        for(std::size_t i=0;i<4;++i)batch.effects.push_back({i+1U,
            {NativeRuntimeAddressSpace::linear,std::nullopt,plan->destination_addresses[i]},
            plan->destination_widths[i],NativeRuntimeByteOrder::big_endian,plan->destination_values[i]});
        const auto applied=next_memory.apply(batch);
        if(!applied.accepted){result.error="Runtime-memory application rejected: "+applied.error;return result;}
        if(!deuteros_amiga_->advance_title_post_command_first_dispatch_packet()){
            result.error="Deuteros first dispatch packet disappeared before commit";return result;}
        *native_runtime_memory_=std::move(next_memory);result.accepted=true;
    }catch(const std::exception&e){result.error=std::string("Deuteros first dispatch packet rejected: ")+e.what();}
    return result;
}

DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::advance_deuteros_amiga_title_post_command_first_dispatch_decode(){
    DeuterosAmigaTitleDependencyObservationResult result;
    if(!active_||!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::deuteros_amiga_title_stage
        ||!deuteros_amiga_||!native_runtime_memory_||!deuteros_amiga_->title_stage_session()){
        result.error="Deuteros first dispatch decode requires an active owned title session";return result;}
    try{
        auto preview=*deuteros_amiga_->title_stage_session();const auto plan=preview.advance_post_command_first_dispatch_decode();
        if(!plan){result.error="Deuteros first dispatch decode did not match its owned boundary";return result;}
        auto next_memory=*native_runtime_memory_;
        NativeRuntimeEffectBatch batch{"deuteros-amiga-title-first-dispatch-decode",true,{}};
        batch.effects.reserve(plan->destination_addresses.size());
        for(std::size_t i=0;i<plan->destination_addresses.size();++i)batch.effects.push_back({i+1U,
            {NativeRuntimeAddressSpace::linear,std::nullopt,plan->destination_addresses[i]},
            MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::big_endian,plan->destination_values[i]});
        const auto applied=next_memory.apply(batch);if(!applied.accepted){result.error="Runtime-memory application rejected: "+applied.error;return result;}
        if(!deuteros_amiga_->advance_title_post_command_first_dispatch_decode()){result.error="Deuteros first dispatch decode disappeared before commit";return result;}
        *native_runtime_memory_=std::move(next_memory);result.accepted=true;
    }catch(const std::exception&e){result.error=std::string("Deuteros first dispatch decode rejected: ")+e.what();}
    return result;
}

DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::advance_deuteros_amiga_title_post_command_first_dispatch_caller_tail(){
    DeuterosAmigaTitleDependencyObservationResult result;
    if(!active_||!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::deuteros_amiga_title_stage
        ||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()){
        result.error="Deuteros first dispatch caller tail requires an active owned title session";return result;}
    try{
        auto preview=*deuteros_amiga_->title_stage_session();
        if(!preview.advance_post_command_first_dispatch_caller_tail()){
            result.error="Deuteros first dispatch caller tail did not match its owned boundary";return result;}
        if(!deuteros_amiga_->advance_title_post_command_first_dispatch_caller_tail()){
            result.error="Deuteros first dispatch caller tail disappeared before commit";return result;}
        result.accepted=true;
    }catch(const std::exception&e){result.error=std::string("Deuteros first dispatch caller tail rejected: ")+e.what();}
    return result;
}

DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_post_command_first_dispatch_destination_words(
    const DeuterosAmigaObservedTitleFirstDispatchDestinationWords observation){
    DeuterosAmigaTitleDependencyObservationResult result;
    if(!active_||!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::deuteros_amiga_title_stage
        ||!deuteros_amiga_||!native_runtime_memory_||!deuteros_amiga_->title_stage_session()){
        result.error="Deuteros first merge requires an active owned title session";return result;}
    try{
        auto preview=*deuteros_amiga_->title_stage_session();const auto plan=preview.observe_post_command_first_dispatch_destination_words(observation);
        if(!plan){result.error="Deuteros first merge did not match its owned boundary";return result;}
        auto next_memory=*native_runtime_memory_;
        for(std::size_t i=0;i<observation.source_addresses.size();++i){
            const auto address=observation.source_addresses[i];const auto word=observation.observed_words[i];
            const auto high=next_memory.read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,address});
            const auto low=next_memory.read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,address+1U});
            if((high&&*high!=static_cast<std::uint8_t>(word>>8U))
                ||(low&&*low!=static_cast<std::uint8_t>(word&0xffU))){
                result.error="Deuteros first merge observation contradicts owned runtime memory";return result;}
        }
        for(std::size_t i=0;i<observation.mask_source_addresses.size();++i){
            const auto address=observation.mask_source_addresses[i];const auto word=observation.observed_mask_words[i];
            const auto high=next_memory.read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,address});
            const auto low=next_memory.read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,address+1U});
            if((high&&*high!=static_cast<std::uint8_t>(word>>8U))
                ||(low&&*low!=static_cast<std::uint8_t>(word&0xffU))){
                result.error="Deuteros first merge mask observation contradicts owned runtime memory";return result;}
        }
        NativeRuntimeEffectBatch batch{"deuteros-amiga-title-first-dispatch-merge",true,{}};
        batch.effects.reserve(plan->destination_addresses.size());
        for(std::size_t i=0;i<plan->destination_addresses.size();++i)batch.effects.push_back({i+1U,
            {NativeRuntimeAddressSpace::linear,std::nullopt,plan->destination_addresses[i]},
            MemoryTransferElementWidth::word,NativeRuntimeByteOrder::big_endian,plan->destination_values[i]});
        const auto applied=next_memory.apply(batch);if(!applied.accepted){result.error="Runtime-memory application rejected: "+applied.error;return result;}
        if(!deuteros_amiga_->observe_title_post_command_first_dispatch_destination_words(observation)){
            result.error="Deuteros first merge disappeared before commit";return result;}
        *native_runtime_memory_=std::move(next_memory);result.accepted=true;
    }catch(const std::exception&e){result.error=std::string("Deuteros first merge rejected: ")+e.what();}
    return result;
}

DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::advance_deuteros_amiga_title_post_command_second_dispatch(){
    DeuterosAmigaTitleDependencyObservationResult result;
    if(!active_||!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::deuteros_amiga_title_stage
        ||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()){
        result.error="Deuteros second post-command dispatch requires an active owned title session";return result;}
    try{auto preview=*deuteros_amiga_->title_stage_session();
        if(!preview.advance_post_command_second_dispatch()){result.error="Deuteros second post-command dispatch did not match its owned boundary";return result;}
        if(!deuteros_amiga_->advance_title_post_command_second_dispatch()){result.error="Deuteros second post-command dispatch disappeared before commit";return result;}
        result.accepted=true;
    }catch(const std::exception&e){result.error=std::string("Deuteros second post-command dispatch rejected: ")+e.what();}
    return result;
}

DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::advance_deuteros_amiga_title_post_command_second_dispatch_decode(){
    DeuterosAmigaTitleDependencyObservationResult result;
    if(!active_||!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::deuteros_amiga_title_stage
        ||!deuteros_amiga_||!native_runtime_memory_||!deuteros_amiga_->title_stage_session()){
        result.error="Deuteros second dispatch decode requires an active owned title session";return result;}
    try{auto preview=*deuteros_amiga_->title_stage_session();const auto plan=preview.advance_post_command_second_dispatch_decode();
        if(!plan){result.error="Deuteros second dispatch decode did not match its owned boundary";return result;}
        auto next_memory=*native_runtime_memory_;NativeRuntimeEffectBatch batch{"deuteros-amiga-title-second-dispatch-decode",true,{}};
        batch.effects.reserve(plan->destination_addresses.size());
        for(std::size_t i=0;i<plan->destination_addresses.size();++i)batch.effects.push_back({i+1U,
            {NativeRuntimeAddressSpace::linear,std::nullopt,plan->destination_addresses[i]},
            MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::big_endian,plan->destination_values[i]});
        const auto applied=next_memory.apply(batch);if(!applied.accepted){result.error="Runtime-memory application rejected: "+applied.error;return result;}
        if(!deuteros_amiga_->advance_title_post_command_second_dispatch_decode()){result.error="Deuteros second dispatch decode disappeared before commit";return result;}
        *native_runtime_memory_=std::move(next_memory);result.accepted=true;
    }catch(const std::exception&e){result.error=std::string("Deuteros second dispatch decode rejected: ")+e.what();}
    return result;
}

DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_post_command_second_dispatch_destination_words(
    const DeuterosAmigaObservedTitleSecondDispatchDestinationWords observation){
    DeuterosAmigaTitleDependencyObservationResult result;
    if(!active_||!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::deuteros_amiga_title_stage
        ||!deuteros_amiga_||!native_runtime_memory_||!deuteros_amiga_->title_stage_session()){
        result.error="Deuteros second merge requires an active owned title session";return result;}
    try{auto preview=*deuteros_amiga_->title_stage_session();const auto plan=preview.observe_post_command_second_dispatch_destination_words(observation);
        if(!plan){result.error="Deuteros second merge did not match its owned boundary";return result;}
        auto next_memory=*native_runtime_memory_;
        for(std::size_t i=0;i<observation.source_addresses.size();++i){const auto address=observation.source_addresses[i];const auto word=observation.observed_words[i];
            const auto high=next_memory.read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,address});
            const auto low=next_memory.read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,address+1U});
            if((high&&*high!=static_cast<std::uint8_t>(word>>8U))||(low&&*low!=static_cast<std::uint8_t>(word&0xffU))){result.error="Deuteros second merge observation contradicts owned runtime memory";return result;}}
        NativeRuntimeEffectBatch batch{"deuteros-amiga-title-second-dispatch-merge",true,{}};batch.effects.reserve(320);
        for(std::size_t i=0;i<plan->destination_addresses.size();++i)batch.effects.push_back({i+1U,
            {NativeRuntimeAddressSpace::linear,std::nullopt,plan->destination_addresses[i]},MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::big_endian,plan->destination_values[i]});
        const auto applied=next_memory.apply(batch);if(!applied.accepted){result.error="Runtime-memory application rejected: "+applied.error;return result;}
        if(!deuteros_amiga_->observe_title_post_command_second_dispatch_destination_words(observation)){result.error="Deuteros second merge disappeared before commit";return result;}
        *native_runtime_memory_=std::move(next_memory);result.accepted=true;
    }catch(const std::exception&e){result.error=std::string("Deuteros second merge rejected: ")+e.what();}
    return result;
}

DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::advance_deuteros_amiga_title_post_command_service_route_prefix(){
    DeuterosAmigaTitleDependencyObservationResult result;
    if(!active_||!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::deuteros_amiga_title_stage
        ||!deuteros_amiga_||!native_runtime_memory_||!deuteros_amiga_->title_stage_session()){
        result.error="Deuteros post-command service prefix requires an active owned title session";return result;}
    try{auto preview=*deuteros_amiga_->title_stage_session();const auto plan=preview.advance_post_command_service_route_prefix();
        if(!plan){result.error="Deuteros post-command service prefix did not match its owned boundary";return result;}
        auto next_memory=*native_runtime_memory_;NativeRuntimeEffectBatch batch{"deuteros-amiga-title-post-command-service-prefix",true,{}};
        for(std::size_t i=0;i<plan->destination_addresses.size();++i)batch.effects.push_back({i+1U,
            {NativeRuntimeAddressSpace::linear,std::nullopt,plan->destination_addresses[i]},plan->destination_widths[i],
            NativeRuntimeByteOrder::big_endian,plan->destination_values[i]});
        const auto applied=next_memory.apply(batch);if(!applied.accepted){result.error="Runtime-memory application rejected: "+applied.error;return result;}
        if(!deuteros_amiga_->advance_title_post_command_service_route_prefix()){result.error="Deuteros post-command service prefix disappeared before commit";return result;}
        *native_runtime_memory_=std::move(next_memory);result.accepted=true;
    }catch(const std::exception&e){result.error=std::string("Deuteros post-command service prefix rejected: ")+e.what();}
    return result;
}

DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_post_command_service_first_return(
    const DeuterosAmigaObservedLocalCallReturn observation){
    DeuterosAmigaTitleDependencyObservationResult result;
    if(!active_||!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::deuteros_amiga_title_stage
        ||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()){
        result.error="Deuteros post-command first service return requires an active owned title session";return result;}
    try{auto preview=*deuteros_amiga_->title_stage_session();
        if(!preview.observe_post_command_service_first_return(observation)){result.error="Deuteros post-command first service return did not match its owned boundary";return result;}
        if(!deuteros_amiga_->observe_title_post_command_service_first_return(observation)){result.error="Deuteros post-command first service return disappeared before commit";return result;}
        result.accepted=true;
    }catch(const std::exception&e){result.error=std::string("Deuteros post-command first service return rejected: ")+e.what();}
    return result;
}

DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_post_command_service_second_return(
    const DeuterosAmigaObservedLocalCallReturn observation){
    DeuterosAmigaTitleDependencyObservationResult result;
    if(!active_||!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::deuteros_amiga_title_stage
        ||!deuteros_amiga_||!native_runtime_memory_||!deuteros_amiga_->title_stage_session()){
        result.error="Deuteros post-command second service return requires an active owned title session";return result;}
    try{auto preview=*deuteros_amiga_->title_stage_session();const auto plan=preview.observe_post_command_service_second_return(observation);
        if(!plan){result.error="Deuteros post-command second service return did not match its owned boundary";return result;}
        auto next_memory=*native_runtime_memory_;NativeRuntimeEffectBatch batch{"deuteros-amiga-title-post-command-second-service-return",true,
            {{1,{NativeRuntimeAddressSpace::linear,std::nullopt,plan->destination_address},MemoryTransferElementWidth::longword,
              NativeRuntimeByteOrder::big_endian,plan->selected_value}}};
        const auto applied=next_memory.apply(batch);if(!applied.accepted){result.error="Runtime-memory application rejected: "+applied.error;return result;}
        if(!deuteros_amiga_->observe_title_post_command_service_second_return(observation)){result.error="Deuteros post-command second service return disappeared before commit";return result;}
        *native_runtime_memory_=std::move(next_memory);result.accepted=true;
    }catch(const std::exception&e){result.error=std::string("Deuteros post-command second service return rejected: ")+e.what();}
    return result;
}

DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_post_command_service_third_return(
    const DeuterosAmigaObservedLocalCallReturn o){
    DeuterosAmigaTitleDependencyObservationResult r;
    if(!active_||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()){r.error="Deuteros post-command third service return requires active title session";return r;}
    try{auto p=*deuteros_amiga_->title_stage_session();if(!p.observe_post_command_service_third_return(o)){r.error="Deuteros post-command third service return did not match boundary";return r;}
        if(!deuteros_amiga_->observe_title_post_command_service_third_return(o)){r.error="Deuteros post-command third service return disappeared";return r;}r.accepted=true;
    }catch(const std::exception&e){r.error=std::string("Deuteros post-command third service return rejected: ")+e.what();}return r;
}

DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_post_command_nested_words(
    const DeuterosAmigaObservedTitlePostCommandNestedWords o){
    DeuterosAmigaTitleDependencyObservationResult r;
    if(!active_||!deuteros_amiga_||!native_runtime_memory_||!deuteros_amiga_->title_stage_session()){r.error="Deuteros post-command nested words require active title session";return r;}
    try{auto p=*deuteros_amiga_->title_stage_session();const auto plan=p.observe_post_command_nested_words(o);if(!plan){r.error="Deuteros post-command nested words did not match boundary";return r;}
        auto memory=*native_runtime_memory_;if(plan->writes_counter){NativeRuntimeEffectBatch b{"deuteros-amiga-title-post-command-nested-counter",true,
            {{1,{NativeRuntimeAddressSpace::linear,std::nullopt,plan->counter_destination},MemoryTransferElementWidth::word,NativeRuntimeByteOrder::big_endian,plan->counter_value}}};
            const auto a=memory.apply(b);if(!a.accepted){r.error="Runtime-memory application rejected: "+a.error;return r;}}
        if(!deuteros_amiga_->observe_title_post_command_nested_words(o)){r.error="Deuteros post-command nested words disappeared";return r;}
        *native_runtime_memory_=std::move(memory);r.accepted=true;
    }catch(const std::exception&e){r.error=std::string("Deuteros post-command nested words rejected: ")+e.what();}return r;
}

DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_post_command_nested_call_return(const DeuterosAmigaObservedLocalCallReturn o){
    DeuterosAmigaTitleDependencyObservationResult r;if(!active_||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()){r.error="Deuteros nested call return requires active title session";return r;}
    try{auto p=*deuteros_amiga_->title_stage_session();if(!p.observe_post_command_nested_call_return(o)){r.error="Deuteros nested call return did not match boundary";return r;}
        if(!deuteros_amiga_->observe_title_post_command_nested_call_return(o)){r.error="Deuteros nested call return disappeared";return r;}r.accepted=true;}catch(const std::exception&e){r.error=e.what();}return r;
}
DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::advance_deuteros_amiga_title_post_command_nested_loop(){
    DeuterosAmigaTitleDependencyObservationResult r;if(!active_||!deuteros_amiga_||!native_runtime_memory_||!deuteros_amiga_->title_stage_session()){r.error="Deuteros nested loop requires active title session";return r;}
    try{auto p=*deuteros_amiga_->title_stage_session();const auto plan=p.advance_post_command_nested_loop();if(!plan){r.error="Deuteros nested loop did not match boundary";return r;}
        auto memory=*native_runtime_memory_;if(plan->writes_counter){NativeRuntimeEffectBatch b{"deuteros-amiga-title-post-command-nested-loop-counter",true,{{1,{NativeRuntimeAddressSpace::linear,std::nullopt,plan->counter_destination},MemoryTransferElementWidth::word,NativeRuntimeByteOrder::big_endian,plan->counter_value}}};const auto a=memory.apply(b);if(!a.accepted){r.error=a.error;return r;}}
        if(!deuteros_amiga_->advance_title_post_command_nested_loop()){r.error="Deuteros nested loop disappeared";return r;}*native_runtime_memory_=std::move(memory);r.accepted=true;}catch(const std::exception&e){r.error=e.what();}return r;
}
DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_post_command_continuation_return(const DeuterosAmigaObservedLocalCallReturn o){DeuterosAmigaTitleDependencyObservationResult r;if(!active_||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()){r.error="Deuteros continuation return requires active title session";return r;}try{auto p=*deuteros_amiga_->title_stage_session();if(!p.observe_post_command_continuation_return(o)||!deuteros_amiga_->observe_title_post_command_continuation_return(o)){r.error="Deuteros continuation return did not match boundary";return r;}r.accepted=true;}catch(const std::exception&e){r.error=e.what();}return r;}
DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_post_command_pointer_chain(const DeuterosAmigaObservedTitlePostCommandPointerChain o){DeuterosAmigaTitleDependencyObservationResult r;if(!active_||!deuteros_amiga_||!native_runtime_memory_||!deuteros_amiga_->title_stage_session()){r.error="Deuteros pointer chain requires active title session";return r;}try{auto p=*deuteros_amiga_->title_stage_session();const auto plan=p.observe_post_command_pointer_chain(o);if(!plan){r.error="Deuteros pointer chain did not match boundary";return r;}auto m=*native_runtime_memory_;NativeRuntimeEffectBatch b{"deuteros-amiga-title-post-command-descriptor",true,{{1,{NativeRuntimeAddressSpace::linear,std::nullopt,plan->descriptor_destination},MemoryTransferElementWidth::word,NativeRuntimeByteOrder::big_endian,plan->descriptor_word}}};const auto a=m.apply(b);if(!a.accepted){r.error=a.error;return r;}if(!deuteros_amiga_->observe_title_post_command_pointer_chain(o)){r.error="Deuteros pointer chain disappeared";return r;}*native_runtime_memory_=std::move(m);r.accepted=true;}catch(const std::exception&e){r.error=e.what();}return r;}
DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_post_command_dispatch_destination(const DeuterosAmigaObservedTitlePostCommandDispatchDestination o){DeuterosAmigaTitleDependencyObservationResult r;if(!active_||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()){r.error="Deuteros dispatch destination requires active title session";return r;}try{auto p=*deuteros_amiga_->title_stage_session();if(!p.observe_post_command_dispatch_destination(o)||!deuteros_amiga_->observe_title_post_command_dispatch_destination(o)){r.error="Deuteros dispatch destination did not match boundary";return r;}r.accepted=true;}catch(const std::exception&e){r.error=e.what();}return r;}
DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::advance_deuteros_amiga_title_post_command_selected_stream(){
    DeuterosAmigaTitleDependencyObservationResult r;
    if(!active_||!deuteros_amiga_||!native_runtime_memory_||!deuteros_amiga_->title_stage_session()){r.error="Deuteros selected stream requires active title session";return r;}
    try{auto p=*deuteros_amiga_->title_stage_session();const auto plan=p.advance_post_command_selected_stream();if(!plan){r.error="Deuteros selected stream did not match boundary";return r;}
        auto m=*native_runtime_memory_;NativeRuntimeEffectBatch b{"deuteros-amiga-title-post-command-selected-stream",true,{}};b.effects.reserve(plan->destination_addresses.size());
        for(std::size_t i=0;i<plan->destination_addresses.size();++i)b.effects.push_back({i+1U,{NativeRuntimeAddressSpace::linear,std::nullopt,plan->destination_addresses[i]},MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::big_endian,plan->destination_values[i]});
        const auto a=m.apply(b);if(!a.accepted){r.error=a.error;return r;}
        if(!deuteros_amiga_->advance_title_post_command_selected_stream()){r.error="Deuteros selected stream disappeared";return r;}*native_runtime_memory_=std::move(m);r.accepted=true;
    }catch(const std::exception&e){r.error=e.what();}return r;
}
DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_post_command_descriptor_call_return(const DeuterosAmigaObservedLocalCallReturn o){DeuterosAmigaTitleDependencyObservationResult r;if(!active_||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()){r.error="Deuteros descriptor call requires active title session";return r;}try{auto p=*deuteros_amiga_->title_stage_session();if(!p.observe_post_command_descriptor_call_return(o)||!deuteros_amiga_->observe_title_post_command_descriptor_call_return(o)){r.error="Deuteros descriptor call did not match boundary";return r;}r.accepted=true;}catch(const std::exception&e){r.error=e.what();}return r;}
DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::advance_deuteros_amiga_title_post_command_descriptor_loop(){DeuterosAmigaTitleDependencyObservationResult r;if(!active_||!deuteros_amiga_||!native_runtime_memory_||!deuteros_amiga_->title_stage_session()){r.error="Deuteros descriptor loop requires active title session";return r;}try{auto p=*deuteros_amiga_->title_stage_session();const auto plan=p.advance_post_command_descriptor_loop();if(!plan){r.error="Deuteros descriptor loop did not match boundary";return r;}auto m=*native_runtime_memory_;if(plan->completed){NativeRuntimeEffectBatch b{"deuteros-amiga-title-post-command-next-descriptor",true,{{1,{NativeRuntimeAddressSpace::linear,std::nullopt,plan->descriptor_destination},MemoryTransferElementWidth::word,NativeRuntimeByteOrder::big_endian,plan->descriptor_value}}};const auto a=m.apply(b);if(!a.accepted){r.error=a.error;return r;}}if(!deuteros_amiga_->advance_title_post_command_descriptor_loop()){r.error="Deuteros descriptor loop disappeared";return r;}*native_runtime_memory_=std::move(m);r.accepted=true;}catch(const std::exception&e){r.error=e.what();}return r;}
DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_post_command_descriptor_byte(const DeuterosAmigaObservedTitlePostCommandDescriptorByte o){DeuterosAmigaTitleDependencyObservationResult r;if(!active_||!deuteros_amiga_||!native_runtime_memory_||!deuteros_amiga_->title_stage_session()){r.error="Deuteros descriptor byte requires active title session";return r;}try{auto p=*deuteros_amiga_->title_stage_session();const auto plan=p.observe_post_command_descriptor_byte(o);if(!plan){r.error="Deuteros descriptor byte did not match boundary";return r;}auto m=*native_runtime_memory_;NativeRuntimeEffectBatch b{"deuteros-amiga-title-post-command-adjusted-descriptor",true,{{1,{NativeRuntimeAddressSpace::linear,std::nullopt,plan->descriptor_destination},MemoryTransferElementWidth::word,NativeRuntimeByteOrder::big_endian,plan->result_descriptor}}};const auto a=m.apply(b);if(!a.accepted){r.error=a.error;return r;}if(!deuteros_amiga_->observe_title_post_command_descriptor_byte(o)){r.error="Deuteros descriptor byte disappeared";return r;}*native_runtime_memory_=std::move(m);r.accepted=true;}catch(const std::exception&e){r.error=e.what();}return r;}
DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_post_command_adjusted_dispatch_destination(
    const DeuterosAmigaObservedTitlePostCommandAdjustedDispatchDestination o){
    DeuterosAmigaTitleDependencyObservationResult r;
    if(!active_||!deuteros_amiga_||!native_runtime_memory_||!deuteros_amiga_->title_stage_session()){
        r.error="Deuteros adjusted dispatch requires active title session";return r;}
    try{auto preview=*deuteros_amiga_->title_stage_session();const auto plan=preview.observe_post_command_adjusted_dispatch_destination(o);
        if(!plan){r.error="Deuteros adjusted dispatch destination did not match boundary";return r;}
        auto memory=*native_runtime_memory_;NativeRuntimeEffectBatch batch{"deuteros-amiga-title-post-command-adjusted-dispatch",true,{}};
        batch.effects.reserve(plan->destination_addresses.size());
        for(std::size_t i=0;i<plan->destination_addresses.size();++i)batch.effects.push_back({i+1U,
            {NativeRuntimeAddressSpace::linear,std::nullopt,plan->destination_addresses[i]},
            MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::big_endian,plan->destination_values[i]});
        const auto applied=memory.apply(batch);if(!applied.accepted){r.error="Runtime-memory application rejected: "+applied.error;return r;}
        if(!deuteros_amiga_->observe_title_post_command_adjusted_dispatch_destination(o)){
            r.error="Deuteros adjusted dispatch disappeared before commit";return r;}
        *native_runtime_memory_=std::move(memory);r.accepted=true;
    }catch(const std::exception&e){r.error=std::string("Deuteros adjusted dispatch rejected: ")+e.what();}
    return r;
}
DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_post_adjusted_caller_pointer(
    const DeuterosAmigaObservedTitlePostAdjustedCallerPointer o){
    DeuterosAmigaTitleDependencyObservationResult r;
    if(!active_||!deuteros_amiga_||!native_runtime_memory_||!deuteros_amiga_->title_stage_session()){
        r.error="Deuteros post-adjusted caller pointer requires active title session";return r;}
    try{auto preview=*deuteros_amiga_->title_stage_session();const auto plan=preview.observe_post_adjusted_caller_pointer(o);
        if(!plan){r.error="Deuteros post-adjusted caller pointer did not match boundary";return r;}
        auto memory=*native_runtime_memory_;NativeRuntimeEffectBatch batch{"deuteros-amiga-title-post-adjusted-caller-pointer",true,
            {{1,{NativeRuntimeAddressSpace::linear,std::nullopt,o.source_address},MemoryTransferElementWidth::longword,NativeRuntimeByteOrder::big_endian,o.observed_pointer}}};
        const auto applied=memory.apply(batch);if(!applied.accepted){r.error=applied.error;return r;}
        if(!deuteros_amiga_->observe_title_post_adjusted_caller_pointer(o)){r.error="Deuteros post-adjusted caller pointer disappeared before commit";return r;}
        *native_runtime_memory_=std::move(memory);r.accepted=true;
    }catch(const std::exception&e){r.error=e.what();}
    return r;
}
DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_post_adjusted_object_gate(
    const DeuterosAmigaObservedTitlePostAdjustedObjectGate o){
    DeuterosAmigaTitleDependencyObservationResult r;
    if(!active_||!deuteros_amiga_||!native_runtime_memory_||!deuteros_amiga_->title_stage_session()){
        r.error="Deuteros post-adjusted object gate requires active title session";return r;}
    try{auto preview=*deuteros_amiga_->title_stage_session();const auto plan=preview.observe_post_adjusted_object_gate(o);
        if(!plan){r.error="Deuteros post-adjusted object gate did not match boundary";return r;}
        auto memory=*native_runtime_memory_;NativeRuntimeEffectBatch batch{"deuteros-amiga-title-post-adjusted-object-gate",true,
            {{1,{NativeRuntimeAddressSpace::linear,std::nullopt,o.first_source_address},MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::big_endian,o.first_value},
             {2,{NativeRuntimeAddressSpace::linear,std::nullopt,o.second_source_address},MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::big_endian,o.second_value}}};
        const auto applied=memory.apply(batch);if(!applied.accepted){r.error=applied.error;return r;}
        if(!deuteros_amiga_->observe_title_post_adjusted_object_gate(o)){r.error="Deuteros post-adjusted object gate disappeared before commit";return r;}
        *native_runtime_memory_=std::move(memory);r.accepted=true;
    }catch(const std::exception&e){r.error=e.what();}
    return r;
}
DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_post_adjusted_first_helper_return(
    const DeuterosAmigaObservedLocalCallReturn o){
    DeuterosAmigaTitleDependencyObservationResult r;
    if(!active_||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()){
        r.error="Deuteros post-adjusted first helper return requires active title session";return r;}
    try{auto preview=*deuteros_amiga_->title_stage_session();
        if(!preview.observe_post_adjusted_first_helper_return(o)){
            r.error="Deuteros post-adjusted first helper return did not match boundary";return r;}
        if(!deuteros_amiga_->observe_title_post_adjusted_first_helper_return(o)){
            r.error="Deuteros post-adjusted first helper return disappeared before commit";return r;}
        r.accepted=true;
    }catch(const std::exception&e){r.error=e.what();}
    return r;
}
DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_post_adjusted_second_helper_return(
    const DeuterosAmigaObservedLocalCallReturn o){
    DeuterosAmigaTitleDependencyObservationResult r;
    if(!active_||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()){
        r.error="Deuteros post-adjusted second helper return requires active title session";return r;}
    try{auto preview=*deuteros_amiga_->title_stage_session();
        if(!preview.observe_post_adjusted_second_helper_return(o)){
            r.error="Deuteros post-adjusted second helper return did not match boundary";return r;}
        if(!deuteros_amiga_->observe_title_post_adjusted_second_helper_return(o)){
            r.error="Deuteros post-adjusted second helper return disappeared before commit";return r;}
        r.accepted=true;
    }catch(const std::exception&e){r.error=e.what();}
    return r;
}
DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_post_adjusted_rts_frame(
    const DeuterosAmigaObservedTitlePostAdjustedRtsFrame o){
    DeuterosAmigaTitleDependencyObservationResult r;
    if(!active_||!deuteros_amiga_||!native_runtime_memory_||!deuteros_amiga_->title_stage_session()){
        r.error="Deuteros post-adjusted RTS frame requires active title session";return r;}
    try{auto preview=*deuteros_amiga_->title_stage_session();
        if(!preview.observe_post_adjusted_rts_frame(o)){r.error="Deuteros post-adjusted RTS frame did not match boundary";return r;}
        auto memory=*native_runtime_memory_;NativeRuntimeEffectBatch batch{"deuteros-amiga-title-post-adjusted-rts-frame",true,
            {{1,{NativeRuntimeAddressSpace::linear,std::nullopt,o.frame_address},MemoryTransferElementWidth::longword,NativeRuntimeByteOrder::big_endian,o.return_address}}};
        const auto applied=memory.apply(batch);if(!applied.accepted){r.error=applied.error;return r;}
        if(!deuteros_amiga_->observe_title_post_adjusted_rts_frame(o)){r.error="Deuteros post-adjusted RTS frame disappeared before commit";return r;}
        *native_runtime_memory_=std::move(memory);r.accepted=true;
    }catch(const std::exception&e){r.error=e.what();}
    return r;
}
DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_post_adjusted_repeated_nested_words(
    const DeuterosAmigaObservedTitlePostCommandNestedWords o){
    DeuterosAmigaTitleDependencyObservationResult r;
    if(!active_||!deuteros_amiga_||!native_runtime_memory_
        ||!deuteros_amiga_->title_stage_session()){
        r.error="Deuteros repeated local-service words require active title session";return r;}
    try{auto preview=*deuteros_amiga_->title_stage_session();
        const auto plan=preview.observe_post_adjusted_repeated_nested_words(o);
        if(!plan){r.error="Deuteros repeated local-service words did not match boundary";return r;}
        auto memory=*native_runtime_memory_;
        if(plan->writes_counter){NativeRuntimeEffectBatch batch{
            "deuteros-amiga-title-repeated-local-service-counter",true,
            {{1,{NativeRuntimeAddressSpace::linear,std::nullopt,plan->counter_destination},
                MemoryTransferElementWidth::word,NativeRuntimeByteOrder::big_endian,
                plan->counter_value}}};
            const auto applied=memory.apply(batch);
            if(!applied.accepted){r.error=applied.error;return r;}}
        if(!deuteros_amiga_->observe_title_post_adjusted_repeated_nested_words(o)){
            r.error="Deuteros repeated local-service words disappeared before commit";return r;}
        *native_runtime_memory_=std::move(memory);r.accepted=true;
    }catch(const std::exception&e){r.error=e.what();}return r;
}
DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_post_adjusted_repeated_nested_call_return(
    const DeuterosAmigaObservedLocalCallReturn o){
    DeuterosAmigaTitleDependencyObservationResult r;
    if(!active_||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()){
        r.error="Deuteros repeated local-service return requires active title session";return r;}
    try{auto preview=*deuteros_amiga_->title_stage_session();
        if(!preview.observe_post_adjusted_repeated_nested_call_return(o)){
            r.error="Deuteros repeated local-service return did not match boundary";return r;}
        if(!deuteros_amiga_->observe_title_post_adjusted_repeated_nested_call_return(o)){
            r.error="Deuteros repeated local-service return disappeared before commit";return r;}
        r.accepted=true;
    }catch(const std::exception&e){r.error=e.what();}return r;
}
DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::advance_deuteros_amiga_title_post_adjusted_repeated_nested_loop(){
    DeuterosAmigaTitleDependencyObservationResult r;
    if(!active_||!deuteros_amiga_||!native_runtime_memory_
        ||!deuteros_amiga_->title_stage_session()){
        r.error="Deuteros repeated local-service loop requires active title session";return r;}
    try{auto preview=*deuteros_amiga_->title_stage_session();
        const auto plan=preview.advance_post_adjusted_repeated_nested_loop();
        if(!plan){r.error="Deuteros repeated local-service loop did not match boundary";return r;}
        auto memory=*native_runtime_memory_;
        if(plan->writes_counter){NativeRuntimeEffectBatch batch{
            "deuteros-amiga-title-repeated-local-service-loop-counter-"
                +std::to_string(plan->iteration),true,
            {{1,{NativeRuntimeAddressSpace::linear,std::nullopt,plan->counter_destination},
                MemoryTransferElementWidth::word,NativeRuntimeByteOrder::big_endian,
                plan->counter_value}}};
            const auto applied=memory.apply(batch);
            if(!applied.accepted){r.error=applied.error;return r;}}
        if(!deuteros_amiga_->advance_title_post_adjusted_repeated_nested_loop()){
            r.error="Deuteros repeated local-service loop disappeared before commit";return r;}
        *native_runtime_memory_=std::move(memory);r.accepted=true;
    }catch(const std::exception&e){r.error=e.what();}return r;
}
DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::advance_deuteros_amiga_title_post_adjusted_caller_indirect(){
    DeuterosAmigaTitleDependencyObservationResult r;
    if(!active_||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()){
        r.error="Deuteros post-adjusted caller continuation requires active title session";return r;}
    try{auto preview=*deuteros_amiga_->title_stage_session();
        if(!preview.advance_post_adjusted_caller_indirect()){
            r.error="Deuteros post-adjusted caller continuation did not match boundary";return r;}
        if(!deuteros_amiga_->advance_title_post_adjusted_caller_indirect()){
            r.error="Deuteros post-adjusted caller continuation disappeared before commit";return r;}
        r.accepted=true;
    }catch(const std::exception&e){r.error=e.what();}return r;
}
DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::advance_deuteros_amiga_title_initializer_eon_prefix(){
    DeuterosAmigaTitleDependencyObservationResult result;
    if(!active_||!deuteros_amiga_||!native_runtime_memory_
        ||!deuteros_amiga_->title_stage_session()){
        result.error="Deuteros Eon initializer requires an active owned title call";return result;}
    if(deuteros_amiga_title_initializer_eon_checkpoint_
        &&deuteros_amiga_title_initializer_eon_checkpoint_->generation==active_runtime_generation_){
        result.error="Deuteros Eon initializer branch already advanced for this generation";return result;}
    try{
        const auto caller=deuteros_amiga_->title_stage_session()
            ->pending_post_adjusted_caller_indirect_plan();
        if(!caller){
            result.error="Deuteros Eon initializer requires the ordered $40536->$20cfe caller boundary";
            return result;
        }
        const auto& stage=deuteros_amiga_->load_plan().title_stage;
        const auto original_stage=deuteros_amiga_->system_disk().bytes(stage.disk_offset,stage.length);
        auto branch_memory=*native_runtime_memory_;
        DeuterosAmigaTitleInitializerEonCompatibilityService initializer(
            active_runtime_generation_,*caller,original_stage,branch_memory);
        const auto applied=branch_memory.apply(initializer.effects());
        if(!applied.accepted){
            result.error="Deuteros Eon initializer branch rejected: "+applied.error;return result;
        }
        deuteros_amiga_title_initializer_eon_memory_=std::move(branch_memory);
        deuteros_amiga_title_initializer_eon_checkpoint_=initializer.checkpoint();
        result.accepted=true;
    }catch(const std::exception& exception){result.error=exception.what();}
    return result;
}
DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_post_adjusted_caller_indirect_return(
    const DeuterosAmigaObservedTitlePostAdjustedIndirectReturn o){
    DeuterosAmigaTitleDependencyObservationResult r;
    if(!active_||!deuteros_amiga_||!native_runtime_memory_||!deuteros_amiga_->title_stage_session()){
        r.error="Deuteros post-adjusted indirect return requires active title session";return r;}
    try{auto preview=*deuteros_amiga_->title_stage_session();
        const auto plan=preview.observe_post_adjusted_caller_indirect_return(o);
        if(!plan){r.error="Deuteros post-adjusted indirect return did not match boundary";return r;}
        auto memory=*native_runtime_memory_;NativeRuntimeEffectBatch batch{
            "deuteros-amiga-title-post-adjusted-caller-shift",true,
            {{1,{NativeRuntimeAddressSpace::linear,std::nullopt,plan->destination_address},
                MemoryTransferElementWidth::word,NativeRuntimeByteOrder::big_endian,
                plan->destination_word}}};
        const auto applied=memory.apply(batch);if(!applied.accepted){r.error=applied.error;return r;}
        if(!deuteros_amiga_->observe_title_post_adjusted_caller_indirect_return(o)){
            r.error="Deuteros post-adjusted indirect return disappeared before commit";return r;}
        *native_runtime_memory_=std::move(memory);r.accepted=true;
    }catch(const std::exception&e){r.error=e.what();}return r;
}
DeuterosAmigaTitleDependencyObservationResult ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_post_adjusted_caller_37180_return(const DeuterosAmigaObservedTitlePostAdjusted37180Return o){DeuterosAmigaTitleDependencyObservationResult r;if(!active_||!deuteros_amiga_||!native_runtime_memory_||!deuteros_amiga_->title_stage_session()){r.error="Deuteros $37180 return requires active title session";return r;}try{auto p=*deuteros_amiga_->title_stage_session();const auto plan=p.observe_post_adjusted_caller_37180_return(o);if(!plan){r.error="Deuteros $37180 return did not match boundary";return r;}auto m=*native_runtime_memory_;NativeRuntimeEffectBatch b{"deuteros-amiga-title-post-adjusted-caller-copy",true,{{1,{NativeRuntimeAddressSpace::linear,std::nullopt,plan->destination_address},MemoryTransferElementWidth::longword,NativeRuntimeByteOrder::big_endian,plan->destination_long}}};const auto a=m.apply(b);if(!a.accepted){r.error=a.error;return r;}if(!deuteros_amiga_->observe_title_post_adjusted_caller_37180_return(o)){r.error="Deuteros $37180 return disappeared before commit";return r;}*native_runtime_memory_=std::move(m);r.accepted=true;}catch(const std::exception&e){r.error=e.what();}return r;}
DeuterosAmigaTitleDependencyObservationResult ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_post_adjusted_mode_return(const DeuterosAmigaObservedLocalCallReturn o){DeuterosAmigaTitleDependencyObservationResult r;if(!active_||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()){r.error="Deuteros selected mode return requires active title session";return r;}try{auto p=*deuteros_amiga_->title_stage_session();if(!p.observe_post_adjusted_mode_return(o)){r.error="Deuteros selected mode return did not match boundary";return r;}if(!deuteros_amiga_->observe_title_post_adjusted_mode_return(o)){r.error="Deuteros selected mode return disappeared before commit";return r;}r.accepted=true;}catch(const std::exception&e){r.error=e.what();}return r;}
DeuterosAmigaTitleDependencyObservationResult ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_post_adjusted_222c0_return(const DeuterosAmigaObservedLocalCallReturn o){DeuterosAmigaTitleDependencyObservationResult r;if(!active_||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()){r.error="Deuteros $222c0 return requires active title session";return r;}try{auto p=*deuteros_amiga_->title_stage_session();if(!p.observe_post_adjusted_222c0_return(o)){r.error="Deuteros $222c0 return did not match boundary";return r;}if(!deuteros_amiga_->observe_title_post_adjusted_222c0_return(o)){r.error="Deuteros $222c0 return disappeared before commit";return r;}r.accepted=true;}catch(const std::exception&e){r.error=e.what();}return r;}
DeuterosAmigaTitleDependencyObservationResult ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_post_adjusted_timer_state(const DeuterosAmigaObservedTitlePostAdjustedTimerState o){DeuterosAmigaTitleDependencyObservationResult r;if(!active_||!deuteros_amiga_||!native_runtime_memory_||!deuteros_amiga_->title_stage_session()){r.error="Deuteros timer observation requires active title session";return r;}try{auto p=*deuteros_amiga_->title_stage_session();const auto plan=p.observe_post_adjusted_timer_state(o);if(!plan){r.error="Deuteros timer observation did not match boundary";return r;}auto m=*native_runtime_memory_;std::vector<NativeRuntimeWriteEffect> effects;std::size_t order=1;if(plan->word_changed)effects.push_back({order++,{NativeRuntimeAddressSpace::linear,std::nullopt,plan->word_destination},MemoryTransferElementWidth::word,NativeRuntimeByteOrder::big_endian,plan->word_value});if(plan->clear_timer)effects.push_back({order,{NativeRuntimeAddressSpace::linear,std::nullopt,plan->timer_destination},MemoryTransferElementWidth::longword,NativeRuntimeByteOrder::big_endian,0});if(!effects.empty()){NativeRuntimeEffectBatch b{"deuteros-amiga-title-post-adjusted-timer",true,std::move(effects)};const auto a=m.apply(b);if(!a.accepted){r.error=a.error;return r;}}if(!deuteros_amiga_->observe_title_post_adjusted_timer_state(o)){r.error="Deuteros timer observation disappeared before commit";return r;}*native_runtime_memory_=std::move(m);r.accepted=true;}catch(const std::exception&e){r.error=e.what();}return r;}
DeuterosAmigaTitleDependencyObservationResult ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_post_adjusted_4069a_return(const DeuterosAmigaObservedLocalCallReturn o){DeuterosAmigaTitleDependencyObservationResult r;if(!active_||!deuteros_amiga_||!native_runtime_memory_||!deuteros_amiga_->title_stage_session()){r.error="Deuteros $4069a return requires active title session";return r;}try{auto p=*deuteros_amiga_->title_stage_session();const auto plan=p.observe_post_adjusted_4069a_return(o);if(!plan){r.error="Deuteros $4069a return did not match boundary";return r;}auto m=*native_runtime_memory_;NativeRuntimeEffectBatch b{"deuteros-amiga-title-post-adjusted-due-clear",true,{{1,{NativeRuntimeAddressSpace::linear,std::nullopt,plan->timer_destination},MemoryTransferElementWidth::longword,NativeRuntimeByteOrder::big_endian,0}}};const auto a=m.apply(b);if(!a.accepted){r.error=a.error;return r;}if(!deuteros_amiga_->observe_title_post_adjusted_4069a_return(o)){r.error="Deuteros $4069a return disappeared before commit";return r;}*native_runtime_memory_=std::move(m);r.accepted=true;}catch(const std::exception&e){r.error=e.what();}return r;}
DeuterosAmigaTitleDependencyObservationResult ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_post_adjusted_join_byte(const DeuterosAmigaObservedTitlePostAdjustedJoinByte o){DeuterosAmigaTitleDependencyObservationResult r;if(!active_||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()){r.error="Deuteros join-byte observation requires active title session";return r;}try{auto p=*deuteros_amiga_->title_stage_session();if(!p.observe_post_adjusted_join_byte(o)){r.error="Deuteros join-byte observation did not match boundary";return r;}if(!deuteros_amiga_->observe_title_post_adjusted_join_byte(o)){r.error="Deuteros join-byte observation disappeared before commit";return r;}r.accepted=true;}catch(const std::exception&e){r.error=e.what();}return r;}
DeuterosAmigaTitleDependencyObservationResult ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_post_adjusted_1f9a4_return(const DeuterosAmigaObservedLocalCallReturn o){DeuterosAmigaTitleDependencyObservationResult r;if(!active_||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()){r.error="Deuteros $1f9a4 return requires active title session";return r;}try{auto p=*deuteros_amiga_->title_stage_session();if(!p.observe_post_adjusted_1f9a4_return(o)){r.error="Deuteros $1f9a4 return did not match boundary";return r;}if(!deuteros_amiga_->observe_title_post_adjusted_1f9a4_return(o)){r.error="Deuteros $1f9a4 return disappeared before commit";return r;}r.accepted=true;}catch(const std::exception&e){r.error=e.what();}return r;}
DeuterosAmigaTitleDependencyObservationResult ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_post_adjusted_1fe88_return(const DeuterosAmigaObservedTitlePostAdjusted1fe88Return o){DeuterosAmigaTitleDependencyObservationResult r;if(!active_||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()){r.error="Deuteros $1fe88 return requires active title session";return r;}try{auto p=*deuteros_amiga_->title_stage_session();if(!p.observe_post_adjusted_1fe88_return(o)){r.error="Deuteros $1fe88 return did not match boundary";return r;}if(!deuteros_amiga_->observe_title_post_adjusted_1fe88_return(o)){r.error="Deuteros $1fe88 return disappeared before commit";return r;}r.accepted=true;}catch(const std::exception&e){r.error=e.what();}return r;}
DeuterosAmigaTitleDependencyObservationResult ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_post_adjusted_final_gate(const DeuterosAmigaObservedTitlePostAdjustedFinalGate o){DeuterosAmigaTitleDependencyObservationResult r;if(!active_||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()){r.error="Deuteros final gate requires active title session";return r;}try{auto p=*deuteros_amiga_->title_stage_session();if(!p.observe_post_adjusted_final_gate(o)){r.error="Deuteros final gate did not match boundary";return r;}if(!deuteros_amiga_->observe_title_post_adjusted_final_gate(o)){r.error="Deuteros final gate disappeared before commit";return r;}r.accepted=true;}catch(const std::exception&e){r.error=e.what();}return r;}
DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_captured_title_selector_passage(
    const std::uint64_t sequence, const std::uint32_t incoming_d0,
    const std::array<DeuterosAmigaObservedTitleSelectorHelperReturn,2> returns) {
    DeuterosAmigaTitleDependencyObservationResult result;
    if (!active_ || !session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::deuteros_amiga_title_stage
        || !deuteros_amiga_ || !deuteros_amiga_->title_stage_session()) {
        result.error = "Captured selector passage requires the active Deuteros Amiga title stage";
        return result;
    }
    try {
        auto pending = *deuteros_amiga_->title_stage_session();
        if (!pending.observe_captured_title_selector_passage(sequence,incoming_d0,returns)) {
            result.error = "Captured selector passage is stale or already consumed";
            return result;
        }
        if (!deuteros_amiga_->observe_captured_title_selector_passage(
                sequence,incoming_d0,returns)) {
            result.error = "Captured selector passage disappeared before commit";
            return result;
        }
        result.accepted = true;
    } catch (const std::exception& error) {
        result.error = std::string("Captured selector passage rejected: ") + error.what();
    }
    return result;
}
DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_captured_title_selector_dispatch(
    const DeuterosAmigaObservedTitleSelectorDispatchRead primary,
    const std::optional<DeuterosAmigaObservedTitleSelectorDispatchRead> secondary) {
    DeuterosAmigaTitleDependencyObservationResult result;
    if (!active_ || !session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::deuteros_amiga_title_stage
        || !deuteros_amiga_ || !deuteros_amiga_->title_stage_session()) {
        result.error = "Captured selector dispatch requires the active Deuteros Amiga title stage";
        return result;
    }
    try {
        auto pending = *deuteros_amiga_->title_stage_session();
        const auto plan = pending.observe_captured_title_selector_dispatch(primary, secondary);
        if (!plan) {
            result.error = "Captured selector dispatch is stale or does not match the original branch";
            return result;
        }
        if (!native_runtime_memory_) {
            result.error = "Captured selector dispatch requires owned title-stage memory";
            return result;
        }
        auto memory = *native_runtime_memory_;
        const auto admit_read = [&](const DeuterosAmigaObservedTitleSelectorDispatchRead& read,
                                    const std::size_t order) {
            const NativeRuntimeLocation location{NativeRuntimeAddressSpace::linear,
                std::nullopt, read.source_address};
            const auto resident = memory.read_byte(location);
            if (resident && *resident != read.value) {
                throw std::runtime_error(
                    "Captured selector byte disagrees with owned title-stage memory");
            }
            return NativeRuntimeWriteEffect{order, location,
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian,
                read.value};
        };
        NativeRuntimeEffectBatch batch{
            "deuteros-amiga-title-selector-dispatch-" +
                std::to_string(primary.trace_sequence), true,
            {admit_read(primary, 1)}};
        if (secondary) batch.effects.push_back(admit_read(*secondary, 2));
        const auto applied = memory.apply(batch);
        if (!applied.accepted) {
            result.error = applied.error;
            return result;
        }
        if (!deuteros_amiga_->observe_captured_title_selector_dispatch(primary, secondary)) {
            result.error = "Captured selector dispatch disappeared before commit";
            return result;
        }
        *native_runtime_memory_ = std::move(memory);
        result.accepted = true;
        result.selector_dispatch = *plan;
    } catch (const std::exception& error) {
        result.error = std::string("Captured selector dispatch rejected: ") + error.what();
    }
    return result;
}
DeuterosAmigaTitleDependencyObservationResult ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_post_adjusted_input_return(const DeuterosAmigaObservedTitlePostAdjustedInputReturn o){DeuterosAmigaTitleDependencyObservationResult r;if(!active_||!deuteros_amiga_||!native_runtime_memory_||!deuteros_amiga_->title_stage_session()){r.error="Deuteros joined input return requires active title session";return r;}try{auto p=*deuteros_amiga_->title_stage_session();const auto plan=p.observe_post_adjusted_input_return(o);if(!plan){r.error="Deuteros joined input return did not match boundary";return r;}auto m=*native_runtime_memory_;NativeRuntimeEffectBatch b{"deuteros-amiga-title-post-adjusted-input-toggle",true,{}};if(plan->writes_toggle)b.effects.push_back({1,{NativeRuntimeAddressSpace::linear,std::nullopt,plan->toggle_destination},MemoryTransferElementWidth::word,NativeRuntimeByteOrder::big_endian,plan->toggle_word});const auto a=m.apply(b);if(!a.accepted){r.error=a.error;return r;}if(!deuteros_amiga_->observe_title_post_adjusted_input_return(o)){r.error="Deuteros joined input return disappeared before commit";return r;}*native_runtime_memory_=std::move(m);r.accepted=true;}catch(const std::exception&e){r.error=e.what();}return r;}
DeuterosAmigaTitleDependencyObservationResult ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_post_adjusted_repeated_input_return(const DeuterosAmigaObservedLocalCallReturn o){DeuterosAmigaTitleDependencyObservationResult r;if(!active_||!deuteros_amiga_||!native_runtime_memory_||!deuteros_amiga_->title_stage_session()){r.error="Deuteros repeated input return requires active title session";return r;}try{auto p=*deuteros_amiga_->title_stage_session();const auto plan=p.observe_post_adjusted_repeated_input_return(o);if(!plan){r.error="Deuteros repeated input return did not match boundary";return r;}auto m=*native_runtime_memory_;NativeRuntimeEffectBatch b{"deuteros-amiga-title-post-adjusted-colour-"+std::to_string(o.trace_sequence),true,{{1,{NativeRuntimeAddressSpace::linear,std::nullopt,plan->colour_destination},MemoryTransferElementWidth::word,NativeRuntimeByteOrder::big_endian,plan->colour_word}}};const auto a=m.apply(b);if(!a.accepted){r.error=a.error;return r;}if(!deuteros_amiga_->observe_title_post_adjusted_repeated_input_return(o)){r.error="Deuteros repeated input return disappeared before commit";return r;}*native_runtime_memory_=std::move(m);r.accepted=true;}catch(const std::exception&e){r.error=e.what();}return r;}
DeuterosAmigaTitleDependencyObservationResult ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_tail_copy(const DeuterosAmigaObservedTitleTailCopy o){DeuterosAmigaTitleDependencyObservationResult r;if(!active_||!deuteros_amiga_||!native_runtime_memory_||!deuteros_amiga_->title_stage_session()){r.error="Deuteros title-tail copy requires active title session";return r;}try{auto p=*deuteros_amiga_->title_stage_session();const auto plan=p.observe_title_tail_copy(o);if(!plan){r.error="Deuteros title-tail copy did not match boundary";return r;}auto m=*native_runtime_memory_;NativeRuntimeEffectBatch b{"deuteros-amiga-title-tail-copy-"+std::to_string(o.trace_sequence),true,{}};b.effects.reserve(plan->source_bytes.size());for(std::size_t i=0;i<plan->source_bytes.size();++i){const NativeRuntimeLocation source{NativeRuntimeAddressSpace::linear,std::nullopt,static_cast<std::uint64_t>(o.source_address+i)};const auto resident=m.read_byte(source);const auto value=resident.value_or(plan->source_bytes[i]);b.effects.push_back({i+1,{NativeRuntimeAddressSpace::linear,std::nullopt,static_cast<std::uint64_t>(o.destination_address+i)},MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::big_endian,value});}const auto a=m.apply(b);if(!a.accepted){r.error=a.error;return r;}if(!deuteros_amiga_->observe_title_tail_copy(o)){r.error="Deuteros title-tail copy disappeared before commit";return r;}*native_runtime_memory_=std::move(m);r.accepted=true;}catch(const std::exception&e){r.error=e.what();}return r;}
DeuterosAmigaTitleDependencyObservationResult ReleaseRuntimeCoordinator::advance_deuteros_amiga_title_tail_subroutine(){DeuterosAmigaTitleDependencyObservationResult r;if(!active_||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()){r.error="Deuteros title-tail subroutine requires active title session";return r;}try{auto p=*deuteros_amiga_->title_stage_session();if(!p.advance_title_tail_subroutine()){r.error="Deuteros title-tail subroutine did not match boundary";return r;}if(!deuteros_amiga_->advance_title_tail_subroutine()){r.error="Deuteros title-tail subroutine disappeared before commit";return r;}r.accepted=true;}catch(const std::exception&e){r.error=e.what();}return r;}
DeuterosAmigaTitleDependencyObservationResult ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_tail_initial_service_return(const DeuterosAmigaObservedLocalCallReturn o){DeuterosAmigaTitleDependencyObservationResult r;if(!active_||!deuteros_amiga_||!native_runtime_memory_||!deuteros_amiga_->title_stage_session()){r.error="Deuteros title-tail service return requires active title session";return r;}try{auto p=*deuteros_amiga_->title_stage_session();const auto plan=p.observe_title_tail_initial_service_return(o);if(!plan){r.error="Deuteros title-tail service return did not match boundary";return r;}auto m=*native_runtime_memory_;NativeRuntimeEffectBatch b{"deuteros-amiga-title-tail-work-area",true,{{1,{NativeRuntimeAddressSpace::linear,std::nullopt,plan->word_destination},MemoryTransferElementWidth::word,NativeRuntimeByteOrder::big_endian,plan->word_value},{2,{NativeRuntimeAddressSpace::linear,std::nullopt,plan->long_destination},MemoryTransferElementWidth::longword,NativeRuntimeByteOrder::big_endian,plan->long_value}}};const auto a=m.apply(b);if(!a.accepted){r.error=a.error;return r;}if(!deuteros_amiga_->observe_title_tail_initial_service_return(o)){r.error="Deuteros title-tail service return disappeared before commit";return r;}*native_runtime_memory_=std::move(m);r.accepted=true;}catch(const std::exception&e){r.error=e.what();}return r;}
DeuterosAmigaTitleDependencyObservationResult ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_tail_exec_return(const DeuterosAmigaObservedTitleTailExecReturn o){DeuterosAmigaTitleDependencyObservationResult r;if(!active_||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()){r.error="Deuteros title-tail Exec return requires active title session";return r;}try{auto p=*deuteros_amiga_->title_stage_session();if(!p.observe_title_tail_exec_return(o)){r.error="Deuteros title-tail Exec return did not match boundary";return r;}if(!deuteros_amiga_->observe_title_tail_exec_return(o)){r.error="Deuteros title-tail Exec return disappeared before commit";return r;}r.accepted=true;}catch(const std::exception&e){r.error=e.what();}return r;}
DeuterosAmigaTitleDependencyObservationResult ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_tail_compare_longs(const DeuterosAmigaObservedTitleTailCompareLongs o){DeuterosAmigaTitleDependencyObservationResult r;if(!active_||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()){r.error="Deuteros title-tail comparison requires active title session";return r;}try{auto p=*deuteros_amiga_->title_stage_session();if(!p.observe_title_tail_compare_longs(o)){r.error="Deuteros title-tail comparison did not match boundary";return r;}if(!deuteros_amiga_->observe_title_tail_compare_longs(o)){r.error="Deuteros title-tail comparison disappeared before commit";return r;}r.accepted=true;}catch(const std::exception&e){r.error=e.what();}return r;}
DeuterosAmigaTitleDependencyObservationResult ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_tail_controller_long(const DeuterosAmigaObservedTitleTailControllerLong o){DeuterosAmigaTitleDependencyObservationResult r;if(!active_||!deuteros_amiga_||!native_runtime_memory_||!deuteros_amiga_->title_stage_session()){r.error="Deuteros title-tail controller read requires active title session";return r;}try{auto p=*deuteros_amiga_->title_stage_session();const auto plan=p.observe_title_tail_controller_long(o);if(!plan){r.error="Deuteros title-tail controller read did not match boundary";return r;}auto m=*native_runtime_memory_;std::uint32_t resident_value=0;bool resident_complete=true;for(std::uint32_t i=0;i<4;++i){const auto byte=m.read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,static_cast<std::uint64_t>(o.source_address+i)});if(!byte){resident_complete=false;break;}resident_value=(resident_value<<8U)|*byte;}if(resident_complete&&resident_value!=o.value){r.error="Deuteros title-tail controller observation disagrees with owned memory";return r;}NativeRuntimeEffectBatch b{"deuteros-amiga-title-tail-bootstrap",true,{{1,{NativeRuntimeAddressSpace::linear,std::nullopt,plan->controller_destination},MemoryTransferElementWidth::longword,NativeRuntimeByteOrder::big_endian,plan->controller_value},{2,{NativeRuntimeAddressSpace::linear,std::nullopt,plan->profile_destination},MemoryTransferElementWidth::longword,NativeRuntimeByteOrder::big_endian,plan->profile_value}}};const auto a=m.apply(b);if(!a.accepted){r.error=a.error;return r;}if(!deuteros_amiga_->observe_title_tail_controller_long(o)){r.error="Deuteros title-tail controller read disappeared before commit";return r;}*native_runtime_memory_=std::move(m);r.accepted=true;}catch(const std::exception&e){r.error=e.what();}return r;}
DeuterosAmigaTitleDependencyObservationResult ReleaseRuntimeCoordinator::advance_deuteros_amiga_title_profile_two_bootstrap(){
    DeuterosAmigaTitleDependencyObservationResult r;
    if(!active_||!deuteros_amiga_||!native_runtime_memory_||!deuteros_amiga_->title_stage_session()){
        r.error="Deuteros profile-two bootstrap requires active title session";return r;
    }
    try{
        auto pending=*deuteros_amiga_->title_stage_session();
        const auto plan=pending.advance_title_profile_two_bootstrap();
        if(!plan){r.error="Deuteros profile-two bootstrap did not match boundary";return r;}
        auto memory=*native_runtime_memory_;
        const auto read_big32=[&](const std::uint32_t address)->std::optional<std::uint32_t>{
            std::uint32_t value=0;
            for(std::uint32_t i=0;i<4;++i){
                const auto byte=memory.read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,
                    static_cast<std::uint64_t>(address+i)});
                if(!byte)return std::nullopt;
                value=(value<<8U)|*byte;
            }
            return value;
        };
        if(read_big32(plan->controller_cell)!=plan->controller_value
            ||read_big32(plan->profile_cell)!=plan->profile_value){
            r.error="Deuteros profile-two bootstrap cells disagree with owned memory";return r;
        }
        NativeRuntimeEffectBatch batch{"deuteros-amiga-profile-two-main-stage-load",true,{}};
        batch.effects.reserve(plan->source_bytes.size());
        for(std::size_t i=0;i<plan->source_bytes.size();++i)
            batch.effects.push_back({i+1,{NativeRuntimeAddressSpace::linear,std::nullopt,
                static_cast<std::uint64_t>(plan->destination_address)+i},MemoryTransferElementWidth::byte,
                NativeRuntimeByteOrder::big_endian,plan->source_bytes[i]});
        const auto applied=memory.apply(batch);
        if(!applied.accepted){r.error=applied.error;return r;}
        if(!deuteros_amiga_->advance_title_profile_two_bootstrap()){
            r.error="Deuteros profile-two bootstrap disappeared before commit";return r;
        }
        *native_runtime_memory_=std::move(memory);r.accepted=true;
    }catch(const std::exception&e){r.error=e.what();}
    return r;
}
DeuterosAmigaTitleDependencyObservationResult ReleaseRuntimeCoordinator::observe_deuteros_amiga_main_stage_reentry_d0(
    const DeuterosAmigaObservedMainStageReentryD0 o){
    DeuterosAmigaTitleDependencyObservationResult r;
    if(!active_||!deuteros_amiga_||!native_runtime_memory_||!deuteros_amiga_->title_stage_session()){
        r.error="Deuteros main-stage re-entry requires active title session";return r;
    }
    try{
        auto pending=*deuteros_amiga_->title_stage_session();
        const auto plan=pending.observe_main_stage_reentry_d0(o);
        if(!plan){r.error="Deuteros main-stage re-entry did not match boundary";return r;}
        auto memory=*native_runtime_memory_;
        std::vector<std::uint8_t> resident_stage;resident_stage.reserve(0x4200);
        for(std::uint32_t i=0;i<0x4200;++i){
            const auto byte=memory.read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,
                static_cast<std::uint64_t>(0x20000U+i)});
            if(!byte){r.error="Deuteros main-stage re-entry lacks complete owned stage";return r;}
            resident_stage.push_back(*byte);
        }
        if(to_hex(sha256(resident_stage))
            !="a82c0d6a12e156e0832d632a6c40dd58713a00b611dbcba7289aa16b0969a0a6"){
            r.error="Deuteros main-stage re-entry owned stage hash changed";return r;
        }
        NativeRuntimeEffectBatch batch{"deuteros-amiga-main-stage-reentry-prefix",true,{
            {1,{NativeRuntimeAddressSpace::linear,std::nullopt,plan->controller_destination},
                MemoryTransferElementWidth::longword,NativeRuntimeByteOrder::big_endian,plan->controller_value},
            {2,{NativeRuntimeAddressSpace::linear,std::nullopt,plan->mode_destination},
                MemoryTransferElementWidth::word,NativeRuntimeByteOrder::big_endian,plan->mode_value}}};
        const auto applied=memory.apply(batch);
        if(!applied.accepted){r.error=applied.error;return r;}
        if(!deuteros_amiga_->observe_main_stage_reentry_d0(o)){
            r.error="Deuteros main-stage re-entry disappeared before commit";return r;
        }
        *native_runtime_memory_=std::move(memory);r.accepted=true;
    }catch(const std::exception&e){r.error=e.what();}
    return r;
}
DeuterosAmigaTitleDependencyObservationResult ReleaseRuntimeCoordinator::observe_deuteros_amiga_main_stage_first_exec_return(
    const DeuterosAmigaObservedMainStageExecReturn o){
    DeuterosAmigaTitleDependencyObservationResult r;
    if(!active_||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()){
        r.error="Deuteros main-stage first Exec return requires active title session";return r;
    }
    try{
        auto pending=*deuteros_amiga_->title_stage_session();
        if(!pending.observe_main_stage_first_exec_return(o)){
            r.error="Deuteros main-stage first Exec return did not match boundary";return r;
        }
        if(!deuteros_amiga_->observe_main_stage_first_exec_return(o)){
            r.error="Deuteros main-stage first Exec return disappeared before commit";return r;
        }
        r.accepted=true;
    }catch(const std::exception&e){r.error=e.what();}
    return r;
}
DeuterosAmigaTitleDependencyObservationResult ReleaseRuntimeCoordinator::observe_deuteros_amiga_main_stage_second_exec_return(
    const DeuterosAmigaObservedMainStageExecReturn o){
    DeuterosAmigaTitleDependencyObservationResult r;
    if(!active_||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()){
        r.error="Deuteros main-stage second Exec return requires active title session";return r;
    }
    try{
        auto pending=*deuteros_amiga_->title_stage_session();
        if(!pending.observe_main_stage_second_exec_return(o)){
            r.error="Deuteros main-stage second Exec return did not match boundary";return r;
        }
        if(!deuteros_amiga_->observe_main_stage_second_exec_return(o)){
            r.error="Deuteros main-stage second Exec return disappeared before commit";return r;
        }
        r.accepted=true;
    }catch(const std::exception&e){r.error=e.what();}
    return r;
}
DeuterosAmigaTitleDependencyObservationResult ReleaseRuntimeCoordinator::observe_deuteros_amiga_main_stage_first_local_return(
    const DeuterosAmigaObservedLocalCallReturn o){
    DeuterosAmigaTitleDependencyObservationResult r;
    if(!active_||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()){
        r.error="Deuteros main-stage first local return requires active title session";return r;
    }
    try{
        auto pending=*deuteros_amiga_->title_stage_session();
        if(!pending.observe_main_stage_first_local_return(o)){
            r.error="Deuteros main-stage first local return did not match boundary";return r;
        }
        if(!deuteros_amiga_->observe_main_stage_first_local_return(o)){
            r.error="Deuteros main-stage first local return disappeared before commit";return r;
        }
        r.accepted=true;
    }catch(const std::exception&e){r.error=e.what();}
    return r;
}
DeuterosAmigaTitleDependencyObservationResult ReleaseRuntimeCoordinator::observe_deuteros_amiga_main_stage_pointer_service_return(
    const DeuterosAmigaObservedMainStagePointerServiceReturn o){
    DeuterosAmigaTitleDependencyObservationResult r;
    if(!active_||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()
        ||!native_runtime_memory_){
        r.error="Deuteros main-stage pointer service return requires active native memory";return r;
    }
    try{
        auto pending=*deuteros_amiga_->title_stage_session();
        const auto plan=pending.observe_main_stage_pointer_service_return(o);
        if(!plan){r.error="Deuteros main-stage pointer service return did not match boundary";return r;}
        auto memory=*native_runtime_memory_;
        NativeRuntimeEffectBatch batch{"deuteros-amiga-main-stage-pointer-service",true,{
            {1,{NativeRuntimeAddressSpace::linear,std::nullopt,plan->zero_word_destination},
                MemoryTransferElementWidth::word,NativeRuntimeByteOrder::big_endian,0},
            {2,{NativeRuntimeAddressSpace::linear,std::nullopt,plan->pointer_destinations[0]},
                MemoryTransferElementWidth::longword,NativeRuntimeByteOrder::big_endian,o.observed_pointer},
            {3,{NativeRuntimeAddressSpace::linear,std::nullopt,plan->pointer_destinations[1]},
                MemoryTransferElementWidth::longword,NativeRuntimeByteOrder::big_endian,o.observed_pointer}}};
        const auto applied=memory.apply(batch);
        if(!applied.accepted){r.error=applied.error;return r;}
        if(!deuteros_amiga_->observe_main_stage_pointer_service_return(o)){
            r.error="Deuteros main-stage pointer service return disappeared before commit";return r;
        }
        *native_runtime_memory_=std::move(memory);r.accepted=true;
    }catch(const std::exception&e){r.error=e.what();}
    return r;
}
DeuterosAmigaTitleDependencyObservationResult ReleaseRuntimeCoordinator::observe_deuteros_amiga_main_stage_audio_setup(
    const DeuterosAmigaObservedMainStageAudioSetup o){
    DeuterosAmigaTitleDependencyObservationResult r;
    if(!active_||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()
        ||!native_runtime_memory_){
        r.error="Deuteros main-stage audio setup requires active native memory";return r;
    }
    try{
        auto pending=*deuteros_amiga_->title_stage_session();
        const auto plan=pending.observe_main_stage_audio_setup(o);
        if(!plan){r.error="Deuteros main-stage audio setup did not match boundary";return r;}
        auto memory=*native_runtime_memory_;
        NativeRuntimeEffectBatch batch{"deuteros-amiga-main-stage-audio-setup",true,{}};
        for(std::size_t i=0;i<plan->custom_register_addresses.size();++i)
            batch.effects.push_back({i+1,{NativeRuntimeAddressSpace::linear,std::nullopt,
                plan->custom_register_addresses[i]},MemoryTransferElementWidth::word,
                NativeRuntimeByteOrder::big_endian,plan->custom_register_values[i]});
        for(std::size_t i=0;i<plan->pointer_destinations.size();++i)
            batch.effects.push_back({batch.effects.size()+1,
                {NativeRuntimeAddressSpace::linear,std::nullopt,plan->pointer_destinations[i]},
                MemoryTransferElementWidth::longword,NativeRuntimeByteOrder::big_endian,
                o.observed_final_pointers[i]});
        const auto applied=memory.apply(batch);
        if(!applied.accepted){r.error=applied.error;return r;}
        if(!deuteros_amiga_->observe_main_stage_audio_setup(o)){
            r.error="Deuteros main-stage audio setup disappeared before commit";return r;
        }
        *native_runtime_memory_=std::move(memory);r.accepted=true;
    }catch(const std::exception&e){r.error=e.what();}
    return r;
}
DeuterosAmigaTitleDependencyObservationResult ReleaseRuntimeCoordinator::advance_deuteros_amiga_main_stage_20994_exec_entry(){
    DeuterosAmigaTitleDependencyObservationResult r;
    if(!active_||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()){
        r.error="Deuteros main-stage $20994 entry requires active title session";return r;
    }
    try{
        auto pending=*deuteros_amiga_->title_stage_session();
        if(!pending.advance_main_stage_20994_exec_entry()){
            r.error="Deuteros main-stage $20994 entry did not match boundary";return r;
        }
        if(!deuteros_amiga_->advance_main_stage_20994_exec_entry()){
            r.error="Deuteros main-stage $20994 entry disappeared before commit";return r;
        }
        r.accepted=true;
    }catch(const std::exception&e){r.error=e.what();}
    return r;
}
DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_main_stage_2099e_exec_return(
    const DeuterosAmigaObservedMainStageExecReturn o){
    DeuterosAmigaTitleDependencyObservationResult r;
    if(!active_||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()
        ||!native_runtime_memory_){
        r.error="Deuteros main-stage $2099e Exec return requires active title session";
        return r;
    }
    try{
        auto pending=*deuteros_amiga_->title_stage_session();
        const auto plan=pending.observe_main_stage_2099e_exec_return(o);
        if(!plan){r.error="Deuteros main-stage $2099e Exec return did not match boundary";return r;}
        auto memory=*native_runtime_memory_;
        NativeRuntimeEffectBatch batch{"deuteros-amiga-main-stage-2099e-return",true,{}};
        const std::array widths{MemoryTransferElementWidth::longword,
            MemoryTransferElementWidth::byte,MemoryTransferElementWidth::byte,
            MemoryTransferElementWidth::byte,MemoryTransferElementWidth::longword};
        for(std::size_t i=0;i<plan->destination_addresses.size();++i)
            batch.effects.push_back({i+1,
                {NativeRuntimeAddressSpace::linear,std::nullopt,plan->destination_addresses[i]},
                widths[i],NativeRuntimeByteOrder::big_endian,plan->values[i]});
        const auto applied=memory.apply(batch);
        if(!applied.accepted){r.error=applied.error;return r;}
        if(!deuteros_amiga_->observe_main_stage_2099e_exec_return(o)){
            r.error="Deuteros main-stage $2099e Exec return disappeared before commit";
            return r;
        }
        *native_runtime_memory_=std::move(memory);r.accepted=true;
    }catch(const std::exception&e){r.error=e.what();}
    return r;
}
DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_main_stage_209ca_exec_return(
    const DeuterosAmigaObservedMainStageExecReturn o){
    DeuterosAmigaTitleDependencyObservationResult r;
    if(!active_||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()
        ||!native_runtime_memory_){
        r.error="Deuteros main-stage $209ca Exec return requires active title session";
        return r;
    }
    try{
        auto pending=*deuteros_amiga_->title_stage_session();
        const auto plan=pending.observe_main_stage_209ca_exec_return(o);
        if(!plan){r.error="Deuteros main-stage $209ca Exec return did not match boundary";return r;}
        auto memory=*native_runtime_memory_;
        NativeRuntimeEffectBatch batch{"deuteros-amiga-main-stage-209ca-return",true,{}};
        for(std::size_t i=0;i<plan->destination_addresses.size();++i)
            batch.effects.push_back({i+1,
                {NativeRuntimeAddressSpace::linear,std::nullopt,plan->destination_addresses[i]},
                MemoryTransferElementWidth::longword,NativeRuntimeByteOrder::big_endian,
                plan->values[i]});
        const auto applied=memory.apply(batch);
        if(!applied.accepted){r.error=applied.error;return r;}
        if(!deuteros_amiga_->observe_main_stage_209ca_exec_return(o)){
            r.error="Deuteros main-stage $209ca Exec return disappeared before commit";
            return r;
        }
        *native_runtime_memory_=std::move(memory);r.accepted=true;
    }catch(const std::exception&e){r.error=e.what();}
    return r;
}
DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_main_stage_209f0_exec_return(
    const DeuterosAmigaObservedMainStageExecReturn o){
    DeuterosAmigaTitleDependencyObservationResult r;
    if(!active_||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()
        ||!native_runtime_memory_){
        r.error="Deuteros main-stage $209f0 Exec return requires active title session";
        return r;
    }
    try{
        if(o.call_a0!=0x20982||o.call_a1!=0x2091c||o.call_d0!=0||o.call_d1!=0){
            r.error="Deuteros main-stage $209f0 OpenDevice registers do not match trackdisk unit 0";
            return r;
        }
        constexpr std::string_view device_name="trackdisk.device";
        for(std::size_t index=0;index<=device_name.size();++index){
            const auto byte=native_runtime_memory_->read_byte({NativeRuntimeAddressSpace::linear,
                std::nullopt,o.call_a0+static_cast<std::uint32_t>(index)});
            const auto expected=index==device_name.size()?0U:
                static_cast<unsigned char>(device_name[index]);
            if(!byte||*byte!=expected){
                r.error="Deuteros main-stage $209f0 A0 does not name the owned trackdisk.device string";
                return r;
            }
        }
        for(std::uint32_t offset=0;offset<0x34;++offset){
            if(!native_runtime_memory_->read_byte({NativeRuntimeAddressSpace::linear,
                    std::nullopt,o.call_a1+offset})){
                r.error="Deuteros main-stage $209f0 IORequest is outside owned native memory";
                return r;
            }
        }
        auto pending=*deuteros_amiga_->title_stage_session();
        const auto plan=pending.observe_main_stage_209f0_exec_return(o);
        if(!plan){r.error="Deuteros main-stage $209f0 Exec return did not match boundary";return r;}
        auto memory=*native_runtime_memory_;
        if(!plan->terminal_spin){
            NativeRuntimeEffectBatch batch{"deuteros-amiga-main-stage-209f0-zero-return",true,{
                {1,{NativeRuntimeAddressSpace::linear,std::nullopt,plan->destination_addresses[0]},
                    MemoryTransferElementWidth::longword,NativeRuntimeByteOrder::big_endian,plan->values[0]},
                {2,{NativeRuntimeAddressSpace::linear,std::nullopt,plan->destination_addresses[1]},
                    MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::big_endian,plan->values[1]}}};
            const auto applied=memory.apply(batch);
            if(!applied.accepted){r.error=applied.error;return r;}
        }
        if(!deuteros_amiga_->observe_main_stage_209f0_exec_return(o)){
            r.error="Deuteros main-stage $209f0 Exec return disappeared before commit";
            return r;
        }
        *native_runtime_memory_=std::move(memory);r.accepted=true;
    }catch(const std::exception&e){r.error=e.what();}
    return r;
}
DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_main_stage_cia_a_bit_set(
    const DeuterosAmigaObservedMainStageCiaABitSet o){
    DeuterosAmigaTitleDependencyObservationResult r;
    if(!active_||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()
        ||!native_runtime_memory_){
        r.error="Deuteros main-stage CIA-A bit-set requires active title session";
        return r;
    }
    try{
        auto pending=*deuteros_amiga_->title_stage_session();
        const auto plan=pending.observe_main_stage_cia_a_bit_set(o);
        if(!plan){r.error="Deuteros main-stage CIA-A bit-set did not match boundary";return r;}
        auto memory=*native_runtime_memory_;
        const auto high=memory.read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,
            o.source_word_address});
        const auto low=memory.read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,
            o.source_word_address+1U});
        if(!high||!low||static_cast<std::uint16_t>((std::uint16_t(*high)<<8U)|*low)
                !=o.source_word){
            r.error="Deuteros main-stage CIA-A continuation source word contradicts owned memory";
            return r;
        }
        const auto execution = execute_deuteros_cia_prefix(
            deuteros_amiga_->main_stage_cia_prefix_code(), o.prior_port_value, o.source_word);
        if (execution.port_value != plan->resulting_port_value
            || static_cast<std::uint16_t>(execution.data_register_zero) != plan->values[0]) {
            r.error="Deuteros main-stage CIA prefix execution contradicts its admitted continuation";
            return r;
        }
        NativeRuntimeEffectBatch batch{"deuteros-amiga-main-stage-cia-a-bit-set",true,{
            {1,{NativeRuntimeAddressSpace::linear,std::nullopt,o.port_address},
                MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::big_endian,
                plan->resulting_port_value},
            {2,{NativeRuntimeAddressSpace::linear,std::nullopt,plan->destination_addresses[0]},
                MemoryTransferElementWidth::word,NativeRuntimeByteOrder::big_endian,plan->values[0]},
            {3,{NativeRuntimeAddressSpace::linear,std::nullopt,plan->destination_addresses[1]},
                MemoryTransferElementWidth::word,NativeRuntimeByteOrder::big_endian,plan->values[1]}}};
        const auto applied=memory.apply(batch);
        if(!applied.accepted){r.error=applied.error;return r;}
        if(!deuteros_amiga_->observe_main_stage_cia_a_bit_set(o)){
            r.error="Deuteros main-stage CIA-A bit-set disappeared before commit";
            return r;
        }
        *native_runtime_memory_=std::move(memory);r.accepted=true;
    }catch(const std::exception&e){r.error=e.what();}
    return r;
}
DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_main_stage_resource_load(
    const DeuterosAmigaObservedMainStageResourceLoad o){
    DeuterosAmigaTitleDependencyObservationResult r;
    if(!active_||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()
        ||!native_runtime_memory_){r.error="Deuteros main-stage resource load requires active title session";return r;}
    try{
        auto pending=*deuteros_amiga_->title_stage_session();
        const auto plan=pending.observe_main_stage_resource_load(o);
        if(!plan){r.error="Deuteros main-stage resource load did not match caller";return r;}
        const auto transfer=deuteros_amiga_->main_resource_transfer(o.resource_index);
        if(!transfer||transfer->resource_index!=o.resource_index||transfer->payload.size()<4
            ||transfer->payload_destination_address!=plan->payload_destination
            ||transfer->probe_destination_address!=plan->probe_destination){
            r.error="Deuteros main-stage resource media transfer is unavailable";return r;
        }
        auto memory=*native_runtime_memory_;
        NativeRuntimeEffectBatch batch{"deuteros-amiga-main-stage-resource-"
            +std::to_string(o.resource_index)+"-"+std::to_string(o.trace_sequence),true,{}};
        const auto read=[&](std::uint32_t address,std::uint32_t width){
            if((width>1&&(address&1U))||address>0x1000000U-width)
                throw std::runtime_error("Deuteros resource source is outside aligned native memory");
            std::uint32_t value=0;
            for(std::uint32_t i=0;i<width;++i){
                const auto byte=memory.read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,address+i});
                if(!byte)throw std::runtime_error("Deuteros recurring resource source is not owned");
                value=(value<<8U)|*byte;
            }
            return value;
        };
        if(plan->recurring){
            if(read(0x21708+o.resource_index*4U,4)!=transfer->source_disk_offset)
                throw std::runtime_error("Deuteros owned resource table contradicts supplied media");
            for(const auto address:{0x21704U,0x21706U})
                batch.effects.push_back({batch.effects.size()+1,{NativeRuntimeAddressSpace::linear,std::nullopt,address},
                    MemoryTransferElementWidth::word,NativeRuntimeByteOrder::big_endian,o.resource_index});
        }
        batch.effects.reserve(4U+transfer->payload.size());
        for(std::size_t i=0;i<4;++i)batch.effects.push_back({batch.effects.size()+1,
            {NativeRuntimeAddressSpace::linear,std::nullopt,plan->probe_destination+i},
            MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::big_endian,
            transfer->payload[i]});
        for(std::size_t i=0;i<transfer->payload.size();++i)batch.effects.push_back({batch.effects.size()+1,
            {NativeRuntimeAddressSpace::linear,std::nullopt,plan->payload_destination+i},
            MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::big_endian,
            transfer->payload[i]});
        if(plan->recurring)batch.effects.push_back({batch.effects.size()+1,
            {NativeRuntimeAddressSpace::linear,std::nullopt,0xdff016},MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::big_endian,o.retry_port_value});
        const auto applied=memory.apply(batch);
        if(!applied.accepted){r.error=applied.error;return r;}
        std::uint32_t restart_d0=0;
        if(plan->recurring&&plan->next_call_address==0x21816){
            std::size_t stores=0;
            const auto write=[&](std::uint32_t address,MemoryTransferElementWidth width,std::uint32_t value){
                const auto effect=memory.apply({"deuteros-amiga-resource-restart-"+std::to_string(o.trace_sequence)+
                    "-"+std::to_string(stores++),true,{{1,{NativeRuntimeAddressSpace::linear,std::nullopt,address},
                    width,NativeRuntimeByteOrder::big_endian,value}}});
                if(!effect.accepted)throw std::runtime_error(effect.error);
            };
            restart_d0=restart_deuteros_amiga_owned_loop(read,write);
        }
        if(!deuteros_amiga_->observe_main_stage_resource_load(o,restart_d0)){
            r.error="Deuteros main-stage resource load disappeared before commit";return r;}
        *native_runtime_memory_=std::move(memory);r.accepted=true;
    }catch(const std::exception&e){r.error=e.what();}
    return r;
}
DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::advance_deuteros_amiga_eon_resource_load(const std::uint8_t retry_port_value){
    DeuterosAmigaTitleDependencyObservationResult r;
    if(!active_||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()||!native_runtime_memory_){
        r.error="Deuteros Eon resource load requires active title session";return r;
    }
    try{
        const auto current=deuteros_amiga_->title_stage_session()->main_stage_loop_graphics_plan();
        const auto initial_index=deuteros_amiga_->main_stage_initial_resource_index();
        const bool initial=!current&&initial_index.has_value();
        if(!initial&&(!current||current->next_instruction_address!=0x21926)){
            r.error="Deuteros Eon resource load is not at an owned loader boundary";return r;
        }
        const auto index=initial?*initial_index:static_cast<std::uint16_t>(current->d0_value&0xffffU);
        if(index>1||(retry_port_value&0x04U)==0){
            r.error="Deuteros Eon resource load requires selected resource and released retry input";return r;
        }
        auto memory=*native_runtime_memory_;
        const auto read=[&](std::uint32_t address,std::uint32_t width){
            if((width>1&&(address&1U))||address>0x1000000U-width)
                throw std::runtime_error("Deuteros resource source is outside aligned native memory");
            std::uint32_t value=0;
            for(std::uint32_t i=0;i<width;++i){
                const auto byte=memory.read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,address+i});
                if(!byte)throw std::runtime_error("Deuteros Eon resource selection is not owned");
                value=(value<<8U)|*byte;
            }
            return value;
        };
        const auto transfer=deuteros_amiga_->main_resource_transfer(index);
        if(!transfer||transfer->resource_index!=index||transfer->payload.size()<4
            ||transfer->payload_destination_address!=0x32a24||transfer->probe_destination_address!=0x2ad24
            ||read(0x21708+index*4U,4)!=transfer->source_disk_offset){
            r.error="Deuteros owned resource table contradicts supplied media";return r;
        }
        const auto plan=deuteros_amiga_->advance_main_stage_eon_resource_load(retry_port_value);
        if(!plan){r.error="Deuteros Eon resource load did not match owned boundary";return r;}
        NativeRuntimeEffectBatch batch{"deuteros-amiga-eon-main-resource-"+std::to_string(index),true,{}};
        batch.effects.reserve(5U+transfer->payload.size());
        for(std::size_t i=0;i<4;++i)batch.effects.push_back({batch.effects.size()+1,
            {NativeRuntimeAddressSpace::linear,std::nullopt,plan->probe_destination+i},
            MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::big_endian,transfer->payload[i]});
        for(std::size_t i=0;i<transfer->payload.size();++i)batch.effects.push_back({batch.effects.size()+1,
            {NativeRuntimeAddressSpace::linear,std::nullopt,plan->payload_destination+i},
            MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::big_endian,transfer->payload[i]});
        batch.effects.push_back({batch.effects.size()+1,
            {NativeRuntimeAddressSpace::linear,std::nullopt,0xdff016},
            MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::big_endian,retry_port_value});
        const auto applied=memory.apply(batch);
        if(!applied.accepted){r.error=applied.error;return r;}
        if(plan->restart){
            std::size_t stores=0;
            const auto write=[&](std::uint32_t address,MemoryTransferElementWidth width,std::uint32_t value){
                const auto result=memory.apply({"deuteros-amiga-eon-resource-restart-"+std::to_string(stores++),true,{{1,
                    {NativeRuntimeAddressSpace::linear,std::nullopt,address},width,NativeRuntimeByteOrder::big_endian,value}}});
                if(!result.accepted)throw std::runtime_error(result.error);
            };
            static_cast<void>(restart_deuteros_amiga_owned_loop(read,write));
        }
        *native_runtime_memory_=std::move(memory);r.accepted=true;
    }catch(const std::exception&e){r.error=e.what();}
    return r;
}
DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::advance_deuteros_amiga_eon_initial_loop_service_return(){
    DeuterosAmigaTitleDependencyObservationResult r;
    if(!active_||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()||!native_runtime_memory_){
        r.error="Deuteros Eon initial loop service requires active title memory";return r;
    }
    try{
        auto memory=*native_runtime_memory_;
        const auto read=[&](std::uint32_t address,std::uint32_t width){
            if((width>1&&(address&1U))||address>0x1000000U-width)
                throw std::runtime_error("Deuteros initial service read is outside aligned native memory");
            std::uint32_t value=0;
            for(std::uint32_t i=0;i<width;++i){
                const auto byte=memory.read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,address+i});
                if(!byte)throw std::runtime_error("Deuteros initial service data is not owned");
                value=(value<<8U)|*byte;
            }
            return value;
        };
        std::size_t stores=0;
        const auto write=[&](std::uint32_t address,MemoryTransferElementWidth width,std::uint32_t value){
            const auto applied=memory.apply({"deuteros-amiga-eon-initial-service-"+std::to_string(stores++),true,{{1,
                {NativeRuntimeAddressSpace::linear,std::nullopt,address},width,
                NativeRuntimeByteOrder::big_endian,value}}});
            if(!applied.accepted)throw std::runtime_error(applied.error);
        };
        static_cast<void>(restart_deuteros_amiga_owned_loop(read,write));
        if(!deuteros_amiga_->advance_main_stage_eon_initial_loop_service_return()){
            r.error="Deuteros Eon initial loop service did not match session boundary";return r;
        }
        *native_runtime_memory_=std::move(memory);r.accepted=true;
    }catch(const std::exception&e){r.error=e.what();}
    return r;
}
DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::execute_deuteros_amiga_main_stage_first_load_rgb4(){
    DeuterosAmigaTitleDependencyObservationResult result;
    if(!active_||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()||!native_runtime_memory_){
        result.error="Deuteros first native LoadRGB4 requires active title memory";return result;
    }
    try{
        auto memory=*native_runtime_memory_;
        const auto current=deuteros_amiga_->title_stage_session()->main_stage_loop_graphics_plan();
        if(!current||current->next_call_address!=0x21310||current->next_vector!=-0xc0
            ||current->a0_value!=0x12e12||(current->d0_value&0xffffU)!=16U||current->a1_value==0){
            result.error="Deuteros first LoadRGB4 call does not match the owned 16-color ABI";return result;
        }
        const auto read_long=[&](std::uint32_t address){
            std::uint32_t value=0;
            for(std::uint32_t i=0;i<4;++i){
                const auto byte=memory.read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,address+i});
                if(!byte)throw std::runtime_error("Deuteros first LoadRGB4 register source is not owned");
                value=(value<<8U)|*byte;
            }
            return value;
        };
        const auto a1=read_long(0x21266),a6=read_long(0x12fec);
        if(a1==0||a6!=current->a6_value){
            result.error="Deuteros first LoadRGB4 reloads disagree with owned caller state";return result;
        }
        std::array<std::uint16_t,16> palette{};
        for(std::uint32_t color=0;color<palette.size();++color){
            const auto high=memory.read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,current->a1_value+color*2U});
            const auto low=memory.read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,current->a1_value+color*2U+1U});
            if(!high||!low){result.error="Deuteros first LoadRGB4 table is not owned";return result;}
            palette[color]=static_cast<std::uint16_t>((std::uint16_t(*high)<<8U)|*low);
            if((palette[color]&0xf000U)!=0){result.error="Deuteros first LoadRGB4 table contains a non-RGB4 word";return result;}
        }
        std::optional<DeuterosAmigaMainStageFrameSnapshot> recolored_pending;
        std::optional<DeuterosAmigaMainStageFrameSnapshot> recolored_displayed;
        if(deuteros_amiga_pending_main_stage_frame_){
            recolored_pending=recolor_deuteros_amiga_main_stage_frame(*deuteros_amiga_pending_main_stage_frame_,palette,
                deuteros_amiga_pending_main_stage_frame_->generation);
            if(!recolored_pending){result.error="Deuteros first LoadRGB4 pending-frame recolor failed";return result;}
        }
        if(deuteros_amiga_main_stage_frame_){
            recolored_displayed=recolor_deuteros_amiga_main_stage_frame(*deuteros_amiga_main_stage_frame_,palette,
                deuteros_amiga_main_stage_frame_->generation);
            if(!recolored_displayed){result.error="Deuteros first LoadRGB4 displayed-frame recolor failed";return result;}
        }
        const auto plan=deuteros_amiga_->execute_native_main_stage_first_load_rgb4(a1,a6);
        if(!plan){result.error="Deuteros first LoadRGB4 session transition failed";return result;}
        *native_runtime_memory_=std::move(memory);
        deuteros_amiga_main_stage_palette_=palette;
        if(recolored_pending)deuteros_amiga_pending_main_stage_frame_=std::move(*recolored_pending);
        if(recolored_displayed)deuteros_amiga_main_stage_frame_=
            std::make_shared<const DeuterosAmigaMainStageFrameSnapshot>(std::move(*recolored_displayed));
        result.accepted=true;
    }catch(const std::exception&e){result.error=e.what();}
    return result;
}
DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_main_stage_loop_service_return(
    const DeuterosAmigaObservedLocalCallReturn o){
    DeuterosAmigaTitleDependencyObservationResult r;
    if(!active_||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()
        ||!native_runtime_memory_){r.error="Deuteros main-stage loop service return requires active title session";return r;}
    try{
        auto pending=*deuteros_amiga_->title_stage_session();
        const auto plan=pending.observe_main_stage_loop_service_return(o);
        if(!plan){r.error="Deuteros main-stage loop service return did not match boundary";return r;}
        auto memory=*native_runtime_memory_;
        NativeRuntimeEffectBatch batch{"deuteros-amiga-main-stage-loop-state",true,{}};
        for(std::size_t i=0;i<plan->destination_addresses.size();++i)
            batch.effects.push_back({i+1,
                {NativeRuntimeAddressSpace::linear,std::nullopt,plan->destination_addresses[i]},
                MemoryTransferElementWidth::word,NativeRuntimeByteOrder::big_endian,
                plan->values[i]});
        const auto applied=memory.apply(batch);
        if(!applied.accepted){r.error=applied.error;return r;}
        if(!deuteros_amiga_->observe_main_stage_loop_service_return(o)){
            r.error="Deuteros main-stage loop service return disappeared before commit";return r;}
        *native_runtime_memory_=std::move(memory);r.accepted=true;
    }catch(const std::exception&e){r.error=e.what();}
    return r;
}
DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::advance_deuteros_amiga_main_stage_loop_prepare_body(){
    DeuterosAmigaTitleDependencyObservationResult r;
    if(!active_||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()
        ||!native_runtime_memory_){r.error="Deuteros main-stage loop prepare body requires active title session";return r;}
    try{
        auto pending=*deuteros_amiga_->title_stage_session();
        const auto plan=pending.advance_main_stage_loop_prepare_body();
        if(!plan){r.error="Deuteros main-stage loop prepare body did not match boundary";return r;}
        auto memory=*native_runtime_memory_;
        const auto read16=[&](const std::uint32_t address)->std::optional<std::uint16_t>{
            const auto high=memory.read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,address});
            const auto low=memory.read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,address+1U});
            if(!high||!low)return std::nullopt;
            return static_cast<std::uint16_t>((std::uint16_t(*high)<<8U)|*low);
        };
        const auto read32=[&](const std::uint32_t address)->std::optional<std::uint32_t>{
            std::uint32_t value=0;
            for(std::uint32_t i=0;i<4;++i){
                const auto byte=memory.read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,address+i});
                if(!byte)return std::nullopt;
                value=(value<<8U)|*byte;
            }
            return value;
        };
        const auto count=read16(plan->count_source_address);
        const auto final_word=read16(plan->final_word_source_address);
        const auto a6=read32(plan->a6_source_address);
        if(!count||!final_word||!a6){r.error="Deuteros loop prepare body source is absent from owned memory";return r;}
        NativeRuntimeEffectBatch batch{"deuteros-amiga-main-stage-loop-prepare-body-"+
            std::to_string(memory.diagnostics().applied_batch_count),true,{
            {1,{NativeRuntimeAddressSpace::linear,std::nullopt,plan->cleared_word_address},
                MemoryTransferElementWidth::word,NativeRuntimeByteOrder::big_endian,0},
            {2,{NativeRuntimeAddressSpace::linear,std::nullopt,plan->count_destination},
                MemoryTransferElementWidth::word,NativeRuntimeByteOrder::big_endian,*count}}};
        std::size_t sequence=3;
        for(std::uint32_t i=0;i<plan->pointer_count;++i){
            const auto source=read32(plan->pointer_source_address+i*4U);
            if(!source){r.error="Deuteros loop prepare pointer table is absent from owned memory";return r;}
            const auto value=*source==0?0U:*source+plan->source_base;
            batch.effects.push_back({sequence++,
                {NativeRuntimeAddressSpace::linear,std::nullopt,plan->pointer_destination+i*4U},
                MemoryTransferElementWidth::longword,NativeRuntimeByteOrder::big_endian,value});
        }
        std::uint32_t next_a1=0;
        for(std::size_t i=0;i<plan->trailing_source_addresses.size();++i){
            const auto source=read32(plan->trailing_source_addresses[i]);
            if(!source){r.error="Deuteros loop prepare trailing source is absent from owned memory";return r;}
            std::uint32_t value=0;
            if(plan->trailing_destination_addresses[i]==0x207eb)value=*source==0?0U:1U;
            else value=(*source==0&&plan->nullable[i])?0U:*source+plan->source_base;
            if(plan->trailing_destination_addresses[i]==plan->a1_source_address)
                next_a1=value;
            batch.effects.push_back({sequence++,
                {NativeRuntimeAddressSpace::linear,std::nullopt,plan->trailing_destination_addresses[i]},
                plan->destination_widths[i],NativeRuntimeByteOrder::big_endian,value});
        }
        batch.effects.push_back({sequence++,
            {NativeRuntimeAddressSpace::linear,std::nullopt,plan->final_byte_destination},
            MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::big_endian,
            static_cast<std::uint8_t>(*final_word)});
        batch.effects.push_back({sequence,
            {NativeRuntimeAddressSpace::linear,std::nullopt,plan->second_cleared_word_address},
            MemoryTransferElementWidth::word,NativeRuntimeByteOrder::big_endian,0});
        const auto applied=memory.apply(batch);
        if(!applied.accepted){r.error=applied.error;return r;}
        if(!deuteros_amiga_->advance_main_stage_loop_prepare_body(next_a1,*a6)){
            r.error="Deuteros main-stage loop prepare body disappeared before commit";return r;}
        *native_runtime_memory_=std::move(memory);r.accepted=true;
    }catch(const std::exception&e){r.error=e.what();}
    return r;
}
DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_main_stage_loop_graphics_return(
    const DeuterosAmigaObservedMainStageExecReturn o){
    DeuterosAmigaTitleDependencyObservationResult result;
    if(!active_||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()
        ||!native_runtime_memory_){
        result.error="Deuteros loop graphics return requires active owned memory";return result;
    }
    try{
        const auto read_long=[&](const std::uint32_t address){
            std::uint32_t value=0;
            for(std::uint32_t i=0;i<4;++i){
                const auto byte=native_runtime_memory_->read_byte(
                    {NativeRuntimeAddressSpace::linear,std::nullopt,address+i});
                if(!byte)throw std::runtime_error("Deuteros loop graphics source is not owned");
                value=(value<<8U)|*byte;
            }
            return value;
        };
        // The first return executes two actual memory reloads. The second
        // reaches a local call without reading either cell again.
        const auto a1=o.call_address==0x21310?read_long(0x21266):0U;
        const auto a6=o.call_address==0x21310?read_long(0x12fec):0U;
        auto pending=*deuteros_amiga_->title_stage_session();
        const auto current=pending.main_stage_loop_graphics_plan();
        const auto plan=pending.advance_main_stage_loop_graphics_return(o,a1,a6);
        if(!plan){
            result.error="Deuteros loop graphics return did not match boundary";return result;
        }
        auto memory=*native_runtime_memory_;
        std::optional<std::array<std::uint16_t,16>> accepted_palette;
        if(o.call_address==0x2132a){
            if(!current||current->next_call_address!=0x2132a)
                throw std::runtime_error("Deuteros main-stage palette call is not pending");
            const auto source=current->a1_value;
            std::array<std::uint16_t,16> palette{};
            for(std::uint32_t color=0;color<palette.size();++color){
                const auto high=memory.read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,source+color*2U});
                const auto low=memory.read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,source+color*2U+1U});
                if(!high||!low)throw std::runtime_error("Deuteros main-stage palette is not owned");
                palette[color]=static_cast<std::uint16_t>((std::uint16_t(*high)<<8U)|*low);
                if((palette[color]&0xf000U)!=0)throw std::runtime_error("Deuteros main-stage palette is not RGB4");
            }
            accepted_palette=palette;
        }
        if(plan->write_count!=0){
            NativeRuntimeEffectBatch batch{"deuteros-amiga-loop-local-request-"+std::to_string(o.trace_sequence),true,{}};
            for(std::size_t i=0;i<plan->write_count;++i)
                batch.effects.push_back({i+1,
                    {NativeRuntimeAddressSpace::linear,std::nullopt,plan->write_addresses[i]},
                    plan->write_widths[i],NativeRuntimeByteOrder::big_endian,plan->write_values[i]});
            const auto applied=memory.apply(batch);
            if(!applied.accepted){result.error=applied.error;return result;}
        }
        if(!deuteros_amiga_->advance_main_stage_loop_graphics_return(o,a1,a6)){
            result.error="Deuteros loop graphics return disappeared before commit";return result;
        }
        *native_runtime_memory_=std::move(memory);
        if(accepted_palette){
            deuteros_amiga_main_stage_palette_=*accepted_palette;
            if(deuteros_amiga_pending_main_stage_frame_){
                auto recolored=recolor_deuteros_amiga_main_stage_frame(
                    *deuteros_amiga_pending_main_stage_frame_,*accepted_palette,
                    deuteros_amiga_pending_main_stage_frame_->generation);
                if(!recolored)throw std::runtime_error("Deuteros pending frame palette update failed");
                deuteros_amiga_pending_main_stage_frame_=std::move(*recolored);
            }
            if(deuteros_amiga_main_stage_frame_){
                auto recolored=recolor_deuteros_amiga_main_stage_frame(
                    *deuteros_amiga_main_stage_frame_,*accepted_palette,
                    deuteros_amiga_main_stage_frame_generation_+1);
                if(!recolored)throw std::runtime_error("Deuteros published frame palette update failed");
                deuteros_amiga_main_stage_frame_=
                    std::make_shared<const DeuterosAmigaMainStageFrameSnapshot>(std::move(*recolored));
                ++deuteros_amiga_main_stage_frame_generation_;
            }
        }
        result.accepted=true;
    }catch(const std::exception&e){result.error=e.what();}
    return result;
}
DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::register_deuteros_amiga_main_stage_vblank_server(){
    DeuterosAmigaTitleDependencyObservationResult result;
    if(!active_||!active_media_||!deuteros_amiga_||!native_runtime_memory_
        ||!deuteros_amiga_->title_stage_session()
        ||!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::deuteros_amiga_title_stage){
        result.error="Deuteros native AddIntServer requires the active title-stage session";
        return result;
    }
    if(active_runtime_generation_==0
        ||deuteros_amiga_vblank_registration_generation_==active_runtime_generation_){
        result.error="Deuteros native AddIntServer is inactive or already registered";
        return result;
    }
    try{
        constexpr std::uint32_t code_address=0x20888;
        constexpr std::size_t code_size=0x2c;
        constexpr std::string_view code_sha256=
            "4b31f3ba22021d8fdd1bbf5909614083d96c973fcfa9d5dd5eccb4fb90898a18";
        auto memory=*native_runtime_memory_;
        const auto code=memory.read_linear_range(code_address,code_size);
        if(!code||to_hex(sha256(*code))!=code_sha256){
            result.error="Deuteros AddIntServer caller bytes are not owned or hash-bound";
            return result;
        }
        constexpr std::string_view call_sha256=
            "1bc5d4252f7ba616e4c3fc2f7da46952324958dffc5850067b577a29db3fef31";
        const auto call=memory.read_linear_range(0x208b4,6);
        if(!call||to_hex(sha256(*call))!=call_sha256){
            result.error="Deuteros AddIntServer JSR/RTS bytes are not owned or hash-bound";
            return result;
        }
        const auto read=[&](const std::uint32_t address,const std::uint32_t width){
            if(width==0||width>4||(width>1&&(address&1U))
                ||address>0x1000000U-width)
                throw std::runtime_error("Deuteros interrupt-node read is unaligned or out of bounds");
            std::uint32_t value=0;
            for(std::uint32_t index=0;index<width;++index){
                const auto byte=memory.read_byte({NativeRuntimeAddressSpace::linear,
                    std::nullopt,address+index});
                if(!byte)throw std::runtime_error("Deuteros interrupt node is not fully owned");
                value=(value<<8U)|*byte;
            }
            return value;
        };
        const auto plan=deuteros_amiga_->title_stage_session()->main_stage_loop_graphics_plan();
        if(!plan||plan->pending_read_instruction!=0x208b0
            ||plan->pending_read_address!=4||plan->next_call_address!=0x208b4
            ||plan->next_return_address!=0x208b8||plan->next_vector!=-0xa8
            ||plan->a1_value!=0x2086a||plan->d0_value!=5
            ||read(0x20872,1)!=2||read(0x20873,1)!=0xc4
            ||read(0x20878,4)!=0x20880||read(0x2087c,4)!=0x207ec){
            result.error="Deuteros AddIntServer call or owned interrupt node changed";
            return result;
        }
        const auto optional_pointer=read(0x2126a,4);
        auto pending=*deuteros_amiga_->title_stage_session();
        if(!pending.execute_main_stage_interrupt_server_registration(optional_pointer)){
            result.error="Deuteros native AddIntServer boundary disappeared before registration";
            return result;
        }
        if(!deuteros_amiga_->execute_main_stage_interrupt_server_registration(optional_pointer)){
            result.error="Deuteros native AddIntServer registration disappeared before commit";
            return result;
        }
        deuteros_amiga_vblank_registration_generation_=active_runtime_generation_;
        deuteros_amiga_vblank_tick_count_=0;
        deuteros_amiga_vblank_pending_service_generation_=0;
        result.accepted=true;
    }catch(const std::exception& error){result.error=error.what();}
    return result;
}

std::optional<std::uint64_t>
ReleaseRuntimeCoordinator::deuteros_amiga_vblank_registration_generation() const{
    if(!active_||active_runtime_generation_==0
        ||deuteros_amiga_vblank_registration_generation_!=active_runtime_generation_
        ||!session_snapshot_||session_snapshot_->game!=Game::deuteros
        ||session_snapshot_->platform!=Platform::amiga)return std::nullopt;
    return deuteros_amiga_vblank_registration_generation_;
}

DeuterosAmigaVblankTickResult ReleaseRuntimeCoordinator::tick_deuteros_amiga_vblank(
    const std::uint64_t expected_generation){
    DeuterosAmigaVblankTickResult result;
    result.generation=expected_generation;
    if(expected_generation==0||expected_generation!=active_runtime_generation_){
        result.status=DeuterosAmigaVblankTickStatus::stale_generation;
        result.error="Deuteros VBL tick belongs to a stale runtime generation";
        return result;
    }
    if(!active_||!session_snapshot_||session_snapshot_->game!=Game::deuteros
        ||session_snapshot_->platform!=Platform::amiga||!native_runtime_memory_){
        result.status=DeuterosAmigaVblankTickStatus::not_applicable;
        return result;
    }
    if(deuteros_amiga_vblank_registration_generation_!=expected_generation){
        result.status=DeuterosAmigaVblankTickStatus::waiting_for_registration;
        return result;
    }
    if(deuteros_amiga_vblank_pending_service_generation_==expected_generation){
        result.status=DeuterosAmigaVblankTickStatus::pending_audio_service;
        result.tick_index=deuteros_amiga_vblank_tick_count_+1;
        result.stop_before_address=0x20860;
        result.audio_service_pending=true;
        return result;
    }
    if(deuteros_amiga_vblank_tick_count_==std::numeric_limits<std::uint64_t>::max()){
        result.status=DeuterosAmigaVblankTickStatus::rejected;
        result.error="Deuteros VBL tick counter exhausted";
        return result;
    }
    try{
        auto memory=*native_runtime_memory_;
        const auto read=[&memory](const std::uint32_t address){
            return memory.read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,address});
        };
        const auto callback=evaluate_deuteros_amiga_vblank_callback(read);
        result.tick_index=deuteros_amiga_vblank_tick_count_+1;
        result.counter_before=callback.counter_before;
        result.counter_after=callback.counter_after;
        result.palette_updated=callback.palette_flag;
        if(callback.audio_dispatch_requested)
            deuteros_amiga_vblank_pending_service_generation_=expected_generation;
        NativeRuntimeEffectBatch batch{
            "deuteros-amiga-vblank-"+std::to_string(expected_generation)+"-"+
                std::to_string(result.tick_index),true,{}};
        batch.effects.reserve(callback.memory_writes.size());
        for(const auto& write:callback.memory_writes){
            if(!memory.read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,write.address}))
                throw std::runtime_error("Deuteros VBL callback destination is not already owned");
            batch.effects.push_back({batch.effects.size()+1,
                {NativeRuntimeAddressSpace::linear,std::nullopt,write.address},
                MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::big_endian,
                write.value});
        }
        if(batch.effects.empty())throw std::runtime_error("Deuteros VBL callback produced no state writes");
        const auto applied=memory.apply(batch);
        if(!applied.accepted)throw std::runtime_error(applied.error);
        if(callback.audio_dispatch_requested){
            // The stage copy at ADF +$5800 -> RAM $20000 maps this exact
            // routine span to $22bea. Hash it before applying its bounded,
            // ordered descriptor and MMIO-intent effects to the private copy.
            constexpr std::size_t audio_service_size=0x438;
            constexpr std::string_view audio_service_sha256=
                "ac71cc9f850f2b1165a42d7583d22c8ef7091fbc960f5610537311ee732b3dc7";
            const auto audio_code=memory.read_linear_range(0x22bea,audio_service_size);
            if(!audio_code||to_hex(sha256(*audio_code))!=audio_service_sha256){
                result.status=DeuterosAmigaVblankTickStatus::pending_audio_service;
                result.audio_service_pending=true;
                result.stop_before_address=0x20860;
                result.error="Deuteros $22bea runtime code is not owned or hash-bound";
                return result;
            }
            std::size_t audio_write_index=0;
            const auto audio_read=[&memory](const std::uint32_t address,
                const std::uint32_t width){
                if(width==0||width>4||(width>1&&(address&1U))
                    ||address>0x1000000U-width)
                    throw std::runtime_error("Deuteros $22bea read is unaligned or out of bounds");
                std::uint32_t value=0;
                for(std::uint32_t byte=0;byte<width;++byte){
                    const auto current=memory.read_byte({NativeRuntimeAddressSpace::linear,
                        std::nullopt,address+byte});
                    if(!current)throw std::runtime_error("Deuteros $22bea read is not owned");
                    value=(value<<8U)|*current;
                }
                return value;
            };
            const auto audio_write=[&memory,&audio_write_index,&result,expected_generation,
                tick_index=result.tick_index](const std::uint32_t address,
                    const MemoryTransferElementWidth width,const std::uint32_t value){
                const auto count=static_cast<std::uint32_t>(width);
                if(count==0||count>4||(count>1&&(address&1U))
                    ||address>0x1000000U-count)
                    throw std::runtime_error("Deuteros $22bea write is unaligned or out of bounds");
                const bool custom_chip_intent=address==0xdff096
                    ||(address>=0xdff0a0&&address<0xdff0e0);
                if(custom_chip_intent){
                    result.audio_hardware_intents.push_back({address,width,value});
                    return;
                }
                for(std::uint32_t byte=0;byte<count;++byte)
                    if(!memory.read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,address+byte}))
                        throw std::runtime_error("Deuteros $22bea RAM destination is not already owned");
                NativeRuntimeEffectBatch effect{
                    "deuteros-amiga-vblank-audio-"+std::to_string(expected_generation)+"-"+
                        std::to_string(tick_index)+"-"+std::to_string(audio_write_index++),
                    true,{{1,{NativeRuntimeAddressSpace::linear,std::nullopt,address},width,
                        NativeRuntimeByteOrder::big_endian,value}}};
                const auto committed=memory.apply(effect);
                if(!committed.accepted)throw std::runtime_error(committed.error);
            };
            const auto audio=consume_deuteros_amiga_owned_audio(audio_read,audio_write);
            result.audio_dma_write_intents=audio.dma_writes;
            result.audio_channel_register_intents=audio.channel_registers;
            result.audio_service_dispatched=true;
        }
        *native_runtime_memory_=std::move(memory);
        deuteros_amiga_vblank_tick_count_=result.tick_index;
        deuteros_amiga_vblank_pending_service_generation_=0;
        result.status=DeuterosAmigaVblankTickStatus::tick_applied;
    }catch(const std::exception& error){
        result.status=deuteros_amiga_vblank_pending_service_generation_==expected_generation
            ?DeuterosAmigaVblankTickStatus::pending_audio_service
            :DeuterosAmigaVblankTickStatus::rejected;
        result.audio_service_pending=result.status==DeuterosAmigaVblankTickStatus::pending_audio_service;
        if(result.audio_service_pending){
            result.stop_before_address=0x20860;
            result.audio_service_dispatched=false;
            result.audio_dma_write_intents={};
            result.audio_channel_register_intents={};
            result.audio_hardware_intents.clear();
        }
        result.error=error.what();
    }
    return result;
}

DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_loop_request_service(
    const DeuterosAmigaObservedLoopRequestService o){
    DeuterosAmigaTitleDependencyObservationResult result;
    if(o.call_address==0x208b4&&o.return_address==0x208b8&&o.vector==-0xa8){
        result.error="Deuteros AddIntServer is handled by the owned native compatibility registration";
        return result;
    }
    if(!active_||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()||!native_runtime_memory_){
        result.error="Deuteros loop request service requires active owned memory";return result;
    }
    try{
        auto memory=*native_runtime_memory_;
        const auto read_owned=[&](std::uint32_t address,std::uint32_t width){
            std::uint32_t value=0;
            for(std::uint32_t i=0;i<width;++i){
                const auto byte=memory.read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,address+i});
                if(!byte)throw std::runtime_error("Deuteros AddIntServer node is not fully owned");
                value=(value<<8U)|*byte;
            }
            return value;
        };
        if(o.call_address!=0x208b4||o.return_address!=0x208b8||o.vector!=-0xa8
            ||read_owned(0x20872,1)!=2||read_owned(0x20873,1)!=0xc4
            ||read_owned(0x20878,4)!=0x20880||read_owned(0x2087c,4)!=0x207ec)
            throw std::runtime_error("Deuteros AddIntServer call or owned interrupt node changed");
        std::uint32_t pointer=0;
        for(std::uint32_t i=0;i<4;++i){
            const auto byte=memory.read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,0x2126a+i});
            if(!byte)throw std::runtime_error("Deuteros optional pointer is not owned");
            pointer=(pointer<<8U)|*byte;
            const auto base_byte=memory.read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,4+i});
            if(base_byte&&*base_byte!=((o.exec_base>>(24U-i*8U))&0xffU))
                throw std::runtime_error("Deuteros ExecBase observation contradicts owned memory");
        }
        auto pending=*deuteros_amiga_->title_stage_session();
        if(!pending.advance_main_stage_loop_request_return(o,pointer)){
            result.error="Deuteros loop request service did not match boundary";return result;
        }
        const auto applied=memory.apply({"deuteros-amiga-loop-exec-base-"+std::to_string(o.trace_sequence),true,{{
            1,{NativeRuntimeAddressSpace::linear,std::nullopt,4},
            MemoryTransferElementWidth::longword,NativeRuntimeByteOrder::big_endian,o.exec_base}}});
        if(!applied.accepted){result.error=applied.error;return result;}
        if(!deuteros_amiga_->advance_main_stage_loop_request_return(o,pointer)){
            result.error="Deuteros loop request service disappeared before commit";return result;
        }
        *native_runtime_memory_=std::move(memory);result.accepted=true;
    }catch(const std::exception&e){result.error=e.what();}
    return result;
}
DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_optional_resource_cia(
    const DeuterosAmigaObservedOptionalResourceCia o){
    DeuterosAmigaTitleDependencyObservationResult result;
    if(!active_||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()||!native_runtime_memory_){
        result.error="Deuteros optional resource initialization requires active owned memory";
        return result;
    }
    try{
        auto pending=*deuteros_amiga_->title_stage_session();
        const auto boundary=pending.main_stage_loop_graphics_plan();
        if(!boundary||boundary->next_call_address!=0x2133c
            ||boundary->local_call_target!=0x22330||boundary->next_return_address!=0x21342
            ||boundary->d0_value==0){
            result.error="Deuteros optional resource initializer did not match boundary";return result;
        }
        auto memory=*native_runtime_memory_;
        const auto read=[&](std::uint32_t address,std::uint32_t width){
            if((width>1&&(address&1U))||width==0||width>4||address>0x1000000U-width)
                throw std::runtime_error("Deuteros optional resource read is outside aligned native memory");
            std::uint32_t value=0;
            for(std::uint32_t byte=0;byte<width;++byte){
                const auto cell=memory.read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,address+byte});
                if(!cell)throw std::runtime_error("Deuteros optional resource source is not owned");
                value=(value<<8U)|*cell;
            }
            return value;
        };
        std::size_t stores=0;
        const auto write=[&](std::uint32_t address,MemoryTransferElementWidth width,std::uint32_t value){
            const auto size=static_cast<std::uint32_t>(width);
            if((size>1&&(address&1U))||address>0x1000000U-size)
                throw std::runtime_error("Deuteros optional resource write is outside aligned native memory");
            const auto applied=memory.apply({"deuteros-amiga-optional-init-"+
                std::to_string(o.trace_sequence)+"-"+std::to_string(stores++),true,{{
                1,{NativeRuntimeAddressSpace::linear,std::nullopt,address},width,
                NativeRuntimeByteOrder::big_endian,value}}});
            if(!applied.accepted)throw std::runtime_error(applied.error);
        };
        const auto initialized=initialize_deuteros_amiga_owned_optional_resource(
            boundary->d0_value,o.prior_port_value,read,write);
        if(!pending.observe_main_stage_optional_resource_cia(o,initialized)){
            result.error="Deuteros optional resource observation did not match boundary";return result;
        }
        if(!deuteros_amiga_->observe_main_stage_optional_resource_cia(o,initialized)){
            result.error="Deuteros optional resource boundary disappeared before commit";return result;
        }
        *native_runtime_memory_=std::move(memory);result.accepted=true;
    }catch(const std::exception&e){result.error=e.what();}
    return result;
}
DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::advance_deuteros_amiga_main_stage_record_loop(){
    DeuterosAmigaTitleDependencyObservationResult result;
    if(deuteros_amiga_vblank_pending_service_generation_==active_runtime_generation_){
        result.error="Deuteros record loop is stopped before pending VBL audio service at $20860";
        return result;
    }
    if(!active_||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()||!native_runtime_memory_){
        result.error="Deuteros record loop requires active owned memory";return result;
    }
    try{
        auto pending=*deuteros_amiga_->title_stage_session();
        if(!pending.advance_main_stage_record_loop()){
            result.error="Deuteros record loop did not match boundary";return result;
        }
        auto memory=*native_runtime_memory_;
        const auto read=[&](const std::uint32_t address,const std::uint32_t width){
            if((address&1U)!=0||address>0x1000000U-width)
                throw std::runtime_error("Deuteros record source is outside aligned native memory");
            std::uint32_t value=0;
            for(std::uint32_t i=0;i<width;++i){
                const auto byte=memory.read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,address+i});
                if(!byte)throw std::runtime_error("Deuteros record source is not owned");
                value=(value<<8U)|*byte;
            }
            return value;
        };
        std::size_t store_index=0;
        const auto record_generation=memory.diagnostics().applied_batch_count;
        const auto write=[&](const std::uint32_t address,const MemoryTransferElementWidth width,
            const std::uint32_t value){
            const auto applied=memory.apply({"deuteros-amiga-record-store-"+std::to_string(record_generation)+
                "-"+std::to_string(store_index++),true,{{
                1,{NativeRuntimeAddressSpace::linear,std::nullopt,address},width,
                NativeRuntimeByteOrder::big_endian,value}}});
            if(!applied.accepted)throw std::runtime_error(applied.error);
        };
        const auto count=read(0x21248,2);
        // SUBQ.W then DBRA: zero is 65536 iterations, not an empty loop.
        const std::uint32_t iterations=count==0?0x10000U:count;
        std::uint32_t last_a1=0,last_d0=0;
        for(std::uint32_t i=0;i<iterations;++i){
            const auto pointer=read(0x2124a+i*4U,4);
            last_d0=pointer;
            if(pointer==0)continue;
            last_a1=pointer;
            const auto destination=0x210f8+i*24U;
            // Preserve instruction order even when source and destination
            // overlap. All stores remain private until the whole loop succeeds.
            write(destination,MemoryTransferElementWidth::longword,read(pointer,4));
            write(destination+4,MemoryTransferElementWidth::longword,read(pointer+4,4));
            write(destination+8,MemoryTransferElementWidth::word,read(pointer+8,2));
            write(destination+16,MemoryTransferElementWidth::longword,pointer+10U);
            last_d0=pointer+10U;
        }
        if(!deuteros_amiga_->advance_main_stage_record_loop(0x2124a+iterations*4U,last_a1,last_d0)){
            result.error="Deuteros record loop disappeared before commit";return result;
        }
        *native_runtime_memory_=std::move(memory);result.accepted=true;
    }catch(const std::exception&e){result.error=e.what();}
    return result;
}
DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::advance_deuteros_amiga_main_stage_scheduler_pass(){
    DeuterosAmigaTitleDependencyObservationResult result;
    if(deuteros_amiga_vblank_pending_service_generation_==active_runtime_generation_){
        result.error="Deuteros scheduler is stopped before pending VBL audio service at $20860";
        return result;
    }
    if(!active_||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()||!native_runtime_memory_){
        result.error="Deuteros scheduler requires active owned memory";return result;
    }
    try{
        auto pending=*deuteros_amiga_->title_stage_session();
        const auto prior=pending.main_stage_loop_graphics_plan();
        const auto resumed=prior&&prior->next_instruction_address==0x214aa
            ?prior->command_stop:std::nullopt;
        if(!pending.advance_main_stage_scheduler_pass()){
            result.error="Deuteros scheduler did not match boundary";return result;
        }
        auto memory=*native_runtime_memory_;
        const auto read=[&](std::uint32_t address,std::uint32_t width){
            if((width>1&&(address&1U))||address>0x1000000U-width)
                throw std::runtime_error("Deuteros scheduler source is outside aligned native memory");
            std::uint32_t value=0;
            for(std::uint32_t i=0;i<width;++i){
                const auto byte=memory.read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,address+i});
                if(!byte)throw std::runtime_error("Deuteros scheduler source is not owned");
                value=(value<<8U)|*byte;
            }
            return value;
        };
        std::size_t stores=0;
        const auto pass_id=memory.diagnostics().applied_batch_count;
        const auto write=[&](std::uint32_t address,MemoryTransferElementWidth width,std::uint32_t value){
            const auto applied=memory.apply({"deuteros-amiga-scheduler-store-"+std::to_string(pass_id)+"-"+std::to_string(stores++),true,{{
                1,{NativeRuntimeAddressSpace::linear,std::nullopt,address},width,NativeRuntimeByteOrder::big_endian,value}}});
            if(!applied.accepted)throw std::runtime_error(applied.error);
        };
        std::optional<DeuterosAmigaOwnedCommandStop> command_stop;
        std::size_t command_budget=resumed?resumed->scheduler_commands_remaining:4096;
        const auto count=resumed?resumed->scheduler_iterations:read(0x21248,2);
        const auto iterations=count?count:0x10000U;
        const auto start_index=resumed?resumed->scheduler_index:0U;
        if(resumed&&(count==0||count>0x10000U||start_index>=count
            ||resumed->record!=0x210f8+start_index*24U))
            throw std::runtime_error("Deuteros scheduler resume state is inconsistent");
        const auto retain_stop=[&](DeuterosAmigaOwnedCommandStop stop,std::uint32_t index){
            stop.scheduler_index=index;stop.scheduler_iterations=iterations;
            stop.scheduler_commands_remaining=command_budget;command_stop=stop;
        };
        for(std::uint32_t i=start_index;i<iterations;++i){
            const auto record=0x210f8+i*24U;
            if(resumed&&i==start_index){
                auto stop=execute_deuteros_amiga_owned_commands(record,resumed->cursor,
                    resumed->d0,read,write,command_budget);
                if(stop.instruction){retain_stop(stop,i);break;}
            }
            // Each local RTS branches back to $2138e for this same record.
            // The shared budget also bounds zero-duration yielding loops.
            for(;;){
            const auto cursor=read(record+16,4);
            if(cursor==0)break;
            const auto mode=read(record+6,2);
            bool revisit=false;
            const auto command=[&](std::uint32_t d0){
                auto stop=execute_deuteros_amiga_owned_commands(record,cursor,d0,read,write,command_budget);
                if(stop.instruction)retain_stop(stop,i);
                else revisit=true;
            };
            const auto timer=[&](std::uint32_t d0_high){
                const auto value=read(record+8,2);
                if(value==0)command(d0_high&0xffff0000U);
                else write(record+8,MemoryTransferElementWidth::word,value-1U);
            };
            if(mode!=0&&(mode&0xffU)==3){timer(cursor);}
            else if(mode!=0&&(mode&0xffU)==5){
                if(((read(0x22a20,4)-1U)&0xffffU)==read(record+8,2)
                    &&read(record+10,2)<read(0x22a16,2))
                    command((cursor&0xffff0000U)|read(record+10,2));
            }
            else if(mode!=0&&(mode&0xffU)==6){
                const auto value=read(record+12,4);
                const auto low=value&0xffffU;
                if((low&0xffU)!=0){
                    write(record+14,MemoryTransferElementWidth::word,(low-1U)&0xffffU);
                }else{
                    write(record+14,MemoryTransferElementWidth::word,value>>16U);
                    write(record+4,MemoryTransferElementWidth::word,
                        (read(record+4,2)+read(record+10,2))&0xffffU);
                    timer(value<<16U);
                }
            }
            else if(mode!=0&&(mode&0xffU)==0x14){
                if(read(0x2171e,1)!=0&&read(0x21720,2)!=0)
                    command((cursor&0xffff0000U)|mode);
            }
            else write(record+16,MemoryTransferElementWidth::longword,0);
            if(command_stop||!revisit)break;
            }
            if(command_stop)break;
        }
        if(!deuteros_amiga_->advance_main_stage_scheduler_pass(command_stop)){
            result.error="Deuteros scheduler disappeared before commit";return result;
        }
        *native_runtime_memory_=std::move(memory);result.accepted=true;
    }catch(const std::exception&e){result.error=e.what();}
    return result;
}
DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_frame_buffer(const DeuterosAmigaObservedFrameBuffer o){
    DeuterosAmigaTitleDependencyObservationResult result;
    if(!active_||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()||!native_runtime_memory_){
        result.error="Deuteros frame buffer requires active owned memory";return result;
    }
    try{
        auto memory=*native_runtime_memory_;
        std::map<std::uint32_t,std::uint8_t> sprite_bytes;
        const auto read=[&](std::uint32_t address,std::uint32_t width){
            if((width>1&&(address&1U))||address>0x1000000U-width)
                throw std::runtime_error("Deuteros frame source is outside aligned native memory");
            std::uint32_t value=0;
            for(std::uint32_t i=0;i<width;++i){
                const auto pending_byte=sprite_bytes.find(address+i);
                const auto byte=pending_byte!=sprite_bytes.end()?std::optional<std::uint8_t>(pending_byte->second)
                    :memory.read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,address+i});
                if(!byte)throw std::runtime_error("Deuteros frame source is not owned");
                value=(value<<8U)|*byte;
            }
            return value;
        };
        const auto counter=static_cast<std::uint16_t>(read(0x21696,2)+1U);
        // $216a4 reads this cell even on the odd branch that overwrites A0.
        static_cast<void>(read(0x12ff4,4));
        auto pending=*deuteros_amiga_->title_stage_session();
        if(!pending.advance_main_stage_frame_buffer(o,counter)){
            result.error="Deuteros frame buffer did not match boundary";return result;
        }
        for(std::uint32_t i=0;i<4;++i){
            const auto existing=memory.read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,o.pointer_address+i});
            if(existing&&*existing!=((o.buffer_address>>(24U-i*8U))&0xffU))
                throw std::runtime_error("Deuteros frame pointer contradicts owned memory");
        }
        const auto frame_id=std::to_string(o.trace_sequence);
        NativeRuntimeEffectBatch batch{"deuteros-amiga-frame-clear-"+frame_id,true,{}};
        batch.effects.reserve(8006);
        const auto add=[&](std::uint32_t address,MemoryTransferElementWidth width,std::uint32_t value){
            batch.effects.push_back({batch.effects.size()+1,{NativeRuntimeAddressSpace::linear,std::nullopt,address},
                width,NativeRuntimeByteOrder::big_endian,value});
        };
        add(o.pointer_address,MemoryTransferElementWidth::longword,o.buffer_address);
        add(0x21696,MemoryTransferElementWidth::word,counter);
        add(0x20128,MemoryTransferElementWidth::longword,o.buffer_address);
        for(std::uint32_t i=0;i<0x7d00;i+=4)
            add(o.buffer_address+i,MemoryTransferElementWidth::longword,0);
        const auto cleared=memory.apply(batch);
        if(!cleared.accepted){result.error=cleared.error;return result;}
        const auto sprite_write=[&](std::uint32_t address,MemoryTransferElementWidth width,std::uint32_t value){
            const auto bytes=static_cast<std::uint32_t>(width);
            if((bytes>1&&(address&1U))||address>0x1000000U-bytes)
                throw std::runtime_error("Deuteros sprite write is outside aligned native memory");
            for(std::uint32_t i=0;i<bytes;++i)
                sprite_bytes[address+i]=static_cast<std::uint8_t>(value>>((bytes-1-i)*8U));
        };
        const auto count=read(0x21248,2);
        std::uint8_t active_count=0;
        for(std::uint32_t i=0;i<(count?count:0x10000U);++i){
            const auto record=0x210f8+i*24U;
            if(read(record+6,2)==0)continue;
            active_count=static_cast<std::uint8_t>(active_count+1U);
            const auto selector=read(record,2);
            if(selector==0xff)continue;
            if(selector==0xfe){
                apply_deuteros_amiga_owned_alternate_renderer(read(record+12,4),read,sprite_write);
                continue;
            }
            draw_deuteros_amiga_owned_sprite(record,read,sprite_write);
        }
        if(!sprite_bytes.empty()){
            NativeRuntimeEffectBatch sprite_batch{"deuteros-amiga-frame-sprites-"+frame_id,true,{}};
            sprite_batch.effects.reserve(sprite_bytes.size());
            // The read-through overlay already evaluated stores in instruction
            // order. Publish its final unique bytes as one atomic state delta.
            for(const auto& [address,value]:sprite_bytes)
                sprite_batch.effects.push_back({sprite_batch.effects.size()+1,
                    {NativeRuntimeAddressSpace::linear,std::nullopt,address},MemoryTransferElementWidth::byte,
                    NativeRuntimeByteOrder::big_endian,value});
            const auto drawn=memory.apply(sprite_batch);
            if(!drawn.accepted){result.error=drawn.error;return result;}
        }
        const auto counted=memory.apply({"deuteros-amiga-frame-active-count-"+frame_id,true,{{
            1,{NativeRuntimeAddressSpace::linear,std::nullopt,0x210f2},MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::big_endian,active_count}}});
        if(!counted.accepted){result.error=counted.error;return result;}
        if(!deuteros_amiga_main_stage_palette_){
            result.error="Deuteros frame has no accepted main-stage palette";return result;
        }
        auto staged_frame=decode_deuteros_amiga_main_stage_frame(
            memory,o.buffer_address,counter,*deuteros_amiga_main_stage_palette_,
            deuteros_amiga_main_stage_frame_generation_+1);
        if(!staged_frame){result.error="Deuteros composed frame is incomplete";return result;}
        if(!deuteros_amiga_->advance_main_stage_frame_buffer(o,counter)){
            result.error="Deuteros frame buffer disappeared before commit";return result;
        }
        *native_runtime_memory_=std::move(memory);
        deuteros_amiga_pending_main_stage_frame_=std::move(*staged_frame);
        result.accepted=true;
    }catch(const std::exception&e){result.error=e.what();}
    return result;
}
DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::advance_deuteros_amiga_view_selection(){
    DeuterosAmigaTitleDependencyObservationResult result;
    if(!active_||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()||!native_runtime_memory_){
        result.error="Deuteros view selection requires active owned memory";return result;
    }
    try{
        const auto read=[&](std::uint32_t address,std::uint32_t width){
            std::uint32_t value=0;
            for(std::uint32_t i=0;i<width;++i){
                const auto byte=native_runtime_memory_->read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,address+i});
                if(!byte)throw std::runtime_error("Deuteros view-selection source is not owned");
                value=(value<<8U)|*byte;
            }
            return value;
        };
        const auto counter=static_cast<std::uint16_t>(read(0x21696,2));
        const auto base=read(0x12fec,4);
        auto pending=*deuteros_amiga_->title_stage_session();
        if(!pending.advance_main_stage_view_selection(counter,base)){
            result.error="Deuteros view selection did not match boundary";return result;
        }
        if(!deuteros_amiga_->advance_main_stage_view_selection(counter,base)){
            result.error="Deuteros view selection disappeared before commit";return result;
        }
        result.accepted=true;
    }catch(const std::exception&e){result.error=e.what();}
    return result;
}
DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_outer_input(const DeuterosAmigaObservedOuterInput o){
    DeuterosAmigaTitleDependencyObservationResult result;
    if(!active_||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()||!native_runtime_memory_){
        result.error="Deuteros outer input requires active owned memory";return result;
    }
    try{
        auto pending=*deuteros_amiga_->title_stage_session();
        const auto current=pending.main_stage_loop_graphics_plan();
        if(!current||(current->next_instruction_address!=0x21822&&current->pending_read_instruction!=0x2185e
            &&current->pending_read_instruction!=0x222ac&&current->pending_read_instruction!=0x218be
            &&current->pending_read_instruction!=0x217e4)){
            result.error="Deuteros outer input did not match boundary";return result;
        }
        auto memory=*native_runtime_memory_;
        const auto read=[&](std::uint32_t address,std::uint32_t width){
            if((width>1&&(address&1U))||address>0x1000000U-width)
                throw std::runtime_error("Deuteros outer input source is outside aligned native memory");
            std::uint32_t value=0;
            for(std::uint32_t i=0;i<width;++i){
                const auto byte=memory.read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,address+i});
                if(!byte)throw std::runtime_error("Deuteros outer input source is not owned");
                value=(value<<8U)|*byte;
            }
            return value;
        };
        std::size_t stores=0;
        const auto write=[&](std::uint32_t address,MemoryTransferElementWidth width,std::uint32_t value){
            const auto applied=memory.apply({"deuteros-amiga-outer-input-"+std::to_string(o.trace_sequence)+
                "-"+std::to_string(stores++),true,{{
                1,{NativeRuntimeAddressSpace::linear,std::nullopt,address},width,NativeRuntimeByteOrder::big_endian,value}}});
            if(!applied.accepted)throw std::runtime_error(applied.error);
        };
        DeuterosAmigaOuterInputRoute route;
        if(o.instruction_address==0x217e4){
            const auto source_word=read(0x21704,2);
            const auto execution = execute_deuteros_cia_prefix(
                deuteros_amiga_->main_stage_cia_prefix_code(), o.value,
                static_cast<std::uint16_t>(source_word), current->d0_value);
            write(0xbfe001,MemoryTransferElementWidth::byte,execution.port_value);
            route={0x21926,execution.data_register_zero,0x217f6};
        }else{
            route=execute_deuteros_amiga_owned_outer_input(o.instruction_address,o.value,
                current->d0_value,read,write,deuteros_amiga_->main_stage_outer_input_code());
        }
        if(!pending.observe_main_stage_outer_input(o,route)){
            result.error="Deuteros outer input route rejected";return result;
        }
        if(!deuteros_amiga_->observe_main_stage_outer_input(o,route)){
            result.error="Deuteros outer input disappeared before commit";return result;
        }
        *native_runtime_memory_=std::move(memory);result.accepted=true;
    }catch(const std::exception&e){result.error=e.what();}
    return result;
}
DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_outer_service(const DeuterosAmigaObservedLoopRequestService o){
    DeuterosAmigaTitleDependencyObservationResult result;
    if(!active_||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()||!native_runtime_memory_){
        result.error="Deuteros outer service requires active owned memory";return result;
    }
    try{
        auto pending=*deuteros_amiga_->title_stage_session();
        const auto current=pending.main_stage_loop_graphics_plan();
        if(!current){result.error="Deuteros outer service did not match boundary";return result;}
        auto memory=*native_runtime_memory_;
        std::map<std::uint32_t,std::uint8_t> service_bytes;
        const auto read=[&](std::uint32_t address,std::uint32_t width){
            if((width>1&&(address&1U))||address>0x1000000U-width)
                throw std::runtime_error("Deuteros outer service source is outside aligned native memory");
            std::uint32_t value=0;
            for(std::uint32_t i=0;i<width;++i){
                const auto found=service_bytes.find(address+i);
                const auto byte=found!=service_bytes.end()?std::optional<std::uint8_t>(found->second)
                    :memory.read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,address+i});
                if(!byte)throw std::runtime_error("Deuteros outer service source is not owned");
                value=(value<<8U)|*byte;
            }
            return value;
        };
        const auto write=[&](std::uint32_t address,MemoryTransferElementWidth width,std::uint32_t value){
            const auto count=static_cast<std::uint32_t>(width);
            if((count>1&&(address&1U))||address>0x1000000U-count)
                throw std::runtime_error("Deuteros outer service destination is outside aligned native memory");
            for(std::uint32_t byte=0;byte<count;++byte)
                service_bytes[address+byte]=static_cast<std::uint8_t>(value>>((count-1-byte)*8U));
        };
        if(current->next_call_address==0x12ad2){
            const auto request=current->a1_value;
            const auto destination=read(request+40,4);
            const auto payload=deuteros_amiga_->bootstrap_profile_payload(
                destination,read(request+36,4),read(request+44,4));
            // Complete the native read in private memory before executing its
            // caller continuation. Any rejected return discards all bytes.
            for(std::size_t i=0;i<payload.size();++i)
                write(destination+static_cast<std::uint32_t>(i),MemoryTransferElementWidth::byte,payload[i]);
        }
        if(current->next_call_address==0x12b98||current->next_call_address==0x12c0a){
            const auto request=current->a1_value;
            const auto destination=read(request+40,4);
            const auto payload=deuteros_amiga_->bootstrap_profile_five_payload(
                destination,read(request+36,4),read(request+44,4));
            for(std::size_t i=0;i<payload.size();++i)
                write(destination+static_cast<std::uint32_t>(i),MemoryTransferElementWidth::byte,payload[i]);
        }
        if(current->next_call_address==0x13354){
            const auto request=current->a1_value;
            const auto destination=read(request+40,4);
            const auto payload=deuteros_amiga_->bootstrap_auxiliary_payload(
                destination,read(request+36,4),read(request+44,4));
            for(std::size_t i=0;i<payload.size();++i)
                write(destination+static_cast<std::uint32_t>(i),MemoryTransferElementWidth::byte,payload[i]);
        }
        const auto service_plan=execute_deuteros_amiga_outer_service(*current,o,read,write);
        auto plan=service_plan;
        if(!pending.observe_main_stage_outer_service(o,service_plan)){
            result.error="Deuteros outer service continuation rejected";return result;
        }
        if(plan.next_call_address==0x13358&&plan.local_call_target==0x1fe00){
            const auto decoded=decode_deuteros_amiga_bootstrap_auxiliary(
                deuteros_amiga_->bootstrap_auxiliary_payload(0x1fe00,0x1800,0xb000));
            plan=execute_deuteros_amiga_auxiliary_local_path(plan,decoded,read,write);
            if(!pending.advance_main_stage_auxiliary_local_path(plan)){
                result.error="Deuteros auxiliary local continuation rejected";return result;
            }
        }
        if(!service_bytes.empty()){
            NativeRuntimeEffectBatch batch{"deuteros-amiga-outer-service-"+std::to_string(o.trace_sequence),true,{}};
            batch.effects.reserve(service_bytes.size());
            for(const auto&[address,value]:service_bytes)
                batch.effects.push_back({batch.effects.size()+1,{NativeRuntimeAddressSpace::linear,std::nullopt,address},
                    MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::big_endian,value});
            const auto applied=memory.apply(batch);
            if(!applied.accepted)throw std::runtime_error(applied.error);
        }
        std::optional<DeuterosAmigaBootstrapFrameSnapshot> bootstrap_frame;
        std::optional<DeuterosAmigaTitleProgramEntrySnapshot> program_entry;
        std::optional<DeuterosAmigaNativeAudioPreparation> native_audio;
        if(current->next_call_address==0x200b2&&plan.next_instruction_address==0x2178e){
            native_audio=prepare_deuteros_amiga_native_audio(plan.main_stage_audio_results,
                memory,deuteros_amiga_native_audio_generation_+1,o.trace_sequence);
            if(!native_audio->accepted){result.error=native_audio->error;return result;}
        }
        // Publish only after the observed graphics.library LoadRGB4 call has
        // returned. Reaching its call boundary after decrunch/deinterleave is
        // necessary, but is not evidence that the original accepted it.
        if(current->next_call_address==0x133aa){
            bootstrap_frame=decode_deuteros_amiga_bootstrap_frame(
                memory.checkpoint(),read(0x12ff4,4),
                deuteros_amiga_bootstrap_frame_generation_+1);
            if(!bootstrap_frame){
                result.error="Deuteros bootstrap frame bytes did not match the admitted frame";return result;
            }
        }
        if(current->next_call_address==0x12b0a&&plan.next_instruction_address==0x13000
            &&(plan.d0_value&0xffffU)==5&&plan.next_call_address==0&&plan.next_vector==0){
            constexpr std::size_t entry_size=6;
            std::vector<std::uint8_t> owned(entry_size);
            for(std::size_t i=0;i<owned.size();++i){
                const auto byte=memory.read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,0x13000+i});
                if(!byte){result.error="Deuteros title program-entry JMP is not owned";return result;}
                owned[i]=*byte;
            }
            const auto opcode=static_cast<std::uint16_t>((owned[0]<<8U)|owned[1]);
            const auto target=(static_cast<std::uint32_t>(owned[2])<<24U)
                |(static_cast<std::uint32_t>(owned[3])<<16U)
                |(static_cast<std::uint32_t>(owned[4])<<8U)|owned[5];
            if(opcode!=0x4ef9||target!=0x40426){result.error="Deuteros title program-entry JMP did not match admitted media";return result;}
            program_entry=DeuterosAmigaTitleProgramEntrySnapshot{
                5,0x13000,0x40426,plan.a1_value,memory.checkpoint().checksum,to_hex(sha256(owned))};
        }
        if(!deuteros_amiga_->observe_main_stage_outer_service(o,service_plan)){
            result.error="Deuteros outer service disappeared before commit";return result;
        }
        if(plan.next_call_address==0x133aa
            &&!deuteros_amiga_->advance_main_stage_auxiliary_local_path(plan)){
            result.error="Deuteros auxiliary local continuation disappeared before commit";return result;
        }
        if(bootstrap_frame){
            deuteros_amiga_bootstrap_frame_=std::move(bootstrap_frame);
            ++deuteros_amiga_bootstrap_frame_generation_;
        }
        *native_runtime_memory_=std::move(memory);
        if(program_entry){
            deuteros_amiga_title_program_entry_=std::move(program_entry);
            session_snapshot_=make_runtime_session_snapshot(
                *active_,RuntimeSessionKind::deuteros_amiga_title_program_entry);
        }
        if(native_audio){
            auto mixer=std::make_unique<DeuterosAmigaNativeAudioMixer>();
            static_cast<void>(mixer->install(std::move(native_audio->voices)));
            deuteros_amiga_native_audio_checkpoint_=std::move(native_audio->checkpoint);
            deuteros_amiga_native_audio_mixer_=std::move(mixer);
            ++deuteros_amiga_native_audio_generation_;
        }
        result.accepted=true;
    }catch(const std::exception&e){result.error=e.what();}
    return result;
}
DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::begin_deuteros_amiga_disk_transition(const AmigaDiskKind selected_disk){
    DeuterosAmigaTitleDependencyObservationResult result;
    if(!active_||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()||!native_runtime_memory_){
        result.error="Deuteros disk transition requires active owned memory";return result;
    }
    if(selected_disk!=AmigaDiskKind::dos&&selected_disk!=AmigaDiskKind::deuteros_data){
        result.error="Deuteros disk transition requires an explicitly selected disk";return result;
    }
    try{
        auto pending=*deuteros_amiga_->title_stage_session();
        const auto current=pending.main_stage_loop_graphics_plan();
        if(!current||current->next_instruction_address!=0x219f8||deuteros_amiga_disk_transition_){
            result.error="Deuteros disk transition did not match boundary";return result;
        }
        auto memory=*native_runtime_memory_;
        std::map<std::uint32_t,std::uint8_t> writes;
        const auto read=[&](const std::uint32_t address,const std::uint32_t width){
            if((width>1&&(address&1U))||address>0x1000000U-width)
                throw std::runtime_error("Deuteros disk transition source is outside aligned native memory");
            std::uint32_t value=0;
            for(std::uint32_t i=0;i<width;++i){
                const auto found=writes.find(address+i);
                const auto byte=found!=writes.end()?std::optional<std::uint8_t>(found->second)
                    :memory.read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,address+i});
                if(!byte)throw std::runtime_error("Deuteros disk transition source is not owned");
                value=(value<<8U)|*byte;
            }
            return value;
        };
        const auto write=[&](const std::uint32_t address,const MemoryTransferElementWidth width,
            const std::uint32_t value){
            const auto count=static_cast<std::uint32_t>(width);
            if((count>1&&(address&1U))||address>0x1000000U-count)
                throw std::runtime_error("Deuteros disk transition destination is outside aligned native memory");
            for(std::uint32_t i=0;i<count;++i)
                writes[address+i]=static_cast<std::uint8_t>(value>>((count-1-i)*8U));
        };
        const auto boot=deuteros_amiga_->disk_transition_boot_block(selected_disk);
        const auto media_read=[&](const std::uint32_t offset,const std::uint32_t width){
            if(width!=1||offset>=boot.size())throw std::runtime_error("Deuteros disk transition media read is outside boot block");
            return static_cast<std::uint32_t>(boot[offset]);
        };
        const auto plan=begin_deuteros_amiga_owned_disk_transition(boot.size(),read,write,media_read);
        if(!pending.advance_main_stage_disk_transition(plan)){
            result.error="Deuteros disk transition continuation rejected";return result;
        }
        NativeRuntimeEffectBatch batch{"deuteros-amiga-disk-transition",true,{}};
        batch.effects.reserve(writes.size());
        for(const auto&[address,value]:writes)
            batch.effects.push_back({batch.effects.size()+1,{NativeRuntimeAddressSpace::linear,std::nullopt,address},
                MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::big_endian,value});
        const auto applied=memory.apply(batch);
        if(!applied.accepted)throw std::runtime_error(applied.error);
        if(!deuteros_amiga_->advance_main_stage_disk_transition(plan)){
            result.error="Deuteros disk transition disappeared before commit";return result;
        }
        *native_runtime_memory_=std::move(memory);
        if(plan.state==DeuterosAmigaOwnedDiskTransitionState::awaiting_palette_return)
            deuteros_amiga_disk_transition_=plan;
        result.accepted=true;
    }catch(const std::exception&e){result.error=e.what();}
    return result;
}
DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_disk_transition_palette_return(
    const DeuterosAmigaObservedDiskTransitionPaletteReturn o){
    DeuterosAmigaTitleDependencyObservationResult result;
    if(!active_||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()
        ||!native_runtime_memory_||!deuteros_amiga_disk_transition_){
        result.error="Deuteros disk-message palette return requires an active transition";return result;
    }
    try{
        auto pending=*deuteros_amiga_->title_stage_session();auto memory=*native_runtime_memory_;
        std::map<std::uint32_t,std::uint8_t> writes;
        const auto read=[&](const std::uint32_t address,const std::uint32_t width){
            if((width>1&&(address&1U))||address>0x1000000U-width)throw std::runtime_error("Deuteros disk-message source is invalid");
            std::uint32_t value=0;
            for(std::uint32_t i=0;i<width;++i){
                const auto found=writes.find(address+i);
                const auto byte=found!=writes.end()?std::optional<std::uint8_t>(found->second):memory.read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,address+i});
                if(!byte)throw std::runtime_error("Deuteros disk-message source is not owned");
                value=(value<<8U)|*byte;
            }return value;
        };
        const auto write=[&](const std::uint32_t address,const MemoryTransferElementWidth width,const std::uint32_t value){
            const auto count=static_cast<std::uint32_t>(width);
            if((count>1&&(address&1U))||address>0x1000000U-count)throw std::runtime_error("Deuteros disk-message destination is invalid");
            for(std::uint32_t i=0;i<count;++i)writes[address+i]=static_cast<std::uint8_t>(value>>((count-1-i)*8U));
        };
        const auto plan=resume_deuteros_amiga_owned_disk_transition_palette(*deuteros_amiga_disk_transition_,o,read,write);
        if(!pending.advance_main_stage_disk_transition(plan)){result.error="Deuteros disk-message continuation rejected";return result;}
        NativeRuntimeEffectBatch batch{"deuteros-amiga-disk-message",true,{}};batch.effects.reserve(writes.size());
        for(const auto&[address,value]:writes)batch.effects.push_back({batch.effects.size()+1,{NativeRuntimeAddressSpace::linear,std::nullopt,address},MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::big_endian,value});
        const auto applied=memory.apply(batch);if(!applied.accepted)throw std::runtime_error(applied.error);
        if(!deuteros_amiga_->advance_main_stage_disk_transition(plan)){result.error="Deuteros disk-message continuation disappeared before commit";return result;}
        *native_runtime_memory_=std::move(memory);deuteros_amiga_disk_transition_=plan;result.accepted=true;
    }catch(const std::exception&e){result.error=e.what();}return result;
}
DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_disk_transition_input(
    const DeuterosAmigaObservedDiskTransitionInput o){
    DeuterosAmigaTitleDependencyObservationResult result;
    if(!active_||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()||!deuteros_amiga_disk_transition_){
        result.error="Deuteros disk-message input requires an active transition";return result;
    }
    try{
        auto pending=*deuteros_amiga_->title_stage_session();
        const auto plan=resume_deuteros_amiga_owned_disk_transition_input(*deuteros_amiga_disk_transition_,o);
        if(!pending.advance_main_stage_disk_transition(plan)){result.error="Deuteros disk-message input continuation rejected";return result;}
        if(!deuteros_amiga_->advance_main_stage_disk_transition(plan)){result.error="Deuteros disk-message input disappeared before commit";return result;}
        deuteros_amiga_disk_transition_=plan;
        if(plan.state==DeuterosAmigaOwnedDiskTransitionState::retry_disk_check)deuteros_amiga_disk_transition_.reset();
        result.accepted=true;
    }catch(const std::exception&e){result.error=e.what();}return result;
}
DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_outer_counter(const DeuterosAmigaObservedOuterCounter o){
    DeuterosAmigaTitleDependencyObservationResult result;
    if(!active_||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()||!native_runtime_memory_){
        result.error="Deuteros outer counter requires active owned memory";return result;
    }
    try{
        auto pending=*deuteros_amiga_->title_stage_session();
        const auto plan=pending.observe_main_stage_outer_counter(o);
        if(!plan){result.error="Deuteros outer counter did not match boundary";return result;}
        auto memory=*native_runtime_memory_;
        NativeRuntimeEffectBatch batch{"deuteros-amiga-outer-counter-"+std::to_string(o.trace_sequence),true,{{
            1,{NativeRuntimeAddressSpace::linear,std::nullopt,0x2079e},MemoryTransferElementWidth::longword,
            NativeRuntimeByteOrder::big_endian,o.value}}};
        if(plan->next_call_address==0x218f8)
            batch.effects.push_back({2,{NativeRuntimeAddressSpace::linear,std::nullopt,0x12fe4},
                MemoryTransferElementWidth::longword,NativeRuntimeByteOrder::big_endian,plan->d0_value});
        const auto applied=memory.apply(batch);
        if(!applied.accepted){result.error=applied.error;return result;}
        if(!deuteros_amiga_->observe_main_stage_outer_counter(o)){
            result.error="Deuteros outer counter disappeared before commit";return result;
        }
        *native_runtime_memory_=std::move(memory);result.accepted=true;
    }catch(const std::exception&e){result.error=e.what();}
    return result;
}
DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::advance_deuteros_amiga_fade_buffers(){
    DeuterosAmigaTitleDependencyObservationResult result;
    if(!active_||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()||!native_runtime_memory_){
        result.error="Deuteros fade buffers require active owned memory";return result;
    }
    try{
        auto pending=*deuteros_amiga_->title_stage_session();
        const auto current=pending.main_stage_loop_graphics_plan();
        if(!current||current->next_call_address!=0x2231e){
            result.error="Deuteros fade buffers did not match boundary";return result;
        }
        // Both clears and their return are one private transaction. The
        // second call sees the first call's writes even if buffers alias.
        auto memory=*native_runtime_memory_;
        std::map<std::uint32_t,std::uint8_t> overlay;
        NativeRuntimeEffectBatch batch{"deuteros-amiga-fade-buffers-"+
            std::to_string(memory.diagnostics().applied_batch_count),true,{}};
        const auto read=[&](std::uint32_t address,std::uint32_t width){
            if((width>1&&(address&1U))||address>0x1000000U-width)
                throw std::runtime_error("Deuteros fade buffer source is outside aligned native memory");
            std::uint32_t value=0;
            for(std::uint32_t i=0;i<width;++i){
                const auto found=overlay.find(address+i);
                const auto byte=found!=overlay.end()?std::optional<std::uint8_t>(found->second)
                    :memory.read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,address+i});
                if(!byte)throw std::runtime_error("Deuteros fade buffer source is not owned");
                value=(value<<8U)|*byte;
            }
            return value;
        };
        const auto write=[&](std::uint32_t address,MemoryTransferElementWidth width,std::uint32_t value){
            const auto bytes=static_cast<std::uint32_t>(width);
            for(std::uint32_t i=0;i<bytes;++i)
                overlay[address+i]=static_cast<std::uint8_t>(value>>((bytes-1-i)*8U));
        };
        static_cast<void>(clear_deuteros_amiga_owned_frame(read,write));
        const auto final_a0=clear_deuteros_amiga_owned_frame(read,write);
        const auto cleanup_d0=execute_deuteros_amiga_owned_cleanup(read,write);
        if(!pending.advance_main_stage_fade_buffers(final_a0,cleanup_d0)){
            result.error="Deuteros fade buffer continuation rejected";return result;
        }
        // Admission represents final state, not a bus trace. Counters and
        // aliased buffers may have been written repeatedly during execution.
        batch.effects.reserve(overlay.size());
        for(const auto&[address,value]:overlay)
            batch.effects.push_back({batch.effects.size()+1,{NativeRuntimeAddressSpace::linear,std::nullopt,address},
                MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::big_endian,value});
        const auto applied=memory.apply(batch);
        if(!applied.accepted){result.error=applied.error;return result;}
        if(!deuteros_amiga_->advance_main_stage_fade_buffers(final_a0,cleanup_d0)){
            result.error="Deuteros fade buffers disappeared before commit";return result;
        }
        *native_runtime_memory_=std::move(memory);result.accepted=true;
    }catch(const std::exception&e){result.error=e.what();}
    return result;
}
DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::advance_deuteros_amiga_command_palette(){
    DeuterosAmigaTitleDependencyObservationResult result;
    if(!active_||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()||!native_runtime_memory_){
        result.error="Deuteros command palette requires active owned memory";return result;
    }
    try{
        auto pending=*deuteros_amiga_->title_stage_session();
        const auto current=pending.main_stage_loop_graphics_plan();
        if(!current||!current->command_stop||current->next_instruction_address!=0x214ee){
            result.error="Deuteros command palette did not match boundary";return result;
        }
        const auto read_long=[&](std::uint32_t address){
            std::uint32_t value=0;
            for(std::uint32_t i=0;i<4;++i){
                const auto byte=native_runtime_memory_->read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,address+i});
                if(!byte)throw std::runtime_error("Deuteros command palette source is not owned");
                value=(value<<8U)|*byte;
            }
            return value;
        };
        const auto index=current->command_stop->d0&0xffffU;
        const auto displacement=(index<<5U)&0xffffU;
        const auto palette=read_long(0x21266)+(displacement<0x8000U?displacement:displacement-0x10000U);
        const auto library=read_long(0x12fec);
        if(!pending.advance_main_stage_command_palette(palette,library)){
            result.error="Deuteros command palette prefix rejected";return result;
        }
        auto memory=*native_runtime_memory_;
        const auto applied=memory.apply({"deuteros-amiga-command-palette-"+
            std::to_string(memory.diagnostics().applied_batch_count),true,{{
            1,{NativeRuntimeAddressSpace::linear,std::nullopt,0x210f6},MemoryTransferElementWidth::word,
            NativeRuntimeByteOrder::big_endian,index}}});
        if(!applied.accepted){result.error=applied.error;return result;}
        if(!deuteros_amiga_->advance_main_stage_command_palette(palette,library)){
            result.error="Deuteros command palette disappeared before commit";return result;
        }
        *native_runtime_memory_=std::move(memory);result.accepted=true;
    }catch(const std::exception&e){result.error=e.what();}
    return result;
}
DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_command_palette_return(const DeuterosAmigaObservedMainStageExecReturn o){
    DeuterosAmigaTitleDependencyObservationResult result;
    if(!active_||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()||!native_runtime_memory_){
        result.error="Deuteros command palette return requires active owned memory";return result;
    }
    try{
        auto pending=*deuteros_amiga_->title_stage_session();
        const auto current=pending.main_stage_loop_graphics_plan();
        std::uint32_t library=0;
        if(current&&(current->next_call_address==0x21514||current->next_call_address==0x222fc)){
            for(std::uint32_t i=0;i<4;++i){
                const auto byte=native_runtime_memory_->read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,0x12fec+i});
                if(!byte)throw std::runtime_error("Deuteros command palette library is not owned");
                library=(library<<8U)|*byte;
            }
        }
        auto memory=*native_runtime_memory_;
        std::optional<std::array<std::uint16_t,16>> accepted_palette;
        const bool second_command_palette=current&&current->next_call_address==0x2152a;
        const bool second_fade_palette=current&&current->next_call_address==0x22312;
        if(second_command_palette||second_fade_palette){
            const auto source=second_fade_palette?0x12eccU:current->command_palette_address;
            std::array<std::uint16_t,16> palette{};
            for(std::uint32_t color=0;color<palette.size();++color){
                const auto high=memory.read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,source+color*2U});
                const auto low=memory.read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,source+color*2U+1U});
                if(!high||!low)throw std::runtime_error("Deuteros accepted palette source is not owned");
                palette[color]=static_cast<std::uint16_t>((std::uint16_t(*high)<<8U)|*low);
                if((palette[color]&0xf000U)!=0)throw std::runtime_error("Deuteros accepted palette source is not RGB4");
            }
            accepted_palette=palette;
        }
        std::optional<std::uint16_t> fade_remaining;
        if(current&&current->outer_fade_return!=0&&current->next_call_address==0x22312){
            const auto high=memory.read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,0x2229a});
            const auto low=memory.read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,0x2229b});
            if(!high||!low)throw std::runtime_error("Deuteros fade counter is not owned");
            fade_remaining=static_cast<std::uint16_t>(((static_cast<std::uint32_t>(*high)<<8U)|*low)-8U);
            const auto applied=memory.apply({"deuteros-amiga-fade-counter-"+std::to_string(o.trace_sequence),true,{{
                1,{NativeRuntimeAddressSpace::linear,std::nullopt,0x2229a},MemoryTransferElementWidth::word,
                NativeRuntimeByteOrder::big_endian,*fade_remaining}}});
            if(!applied.accepted)throw std::runtime_error(applied.error);
        }
        if(!pending.observe_main_stage_command_palette_return(o,library,fade_remaining)){
            result.error="Deuteros command palette return did not match boundary";return result;
        }
        if(!deuteros_amiga_->observe_main_stage_command_palette_return(o,library,fade_remaining)){
            result.error="Deuteros command palette return disappeared before commit";return result;
        }
        *native_runtime_memory_=std::move(memory);
        if(accepted_palette){
            deuteros_amiga_main_stage_palette_=*accepted_palette;
            if(deuteros_amiga_pending_main_stage_frame_){
                auto recolored=recolor_deuteros_amiga_main_stage_frame(
                    *deuteros_amiga_pending_main_stage_frame_,*accepted_palette,
                    deuteros_amiga_pending_main_stage_frame_->generation);
                if(!recolored)throw std::runtime_error("Deuteros pending frame palette update failed");
                deuteros_amiga_pending_main_stage_frame_=std::move(*recolored);
            }
            if(deuteros_amiga_main_stage_frame_){
                auto recolored=recolor_deuteros_amiga_main_stage_frame(
                    *deuteros_amiga_main_stage_frame_,*accepted_palette,
                    deuteros_amiga_main_stage_frame_generation_+1);
                if(!recolored)throw std::runtime_error("Deuteros published frame palette update failed");
                deuteros_amiga_main_stage_frame_=
                    std::make_shared<const DeuterosAmigaMainStageFrameSnapshot>(std::move(*recolored));
                ++deuteros_amiga_main_stage_frame_generation_;
            }
        }
        result.accepted=true;
    }catch(const std::exception&e){result.error=e.what();}
    return result;
}
DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_view_wait(const DeuterosAmigaObservedViewWait o){
    DeuterosAmigaTitleDependencyObservationResult result;
    if(!active_||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()||!native_runtime_memory_){
        result.error="Deuteros view wait requires active owned memory";return result;
    }
    try{
        auto pending=*deuteros_amiga_->title_stage_session();
        if(!pending.observe_main_stage_view_wait(o)){
            result.error="Deuteros view wait did not match boundary";return result;
        }
        if(!deuteros_amiga_->observe_main_stage_view_wait(o)){
            result.error="Deuteros view wait disappeared before commit";return result;
        }
        if((o.value&0x20U)!=0&&deuteros_amiga_pending_main_stage_frame_){
            deuteros_amiga_main_stage_frame_=
                std::make_shared<const DeuterosAmigaMainStageFrameSnapshot>(
                    std::move(*deuteros_amiga_pending_main_stage_frame_));
            deuteros_amiga_pending_main_stage_frame_.reset();
            ++deuteros_amiga_main_stage_frame_generation_;
        }
        result.accepted=true;
    }catch(const std::exception&e){result.error=e.what();}
    return result;
}

DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::execute_deuteros_amiga_main_stage_load_rgb4(){
    DeuterosAmigaTitleDependencyObservationResult result;
    if(!active_||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()
        ||!native_runtime_memory_){
        result.error="Deuteros native LoadRGB4 requires active title memory";return result;
    }
    try{
        auto pending=*deuteros_amiga_->title_stage_session();
        const auto current=pending.main_stage_loop_graphics_plan();
        if(!current||current->next_call_address!=0x2132a||current->next_vector!=-0xc0
            ||current->a0_value!=0x12f12||(current->d0_value&0xffffU)!=16U
            ||current->a1_value==0){
            result.error="Deuteros LoadRGB4 call does not match the owned 16-color ABI";return result;
        }
        auto memory=*native_runtime_memory_;
        std::array<std::uint16_t,16> palette{};
        for(std::uint32_t color=0;color<palette.size();++color){
            const auto high=memory.read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,
                current->a1_value+color*2U});
            const auto low=memory.read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,
                current->a1_value+color*2U+1U});
            if(!high||!low){result.error="Deuteros LoadRGB4 table is not owned";return result;}
            palette[color]=static_cast<std::uint16_t>((std::uint16_t(*high)<<8U)|*low);
            if((palette[color]&0xf000U)!=0){
                result.error="Deuteros LoadRGB4 table contains a non-RGB4 word";return result;
            }
        }
        const auto plan=pending.execute_native_main_stage_load_rgb4();
        if(!plan){result.error="Deuteros LoadRGB4 service is detached from its call boundary";return result;}
        NativeRuntimeEffectBatch batch{"deuteros-amiga-load-rgb4-continuation-"+
            std::to_string(memory.diagnostics().applied_batch_count+1),true,{}};
        for(std::size_t i=0;i<plan->write_count;++i)
            batch.effects.push_back({i+1,{NativeRuntimeAddressSpace::linear,std::nullopt,
                plan->write_addresses[i]},plan->write_widths[i],NativeRuntimeByteOrder::big_endian,
                plan->write_values[i]});
        const auto applied=memory.apply(batch);
        if(!applied.accepted){result.error=applied.error;return result;}
        std::optional<DeuterosAmigaMainStageFrameSnapshot> recolored_pending;
        std::optional<DeuterosAmigaMainStageFrameSnapshot> recolored_displayed;
        if(deuteros_amiga_pending_main_stage_frame_){
            recolored_pending=recolor_deuteros_amiga_main_stage_frame(
                *deuteros_amiga_pending_main_stage_frame_,palette,
                deuteros_amiga_pending_main_stage_frame_->generation);
            if(!recolored_pending){result.error="Deuteros LoadRGB4 pending-frame recolor failed";return result;}
        }
        if(deuteros_amiga_main_stage_frame_){
            recolored_displayed=recolor_deuteros_amiga_main_stage_frame(
                *deuteros_amiga_main_stage_frame_,palette,
                deuteros_amiga_main_stage_frame_->generation);
            if(!recolored_displayed){result.error="Deuteros LoadRGB4 displayed-frame recolor failed";return result;}
        }
        if(!deuteros_amiga_->execute_native_main_stage_load_rgb4()){
            result.error="Deuteros LoadRGB4 session disappeared before commit";return result;
        }
        *native_runtime_memory_=std::move(memory);
        deuteros_amiga_main_stage_palette_=palette;
        if(recolored_pending)deuteros_amiga_pending_main_stage_frame_=std::move(*recolored_pending);
        if(recolored_displayed)deuteros_amiga_main_stage_frame_=
            std::make_shared<const DeuterosAmigaMainStageFrameSnapshot>(std::move(*recolored_displayed));
        result.accepted=true;
    }catch(const std::exception&e){result.error=e.what();}
    return result;
}

DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_main_stage_loop_prepare_return(
    const DeuterosAmigaObservedLocalCallReturn o){
    DeuterosAmigaTitleDependencyObservationResult r;
    if(!active_||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()){
        r.error="Deuteros main-stage loop prepare return requires active title session";return r;}
    try{
        auto pending=*deuteros_amiga_->title_stage_session();
        if(!pending.observe_main_stage_loop_prepare_return(o)){
            r.error="Deuteros main-stage loop prepare return did not match boundary";return r;}
        if(!deuteros_amiga_->observe_main_stage_loop_prepare_return(o)){
            r.error="Deuteros main-stage loop prepare return disappeared before commit";return r;}
        r.accepted=true;
    }catch(const std::exception&e){r.error=e.what();}
    return r;
}
DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_main_stage_loop_scheduler_return(
    const DeuterosAmigaObservedLocalCallReturn o){
    DeuterosAmigaTitleDependencyObservationResult r;
    if(!active_||!deuteros_amiga_||!deuteros_amiga_->title_stage_session()){
        r.error="Deuteros main-stage loop scheduler return requires active title session";return r;}
    try{
        auto pending=*deuteros_amiga_->title_stage_session();
        if(!pending.observe_main_stage_loop_scheduler_return(o)){
            r.error="Deuteros main-stage loop scheduler return did not match boundary";return r;}
        if(!deuteros_amiga_->observe_main_stage_loop_scheduler_return(o)){
            r.error="Deuteros main-stage loop scheduler return disappeared before commit";return r;}
        r.accepted=true;
    }catch(const std::exception&e){r.error=e.what();}
    return r;
}
DeuterosAmigaTitleDependencyObservationResult
ReleaseRuntimeCoordinator::observe_deuteros_amiga_title_custom_chip_write(
    const DeuterosAmigaObservedCustomChipWrite observation) {
    DeuterosAmigaTitleDependencyObservationResult result;
    if (!session_snapshot_ || session_snapshot_->kind != RuntimeSessionKind::deuteros_amiga_title_stage
        || !deuteros_amiga_ || !deuteros_amiga_->title_stage_session()
        || !deuteros_amiga_->title_stage_session()->custom_chip_boundary()) {
        result.error="Deuteros title observation requires the active custom-chip boundary";
        return result;
    }
    if(deuteros_amiga_vblank_pending_service_generation_==active_runtime_generation_){
        result.error="Deuteros scheduler is stopped before pending VBL audio service $20860";
        return result;
    }
    const auto before=deuteros_amiga_->title_stage_session()->custom_chip_boundary()->observed_write_count();
    try {
        static_cast<void>(deuteros_amiga_->observe_title_custom_chip_write(observation));
        const auto* after=deuteros_amiga_->title_stage_session()->custom_chip_boundary();
        if (!after || after->observed_write_count()!=before+1) { result.error="Deuteros custom-chip observation did not advance"; return result; }
        result.accepted=true;
    } catch(const std::exception& e) { result.error=std::string("Deuteros title observation rejected: ")+e.what(); }
    return result;
}

DeuterosAmigaTitleDisplayTraceAdmission
ReleaseRuntimeCoordinator::admit_active_deuteros_amiga_title_display_trace(
    const ReferenceTrace& trace) {
    DeuterosAmigaTitleDisplayTraceAdmission rejected;
    if (!active_ || !session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::deuteros_amiga_title_stage
        || active_->release.game != Game::deuteros
        || active_->release.platform != Platform::amiga
        || active_->release.language != "en"
        || active_->release.sha256 != trace.source_release.sha256) {
        rejected.error = "Active session has not reached the exact Deuteros Amiga title stage";
        return rejected;
    }
    auto admission = admit_deuteros_amiga_title_display_trace(trace);
    if (!admission.session) return admission;
    // Publish only after every external file has been consumed and rehashed.
    // The stored session has no paths or borrows into the external capture.
    deuteros_amiga_title_display_trace_ = *admission.session;
    session_snapshot_ = make_runtime_session_snapshot(*active_,
        RuntimeSessionKind::deuteros_amiga_title_display_trace_boundary);
    return admission;
}

std::optional<DeuterosAmigaTitleDisplayTraceCheckpoint>
ReleaseRuntimeCoordinator::deuteros_amiga_title_display_trace_checkpoint() const {
    if (!session_snapshot_
        || session_snapshot_->kind
            != RuntimeSessionKind::deuteros_amiga_title_display_trace_boundary
        || !deuteros_amiga_title_display_trace_) return std::nullopt;
    return deuteros_amiga_title_display_trace_->checkpoint();
}

std::optional<DeuterosAmigaTitlePlanarPatchSnapshot>
ReleaseRuntimeCoordinator::deuteros_amiga_title_planar_patch() const {
    if (!session_snapshot_
        || session_snapshot_->kind
            != RuntimeSessionKind::deuteros_amiga_title_display_trace_boundary
        || !deuteros_amiga_title_display_trace_ || !deuteros_amiga_
        || !deuteros_amiga_->title_stage_session() || !native_runtime_memory_
        || !deuteros_amiga_title_planar_base_
        || deuteros_amiga_title_planar_generation_ == 0) {
        return std::nullopt;
    }
    const auto& trace = deuteros_amiga_title_display_trace_->checkpoint();
    if (trace.display_layout_count != 1 || trace.bitplane_layout_count != 1
        || trace.palette_checkpoint_count != 1 || trace.frame_checkpoint_count != 1) {
        return std::nullopt;
    }
    const auto palette20 =
        deuteros_amiga_->title_stage_session()->graphics_setup_palette_evidence();
    std::array<RgbColor, 16> palette{};
    std::copy_n(palette20.begin(), palette.size(), palette.begin());
    return decode_deuteros_amiga_title_planar_patch(
        native_runtime_memory_->checkpoint(), *deuteros_amiga_title_planar_base_,
        deuteros_amiga_title_planar_generation_, palette);
}

std::optional<DeuterosAmigaTitlePlanarSurfaceSnapshot>
ReleaseRuntimeCoordinator::deuteros_amiga_title_planar_surface() const {
    if (!session_snapshot_
        || session_snapshot_->kind
            != RuntimeSessionKind::deuteros_amiga_title_display_trace_boundary
        || !deuteros_amiga_title_display_trace_ || !deuteros_amiga_
        || !deuteros_amiga_->title_stage_session() || !native_runtime_memory_
        || !deuteros_amiga_title_planar_surface_) {
        return std::nullopt;
    }
    const auto& trace = deuteros_amiga_title_display_trace_->checkpoint();
    if (trace.display_layout_count != 1 || trace.bitplane_layout_count != 1
        || trace.palette_checkpoint_count != 1 || trace.frame_checkpoint_count != 1) {
        return std::nullopt;
    }
    const auto palette20 =
        deuteros_amiga_->title_stage_session()->graphics_setup_palette_evidence();
    std::array<RgbColor, 16> palette{};
    std::copy_n(palette20.begin(), palette.size(), palette.begin());
    return deuteros_amiga_title_planar_surface_->snapshot(
        palette, native_runtime_memory_->checkpoint().checksum);
}

std::optional<DeuterosAtariBootstrapCheckpoint>
ReleaseRuntimeCoordinator::deuteros_atari_bootstrap_checkpoint() const {
    if (!session_snapshot_ || session_snapshot_->kind != RuntimeSessionKind::deuteros_atari_bootstrap
        || !deuteros_atari_) return std::nullopt;
    return deuteros_atari_->checkpoint();
}

std::optional<DeuterosAtariBootstrapPresentationSnapshot>
ReleaseRuntimeCoordinator::deuteros_atari_bootstrap_presentation() const {
    if (!session_snapshot_ || session_snapshot_->kind != RuntimeSessionKind::deuteros_atari_bootstrap
        || !deuteros_atari_) return std::nullopt;
    const auto& boot = deuteros_atari_->boot();
    return DeuterosAtariBootstrapPresentationSnapshot{
        deuteros_atari_->checkpoint(),
        boot.first_stage_offset,
        boot.first_stage_length,
        deuteros_atari_->first_stage_copy_execution(),
        deuteros_atari_->entry_execution(),
    };
}

std::optional<MillenniumAmigaBootstrapPresentationSnapshot>
ReleaseRuntimeCoordinator::millennium_amiga_bootstrap_presentation() const {
    if (!session_snapshot_ || session_snapshot_->kind != RuntimeSessionKind::millennium_amiga_bootstrap
        || !millennium_amiga_) return std::nullopt;
    return MillenniumAmigaBootstrapPresentationSnapshot{
        millennium_amiga_->plan(),
        millennium_amiga_->opaque_invocation_boundary(),
        millennium_amiga_->first_stage_entry_boundary(),
    };
}

MillenniumAmigaBootstrapRelocatorObservationResult
ReleaseRuntimeCoordinator::observe_millennium_amiga_bootstrap_relocator_overread(
    const MillenniumAmigaBootstrapRelocatorObservation observation){
    MillenniumAmigaBootstrapRelocatorObservationResult result;
    if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_amiga_bootstrap||!millennium_amiga_relocator_||!native_runtime_memory_||millennium_amiga_relocator_overread_sequence_||observation.sequence==0){result.error="Relocator over-read requires the active direct Defjam bootstrap";return result;}
    try{auto next_session=*millennium_amiga_relocator_;next_session.observe_overread_byte(observation.instruction_address,observation.source_or_target_address,observation.value);const auto& effect=next_session.copy_effects().back();NativeRuntimeEffectBatch batch{"millennium-amiga-bootstrap-relocator-"+std::to_string(millennium_amiga_relocator_generation_)+"-overread",true,{{1,{NativeRuntimeAddressSpace::linear,std::nullopt,effect.destination_address},MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::big_endian,effect.value}}};auto next_memory=*native_runtime_memory_;const auto applied=next_memory.apply(batch);if(!applied.accepted){result.error="Runtime-memory application rejected: "+applied.error;return result;}*millennium_amiga_relocator_=std::move(next_session);*native_runtime_memory_=std::move(next_memory);millennium_amiga_relocator_overread_sequence_=observation.sequence;result.accepted=true;}catch(const std::exception&e){result.error=std::string("Relocator over-read rejected: ")+e.what();}return result;
}

MillenniumAmigaBootstrapRelocatorObservationResult
ReleaseRuntimeCoordinator::observe_millennium_amiga_bootstrap_relocator_terminal_jump(
    const MillenniumAmigaBootstrapRelocatorObservation observation){
    MillenniumAmigaBootstrapRelocatorObservationResult result;
    if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_amiga_bootstrap||!millennium_amiga_relocator_||!millennium_amiga_relocator_overread_sequence_||millennium_amiga_relocator_terminal_sequence_||observation.sequence<=*millennium_amiga_relocator_overread_sequence_){result.error="Relocator jump requires the later active over-read generation";return result;}try{auto next=*millennium_amiga_relocator_;next.observe_terminal_jump(observation.instruction_address,observation.source_or_target_address);*millennium_amiga_relocator_=std::move(next);millennium_amiga_relocator_terminal_sequence_=observation.sequence;result.accepted=true;}catch(const std::exception&e){result.error=std::string("Relocator jump rejected: ")+e.what();}return result;
}

MillenniumAmigaBootstrapRelocatorObservationResult
ReleaseRuntimeCoordinator::observe_millennium_amiga_bootstrap_setup_call_return(
    const MillenniumAmigaBootstrapRelocatorObservation observation){
    MillenniumAmigaBootstrapRelocatorObservationResult result;
    if(!millennium_amiga_relocator_||!millennium_amiga_relocator_terminal_sequence_||millennium_amiga_setup_return_sequence_||observation.sequence<=*millennium_amiga_relocator_terminal_sequence_){result.error="Setup return requires the transferred direct Defjam bootstrap";return result;}
    try{auto next=*millennium_amiga_relocator_;next.observe_setup_call_return(observation.instruction_address,observation.source_or_target_address);*millennium_amiga_relocator_=std::move(next);millennium_amiga_setup_return_sequence_=observation.sequence;result.accepted=true;}catch(const std::exception&e){result.error=std::string("Setup return rejected: ")+e.what();}return result;
}

MillenniumAmigaBootstrapRelocatorObservationResult
ReleaseRuntimeCoordinator::observe_millennium_amiga_bootstrap_first_read_return(
    const MillenniumAmigaBootstrapRelocatorObservation observation){
    MillenniumAmigaBootstrapRelocatorObservationResult result;
    if(!millennium_amiga_relocator_||!native_runtime_memory_||!millennium_amiga_setup_return_sequence_||millennium_amiga_first_read_return_sequence_||observation.sequence<=*millennium_amiga_setup_return_sequence_){result.error="First-read return requires the later direct Defjam setup generation";return result;}
    try{
        auto next=*millennium_amiga_relocator_;
        next.observe_first_read_return(observation.instruction_address,
            observation.source_or_target_address,observation.value);
        NativeRuntimeEffectBatch batch{"millennium-amiga-first-stage-"+
            std::to_string(millennium_amiga_relocator_generation_),true,{}};
        const auto bytes=next.first_stage_bytes();
        batch.effects.reserve(bytes.size());
        for(std::size_t i=0;i<bytes.size();++i){
            batch.effects.push_back({i+1,
                {NativeRuntimeAddressSpace::linear,std::nullopt,0x41000+i},
                MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::big_endian,bytes[i]});
        }
        auto memory=*native_runtime_memory_;
        const auto applied=memory.apply(batch);
        if(!applied.accepted){result.error="First-stage materialization rejected: "+applied.error;return result;}
        *millennium_amiga_relocator_=std::move(next);
        *native_runtime_memory_=std::move(memory);
        millennium_amiga_first_read_return_sequence_=observation.sequence;
        result.accepted=true;
    }catch(const std::exception&e){result.error=std::string("First-read return rejected: ")+e.what();}return result;
}

std::optional<MillenniumAmigaBootstrapRelocatorCheckpoint>
ReleaseRuntimeCoordinator::millennium_amiga_bootstrap_relocator_checkpoint()const{
    if(!session_snapshot_
        ||session_snapshot_->kind!=RuntimeSessionKind::millennium_amiga_bootstrap
        ||!millennium_amiga_relocator_) return std::nullopt;
    const auto& session=*millennium_amiga_relocator_;
    return MillenniumAmigaBootstrapRelocatorCheckpoint{
        millennium_amiga_relocator_generation_,session.state(),session.boundary(),
        session.copy_effects().size(),session.custom_chip_effect(),session.final_a3(),
        session.final_a5(),session.final_d1(),
        (session.state()==MillenniumAmigaBootstrapRelocatorState::awaiting_opaque_first_stage
            || session.state()==MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_illegal_exception
            || session.state()==MillenniumAmigaBootstrapRelocatorState::awaiting_second_first_stage_illegal_exception
            || session.state()==MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_trace_exception
            || session.state()==MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_decrypted_instruction
            || session.state()==MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_decrypted_memory_write
            || session.state()==MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_custom_chip_write
            || session.state()==MillenniumAmigaBootstrapRelocatorState::awaiting_first_stage_exec_service)
            ? session.first_stage_bytes().size():0,
        session.first_stage_sha256(),session.first_stage_entry_execution(),
        session.first_stage_illegal_execution(),session.second_illegal_execution(),
        session.first_trace_execution(),session.trace_branch_chain_execution(),session.trace_register_prefix_execution(),
        session.bus_error_prefix_execution(),session.custom_chip_exec_prefix_execution(),session.exec_transition_execution(),session.open_graphics_execution(),session.allocation_consumer_execution(),session.graphics_initialization_execution(),session.view_service_execution(),session.interrupt_control_execution()};
}

std::optional<MillenniumAtariBootstrapPresentationSnapshot>
ReleaseRuntimeCoordinator::millennium_atari_bootstrap_presentation() const {
    if (!session_snapshot_ || session_snapshot_->kind != RuntimeSessionKind::millennium_atari_bootstrap
        || !millennium_atari_ || !millennium_atari_config_consumer_) return std::nullopt;
    return MillenniumAtariBootstrapPresentationSnapshot{
        atari_st_prg_load_diagnostics(millennium_atari_->native_prg_image()),
        millennium_atari_->read_only_gemdos().checkpoint(),
        millennium_atari_config_consumer_->checkpoint(),
        millennium_atari_->bootstrap(), millennium_atari_->bss_entry(),
        millennium_atari_->bss_source(), millennium_atari_->target(),
        millennium_atari_->execution(), millennium_atari_->fopen_boundary(),
        millennium_atari_->fopen_result_gate(), millennium_atari_->fopen_fallthrough(),
        millennium_atari_->fread_frame_prefix(), millennium_atari_->fread_config_transfer(),
        millennium_atari_->root_inventory(), millennium_atari_->config(),
        millennium_atari_->config_entry(), millennium_atari_->fread_config_load_address_boundary(),
        millennium_atari_->fread_mapped_config_prelude(),
        millennium_atari_post_config_entry_
            ? std::optional<MillenniumAtariPostConfigEntryCheckpoint>{
                millennium_atari_post_config_entry_->checkpoint()}
            : std::nullopt,
    };
}

MillenniumAtariConfigConsumerResult
ReleaseRuntimeCoordinator::observe_millennium_atari_post_config_entry_jump(
    const MillenniumAtariPostConfigEntryJumpObservation observation) {
    if (!session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::millennium_atari_bootstrap
        || !millennium_atari_config_consumer_ || !millennium_atari_post_config_entry_
        || !native_runtime_memory_) {
        return {false, "Post-config entry jump requires active Millennium Atari runtime"};
    }
    if (millennium_atari_config_consumer_->checkpoint().state
            != MillenniumAtariConfigConsumerState::game_init_post_config_complete
        || observation.sequence <= millennium_atari_config_consumer_->checkpoint().last_sequence) {
        return {false, "Post-config entry jump requires completed typed GEMDOS caller return"};
    }
    if (millennium_atari_config_consumer_->checkpoint()
            .game_init_post_config_rts_return_address != 0x11e00U) {
        return {false, "Post-config entry jump requires the loader RTS to return to $11e00"};
    }
    auto next = *millennium_atari_post_config_entry_;
    const auto result = next.observe_entry_jump(observation, *native_runtime_memory_);
    if (result.accepted) *millennium_atari_post_config_entry_ = std::move(next);
    return {result.accepted, result.error};
}

MillenniumAtariConfigConsumerResult
ReleaseRuntimeCoordinator::observe_millennium_atari_post_config_status_register(
    const MillenniumAtariStatusRegisterObservation observation) {
    if (!session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::millennium_atari_bootstrap
        || !millennium_atari_config_consumer_ || !millennium_atari_post_config_entry_
        || !native_runtime_memory_) {
        return {false, "Post-config SR observation requires active Millennium Atari runtime"};
    }
    try {
        auto next = *millennium_atari_post_config_entry_;
        auto result = next.observe_status_register(observation, *native_runtime_memory_);
        if (!result.accepted) return {false, result.error};
        auto memory = *native_runtime_memory_;
        const auto batch = next.make_hardware_effect_batch(
            "millennium-atari-post-config-sr-" + std::to_string(observation.generation)
                + "-" + std::to_string(observation.sequence));
        if (!batch.effects.empty()) {
            const auto applied = memory.apply(batch);
            if (!applied.accepted) {
                return {false, "Post-config PSG effect rejected: " + applied.error};
            }
        }
        *millennium_atari_post_config_entry_ = std::move(next);
        *native_runtime_memory_ = std::move(memory);
        return {true, {}};
    } catch (const std::exception& error) {
        return {false, std::string("Post-config SR observation rejected: ") + error.what()};
    }
}

MillenniumAtariConfigConsumerResult
ReleaseRuntimeCoordinator::observe_millennium_atari_post_config_xbios_26_return(
    const MillenniumAtariPostConfigXbiosReturnObservation observation) {
    if (!session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::millennium_atari_bootstrap
        || !millennium_atari_post_config_entry_) {
        return {false, "Post-config XBIOS return requires active Millennium Atari runtime"};
    }
    auto next = *millennium_atari_post_config_entry_;
    const auto result = next.observe_xbios_26_return(observation);
    if (result.accepted) *millennium_atari_post_config_entry_ = std::move(next);
    return {result.accepted, result.error};
}

MillenniumAtariConfigConsumerResult
ReleaseRuntimeCoordinator::observe_millennium_atari_post_config_xbios_result(
    const MillenniumAtariPostConfigXbiosResultObservation observation) {
    if (!session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::millennium_atari_bootstrap
        || !millennium_atari_post_config_entry_ || !native_runtime_memory_) {
        return {false, "Post-config XBIOS result requires active Millennium Atari runtime"};
    }
    try {
        auto next = *millennium_atari_post_config_entry_;
        const auto result = next.observe_xbios_result(observation, *native_runtime_memory_);
        if (!result.accepted) return {false, result.error};
        auto memory = *native_runtime_memory_;
        const auto batch = next.make_xbios_result_effect_batch(
            "millennium-atari-post-config-xbios-" + std::to_string(observation.generation)
                + "-" + std::to_string(observation.sequence));
        if (!batch.effects.empty()) {
            const auto applied = memory.apply(batch);
            if (!applied.accepted) {
                return {false, "Post-config XBIOS result store rejected: " + applied.error};
            }
        }
        *millennium_atari_post_config_entry_ = std::move(next);
        *native_runtime_memory_ = std::move(memory);
        return {true, {}};
    } catch (const std::exception& error) {
        return {false, std::string("Post-config XBIOS result rejected: ") + error.what()};
    }
}

MillenniumAtariConfigConsumerResult
ReleaseRuntimeCoordinator::observe_millennium_atari_post_config_line_a_return(
    const MillenniumAtariPostConfigLineAObservation observation) {
    if (!session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::millennium_atari_bootstrap
        || !millennium_atari_post_config_entry_ || !native_runtime_memory_) {
        return {false, "Post-config Line-A return requires active Millennium Atari runtime"};
    }
    try {
        auto next = *millennium_atari_post_config_entry_;
        const auto result = next.observe_line_a_return(observation, *native_runtime_memory_);
        if (!result.accepted) return {false, result.error};
        auto memory = *native_runtime_memory_;
        const auto batch = next.make_line_a_continuation_effect_batch(
            "millennium-atari-post-config-line-a-" + std::to_string(observation.generation)
                + "-" + std::to_string(observation.sequence));
        if (!batch.effects.empty()) {
            const auto applied = memory.apply(batch);
            if (!applied.accepted) {
                return {false, "Post-config Line-A continuation rejected: " + applied.error};
            }
        }
        *millennium_atari_post_config_entry_ = std::move(next);
        *native_runtime_memory_ = std::move(memory);
        return {true, {}};
    } catch (const std::exception& error) {
        return {false, std::string("Post-config Line-A return rejected: ") + error.what()};
    }
}

MillenniumAtariConfigConsumerResult
ReleaseRuntimeCoordinator::observe_millennium_atari_post_config_local_call(
    MillenniumAtariPostConfigLocalCallObservation observation) {
    if (!session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::millennium_atari_bootstrap
        || !millennium_atari_post_config_entry_ || !native_runtime_memory_) {
        return {false, "Post-config local call requires active Millennium Atari runtime"};
    }
    try {
        auto next = *millennium_atari_post_config_entry_;
        const auto result = next.observe_local_call_2340c(observation, *native_runtime_memory_);
        if (!result.accepted) return {false, result.error};
        auto memory = *native_runtime_memory_;
        const auto batch = next.make_local_call_2340c_effect_batch(
            "millennium-atari-post-config-local-call-" + std::to_string(observation.generation)
                + "-" + std::to_string(observation.sequence));
        const auto applied = memory.apply(batch);
        if (!applied.accepted) {
            return {false, "Post-config local call effects rejected: " + applied.error};
        }
        const auto continuation = next.execute_bytecode_continuation(memory);
        if (!continuation.accepted) {
            return {false, "Post-config bytecode continuation rejected: "
                + continuation.error};
        }
        const auto continuation_batch = next.make_bytecode_continuation_effect_batch(
            "millennium-atari-post-config-bytecode-"
                + std::to_string(observation.generation) + "-"
                + std::to_string(observation.sequence));
        const auto continuation_applied = memory.apply(continuation_batch);
        if (!continuation_applied.accepted) {
            return {false, "Post-config bytecode effects rejected: "
                + continuation_applied.error};
        }
        *millennium_atari_post_config_entry_ = std::move(next);
        *native_runtime_memory_ = std::move(memory);
        return {true, {}};
    } catch (const std::exception& error) {
        return {false, std::string("Post-config local call rejected: ") + error.what()};
    }
}

MillenniumAtariConfigConsumerResult
ReleaseRuntimeCoordinator::observe_millennium_atari_post_config_crawcin_branch(
    const MillenniumAtariPostConfigCrawcinBranchObservation observation) {
    if (!session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::millennium_atari_bootstrap
        || !millennium_atari_post_config_entry_ || !native_runtime_memory_) {
        return {false, "Post-config Crawcin branch requires active Millennium Atari runtime"};
    }
    auto next = *millennium_atari_post_config_entry_;
    const auto result = next.observe_crawcin_flag_branch(observation, *native_runtime_memory_);
    if (result.accepted) *millennium_atari_post_config_entry_ = std::move(next);
    return {result.accepted, result.error};
}

MillenniumAtariConfigConsumerResult
ReleaseRuntimeCoordinator::observe_millennium_atari_post_config_gemdos_fopen(
    const MillenniumAtariPostConfigFopenObservation observation) {
    if (!session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::millennium_atari_bootstrap
        || !millennium_atari_post_config_entry_ || !native_runtime_memory_) {
        return {false, "Post-config GEMDOS Fopen requires active Millennium Atari runtime"};
    }
    auto next = *millennium_atari_post_config_entry_;
    const auto result = next.observe_gemdos_fopen(observation, *native_runtime_memory_);
    if (result.accepted) *millennium_atari_post_config_entry_ = std::move(next);
    return {result.accepted, result.error};
}

MillenniumAtariConfigConsumerResult
ReleaseRuntimeCoordinator::observe_millennium_atari_post_config_gemdos_fopen_return(
    const MillenniumAtariPostConfigFopenReturnObservation observation) {
    if (!session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::millennium_atari_bootstrap
        || !millennium_atari_post_config_entry_ || !native_runtime_memory_) {
        return {false, "Post-config GEMDOS Fopen return requires active Millennium Atari runtime"};
    }
    try {
        auto next = *millennium_atari_post_config_entry_;
        const auto result = next.observe_gemdos_fopen_return(observation, *native_runtime_memory_);
        if (!result.accepted) return {false, result.error};
        auto memory = *native_runtime_memory_;
        auto batch = next.make_gemdos_fopen_result_effect_batch(
            "millennium-atari-post-config-fopen-result-"
                + std::to_string(observation.generation) + "-"
                + std::to_string(observation.sequence));
        const auto applied = memory.apply(batch);
        if (!applied.accepted) return {false, "Post-config Fopen result store rejected: " + applied.error};
        *millennium_atari_post_config_entry_ = std::move(next);
        *native_runtime_memory_ = std::move(memory);
        return {true, {}};
    } catch (const std::exception& error) {
        return {false, std::string("Post-config GEMDOS Fopen return rejected: ") + error.what()};
    }
}

MillenniumAtariConfigConsumerResult
ReleaseRuntimeCoordinator::observe_millennium_atari_post_config_gemdos_fcreate(
    const MillenniumAtariPostConfigFcreateObservation observation) {
    if (!session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::millennium_atari_bootstrap
        || !millennium_atari_post_config_entry_ || !native_runtime_memory_) {
        return {false, "Post-config GEMDOS Fcreate requires active Millennium Atari runtime"};
    }
    auto next = *millennium_atari_post_config_entry_;
    const auto result = next.observe_gemdos_fcreate(observation, *native_runtime_memory_);
    if (result.accepted) *millennium_atari_post_config_entry_ = std::move(next);
    return {result.accepted, result.error};
}

MillenniumAtariConfigConsumerResult
ReleaseRuntimeCoordinator::observe_millennium_atari_post_config_gemdos_fcreate_return(
    const MillenniumAtariPostConfigFcreateReturnObservation observation) {
    if (!session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::millennium_atari_bootstrap
        || !millennium_atari_post_config_entry_ || !native_runtime_memory_) {
        return {false, "Post-config GEMDOS Fcreate return requires active Millennium Atari runtime"};
    }
    try {
        auto next = *millennium_atari_post_config_entry_;
        const auto result = next.observe_gemdos_fcreate_return(observation, *native_runtime_memory_);
        if (!result.accepted) return {false, result.error};
        auto memory = *native_runtime_memory_;
        const auto batch = next.make_gemdos_fcreate_result_effect_batch(
            "millennium-atari-post-config-fcreate-result-"
                + std::to_string(observation.generation) + "-"
                + std::to_string(observation.sequence));
        const auto applied = memory.apply(batch);
        if (!applied.accepted) {
            return {false, "Post-config Fcreate result store rejected: " + applied.error};
        }
        *millennium_atari_post_config_entry_ = std::move(next);
        *native_runtime_memory_ = std::move(memory);
        return {true, {}};
    } catch (const std::exception& error) {
        return {false, std::string("Post-config GEMDOS Fcreate return rejected: ") + error.what()};
    }
}

MillenniumAtariConfigConsumerResult
ReleaseRuntimeCoordinator::observe_millennium_atari_status_register(
    const MillenniumAtariStatusRegisterObservation observation) {
    if (!session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::millennium_atari_bootstrap
        || !millennium_atari_config_consumer_ || !native_runtime_memory_) {
        return {false, "Atari SR observation requires the active Millennium config consumer"};
    }
    try {
        auto next_consumer = *millennium_atari_config_consumer_;
        auto result = next_consumer.observe_status_register(observation);
        if (!result.accepted) return result;
        auto next_memory = *native_runtime_memory_;
        const auto batches = next_consumer.make_hardware_effect_batches(
            "millennium-atari-" + std::to_string(observation.generation) + "-sr-"
                + std::to_string(observation.sequence));
        for (const auto& batch : batches) {
            const auto applied = next_memory.apply(batch);
            if (!applied.accepted) {
                return {false, "Atari hardware effect rejected: " + applied.error};
            }
        }
        *millennium_atari_config_consumer_ = std::move(next_consumer);
        *native_runtime_memory_ = std::move(next_memory);
        return {true, {}};
    } catch (const std::exception& error) {
        return {false, std::string("Atari SR observation rejected: ") + error.what()};
    }
}

MillenniumAtariConfigConsumerResult
ReleaseRuntimeCoordinator::observe_millennium_atari_xbios_selector_two(
    const MillenniumAtariXbiosSelectorTwoObservation observation) {
    if (!session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::millennium_atari_bootstrap
        || !millennium_atari_config_consumer_ || !native_runtime_memory_) {
        return {false, "XBIOS selector-2 result requires the active Millennium Atari consumer"};
    }
    try {
        auto next_consumer = *millennium_atari_config_consumer_;
        auto result = next_consumer.observe_xbios_selector_two(observation);
        if (!result.accepted) return result;
        auto next_memory = *native_runtime_memory_;
        const auto batch = next_consumer.make_selector_two_result_effect_batch(
            "millennium-atari-" + std::to_string(observation.generation)
                + "-xbios-2-" + std::to_string(observation.sequence));
        const auto applied = next_memory.apply(batch);
        if (!applied.accepted) {
            return {false, "XBIOS selector-2 memory effect rejected: " + applied.error};
        }
        *millennium_atari_config_consumer_ = std::move(next_consumer);
        *native_runtime_memory_ = std::move(next_memory);
        return {true, {}};
    } catch (const std::exception& error) {
        return {false, std::string("XBIOS selector-2 result rejected: ") + error.what()};
    }
}

MillenniumAtariConfigConsumerResult
ReleaseRuntimeCoordinator::observe_millennium_atari_xbios_selector_three(
    const MillenniumAtariXbiosSelectorThreeObservation observation) {
    if (!session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::millennium_atari_bootstrap
        || !millennium_atari_config_consumer_ || !native_runtime_memory_) {
        return {false, "XBIOS selector-3 result requires the active Millennium Atari consumer"};
    }
    try {
        auto next_consumer = *millennium_atari_config_consumer_;
        auto result = next_consumer.observe_xbios_selector_three(observation);
        if (!result.accepted) return result;
        auto next_memory = *native_runtime_memory_;
        const auto batch = next_consumer.make_selector_three_result_effect_batch(
            "millennium-atari-" + std::to_string(observation.generation)
                + "-xbios-3-" + std::to_string(observation.sequence));
        const auto applied = next_memory.apply(batch);
        if (!applied.accepted) return {false, "XBIOS selector-3 memory effect rejected: " + applied.error};
        *millennium_atari_config_consumer_ = std::move(next_consumer);
        *native_runtime_memory_ = std::move(next_memory);
        return {true, {}};
    } catch (const std::exception& error) {
        return {false, std::string("XBIOS selector-3 result rejected: ") + error.what()};
    }
}

MillenniumAtariConfigConsumerResult
ReleaseRuntimeCoordinator::observe_millennium_atari_xbios_selector_four(
    const MillenniumAtariXbiosSelectorFourObservation observation) {
    if (!session_snapshot_ || session_snapshot_->kind != RuntimeSessionKind::millennium_atari_bootstrap
        || !millennium_atari_config_consumer_ || !native_runtime_memory_) {
        return {false, "XBIOS selector-4 result requires the active Millennium Atari consumer"};
    }
    try {
        auto next_consumer = *millennium_atari_config_consumer_;
        auto result = next_consumer.observe_xbios_selector_four(observation);
        if (!result.accepted) return result;
        auto next_memory = *native_runtime_memory_;
        const auto batch = next_consumer.make_selector_four_result_effect_batch(
            "millennium-atari-" + std::to_string(observation.generation)
                + "-xbios-4-" + std::to_string(observation.sequence));
        const auto applied = next_memory.apply(batch);
        if (!applied.accepted) return {false, "XBIOS selector-4 memory effect rejected: " + applied.error};
        *millennium_atari_config_consumer_ = std::move(next_consumer);
        *native_runtime_memory_ = std::move(next_memory);
        return {true, {}};
    } catch (const std::exception& error) {
        return {false, std::string("XBIOS selector-4 result rejected: ") + error.what()};
    }
}

MillenniumAtariConfigConsumerResult ReleaseRuntimeCoordinator::observe_millennium_atari_line_a(
    const MillenniumAtariLineAObservation observation) {
    if (!session_snapshot_ || session_snapshot_->kind != RuntimeSessionKind::millennium_atari_bootstrap
        || !millennium_atari_config_consumer_ || !native_runtime_memory_) {
        return {false, "Line-A result requires the active Millennium Atari consumer"};
    }
    try {
        auto next_consumer = *millennium_atari_config_consumer_;
        auto result = next_consumer.observe_line_a(observation);
        if (!result.accepted) return result;
        auto next_memory = *native_runtime_memory_;
        const auto batch = next_consumer.make_line_a_result_effect_batch(
            "millennium-atari-" + std::to_string(observation.generation)
                + "-line-a-" + std::to_string(observation.sequence));
        const auto applied = next_memory.apply(batch);
        if (!applied.accepted) return {false, "Line-A memory effect rejected: " + applied.error};
        *millennium_atari_config_consumer_ = std::move(next_consumer);
        *native_runtime_memory_ = std::move(next_memory);
        return {true, {}};
    } catch (const std::exception& error) {
        return {false, std::string("Line-A result rejected: ") + error.what()};
    }
}

MillenniumAtariConfigConsumerResult
ReleaseRuntimeCoordinator::observe_millennium_atari_xbios_selector_21(
    const MillenniumAtariXbiosSelector21Observation observation) {
    if (!session_snapshot_ || session_snapshot_->kind != RuntimeSessionKind::millennium_atari_bootstrap
        || !millennium_atari_config_consumer_) {
        return {false, "XBIOS selector-21 result requires the active Millennium Atari consumer"};
    }
    auto next = *millennium_atari_config_consumer_;
    auto result = next.observe_xbios_selector_21(observation);
    if (!result.accepted) return result;
    *millennium_atari_config_consumer_ = std::move(next);
    return {true, {}};
}

MillenniumAtariConfigConsumerResult
ReleaseRuntimeCoordinator::observe_millennium_atari_xbios_selector_6(
    const MillenniumAtariXbiosSelector6Observation observation) {
    if (!session_snapshot_ || session_snapshot_->kind != RuntimeSessionKind::millennium_atari_bootstrap
        || !millennium_atari_config_consumer_) return {false, "XBIOS selector-6 result requires the active Millennium Atari consumer"};
    auto next = *millennium_atari_config_consumer_;
    auto result = next.observe_xbios_selector_6(observation);
    if (!result.accepted) return result;
    *millennium_atari_config_consumer_ = std::move(next);
    return {true, {}};
}

MillenniumAtariConfigConsumerResult ReleaseRuntimeCoordinator::observe_millennium_atari_bchg_2b55a(
    const MillenniumAtariBchgObservation observation) {
    if (!session_snapshot_ || session_snapshot_->kind != RuntimeSessionKind::millennium_atari_bootstrap
        || !millennium_atari_config_consumer_ || !native_runtime_memory_) return {false, "BCHG requires active Millennium Atari consumer"};
    const auto before = native_runtime_memory_->read_byte(
        {NativeRuntimeAddressSpace::linear, std::nullopt, observation.a2});
    if (!before || *before != observation.byte_before) return {false, "BCHG observed byte does not match native memory"};
    auto next = *millennium_atari_config_consumer_;
    auto result = next.observe_bchg_2b55a(observation);
    if (!result.accepted) return result;
    auto memory = *native_runtime_memory_;
    const auto applied = memory.apply(next.make_bchg_effect_batch("millennium-atari-bchg-" + std::to_string(observation.sequence)));
    if (!applied.accepted) return {false, applied.error};
    *millennium_atari_config_consumer_ = std::move(next);
    *native_runtime_memory_ = std::move(memory);
    return {true, {}};
}

MillenniumAtariConfigConsumerResult ReleaseRuntimeCoordinator::execute_millennium_atari_jsr_2b55a() {
    if (!session_snapshot_ || session_snapshot_->kind != RuntimeSessionKind::millennium_atari_bootstrap
        || !millennium_atari_config_consumer_) return {false, "JSR $2b55a requires active Millennium Atari consumer"};
    auto next = *millennium_atari_config_consumer_;
    auto result = next.execute_jsr_2b55a();
    if (result.accepted) *millennium_atari_config_consumer_ = std::move(next);
    return result;
}

MillenniumAtariConfigConsumerResult ReleaseRuntimeCoordinator::execute_millennium_atari_bsr_2b59a() {
    if (!session_snapshot_ || session_snapshot_->kind != RuntimeSessionKind::millennium_atari_bootstrap
        || !millennium_atari_config_consumer_ || !native_runtime_memory_) return {false, "BSR $2b59a requires active Millennium Atari consumer"};
    auto next = *millennium_atari_config_consumer_;
    auto result = next.execute_bsr_2b59a();
    if (!result.accepted) return result;
    auto memory = *native_runtime_memory_;
    const auto applied = memory.apply(next.make_bsr_2b59a_effect_batch("millennium-atari-bsr-2b59a"));
    if (!applied.accepted) return {false, applied.error};
    *millennium_atari_config_consumer_ = std::move(next);
    *native_runtime_memory_ = std::move(memory);
    return {true, {}};
}

MillenniumAtariConfigConsumerResult
ReleaseRuntimeCoordinator::observe_millennium_atari_d0_indexed_byte(
    const MillenniumAtariD0IndexedByteObservation observation) {
    if (!session_snapshot_ || session_snapshot_->kind != RuntimeSessionKind::millennium_atari_bootstrap
        || !millennium_atari_config_consumer_ || !native_runtime_memory_) return {false, "D0-indexed byte requires active Millennium Atari consumer"};
    const auto actual = native_runtime_memory_->read_byte(
        {NativeRuntimeAddressSpace::linear, std::nullopt, observation.source_address});
    if (!actual || *actual != observation.source_byte) return {false, "D0-indexed source byte contradicts native memory"};
    auto next = *millennium_atari_config_consumer_;
    auto result = next.observe_d0_indexed_byte(observation);
    if (!result.accepted) return result;
    auto memory = *native_runtime_memory_;
    const auto applied = memory.apply(next.make_d0_indexed_effect_batch(
        "millennium-atari-indexed-" + std::to_string(observation.sequence)));
    if (!applied.accepted) return {false, applied.error};
    *millennium_atari_config_consumer_ = std::move(next);
    *native_runtime_memory_ = std::move(memory);
    return {true, {}};
}

MillenniumAtariConfigConsumerResult ReleaseRuntimeCoordinator::execute_millennium_atari_a1_setup() {
    if (!session_snapshot_ || session_snapshot_->kind != RuntimeSessionKind::millennium_atari_bootstrap || !millennium_atari_config_consumer_ || !native_runtime_memory_) return {false,"A1 setup requires active Millennium Atari consumer"};
    auto next=*millennium_atari_config_consumer_; auto result=next.execute_a1_setup(); if(!result.accepted)return result;
    auto memory=*native_runtime_memory_; const auto applied=memory.apply(next.make_a1_setup_effect_batch("millennium-atari-a1-setup")); if(!applied.accepted)return {false,applied.error};
    *millennium_atari_config_consumer_=std::move(next); *native_runtime_memory_=std::move(memory); return {true,{}};
}

MillenniumAtariConfigConsumerResult ReleaseRuntimeCoordinator::observe_millennium_atari_d0_indexed_word(const MillenniumAtariD0IndexedWordObservation o){
if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_atari_bootstrap||!millennium_atari_config_consumer_||!native_runtime_memory_)return{false,"Indexed word requires active Millennium Atari consumer"};
const auto hi=native_runtime_memory_->read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,o.source_address});const auto lo=native_runtime_memory_->read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,o.source_address+1U});if(!hi||!lo||static_cast<std::uint16_t>((*hi<<8U)|*lo)!=o.source_word)return{false,"Indexed word contradicts native memory"};
auto next=*millennium_atari_config_consumer_;auto result=next.observe_d0_indexed_word(o);if(!result.accepted)return result;auto memory=*native_runtime_memory_;auto applied=memory.apply(next.make_d0_indexed_word_effect_batch("millennium-atari-indexed-word-"+std::to_string(o.sequence)));if(!applied.accepted)return{false,applied.error};*millennium_atari_config_consumer_=std::move(next);*native_runtime_memory_=std::move(memory);return{true,{}};}

MillenniumAtariConfigConsumerResult ReleaseRuntimeCoordinator::observe_millennium_atari_a0_indexed_word(const MillenniumAtariA0IndexedWordObservation o){
if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_atari_bootstrap||!millennium_atari_config_consumer_||!native_runtime_memory_)return{false,"A0-indexed word requires active Millennium Atari consumer"};
const auto hi=native_runtime_memory_->read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,o.source_address});const auto lo=native_runtime_memory_->read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,o.source_address+1U});if(!hi||!lo||static_cast<std::uint16_t>((*hi<<8U)|*lo)!=o.source_word)return{false,"A0-indexed word contradicts native memory"};
auto next=*millennium_atari_config_consumer_;auto result=next.observe_a0_indexed_word(o);if(!result.accepted)return result;auto memory=*native_runtime_memory_;auto applied=memory.apply(next.make_a0_indexed_tail_effect_batch("millennium-atari-a0-indexed-"+std::to_string(o.sequence)));if(!applied.accepted)return{false,applied.error};*millennium_atari_config_consumer_=std::move(next);*native_runtime_memory_=std::move(memory);return{true,{}};}

MillenniumAtariConfigConsumerResult ReleaseRuntimeCoordinator::execute_millennium_atari_loop_iteration_setup(){if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_atari_bootstrap||!millennium_atari_config_consumer_||!native_runtime_memory_)return{false,"Loop setup requires active Millennium Atari consumer"};auto next=*millennium_atari_config_consumer_;auto result=next.execute_loop_iteration_setup();if(!result.accepted)return result;auto memory=*native_runtime_memory_;const auto iteration=next.checkpoint().loop_iteration;auto applied=memory.apply(next.make_loop_iteration_setup_effect_batch("millennium-atari-loop-"+std::to_string(iteration)));if(!applied.accepted)return{false,applied.error};*millennium_atari_config_consumer_=std::move(next);*native_runtime_memory_=std::move(memory);return{true,{}};}

MillenniumAtariConfigConsumerResult ReleaseRuntimeCoordinator::execute_millennium_atari_loop_epilogue(){if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_atari_bootstrap||!millennium_atari_config_consumer_||!native_runtime_memory_)return{false,"Loop epilogue requires active Millennium Atari consumer"};auto next=*millennium_atari_config_consumer_;auto result=next.execute_loop_epilogue();if(!result.accepted)return result;auto memory=*native_runtime_memory_;auto applied=memory.apply(next.make_loop_epilogue_effect_batch("millennium-atari-loop-epilogue"));if(!applied.accepted)return{false,applied.error};*millennium_atari_config_consumer_=std::move(next);*native_runtime_memory_=std::move(memory);return{true,{}};}

MillenniumAtariConfigConsumerResult ReleaseRuntimeCoordinator::observe_millennium_atari_movem_frame(const MillenniumAtariMovemFrameObservation o){if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_atari_bootstrap||!millennium_atari_config_consumer_)return{false,"MOVEM frame requires active Millennium Atari consumer"};auto next=*millennium_atari_config_consumer_;auto result=next.observe_movem_frame(o);if(result.accepted)*millennium_atari_config_consumer_=std::move(next);return result;}

MillenniumAtariConfigConsumerResult ReleaseRuntimeCoordinator::execute_millennium_atari_jsr_2aa68(){if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_atari_bootstrap||!millennium_atari_config_consumer_)return{false,"JSR $2aa68 requires active Millennium Atari consumer"};auto next=*millennium_atari_config_consumer_;auto result=next.execute_jsr_2aa68();if(result.accepted)*millennium_atari_config_consumer_=std::move(next);return result;}

MillenniumAtariConfigConsumerResult ReleaseRuntimeCoordinator::observe_millennium_atari_xbios_selector_38(const MillenniumAtariXbiosSelector38Observation o){if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_atari_bootstrap||!millennium_atari_config_consumer_)return{false,"Selector 38 requires active Millennium Atari consumer"};auto next=*millennium_atari_config_consumer_;auto result=next.observe_xbios_selector_38(o);if(result.accepted)*millennium_atari_config_consumer_=std::move(next);return result;}

MillenniumAtariConfigConsumerResult ReleaseRuntimeCoordinator::execute_millennium_atari_jsr_2aa0c(){if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_atari_bootstrap||!millennium_atari_config_consumer_)return{false,"JSR $2aa0c requires active Millennium Atari consumer"};auto next=*millennium_atari_config_consumer_;auto result=next.execute_jsr_2aa0c();if(result.accepted)*millennium_atari_config_consumer_=std::move(next);return result;}
MillenniumAtariConfigConsumerResult ReleaseRuntimeCoordinator::observe_millennium_atari_gemdos_selector_61(const MillenniumAtariGemdosSelector61Observation o){if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_atari_bootstrap||!millennium_atari_config_consumer_||!native_runtime_memory_)return{false,"GEMDOS selector 61 requires active Millennium Atari consumer"};auto next=*millennium_atari_config_consumer_;auto result=next.observe_gemdos_selector_61(o);if(!result.accepted)return result;auto memory=*native_runtime_memory_;auto applied=memory.apply(next.make_gemdos_selector_61_effect_batch("millennium-atari-gemdos-61-"+std::to_string(o.sequence)));if(!applied.accepted)return{false,applied.error};*millennium_atari_config_consumer_=std::move(next);*native_runtime_memory_=std::move(memory);return{true,{}};}
MillenniumAtariConfigConsumerResult ReleaseRuntimeCoordinator::execute_millennium_atari_jsr_2a5c2(){if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_atari_bootstrap||!millennium_atari_config_consumer_)return{false,"JSR $2a5c2 requires active Millennium Atari consumer"};auto next=*millennium_atari_config_consumer_;auto result=next.execute_jsr_2a5c2();if(result.accepted)*millennium_atari_config_consumer_=std::move(next);return result;}
MillenniumAtariConfigConsumerResult ReleaseRuntimeCoordinator::observe_millennium_atari_gemdos_selector_63(const MillenniumAtariGemdosSelector63Observation o){if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_atari_bootstrap||!millennium_atari_config_consumer_)return{false,"GEMDOS selector 63 requires active Millennium Atari consumer"};auto next=*millennium_atari_config_consumer_;auto result=next.observe_gemdos_selector_63(o);if(result.accepted)*millennium_atari_config_consumer_=std::move(next);return result;}
MillenniumAtariConfigConsumerResult ReleaseRuntimeCoordinator::observe_millennium_atari_gemdos_selector_62(const MillenniumAtariGemdosSelector62Observation o){if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_atari_bootstrap||!millennium_atari_config_consumer_)return{false,"GEMDOS selector 62 requires active Millennium Atari consumer"};auto next=*millennium_atari_config_consumer_;auto result=next.observe_gemdos_selector_62(o);if(result.accepted)*millennium_atari_config_consumer_=std::move(next);return result;}
MillenniumAtariConfigConsumerResult ReleaseRuntimeCoordinator::observe_millennium_atari_fread_prefix(const MillenniumAtariFreadPrefixObservation o){if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_atari_bootstrap||!millennium_atari_config_consumer_||!native_runtime_memory_)return{false,"Fread prefix requires active Millennium Atari consumer"};const auto mapped=[&](const std::uint32_t address){return native_runtime_memory_->read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,0x2a500U+(address-0x2c24aU)});};const auto b0=mapped(o.first_address),b1=mapped(o.first_address+1U),b2=mapped(o.second_address),b3=mapped(o.second_address+1U);if(!b0||!b1||!b2||!b3||((std::uint16_t(*b0)<<8U)|*b1)!=o.first_word||((std::uint16_t(*b2)<<8U)|*b3)!=o.second_word)return{false,"Fread prefix contradicts admitted MILL22A.INF"};auto next=*millennium_atari_config_consumer_;auto result=next.observe_fread_prefix(o);if(!result.accepted)return result;auto memory=*native_runtime_memory_;auto applied=memory.apply(next.make_fread_prefix_effect_batch("millennium-atari-fread-prefix-"+std::to_string(o.sequence)));if(!applied.accepted)return{false,applied.error};*millennium_atari_config_consumer_=std::move(next);*native_runtime_memory_=std::move(memory);return{true,{}};}
MillenniumAtariConfigConsumerResult ReleaseRuntimeCoordinator::execute_millennium_atari_jsr_2b2be(){if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_atari_bootstrap||!millennium_atari_config_consumer_||!native_runtime_memory_)return{false,"JSR $2b2be requires active Millennium Atari consumer"};auto next=*millennium_atari_config_consumer_;auto result=next.execute_jsr_2b2be();if(!result.accepted)return result;auto memory=*native_runtime_memory_;auto applied=memory.apply(next.make_game_init_setup_effect_batch("millennium-atari-game-init-setup"));if(!applied.accepted)return{false,applied.error};*millennium_atari_config_consumer_=std::move(next);*native_runtime_memory_=std::move(memory);return{true,{}};}
MillenniumAtariConfigConsumerResult ReleaseRuntimeCoordinator::observe_millennium_atari_game_init_source_byte(const MillenniumAtariGameInitSourceByteObservation o){if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_atari_bootstrap||!millennium_atari_config_consumer_||!native_runtime_memory_)return{false,"Game-init source byte requires active Millennium Atari consumer"};auto source=native_runtime_memory_->read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,o.source_address});if(!source&&o.source_address>=0x2c24aU)source=native_runtime_memory_->read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,0x2a500U+(o.source_address-0x2c24aU)});if(!source||*source!=o.source_byte)return{false,"Game-init source byte contradicts admitted MILL22A.INF"};auto next=*millennium_atari_config_consumer_;auto result=next.observe_game_init_source_byte(o);if(!result.accepted)return result;auto memory=*native_runtime_memory_;auto applied=memory.apply(next.make_game_init_source_byte_effect_batch("millennium-atari-game-init-source-"+std::to_string(o.sequence)));if(!applied.accepted)return{false,applied.error};*millennium_atari_config_consumer_=std::move(next);*native_runtime_memory_=std::move(memory);return{true,{}};}
MillenniumAtariConfigConsumerResult ReleaseRuntimeCoordinator::observe_millennium_atari_game_init_zero_pair(const MillenniumAtariGameInitZeroPairObservation o){if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_atari_bootstrap||!millennium_atari_config_consumer_||!native_runtime_memory_)return{false,"Game-init zero pair requires active Millennium Atari consumer"};const auto first=native_runtime_memory_->read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,o.first_source_address});const auto second=native_runtime_memory_->read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,o.second_source_address});if(!first||!second||*first!=o.first_source_byte||*second!=o.second_source_byte)return{false,"Game-init zero pair contradicts native memory"};auto next=*millennium_atari_config_consumer_;auto result=next.observe_game_init_zero_pair(o);if(!result.accepted)return result;auto memory=*native_runtime_memory_;auto applied=memory.apply(next.make_game_init_zero_pair_effect_batch("millennium-atari-game-init-zero-pair-"+std::to_string(o.sequence)));if(!applied.accepted)return{false,applied.error};*millennium_atari_config_consumer_=std::move(next);*native_runtime_memory_=std::move(memory);return{true,{}};}
MillenniumAtariConfigConsumerResult ReleaseRuntimeCoordinator::execute_millennium_atari_game_init_zero_counter_branch(){if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_atari_bootstrap||!millennium_atari_config_consumer_)return{false,"Game-init zero counter branch requires active Millennium Atari consumer"};auto next=*millennium_atari_config_consumer_;auto result=next.execute_game_init_zero_counter_branch();if(result.accepted)*millennium_atari_config_consumer_=std::move(next);return result;}
MillenniumAtariConfigConsumerResult ReleaseRuntimeCoordinator::observe_millennium_atari_game_init_replicated_byte(const MillenniumAtariGameInitReplicatedByteObservation o){if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_atari_bootstrap||!millennium_atari_config_consumer_||!native_runtime_memory_)return{false,"Replicated-byte run requires active Millennium Atari consumer"};const auto source=native_runtime_memory_->read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,o.source_address});if(!source||*source!=o.source_byte)return{false,"Replicated-byte source contradicts native memory"};auto next=*millennium_atari_config_consumer_;auto result=next.observe_game_init_replicated_byte(o);if(!result.accepted)return result;auto memory=*native_runtime_memory_;auto applied=memory.apply(next.make_game_init_alternate_effect_batch("millennium-atari-game-init-replicated-"+std::to_string(o.sequence)));if(!applied.accepted)return{false,applied.error};*millennium_atari_config_consumer_=std::move(next);*native_runtime_memory_=std::move(memory);return{true,{}};}
MillenniumAtariConfigConsumerResult ReleaseRuntimeCoordinator::observe_millennium_atari_game_init_swapped_pair(const MillenniumAtariGameInitSwappedPairObservation o){if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_atari_bootstrap||!millennium_atari_config_consumer_||!native_runtime_memory_)return{false,"Swapped-pair run requires active Millennium Atari consumer"};const auto first=native_runtime_memory_->read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,o.first_source_address});const auto second=native_runtime_memory_->read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,o.second_source_address});if(!first||!second||*first!=o.first_source_byte||*second!=o.second_source_byte)return{false,"Swapped-pair source contradicts native memory"};auto next=*millennium_atari_config_consumer_;auto result=next.observe_game_init_swapped_pair(o);if(!result.accepted)return result;auto memory=*native_runtime_memory_;auto applied=memory.apply(next.make_game_init_alternate_effect_batch("millennium-atari-game-init-swapped-"+std::to_string(o.sequence)));if(!applied.accepted)return{false,applied.error};*millennium_atari_config_consumer_=std::move(next);*native_runtime_memory_=std::move(memory);return{true,{}};}
MillenniumAtariConfigConsumerResult ReleaseRuntimeCoordinator::observe_millennium_atari_game_init_extended_run(const MillenniumAtariGameInitExtendedRunObservation o){if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_atari_bootstrap||!millennium_atari_config_consumer_||!native_runtime_memory_)return{false,"Extended run requires active Millennium Atari consumer"};const auto count=native_runtime_memory_->read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,o.count_source_address});const auto first=native_runtime_memory_->read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,o.first_value_address});const auto second=native_runtime_memory_->read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,o.second_value_address});if(!count||!first||!second||*count!=o.count_low_byte||*first!=o.first_value_byte||*second!=o.second_value_byte)return{false,"Extended-run source contradicts native memory"};auto next=*millennium_atari_config_consumer_;auto result=next.observe_game_init_extended_run(o);if(!result.accepted)return result;auto memory=*native_runtime_memory_;auto applied=memory.apply(next.make_game_init_alternate_effect_batch("millennium-atari-game-init-extended-"+std::to_string(o.sequence)));if(!applied.accepted)return{false,applied.error};*millennium_atari_config_consumer_=std::move(next);*native_runtime_memory_=std::move(memory);return{true,{}};}
MillenniumAtariConfigConsumerResult ReleaseRuntimeCoordinator::execute_millennium_atari_game_init_return(){if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_atari_bootstrap||!millennium_atari_config_consumer_)return{false,"Game-init return requires active Millennium Atari consumer"};auto next=*millennium_atari_config_consumer_;auto result=next.execute_game_init_return();if(result.accepted)*millennium_atari_config_consumer_=std::move(next);return result;}
MillenniumAtariConfigConsumerResult ReleaseRuntimeCoordinator::execute_millennium_atari_game_init_palette_copy_prefix(){if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_atari_bootstrap||!millennium_atari_config_consumer_||!native_runtime_memory_)return{false,"Palette-copy prefix requires active Millennium Atari consumer"};auto next=*millennium_atari_config_consumer_;auto result=next.execute_game_init_palette_copy_prefix();if(!result.accepted)return result;auto memory=*native_runtime_memory_;auto applied=memory.apply(next.make_game_init_palette_copy_effect_batch("millennium-atari-palette-copy-prefix"));if(!applied.accepted)return{false,applied.error};*millennium_atari_config_consumer_=std::move(next);*native_runtime_memory_=std::move(memory);return{true,{}};}
MillenniumAtariConfigConsumerResult ReleaseRuntimeCoordinator::observe_millennium_atari_game_init_palette_words(const MillenniumAtariGameInitPaletteWordsObservation o){if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_atari_bootstrap||!millennium_atari_config_consumer_||!native_runtime_memory_)return{false,"Palette arithmetic requires active Millennium Atari consumer"};for(std::size_t i=0;i<o.destination_words.size();++i){const auto address=o.destination_address+static_cast<std::uint32_t>(i*2U);const auto hi=native_runtime_memory_->read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,address});const auto lo=native_runtime_memory_->read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,address+1U});if(!hi||!lo||static_cast<std::uint16_t>((*hi<<8U)|*lo)!=o.destination_words[i])return{false,"Palette-word observation contradicts native memory"};}auto next=*millennium_atari_config_consumer_;auto result=next.observe_game_init_palette_words(o);if(!result.accepted)return result;auto memory=*native_runtime_memory_;auto applied=memory.apply(next.make_game_init_palette_arithmetic_effect_batch("millennium-atari-palette-arithmetic-"+std::to_string(o.sequence)));if(!applied.accepted)return{false,applied.error};*millennium_atari_config_consumer_=std::move(next);*native_runtime_memory_=std::move(memory);return{true,{}};}
MillenniumAtariConfigConsumerResult ReleaseRuntimeCoordinator::observe_millennium_atari_game_init_palette_xbios_selector_6(const MillenniumAtariGameInitPaletteXbios6Observation o){if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_atari_bootstrap||!millennium_atari_config_consumer_)return{false,"Palette XBIOS selector-6 result requires active Millennium Atari consumer"};auto next=*millennium_atari_config_consumer_;auto result=next.observe_game_init_palette_xbios_selector_6(o);if(result.accepted)*millennium_atari_config_consumer_=std::move(next);return result;}
MillenniumAtariConfigConsumerResult ReleaseRuntimeCoordinator::observe_millennium_atari_game_init_palette_recurrence(const MillenniumAtariGameInitPaletteRecurrenceObservation o){if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_atari_bootstrap||!millennium_atari_config_consumer_||!native_runtime_memory_)return{false,"Recurrent palette pass requires active Millennium Atari consumer"};for(std::size_t i=0;i<o.source_bytes.size();++i){const auto value=native_runtime_memory_->read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,o.source_address+static_cast<std::uint32_t>(i)});if(!value||*value!=o.source_bytes[i])return{false,"Recurrent palette source contradicts native memory"};}for(std::size_t i=0;i<o.destination_words.size();++i){const auto address=o.destination_address+static_cast<std::uint32_t>(i*2U);const auto hi=native_runtime_memory_->read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,address});const auto lo=native_runtime_memory_->read_byte({NativeRuntimeAddressSpace::linear,std::nullopt,address+1U});if(!hi||!lo||static_cast<std::uint16_t>((*hi<<8U)|*lo)!=o.destination_words[i])return{false,"Recurrent palette words contradict native memory"};}auto next=*millennium_atari_config_consumer_;auto result=next.observe_game_init_palette_recurrence(o);if(!result.accepted)return result;auto memory=*native_runtime_memory_;auto applied=memory.apply(next.make_game_init_palette_arithmetic_effect_batch("millennium-atari-palette-recurrence-"+std::to_string(o.sequence)));if(!applied.accepted)return{false,applied.error};*millennium_atari_config_consumer_=std::move(next);*native_runtime_memory_=std::move(memory);return{true,{}};}
MillenniumAtariConfigConsumerResult ReleaseRuntimeCoordinator::observe_millennium_atari_game_init_palette_rts(const MillenniumAtariGameInitPaletteRtsObservation o){if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_atari_bootstrap||!millennium_atari_config_consumer_)return{false,"Palette RTS requires active Millennium Atari consumer"};auto next=*millennium_atari_config_consumer_;auto result=next.observe_game_init_palette_rts(o);if(result.accepted)*millennium_atari_config_consumer_=std::move(next);return result;}
MillenniumAtariConfigConsumerResult ReleaseRuntimeCoordinator::observe_millennium_atari_game_init_second_config_fopen(const MillenniumAtariGemdosSelector61Observation o){if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_atari_bootstrap||!millennium_atari_config_consumer_||!native_runtime_memory_)return{false,"Second config Fopen requires active Millennium Atari consumer"};auto next=*millennium_atari_config_consumer_;auto result=next.observe_game_init_second_config_fopen(o);if(!result.accepted)return result;auto memory=*native_runtime_memory_;auto applied=memory.apply(next.make_gemdos_selector_61_effect_batch("millennium-atari-second-config-fopen-"+std::to_string(o.sequence)));if(!applied.accepted)return{false,applied.error};*millennium_atari_config_consumer_=std::move(next);*native_runtime_memory_=std::move(memory);return{true,{}};}
MillenniumAtariConfigConsumerResult ReleaseRuntimeCoordinator::observe_millennium_atari_game_init_second_config_fread(const MillenniumAtariGemdosSelector63Observation o){if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_atari_bootstrap||!millennium_atari_config_consumer_)return{false,"Second config Fread requires active Millennium Atari consumer"};auto next=*millennium_atari_config_consumer_;auto result=next.observe_game_init_second_config_fread(o);if(result.accepted)*millennium_atari_config_consumer_=std::move(next);return result;}
MillenniumAtariConfigConsumerResult ReleaseRuntimeCoordinator::observe_millennium_atari_game_init_second_config_fclose(const MillenniumAtariGemdosSelector62Observation o){if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_atari_bootstrap||!millennium_atari_config_consumer_)return{false,"Second config Fclose requires active Millennium Atari consumer"};auto next=*millennium_atari_config_consumer_;auto result=next.observe_game_init_second_config_fclose(o);if(result.accepted)*millennium_atari_config_consumer_=std::move(next);return result;}
MillenniumAtariConfigConsumerResult ReleaseRuntimeCoordinator::observe_millennium_atari_game_init_second_config_rts(const MillenniumAtariGameInitSecondConfigRtsObservation o){if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_atari_bootstrap||!millennium_atari_config_consumer_)return{false,"Second config RTS requires active Millennium Atari consumer"};auto next=*millennium_atari_config_consumer_;auto result=next.observe_game_init_second_config_rts(o);if(result.accepted)*millennium_atari_config_consumer_=std::move(next);return result;}
MillenniumAtariConfigConsumerResult ReleaseRuntimeCoordinator::observe_millennium_atari_game_init_second_config_xbios_38(const MillenniumAtariXbiosSelector38Observation o){if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_atari_bootstrap||!millennium_atari_config_consumer_)return{false,"Second config XBIOS selector-38 requires active Millennium Atari consumer"};auto next=*millennium_atari_config_consumer_;auto result=next.observe_game_init_second_config_xbios_38(o);if(result.accepted)*millennium_atari_config_consumer_=std::move(next);return result;}
MillenniumAtariConfigConsumerResult ReleaseRuntimeCoordinator::observe_millennium_atari_game_init_config_final_rts(const MillenniumAtariGameInitSecondConfigRtsObservation o){if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_atari_bootstrap||!millennium_atari_config_consumer_)return{false,"Final config RTS requires active Millennium Atari consumer"};auto next=*millennium_atari_config_consumer_;auto result=next.observe_game_init_config_final_rts(o);if(result.accepted)*millennium_atari_config_consumer_=std::move(next);return result;}
MillenniumAtariConfigConsumerResult ReleaseRuntimeCoordinator::observe_millennium_atari_game_init_post_config_fopen(const MillenniumAtariGemdosSelector61Observation o){if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_atari_bootstrap||!millennium_atari_config_consumer_)return{false,"Post-config Fopen requires active Millennium Atari consumer"};auto next=*millennium_atari_config_consumer_;auto result=next.observe_game_init_post_config_fopen(o);if(result.accepted)*millennium_atari_config_consumer_=std::move(next);return result;}
MillenniumAtariConfigConsumerResult ReleaseRuntimeCoordinator::observe_millennium_atari_game_init_post_config_fread(const MillenniumAtariGemdosSelector63Observation o){if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_atari_bootstrap||!millennium_atari_config_consumer_||!millennium_atari_||!native_runtime_memory_)return{false,"Post-config Fread requires active Millennium Atari consumer"};auto next=*millennium_atari_config_consumer_;auto result=next.observe_game_init_post_config_fread(o);if(!result.accepted)return result;try{auto memory=*native_runtime_memory_;auto batch=millennium_atari_->make_post_config_fread_effect_batch(o.result_d0,"millennium-atari-post-config-fread-"+std::to_string(o.sequence));if(!batch.effects.empty()){auto applied=memory.apply(batch);if(!applied.accepted)return{false,applied.error};}*millennium_atari_config_consumer_=std::move(next);*native_runtime_memory_=std::move(memory);return{true,{}};}catch(const std::exception& error){return{false,error.what()};}}
MillenniumAtariConfigConsumerResult ReleaseRuntimeCoordinator::observe_millennium_atari_game_init_post_config_fclose(const MillenniumAtariGemdosSelector62Observation o){if(!session_snapshot_||session_snapshot_->kind!=RuntimeSessionKind::millennium_atari_bootstrap||!millennium_atari_config_consumer_||!native_runtime_memory_)return{false,"Post-config Fclose requires active Millennium Atari consumer"};auto next=*millennium_atari_config_consumer_;auto result=next.observe_game_init_post_config_fclose(o);if(!result.accepted)return result;auto memory=*native_runtime_memory_;auto applied=memory.apply(next.make_game_init_post_config_effect_batch("millennium-atari-post-config-"+std::to_string(o.sequence)));if(!applied.accepted)return{false,applied.error};*millennium_atari_config_consumer_=std::move(next);*native_runtime_memory_=std::move(memory);return{true,{}};}
MillenniumAtariConfigConsumerResult ReleaseRuntimeCoordinator::observe_millennium_atari_game_init_post_config_rts(
    const MillenniumAtariGameInitSecondConfigRtsObservation observation) {
    if (!session_snapshot_
        || session_snapshot_->kind != RuntimeSessionKind::millennium_atari_bootstrap
        || !millennium_atari_config_consumer_) {
        return {false, "Post-config RTS requires active Millennium Atari consumer"};
    }

    auto next_consumer = *millennium_atari_config_consumer_;
    const auto result = next_consumer.observe_game_init_post_config_rts(observation);
    if (!result.accepted) return result;

    // The caller enters MILL22B.INF only when the observed loader RTS returns
    // to its Fread buffer and the loaded entry bytes validate. Keep both
    // session copies private until that cross-session transition succeeds.
    // Other typed return destinations do not assert that the module executed.
    if (observation.return_address == 0x11e00U) {
        if (!millennium_atari_post_config_entry_ || !native_runtime_memory_) {
            return {false, "MILL22B.INF entry state is unavailable at loader return"};
        }
        auto next_entry = *millennium_atari_post_config_entry_;
        const auto entry_result = next_entry.execute_entry_jump(
            *native_runtime_memory_, observation.sequence, observation.return_address);
        if (!entry_result.accepted) return {false, entry_result.error};
        *millennium_atari_post_config_entry_ = std::move(next_entry);
    }

    *millennium_atari_config_consumer_ = std::move(next_consumer);
    return {true, {}};
}

RuntimeLaunchAdmission admit_runtime_launch(ReleaseRuntimeCoordinator& coordinator,
    const std::optional<LaunchRequest>& candidate, const std::vector<ReleaseArchive>& releases) {
    if (!candidate) {
        coordinator.reset();
        return {ReleaseRuntimeAdmission::identity_rejected,
            ReleaseRuntimeRejection::launch_identity};
    }
    const auto resolved = resolve_launch_request_identity(*candidate, releases);
    if (!resolved) {
        coordinator.reset();
        return {ReleaseRuntimeAdmission::identity_rejected,
            ReleaseRuntimeRejection::launch_identity};
    }
    static_cast<void>(coordinator.acquire(*resolved));
    return {coordinator.admission(), coordinator.rejection()};
}

std::unique_ptr<DeuterosAmigaOpening> load_deuteros_amiga_runtime(const ReleaseArchive& release) {
    try { return load_deuteros_amiga_runtime(VerifiedReleaseMedia::open(release)); }
    catch (...) { return {}; }
}

std::unique_ptr<DeuterosAmigaOpening> load_deuteros_amiga_runtime(const VerifiedReleaseMedia& media) {
    const auto& release = media.release();
    if (release.game != Game::deuteros || release.platform != Platform::amiga || release.language != "en") return {};
    constexpr auto clean_system_adf = "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38";
    constexpr auto clean_data_adf = "99909db1e190be02e049084743af44f00e331be6bf2d97b4831ada5fe4c30b4a";
    try {
        const auto main_stage = admit_native_code_image(media,
            "deuteros-amiga-clean-loaded-spans", "deuteros-amiga-clean-main-stage");
        const auto title_stage = admit_native_code_image(media,
            "deuteros-amiga-clean-loaded-spans", "deuteros-amiga-clean-title-handoff");
        if (!main_stage.accepted() || !title_stage.accepted()) return {};
        const auto system_image = media.extract(clean_system_adf);
        const auto data_image = media.extract(clean_data_adf);
        return system_image && data_image
            ? std::make_unique<DeuterosAmigaOpening>(std::move(*system_image), std::move(*data_image))
            : nullptr;
    } catch (...) { return {}; }
}

std::unique_ptr<DeuterosAtariBootstrapSession> load_deuteros_atari_runtime(const ReleaseArchive& release) {
    try { return load_deuteros_atari_runtime(VerifiedReleaseMedia::open(release)); }
    catch (...) { return {}; }
}

std::unique_ptr<DeuterosAtariBootstrapSession> load_deuteros_atari_runtime(const VerifiedReleaseMedia& media) {
    const auto& release = media.release();
    if (release.game != Game::deuteros || release.platform != Platform::atari_st || release.language != "en") return {};
    constexpr auto disk = "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee";
    try {
        const auto first_stage = admit_native_code_image(media,
            "deuteros-atari-replicants-first-stage-linear",
            "deuteros-atari-replicants-first-stage");
        const auto second_stage = admit_native_code_image(media,
            "deuteros-atari-replicants-second-stage-linear",
            "deuteros-atari-replicants-second-stage");
        const auto killer_boot = admit_native_code_image(media,
            "deuteros-atari-killer-boot-linear", "deuteros-atari-killer-boot");
        if (!first_stage.accepted() || !second_stage.accepted() || !killer_boot.accepted()) return {};
        const auto image = media.extract(disk);
        return image ? std::make_unique<DeuterosAtariBootstrapSession>(std::move(*image)) : nullptr;
    } catch (...) { return {}; }
}

std::unique_ptr<MillenniumAmigaBootstrapSession> load_millennium_amiga_runtime(const ReleaseArchive& release) {
    try { return load_millennium_amiga_runtime(VerifiedReleaseMedia::open(release)); }
    catch (...) { return {}; }
}

std::unique_ptr<MillenniumAmigaBootstrapSession> load_millennium_amiga_runtime(const VerifiedReleaseMedia& media) {
    const auto& release = media.release();
    if (release.game != Game::millennium || release.platform != Platform::amiga || release.language != "en") return {};
    constexpr auto adf = "8263e19b431b61c3c34363bb282703476145a45259c94132be82b529ec13b53c";
    try {
        const auto image = media.extract(adf);
        return image ? std::make_unique<MillenniumAmigaBootstrapSession>(std::move(*image)) : nullptr;
    } catch (...) { return {}; }
}

std::unique_ptr<MillenniumAtariBootstrapSession> load_millennium_atari_runtime(const ReleaseArchive& release) {
    try { return load_millennium_atari_runtime(VerifiedReleaseMedia::open(release)); }
    catch (...) { return {}; }
}

std::unique_ptr<MillenniumAtariBootstrapSession> load_millennium_atari_runtime(const VerifiedReleaseMedia& media) {
    const auto& release = media.release();
    if (release.game != Game::millennium || release.platform != Platform::atari_st || release.language != "en") return {};
    constexpr auto disk = "3f090651ee586cf32a3f37f41b748ba36c78799e7bf761b66ddca2352579afe7";
    try {
        const auto image = media.extract(disk);
        if (!image) return {};
        const Fat12Disk volume{std::span<const std::uint8_t>(*image)};
        const auto* executable = volume.find("MILENIUM.TOS");
        return executable ? std::make_unique<MillenniumAtariBootstrapSession>(volume, volume.read(*executable)) : nullptr;
    } catch (...) { return {}; }
}

std::optional<MillenniumDosRuntimeAssets> load_millennium_dos_runtime(
    const ReleaseArchive& release) {
    try { return load_millennium_dos_runtime(VerifiedReleaseMedia::open(release)); }
    catch (...) { return std::nullopt; }
}

std::optional<MillenniumDosRuntimeAssets> load_millennium_dos_runtime(
    const VerifiedReleaseMedia& media) {
    const auto& release = media.release();
    // These profiles are asserted only for the selected DOS language. A
    // caller that selected Amiga, Atari ST, or an unrecognised DOS edition
    // receives no runtime object rather than a scan-order substitute.
    if (release.game != Game::millennium || release.platform != Platform::dos
        || (release.language != "en" && release.language != "es")) return std::nullopt;
    constexpr auto title_lib_sha256 =
        "6bc6484fbea66a8e4eaf61b53d7eeab62a358b2c76a40897cca9f80c861b7678";
    constexpr auto gx_lib_sha256 =
        "4adf9991226deab4749ac07ad637851994f57d11f6dc45f3f5ce862b5bc34c2f";
    constexpr auto initial_save_sha256 =
        "a9b3d77534d3d575012f9553bfed9520edf92a83af408c977e7f0fd226a470e7";
    constexpr auto static_data_sha256 =
        "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d";
    constexpr auto ega640_sha256 =
        "ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a";
    constexpr auto mcga_sha256 =
        "bb5106d7412a9f139b74ffdcacfc4f8dcdf25595aa90565eaec114a4301fb228";
    constexpr auto sound_blaster_sha256 =
        "be5a00e0b71d893a3aeaaa1127b1e5b870fe734dc876e636c6a933b6444f1b72";
    constexpr auto covox_sha256 =
        "99e110b91534206a6b83680a3e11cceadd0e5ddf863560aed53dcbd2c49df7c4";
    constexpr auto ibm_speaker_sha256 =
        "f3224caa43c1149907f852fa98816ed68c489b70f1ba795592d684d4e51f31b1";
    try {
        if (release.language == "es") {
            constexpr auto spanish_image_sha256 =
                "1cb7d399ab22110317b1c7486a575c00895f12a17268d0c984ac264a5695961d";
            const auto image = media.extract(spanish_image_sha256);
            if (!image) return std::nullopt;
            const Fat12Disk disk{std::span<const std::uint8_t>(*image)};
            const auto* title_entry = disk.find("TITLE.LIB");
            const auto* titles_entry = disk.find("TITLES.EXE");
            const auto* static_data_entry = disk.find("2200AD4.BIN");
            if (!title_entry || !titles_entry || !static_data_entry) return std::nullopt;
            auto title_library_bytes = disk.read(*title_entry);
            const auto titles_bytes = disk.read(*titles_entry);
            const auto static_data = disk.read(*static_data_entry);
            static_cast<void>(parse_millennium_dos_spanish_title_presentation_evidence(
                titles_bytes, title_library_bytes));
            const MillenniumDosLib title_lib(std::move(title_library_bytes));
            const auto* p00 = title_lib.find("P00");
            if (!p00) return std::nullopt;
            const auto resource = title_lib.read(*p00);
            const auto bitmap = decode_millennium_dos_bitmap(resource);
            const auto palette = decode_millennium_dos_palette(resource, bitmap);
            return MillenniumDosRuntimeAssets{
                .title = {bitmap.width, bitmap.height,
                    {colorize_millennium_dos_bitmap(bitmap, palette)}},
                .language = "es",
                .gx_canvas = std::nullopt,
                .static_game_data = parse_millennium_dos_game_data(static_data),
                .static_data_evidence = parse_millennium_dos_static_data_evidence(static_data),
                .admitted_celestial_text = admit_all_game_text_from_source(
                    Game::millennium, Platform::dos, "2200AD4.BIN", static_data),
                .admitted_launcher_text = {},
                .voice_bank = std::nullopt,
                .title_flow = std::nullopt,
                .sound_selection = std::nullopt,
                .sound_selection_prompt = std::nullopt,
                .ibm_speaker_driver = std::nullopt,
                .sound_blaster_driver = std::nullopt,
                .covox_driver = std::nullopt,
                .spanish_title_boundary = parse_millennium_dos_spanish_title_boundary(titles_bytes),
                .game_flow = std::nullopt,
                .ega_video_driver = std::nullopt,
                .mcga_video_driver = std::nullopt,
                .initial_save = std::nullopt,
            };
        }
        const auto bytes = media.borrow(title_lib_sha256);
        if (!bytes) return std::nullopt;
        const MillenniumDosLib title_lib(*bytes);
        const auto gx_bytes = media.borrow(gx_lib_sha256);
        const auto titles_code = admit_native_code_image(media,
            "millennium-dos-titles-exe-linear", "millennium-dos-title-flow");
        const auto launcher_code = admit_native_code_image(media,
            "millennium-dos-mill-com-linear", "millennium-dos-launcher");
        const auto game_code = admit_native_code_image(media,
            "millennium-dos-2200ad-exe-linear", "millennium-dos-game-flow");
        const auto initial_save = media.borrow(initial_save_sha256);
        const auto static_data = media.borrow(static_data_sha256);
        const auto ega640 = media.borrow(ega640_sha256);
        const auto mcga = media.borrow(mcga_sha256);
        const auto sound_blaster = media.borrow(sound_blaster_sha256);
        const auto covox = media.borrow(covox_sha256);
        const auto ibm_speaker = media.borrow(ibm_speaker_sha256);
        if (!gx_bytes || !titles_code.accepted() || !launcher_code.accepted()
            || !game_code.accepted() || !initial_save || !static_data || !ega640 || !mcga
            || !sound_blaster || !covox || !ibm_speaker) {
            return std::nullopt;
        }
        // The live presentation admission deliberately uses the same
        // complete, hash-locked P00/P01..P25 model that inspection reports.
        // This keeps SDL from accepting an independently decoded P00 after a
        // later title-patch/profile boundary has ceased to match original
        // media. It still exposes only P00 as the static title frame: patch
        // composition, cadence, title input, and the DOS hand-off remain
        // unproven.
        const auto title_flow = parse_millennium_dos_title_flow(
            titles_code.view->bytes, launcher_code.view->bytes);
        const auto title_presentation = parse_millennium_dos_title_presentation_assets(
            title_lib, title_flow);
        const auto gx_canvas = parse_millennium_dos_gameplay_screen(*gx_bytes);
        const auto sound_selection = parse_millennium_dos_sound_selection(launcher_code.view->bytes);
        const auto sound_selection_prompt = extract_millennium_dos_sound_selection_prompt(
            launcher_code.view->bytes, sound_selection);
        return MillenniumDosRuntimeAssets{
            .title = {title_presentation.base_bitmap.width, title_presentation.base_bitmap.height,
                {title_presentation.base_rgba}},
            .language = "en",
            .gx_canvas = MillenniumDosPreviewAnimation{
                gx_canvas.canvas.width, gx_canvas.canvas.height, {gx_canvas.rgba}},
            .static_game_data = parse_millennium_dos_game_data(*static_data),
            .static_data_evidence = parse_millennium_dos_static_data_evidence(*static_data),
            .admitted_celestial_text = admit_all_game_text_from_source(
                Game::millennium, Platform::dos, "2200AD4.BIN", *static_data),
            .admitted_launcher_text = admit_all_game_text_from_source(
                Game::millennium, Platform::dos, "MILL.COM", launcher_code.view->bytes),
            .voice_bank = parse_millennium_dos_voice_bank(media),
            .title_flow = title_flow,
            .sound_selection = sound_selection,
            .sound_selection_prompt = sound_selection_prompt,
            .ibm_speaker_driver = admit_millennium_dos_sound_driver_leaf(*ibm_speaker),
            .sound_blaster_driver = admit_millennium_dos_sound_driver_leaf(*sound_blaster),
            .covox_driver = admit_millennium_dos_sound_driver_leaf(*covox),
            .spanish_title_boundary = std::nullopt,
            .game_flow = parse_millennium_dos_game_flow(game_code.view->bytes),
            .ega_video_driver = parse_millennium_dos_video_driver(*ega640,
                MillenniumDosVideoDriverKind::ega640),
            .mcga_video_driver = parse_millennium_dos_video_driver(*mcga,
                MillenniumDosVideoDriverKind::mcga),
            .initial_save = MillenniumDosSaveSession(*initial_save),
        };
    } catch (...) {
        return std::nullopt;
    }
}

} // namespace eon
