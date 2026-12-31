#pragma once

#include "engine/deuteros_atari_native_runtime.hpp"
#include "engine/deuteros_atari_physical_raw_reader.hpp"
#include "engine/deuteros_atari_state0_interrupt_service.hpp"
#include "engine/deuteros_atari_state0_initial_sprites.hpp"
#include "engine/deuteros_atari_state0_setscreen.hpp"
#include "engine/deuteros_atari_state0_pass45_46.hpp"
#include "engine/deuteros_atari_state0_pass47_50.hpp"
#include "engine/deuteros_atari_state0_scripted_frame.hpp"
#include "engine/deuteros_atari_state0_wait_frame.hpp"
#include "engine/deuteros_atari_state0_script.hpp"
#include "engine/deuteros_atari_state0_renderer.hpp"
#include "engine/deuteros_atari_post_wait_84.hpp"
#include "engine/deuteros_atari_post_wait_transition.hpp"
#include "engine/deuteros_atari_post_wait_general_script.hpp"
#include "engine/deuteros_atari_post_wait_general_renderer.hpp"
#include "engine/deuteros_atari_post_wait_first_frame.hpp"
#include "engine/deuteros_atari_post_wait_reload.hpp"
#include "engine/deuteros_atari_state0_left_reload.hpp"
#include "engine/deuteros_atari_psg_control.hpp"
#include "engine/deuteros_atari_post_wait_menu.hpp"
#include "engine/deuteros_atari_game_ram_vbl.hpp"
#include "engine/deuteros_atari_reload_vbl_initial_services.hpp"
#include "engine/deuteros_atari_reload_vbl_next_services.hpp"
#include "engine/deuteros_atari_startup_vbl_sound.hpp"
#include "engine/deuteros_atari_startup_vbl_return.hpp"
#include "engine/deuteros_atari_startup_first_text.hpp"
#include "engine/deuteros_atari_startup_second_resource.hpp"
#include "engine/deuteros_atari_startup_score.hpp"
#include "engine/deuteros_atari_startup_setpalette.hpp"
#include "engine/deuteros_atari_startup_resource_1e.hpp"
#include "engine/deuteros_atari_startup_sound_prefix.hpp"
#include "engine/deuteros_atari_startup_sound_dispatch.hpp"
#include "engine/deuteros_atari_startup_tail.hpp"
#include "engine/deuteros_atari_startup_numeric.hpp"
#include "engine/deuteros_atari_startup_clock_map.hpp"
#include "engine/deuteros_atari_startup_sidebar_modal.hpp"
#include "engine/deuteros_atari_startup_production_graphics.hpp"
#include "engine/deuteros_atari_startup_score.hpp"
#include <algorithm>
#include <chrono>
#include <deque>

namespace eon {

struct DeuterosAtariNativeRuntime::State {
    struct PostWaitExitProgress {
        AtariPostWaitExitDispatch dispatch;
        std::array<std::uint16_t, 16> initial_palette;
        std::uint32_t clock_before;
        std::vector<std::uint8_t> sound_after_wait;
        unsigned remaining_vbl;
        bool final_wait;
    };
    std::vector<std::uint8_t> game;
    // The admitted media session owns this verified, read-only view for
    // the lifetime of the native runtime.
    std::span<const std::uint8_t> disk;
    DeuterosAtariVirtualInterruptMemory interrupt_memory{};
    std::array<std::uint8_t, 0x466> sprite_workspace{};
    std::vector<std::uint8_t> front_screen;
    std::optional<DeuterosAtariState0InitialPayload> initial_payload;
    DeuterosAtariVirtualPaletteMemory palette_memory{};
    std::optional<DeuterosAtariPaletteTrap> palette_trap;
    DeuterosAtariVirtualVbl vbl{};
    DeuterosAtariState0VirtualVideo video{};
    DeuterosAtariFirstFrame first_frame{};
    std::array<std::uint8_t, 4 * 0x18> slots{};
    std::array<std::uint8_t, 0x3020> sprite_scratch{};
    std::array<std::uint8_t, 32000> interactive_scratch{};
    DeuterosAtariSpriteCache sprite_cache{};
    std::uint8_t input_gate = 0;
    std::uint16_t mouse_latch = 0;
    std::optional<AtariPostWaitRightTransition> post_wait_pending;
    std::array<std::uint8_t, 6 * 0x18> post_wait_slots{};
    bool post_wait_active = false;
    std::optional<PostWaitExitProgress> post_wait_exit;
    std::optional<AtariPostWaitReload> post_wait_reload;
    std::optional<AtariState0LeftSelection> state0_left_pending;
    std::vector<std::uint8_t> left_reload_prefix;
    std::optional<AtariReloadMenuMachine> menu_machine;
    std::optional<AtariReloadMenuContinuation> menu;
    std::optional<AtariReloadMenuLoad> menu_load;
    std::span<const std::uint8_t> selected_disk2;
    std::optional<AtariReloadRam> reload_ram;
    bool startup_map_blocked = false;
    // Console bytes can arrive faster than the 50 Hz foreground poll.
    std::deque<unsigned> startup_pending_keys;
    std::optional<std::pair<std::uint16_t,std::uint16_t>> startup_mouse_position;
    std::optional<bool> startup_mouse_left;
    // Preserve SDL edges across the modal's separate release and press polls.
    std::deque<bool> startup_modal_buttons;
    std::pair<bool,bool> startup_status_buttons{true,false};
    bool startup_production_wait=false;
    bool startup_training_click_down=false;
    bool startup_teams_active=false;
    bool startup_teams_click_down=false;
    AtariStartupSetpaletteService startup_setpalette;
    std::array<std::uint16_t, 16> startup_display_palette{};
    std::vector<AdmittedGameText> menu_tokens;
    std::optional<DeuterosAtariPsgControl> psg_control;
    std::optional<AtariStartupVblSoundReceipt> startup_psg_receipt;
    // $14a34 advances by four 200 Hz units for each installed VBL.
    std::uint32_t clock_200hz = 0;
    unsigned post_wait_clock = 0;
    std::array<std::uint8_t, 32000> post_wait_scratch{};
    AtariPostWaitSavedBackground post_wait_background;
    DeuterosAtariWaitText english_wait_text;
    AdmittedGameText wait_token;
    std::vector<std::uint8_t> back_screen;
    std::chrono::steady_clock::time_point next_tick;
};

DeuterosAtariNativeRuntime::DeuterosAtariNativeRuntime() = default;
DeuterosAtariNativeRuntime::~DeuterosAtariNativeRuntime() = default;
DeuterosAtariNativeRuntime::DeuterosAtariNativeRuntime(DeuterosAtariNativeRuntime&&) noexcept = default;
DeuterosAtariNativeRuntime& DeuterosAtariNativeRuntime::operator=(DeuterosAtariNativeRuntime&&) noexcept = default;

bool DeuterosAtariNativeRuntime::begin(std::span<const std::uint8_t> disk, std::uint64_t generation) {
    if (snapshot_ || !generation || disk.size() != DeuterosAtariDisk::standard_size
        || to_hex(sha256(disk)) != "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee")
        return false;
    const DeuterosAtariDisk source(disk);
    const auto loader = source.read_sectors(2, 0, 1, 9);
    if (to_hex(sha256(loader)) != "2489256511e857a4a1b20d413b4f869edaae1f4df7f62ce869e324cad40e81d7"
        || loader[0x7f4] || loader[0x7f5] || loader[0x7f6] || loader[0x7f7]
        || loader[0x7fc] || loader[0x7fd] || loader[0x7fe] || loader[0x7ff]
        || to_hex(sha256(std::span(loader).subspan(0xc4, 0x5a))) !=
            "d62d3c7cd2c46da645ec9977a051a2fb53dcaa830d4b4637f05dfa6d9ea5bdb1"
        || to_hex(sha256(std::span(loader).subspan(0x60, 0x4a))) !=
            "a5bec9d04daa8ce600add594f6325030acd2ad8535910dee62497da90d572c90")
        return false;
    const auto screen = read_deuteros_atari_physical_raw_range(disk, 0x9000, 0x7e00);
    const auto game = read_deuteros_atari_physical_raw_range(disk, 0x4800, 0x4800);
    if (!screen || !game || to_hex(sha256(*screen)) !=
        "2be144afa368c55c33b34a4dd11acdbf19404880a2b6c669c0b4bf1503177dcc")
        return false;
    // The source sets A7 to $2478 and forwards the zero state word in D0.
    const auto entry = project_deuteros_atari_state0_game_entry(*game, generation, 0, 0x2478);
    if (!entry) return false;
    // The virtual OS owns these buffers and never installs host vectors.
    std::array<std::uint8_t, 16> vectors{};
    const auto line_a = advance_deuteros_atari_state0_supexec(*game, *entry,
        {generation, true, 0, 0x71100}, vectors);
    if (!line_a) return false;
    std::array<std::uint8_t, 16> line_a_memory{};
    line_a_memory[9] = 0x07;
    line_a_memory[10] = 0xd0;
    line_a_memory[13] = 0x07;
    line_a_memory[14] = 0xd1;
    const auto clock = advance_deuteros_atari_state0_line_a(*game, *line_a,
        {generation, true, line_a_memory});
    if (!clock) return false;
    // The virtual 200 Hz clock starts at zero when this runtime starts.
    const auto interrupt = advance_deuteros_atari_state0_clock(*game, *clock, generation, true, 0);
    if (!interrupt) return false;
    DeuterosAtariVirtualInterruptMemory interrupt_memory{};
    interrupt_memory.generation = generation;
    const auto receipt = advance_deuteros_atari_state0_interrupt_service(*game, *interrupt,
        interrupt_memory, true, {true, true});
    if (!receipt) return false;
    auto dispatch = advance_deuteros_atari_state0_initial_dispatch(*game, disk, *entry,
        *interrupt, *receipt, 0);
    if (!dispatch) return false;
    auto payload = read_deuteros_atari_state0_initial_payload(*game, disk, *dispatch);
    if (!payload) return false;
    const auto wait_text = project_deuteros_atari_wait_text(*game, payload->payload_read, disk, "en", {});
    if (!wait_text) return false;
    const auto wait_tokens = admit_all_game_text_from_source(Game::deuteros, Platform::atari_st,
        "Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].st", disk);
    const auto wait_token = std::find_if(wait_tokens.begin(), wait_tokens.end(),
        [&](const auto& token) { return token.id == wait_text->id; });
    if (wait_token == wait_tokens.end()) return false;
    std::array<std::uint8_t, 0x466> sprite_workspace{};
    std::copy_n(game->begin() + (0x16ee4 - 0x13200), sprite_workspace.size(), sprite_workspace.begin());
    const auto sprites = advance_deuteros_atari_state0_initial_sprites(*game, *dispatch,
        std::span(sprite_workspace).first(0x358));
    if (!sprites) return false;
    DeuterosAtariVirtualPaletteMemory palette_memory{};
    palette_memory.generation = generation;
    std::copy_n(game->begin() + 0x1e2e, palette_memory.objects.size(), palette_memory.objects.begin());
    palette_memory.byte_14a8c = (*game)[0x188c];
    palette_memory.flag_14a8d = (*game)[0x188d];
    const auto palette_trap = advance_deuteros_atari_state0_palette_header(*payload, palette_memory);
    if (!palette_trap) return false;
    if (!complete_deuteros_atari_state0_palette_xbios6(*payload, *palette_trap, true, palette_memory))
        return false;
    // The queue and both screen buffers belong to the virtual display.
    // Installing the callback does not deliver a VBL.
    DeuterosAtariVirtualVbl vbl{generation, 0, 0x7d200, 0, 0};
    const auto vbl_receipt = advance_deuteros_atari_state0_vbl(*game, *payload,
        *palette_trap, true, 0, palette_memory, vbl);
    if (!vbl_receipt) return false;
    std::array<std::uint8_t, 4 * 0x18> slots{};
    std::copy_n(palette_memory.objects.begin() + 2, slots.size(), slots.begin());
    std::vector<std::uint8_t> back_screen(32000);
    const auto counter = static_cast<std::uint16_t>(((*game)[0x2368] << 8U) | (*game)[0x2369]);
    // The cold loader writes $b000 to $25f0 and $71100 to $25f4.
    const auto first_frame = advance_deuteros_atari_state0_first_frame(*game, *payload,
        *vbl_receipt, vbl, palette_memory, counter, 0xb000, 0x71100, 0xb000, slots, back_screen);
    if (!first_frame) return false;
    DeuterosAtariState0VirtualVideo video{};
    video.generation = generation;
    const auto vsync = advance_deuteros_atari_state0_setscreen(*game, *first_frame,
        back_screen, true, video);
    if (!vsync) return false;
    const auto resume = complete_deuteros_atari_state0_vsync(*vsync, true, video);
    if (!resume) return false;
    auto frame = decode_atari_st_colour_frame(AtariStColourMode::low,
        back_screen, palette_memory.display_palette);
    if (!frame) return false;
    auto state = std::make_unique<State>();
    state->game = *game;
    state->disk = disk;
    state->menu_machine = AtariReloadMenuMachine::from_initial_loader(
        disk, 0xb000, 0x71100, video.resolution, AtariRamConfiguration::one_mebibyte());
    if (!state->menu_machine) return false;
    state->menu_tokens = admit_all_game_text_from_source(Game::deuteros, Platform::atari_st,
        "Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].st", disk);
    state->interrupt_memory = interrupt_memory;
    state->sprite_workspace = sprite_workspace;
    state->initial_payload = std::move(payload);
    state->english_wait_text = *wait_text;
    state->wait_token = *wait_token;
    state->palette_memory = palette_memory;
    state->palette_trap = *palette_trap;
    state->vbl = vbl;
    state->video = video;
    state->first_frame = *first_frame;
    state->slots = slots;
    state->back_screen = std::move(back_screen);
    state->front_screen.assign(screen->begin() + 32, screen->begin() + 32 + 32000);
    state->next_tick = std::chrono::steady_clock::now() + std::chrono::milliseconds(20);
    state->clock_200hz = 4;
    state_ = std::move(state);
    snapshot_ = DeuterosAtariNativeRuntimeSnapshot{std::move(*frame), 1, *entry,
        *resume, {0, (*game)[0x374]}};
    return true;
}

bool DeuterosAtariNativeRuntime::advance() {
    if (!state_ || !snapshot_ || !state_->initial_payload)
        return false;
    if (snapshot_->required_workspace_address) return false;
    const auto now = std::chrono::steady_clock::now();
    if (now < state_->next_tick) return false;
    const auto publish_teams_labels=[&](bool panel,bool occupied) {
        const auto teams_label=[](const auto& t) {
            return t.id.starts_with("deuteros.atari.teams.artisan-")
                || t.id.starts_with("deuteros.atari.teams.vacant-");
        };
        std::erase_if(snapshot_->menu_text,teams_label);
        std::erase_if(snapshot_->menu_labels,teams_label);
        if (!panel) return true;
        if (!state_->menu_machine) return false;
        const auto selection=state_->menu_machine->selection_25d8;
        if (selection<1 || selection>3) return false;
        constexpr const char* artisan[]={"deuteros.atari.teams.artisan-en",
            "deuteros.atari.teams.artisan-fr","deuteros.atari.teams.artisan-de"};
        constexpr const char* vacant[]={"deuteros.atari.teams.vacant-en",
            "deuteros.atari.teams.vacant-fr","deuteros.atari.teams.vacant-de"};
        for(unsigned row=0;row<4;++row) {
            const auto id=std::string_view(row==0 && occupied ? artisan[selection-1] : vacant[selection-1]);
            const auto token=std::find_if(state_->menu_tokens.begin(),state_->menu_tokens.end(),
                [&](const auto& t){return t.id==id;});
            if (token==state_->menu_tokens.end()) return false;
            snapshot_->menu_labels.push_back({token->id,88,60+28*row,64,8});
            if (std::none_of(snapshot_->menu_text.begin(),snapshot_->menu_text.end(),
                    [&](const auto& t){return t.id==id;})) snapshot_->menu_text.push_back(*token);
        }
        return true;
    };
    if (state_->post_wait_reload && !state_->menu) {
        if (!state_->menu_machine || snapshot_->presentation_revision == UINT64_MAX) return false;
        auto menu = AtariReloadMenuContinuation::begin(state_->disk, *state_->post_wait_reload, *state_->menu_machine);
        if (!menu) return false;
        menu->menu().poll(); // The source first observes a released key.
        const auto& overlay = menu->menu().overlay(false);
        auto frame = decode_atari_st_colour_frame(AtariStColourMode::low, overlay.screen, menu->menu().palette());
        if (!frame) return false;
        std::vector<DeuterosAtariMenuLabel> labels;
        std::vector<AdmittedGameText> tokens;
        for (const auto& label : overlay.labels) {
            const auto token = std::find_if(state_->menu_tokens.begin(), state_->menu_tokens.end(),
                [&](const auto& item) { return item.id == label.key; });
            if (token == state_->menu_tokens.end()) return false;
            labels.push_back({std::string(label.key), label.x, label.y, label.width, label.height});
            tokens.push_back(*token);
        }
        snapshot_->frame = std::move(*frame);
        snapshot_->display_palette = menu->menu().palette();
        snapshot_->wait_text.reset();
        snapshot_->menu_phase = DeuterosAtariMenuPhase::language;
        snapshot_->menu_labels = std::move(labels);
        snapshot_->menu_text = std::move(tokens);
        snapshot_->stop_before_address = 0x27b28;
        ++snapshot_->presentation_revision;
        state_->menu = std::move(menu);
        return true;
    }
    if (state_->menu) {
        auto& menu = *state_->menu;
        if (snapshot_->menu_phase == DeuterosAtariMenuPhase::language && menu.menu().selection()) {
            if (!menu.begin_choice()) return false;
            std::vector<AdmittedGameText> tokens;
            for (const auto id : {"deuteros.atari.prompt.insert-deuteros",
                    "deuteros.atari.prompt.data-disk-drive", "deuteros.atari.prompt.press-any-key"}) {
                const auto token = std::find_if(state_->menu_tokens.begin(), state_->menu_tokens.end(),
                    [&](const auto& item) { return item.id == id; });
                if (token == state_->menu_tokens.end()) return false;
                tokens.push_back(*token);
            }
            snapshot_->menu_phase = DeuterosAtariMenuPhase::disk_prompt;
            snapshot_->stop_before_address = 0x279aa;
            snapshot_->menu_labels.clear();
            snapshot_->menu_text = std::move(tokens);
            static_cast<void>(menu.poll_disk_key(false));
            return true;
        }
        if (state_->menu_load && snapshot_->menu_phase == DeuterosAtariMenuPhase::disk_prompt) {
            if (!state_->post_wait_reload || state_->selected_disk2.empty()) return false;
            auto ram = AtariReloadRam::from_cold_reload(state_->disk, *state_->post_wait_reload,
                0x800, state_->clock_200hz);
            if (!ram || !AtariReloadMediaProjection::apply_menu(*ram, state_->disk,
                    state_->selected_disk2, *state_->menu_load)
                || !AtariReloadVblPrefix::install_from_source(*ram)
                || !AtariReloadMediaProjection::apply_graphics(*ram, state_->selected_disk2,
                    *state_->menu_load)) return false;
            state_->reload_ram = std::move(ram);
            snapshot_->menu_phase = DeuterosAtariMenuPhase::source_boundary;
            snapshot_->stop_before_address = 0x171a2;
            snapshot_->menu_text.clear();
            state_->menu_machine->selection_25d8 = static_cast<std::uint16_t>(state_->menu_load->selection);
            state_->menu_machine->workspace_25dc = 0xc8000;
            return true;
        }
        if (snapshot_->menu_phase == DeuterosAtariMenuPhase::source_boundary
            && state_->reload_ram && state_->menu_machine
            && snapshot_->stop_before_address == 0x171a2) {
            // These receipts cover the foreground text state and the
            // directly written pixels. Other preamble services and a full
            // screen remain unowned. Do not present a partial screen.
            auto next = *state_->reload_ram;
            const auto& machine = *state_->menu_machine;
            if (!AtariStartupFirstTextProjection::project_prelude(next, machine)
                || !AtariStartupEntryProjection::project(next, machine.ram)
                || !AtariStartupFirstResourceProjection::project(next, machine)
                || !AtariStartupSecondResourceProjection::project(next)
                || !AtariStartupCursorEnableProjection::before_vbl(next)) return false;
            const auto text=AtariStartupFirstTextProjection::project_string_pass(next);
            if (!text) return false;
            state_->reload_ram = std::move(next);
            snapshot_->stop_before_address = text->stop_before;
            // Eon delivers the next host VBL at this foreground checkpoint.
            // This scheduling policy does not assert original CPU cycle timing.
            state_->next_tick = now + std::chrono::milliseconds(20);
            return true;
        }
        if (snapshot_->menu_phase == DeuterosAtariMenuPhase::source_boundary
            && state_->reload_ram && !snapshot_->vbl_projection
            && snapshot_->stop_before_address == 0x18fc6) {
            auto next=*state_->reload_ram;
            const auto receipt=AtariReloadVblInitialServices::deliver(next);
            const auto clock=next.read(0x18850,4);
            if(!receipt || !clock) return false;
            const auto elapsed=(static_cast<std::uint32_t>((*clock)[0])<<24U)
                | (static_cast<std::uint32_t>((*clock)[1])<<16U)
                | (static_cast<std::uint32_t>((*clock)[2])<<8U) | (*clock)[3];
            state_->reload_ram=std::move(next);
            snapshot_->vbl_projection=DeuterosAtariVblProjection{
                receipt->stop_before_address,elapsed,receipt->prefix.d1_low,
                receipt->prefix.palette_ffff825c,0x18fc6};
            snapshot_->stop_before_address=receipt->stop_before_address;
            // The callback remains pending. No foreground service may run
            // until the remaining source services and RTE are modeled.
            return true;
        }
        if (snapshot_->menu_phase == DeuterosAtariMenuPhase::source_boundary
            && state_->reload_ram && snapshot_->vbl_projection
            && snapshot_->stop_before_address == 0x18952) {
            auto next=*state_->reload_ram;
            const auto receipt=AtariReloadVblNextServices::project(next);
            if(!receipt) return false;
            state_->reload_ram=std::move(next);
            snapshot_->stop_before_address=receipt->stop_before_address;
            snapshot_->vbl_projection->stop_before_address=receipt->stop_before_address;
            // The sound service and interrupt return remain pending.
            return true;
        }
        if (snapshot_->menu_phase == DeuterosAtariMenuPhase::source_boundary
            && state_->reload_ram && snapshot_->vbl_projection
            && snapshot_->stop_before_address == 0x18a26 && !state_->startup_psg_receipt) {
            auto next=*state_->reload_ram;
            auto receipt=AtariStartupVblSoundProjection::project(next);
            if(!receipt) return false;
            state_->reload_ram=std::move(next);
            snapshot_->stop_before_address=receipt->stop_before_address;
            snapshot_->vbl_projection->stop_before_address=receipt->stop_before_address;
            state_->startup_psg_receipt=std::move(receipt);
            // The PSG bus journal is owned. Sound synthesis and the
            // remaining source input services are still unprojected.
            return true;
        }
        if (snapshot_->menu_phase == DeuterosAtariMenuPhase::source_boundary
            && state_->reload_ram && snapshot_->vbl_projection
            && snapshot_->stop_before_address == 0x18a2c) {
            auto next = *state_->reload_ram;
            const auto resumed = AtariStartupVblReturnProjection::project(next);
            if (!resumed || *resumed != snapshot_->vbl_projection->foreground_resume_address) return false;
            state_->reload_ram = std::move(next);
            snapshot_->stop_before_address = *resumed;
            snapshot_->vbl_projection->stop_before_address = *resumed;
            return true;
        }
        if (snapshot_->menu_phase == DeuterosAtariMenuPhase::source_boundary
            && state_->reload_ram && snapshot_->vbl_projection
            && snapshot_->stop_before_address == 0x18fc6) {
            auto next = *state_->reload_ram;
            if (!AtariStartupFirstTextProjection::project_compressed_pass(next)) return false;
            state_->reload_ram = std::move(next);
            snapshot_->stop_before_address = 0x18fd6;
            return true;
        }
        if (snapshot_->menu_phase == DeuterosAtariMenuPhase::source_boundary
            && state_->reload_ram && snapshot_->stop_before_address == 0x18fd6) {
            auto next = *state_->reload_ram;
            auto service = state_->startup_setpalette;
            if (!AtariStartupScoreProjection::prepare(next)
                || !AtariStartupSpriteDrawProjection::project(next)
                || !AtariStartupScoreProjection::project(next)
                || !AtariStartupSpriteDrawProjection::project_repeat(next)) return false;
            const auto palette = AtariStartupPaletteProjection::project(next);
            if (!palette || !service.request(next, *palette)
                || !AtariStartupResource1eProjection::project(next)) return false;
            const auto sound = AtariStartupSoundPrefixProjection::project(next);
            if (!sound) return false;
            state_->reload_ram = std::move(next);
            state_->startup_setpalette = std::move(service);
            snapshot_->stop_before_address = sound->stop_before;
            snapshot_->startup_palette_pending = true;
            state_->next_tick = now + std::chrono::milliseconds(20);
            return true;
        }
        if (snapshot_->menu_phase == DeuterosAtariMenuPhase::source_boundary
            && state_->reload_ram && state_->startup_setpalette.pending()) {
            // Deliver the retained XBIOS 6 table on the next host VBL.
            // The displayed menu remains unchanged until a complete frame is owned.
            if (!state_->startup_setpalette.on_vbl(*state_->reload_ram, state_->startup_display_palette))
                return false;
            snapshot_->startup_palette_pending = false;
            snapshot_->startup_palette_delivered = true;
            return true;
        }
        if (snapshot_->menu_phase == DeuterosAtariMenuPhase::source_boundary
            && state_->reload_ram && snapshot_->startup_palette_delivered
            && snapshot_->stop_before_address == 0x29fe2) {
            // These source-bound calls copy control tables only. No PSG
            // synthesis or complete frame is implied by the receipt.
            auto next = *state_->reload_ram;
            for (const auto input : {0U, 0x36U, 0x37U})
                if (!AtariStartupSoundDispatchProjection::project_next(next, input)) return false;
            if (!AtariStartupSoundDispatchProjection::project_counter(next)) return false;
            state_->reload_ram = std::move(next);
            snapshot_->stop_before_address = 0x18eaa;
            return true;
        }
        if (snapshot_->menu_phase == DeuterosAtariMenuPhase::source_boundary
            && state_->reload_ram && snapshot_->stop_before_address == 0x18eaa) {
            auto next = *state_->reload_ram;
            if (!AtariStartupPostResourcePrefixProjection::project(next)
                || !AtariStartupTailProjection::project(next)
                || !AtariStartupScoreProjection::project_repeat(next)) return false;
            state_->reload_ram = std::move(next);
            snapshot_->stop_before_address = 0x18f58;
            return true;
        }
        if (snapshot_->menu_phase == DeuterosAtariMenuPhase::source_boundary
            && state_->reload_ram && snapshot_->stop_before_address == 0x18f58) {
            auto next = *state_->reload_ram;
            const auto numeric = AtariStartupNumericProjection::project(next);
            if (!numeric) return false;
            state_->reload_ram = std::move(next);
            snapshot_->stop_before_address = numeric->stop_before_address;
            return true;
        }
        if (snapshot_->menu_phase == DeuterosAtariMenuPhase::source_boundary
            && state_->reload_ram && snapshot_->stop_before_address == 0x171e4) {
            auto next = *state_->reload_ram;
            const auto clock = AtariStartupClockSeedProjection::project(next);
            if (!clock) return false;
            state_->reload_ram = std::move(next);
            snapshot_->stop_before_address = clock->stop_before_address;
            return true;
        }
        if (snapshot_->menu_phase == DeuterosAtariMenuPhase::source_boundary
            && state_->reload_ram && snapshot_->stop_before_address == 0x26466
            && !state_->startup_map_blocked) {
            auto next = *state_->reload_ram;
            const auto cursor = AtariStartupClockMapProjection::project_map(next);
            if (!cursor) {
                // Retrying unchanged foreground state cannot establish
                // missing RNG ownership or complete the pending VBL service.
                state_->startup_map_blocked = true;
                return false;
            }
            state_->reload_ram = std::move(next);
            snapshot_->stop_before_address = cursor->stop_before_address;
            return true;
        }
        if (snapshot_->menu_phase == DeuterosAtariMenuPhase::source_boundary
            && state_->reload_ram && snapshot_->stop_before_address == 0x17224) {
            auto next=*state_->reload_ram;
            if (!AtariStartupMapToCursorProjection::project_foreground_text(next)) return false;
            const auto layout=AtariStartupMapToCursorProjection::foreground_labels(next);
            if (!layout) return false;
            std::vector<DeuterosAtariMenuLabel> labels;
            std::vector<AdmittedGameText> tokens;
            for (const auto& cell:*layout) {
                const auto token=std::find_if(state_->menu_tokens.begin(),state_->menu_tokens.end(),
                    [&](const auto& item) { return item.id==cell.id; });
                const auto source=next.read(cell.source,cell.width/8U);
                if (token==state_->menu_tokens.end() || !source
                    || !std::equal(source->begin(),source->end(),token->original_text.begin(),
                        token->original_text.end(),[](std::uint8_t a,char b) {
                            return a==static_cast<unsigned char>(b);
                        })) return false;
                labels.push_back({cell.id,cell.x,cell.y,cell.width,cell.height});
                tokens.push_back(*token);
            }
            const auto screen=next.read(0x71100,32000);
            if (!screen || snapshot_->presentation_revision==UINT64_MAX) return false;
            auto frame=decode_atari_st_colour_frame(AtariStColourMode::low,*screen,state_->startup_display_palette);
            if (!frame) return false;
            snapshot_->frame=std::move(*frame);
            snapshot_->menu_labels=std::move(labels);
            snapshot_->menu_text=std::move(tokens);
            ++snapshot_->presentation_revision;
            state_->reload_ram=std::move(next);
            snapshot_->stop_before_address=0x1722a;
            return true;
        }
        if (snapshot_->menu_phase == DeuterosAtariMenuPhase::source_boundary
            && state_->reload_ram && snapshot_->stop_before_address == 0x1722a) {
            auto next=*state_->reload_ram;
            if (state_->startup_teams_active) {
                if (!AtariStartupMapToCursorProjection::project_foreground_clock_tick(next)) return false;
                bool changed=false;
                if (state_->startup_mouse_position) {
                    const auto [x,y]=*state_->startup_mouse_position;
                    if (!AtariStartupSidebarModalProjection::move_teams_cursor(next,x,y)) return false;
                    const auto action=next.read(0x1a3f6,4);
                    if (!action || !state_->menu_machine) return false;
                    const auto selection=state_->menu_machine->selection_25d8;
                    if (selection<1 || selection>3) return false;
                    const unsigned code=(*action)[3];
                    const char* prefix=code==18 ? "deuteros.atari.sidebar.bay-"
                        : code==174 ? "deuteros.atari.teams.assign-"
                        : code==129 ? "deuteros.atari.teams.remove-crew-"
                        : code==15 ? "deuteros.atari.sidebar.training-"
                        : code==13 ? "deuteros.atari.sidebar.production-"
                        : code==26 ? "deuteros.atari.sidebar.advance-time-" : "";
                    snapshot_->sidebar_text.reset();
                    if (*prefix) {
                        const std::string id=std::string(prefix)+(selection==1 ? "en" : selection==2 ? "fr" : "de");
                        const auto token=std::find_if(state_->menu_tokens.begin(),state_->menu_tokens.end(),
                            [&](const auto& t){return t.id==id;});
                        if (token==state_->menu_tokens.end()) return false;
                        snapshot_->sidebar_text=*token;
                    }
                    changed=true;
                }
                if (state_->startup_mouse_left) {
                    const bool left=*state_->startup_mouse_left;
                    if (!AtariStartupMapToCursorProjection::project_foreground_left_state(next,left)) return false;
                    if (left && !state_->startup_teams_click_down) {
                        const auto action=next.read(0x1a3f6,4);
                        if (!action) return false;
                        if ((*action)[3]==174) {
                            if (!AtariStartupSidebarModalProjection::click_first_bay(next)
                                || !publish_teams_labels(true,false)) return false;
                            changed=true;
                        } else if ((*action)[3]==13) {
                            if (!AtariStartupSidebarModalProjection::dispatch_production(next)
                                || !publish_teams_labels(false,false)) return false;
                            state_->startup_teams_active=false;
                            state_->startup_production_wait=true;
                            state_->startup_status_buttons={true,false};
                            snapshot_->stop_before_address=0x1cdb4;
                            snapshot_->sidebar_text.reset();
                            changed=true;
                        } else if ((*action)[3]==15) {
                            if (!AtariStartupSidebarModalProjection::open_training(next)
                                || !publish_teams_labels(false,false)) return false;
                            state_->startup_teams_active=false;
                            state_->startup_training_click_down=true;
                            snapshot_->stop_before_address=0x1c10c;
                            snapshot_->sidebar_text.reset();
                            changed=true;
                        } else if ((*action)[3]==26) {
                            if (!AtariStartupMapToCursorProjection::project_foreground_clock_tick(next)
                                || !AtariStartupSidebarModalProjection::enter(next)
                                || !publish_teams_labels(false,false)) return false;
                            state_->startup_teams_active=false;
                            snapshot_->stop_before_address=0x1c10c;
                            snapshot_->sidebar_text.reset();
                            changed=true;
                        }
                    }
                    state_->startup_teams_click_down=left;
                }
                if (changed) {
                    const auto screen=next.read(0x71100,32000);
                    if (!screen || snapshot_->presentation_revision==UINT64_MAX) return false;
                    auto frame=decode_atari_st_colour_frame(AtariStColourMode::low,*screen,
                        state_->startup_display_palette);
                    if (!frame) return false;
                    snapshot_->frame=std::move(*frame); ++snapshot_->presentation_revision;
                }
                state_->startup_mouse_left.reset(); state_->startup_mouse_position.reset();
                state_->reload_ram=std::move(next);
                state_->next_tick=now+std::chrono::milliseconds(20);
                return true;
            }
            if (state_->startup_mouse_left
                && !AtariStartupMapToCursorProjection::project_foreground_left_state(next,*state_->startup_mouse_left))
                return false;
            const bool moved=state_->startup_mouse_position.has_value();
            if (moved) {
                const auto [x,y]=*state_->startup_mouse_position;
                if (!AtariStartupCursorProjection::project_move(next,x,y)) return false;
            }
            if (state_->startup_mouse_left && *state_->startup_mouse_left) {
                const auto action=next.read(0x1a3f6,4);
                const auto panel=next.read(0x1a416,4);
                const bool training_panel=panel && (*panel)[0]==0 && (*panel)[1]==1
                    && (*panel)[2]==0x97 && (*panel)[3]==0x1a;
                if (action && (*action)[3]==18) {
                    const auto bay_count=next.read(0x11e0a,2);
                    if (!bay_count) return false;
                    if (!AtariStartupSidebarModalProjection::open_teams(next)
                        || snapshot_->presentation_revision==UINT64_MAX
                        || !publish_teams_labels(true,(*bay_count)[0] || (*bay_count)[1])) return false;
                    const auto production_label=[](const auto& t) {
                        return t.id.starts_with("deuteros.atari.production.apprentice-")
                            || t.id.starts_with("deuteros.atari.production.none-");
                    };
                    std::erase_if(snapshot_->menu_text,production_label);
                    std::erase_if(snapshot_->menu_labels,production_label);
                    const auto screen=next.read(0x71100,32000);
                    if (!screen) return false;
                    auto frame=decode_atari_st_colour_frame(AtariStColourMode::low,*screen,
                        state_->startup_display_palette);
                    if (!frame) return false;
                    snapshot_->frame=std::move(*frame); ++snapshot_->presentation_revision;
                    snapshot_->sidebar_text.reset();
                    state_->startup_teams_active=true; state_->startup_teams_click_down=true;
                    state_->startup_mouse_position.reset(); state_->startup_mouse_left.reset();
                    state_->reload_ram=std::move(next);
                    state_->next_tick=now+std::chrono::milliseconds(20);
                    return true;
                }
                if (action && (*action)[3]==15) {
                    if (!AtariStartupSidebarModalProjection::open_training(next)
                        || !AtariStartupMapToCursorProjection::project_foreground_left_state(next,false)
                        || snapshot_->presentation_revision==UINT64_MAX) return false;
                    const auto screen=next.read(0x71100,32000);
                    if (!screen) return false;
                    auto frame=decode_atari_st_colour_frame(
                        AtariStColourMode::low,*screen,state_->startup_display_palette);
                    if (!frame) return false;
                    snapshot_->frame=std::move(*frame);
                    ++snapshot_->presentation_revision;
                    snapshot_->sidebar_text.reset();
                    state_->startup_training_click_down=true;
                    state_->startup_mouse_position.reset();
                    state_->startup_mouse_left.reset();
                    state_->reload_ram=std::move(next);
                    state_->next_tick=now+std::chrono::milliseconds(20);
                    return true;
                }
                if (training_panel && action && ((*action)[3]==44 || (*action)[3]==43)) {
                    if (!state_->startup_training_click_down) {
                        const auto index=next.read(0x1a402,2);
                        if (!index || !AtariStartupSidebarModalProjection::click_training_recruit(
                                next,(*action)[3]==43,(*index)[1]==27 || (*index)[1]==28)
                            || snapshot_->presentation_revision==UINT64_MAX) return false;
                        const auto screen=next.read(0x71100,32000);
                        if (!screen) return false;
                        auto frame=decode_atari_st_colour_frame(
                            AtariStColourMode::low,*screen,state_->startup_display_palette);
                        if (!frame) return false;
                        snapshot_->frame=std::move(*frame);
                        ++snapshot_->presentation_revision;
                        state_->startup_training_click_down=true;
                    }
                    if (!AtariStartupMapToCursorProjection::project_foreground_left_state(next,false)) return false;
                    state_->startup_mouse_left.reset();
                    state_->startup_mouse_position.reset();
                    state_->reload_ram=std::move(next);
                    state_->next_tick=now+std::chrono::milliseconds(20);
                    return true;
                }
                if (action && (*action)[3]==13) {
                    if (!AtariStartupSidebarModalProjection::dispatch_production(next)) return false;
                    state_->startup_production_wait=true;
                    state_->startup_status_buttons={true,false};
                    state_->startup_mouse_position.reset();
                    state_->startup_mouse_left.reset();
                    snapshot_->sidebar_text.reset();
                    state_->reload_ram=std::move(next);
                    snapshot_->stop_before_address=0x1cdb4;
                    state_->next_tick=now+std::chrono::milliseconds(20);
                    return true;
                }
                if (action && (*action)[3]==173) {
                    if (!AtariStartupSidebarModalProjection::send_first_team_to_bay(next)) return false;
                    state_->startup_production_wait=true;
                    state_->startup_status_buttons={true,false};
                    state_->startup_mouse_position.reset();
                    state_->startup_mouse_left.reset();
                    snapshot_->sidebar_text.reset();
                    state_->reload_ram=std::move(next);
                    snapshot_->stop_before_address=0x1cdb4;
                    state_->next_tick=now+std::chrono::milliseconds(20);
                    return true;
                }
                if (action && (*action)[3]==82) {
                    if (!AtariStartupSidebarModalProjection::order_first_production_team(next)) return false;
                    state_->startup_production_wait=true;
                    state_->startup_status_buttons={true,false};
                    state_->startup_mouse_position.reset();
                    state_->startup_mouse_left.reset();
                    snapshot_->sidebar_text.reset();
                    state_->reload_ram=std::move(next);
                    snapshot_->stop_before_address=0x1cdb4;
                    state_->next_tick=now+std::chrono::milliseconds(20);
                    return true;
                }
                if (action && (*action)[3]==26) {
                    if (!AtariStartupMapToCursorProjection::project_foreground_clock_tick(next)
                        || !AtariStartupSidebarModalProjection::enter(next)
                        || snapshot_->presentation_revision==UINT64_MAX) return false;
                    const auto screen=next.read(0x71100,32000);
                    if (!screen) return false;
                    auto frame=decode_atari_st_colour_frame(
                        AtariStColourMode::low,*screen,state_->startup_display_palette);
                    if (!frame) return false;
                    snapshot_->frame=std::move(*frame);
                    ++snapshot_->presentation_revision;
                    snapshot_->stop_before_address=0x1c10c;
                    state_->startup_mouse_position.reset();
                    state_->startup_mouse_left.reset();
                    state_->reload_ram=std::move(next);
                    state_->next_tick=now+std::chrono::milliseconds(20);
                    return true;
                }
            }
            if (state_->startup_mouse_left && !*state_->startup_mouse_left)
                state_->startup_training_click_down=false;
            if (!AtariStartupMapToCursorProjection::project_foreground_idle_services(next)
                && !AtariStartupMapToCursorProjection::project_foreground_repeat_services(next)) return false;
            const auto action=next.read(0x1a3f6,4);
            if (!action) return false;
            const bool sidebar_active=(*action)[3]==26 || (*action)[3]==13 || (*action)[3]==15 || (*action)[3]==18
                || (*action)[3]==44 || (*action)[3]==43 || (*action)[3]==173 || (*action)[3]==82;
            std::optional<AdmittedGameText> sidebar;
            if (sidebar_active) {
                if (!state_->menu_machine) return false;
                const auto selection=state_->menu_machine->selection_25d8;
                if (selection<1 || selection>3) return false;
                const std::string_view language=selection==1 ? "en" : selection==2 ? "fr" : "de";
                const auto token=std::find_if(state_->menu_tokens.begin(),state_->menu_tokens.end(),
                    [&](const auto& t) { return t.id.starts_with((*action)[3]==15 ? "deuteros.atari.sidebar.training-"
                        : (*action)[3]==44 ? "deuteros.atari.training.recruit-"
                        : (*action)[3]==43 ? "deuteros.atari.training.return-to-pool-"
                        : (*action)[3]==173 ? "deuteros.atari.sidebar.send-team-to-bay-"
                        : (*action)[3]==82 ? "deuteros.atari.sidebar.resource-mining-rig-"
                        : (*action)[3]==13 ? "deuteros.atari.sidebar.production-"
                        : (*action)[3]==18 ? "deuteros.atari.sidebar.bay-" : "deuteros.atari.sidebar.advance-time-")
                        && t.source_language==language; });
                if (token==state_->menu_tokens.end()) return false;
                sidebar=*token;
            }
            if (moved || sidebar_active!=snapshot_->sidebar_text.has_value()) {
                const auto screen=next.read(0x71100,32000);
                if (!screen || snapshot_->presentation_revision==UINT64_MAX) return false;
                auto frame=decode_atari_st_colour_frame(AtariStColourMode::low,*screen,state_->startup_display_palette);
                if (!frame) return false;
                snapshot_->frame=std::move(*frame);
                ++snapshot_->presentation_revision;
                state_->startup_mouse_position.reset();
            }
            snapshot_->sidebar_text=std::move(sidebar);
            state_->startup_mouse_left.reset();
            state_->reload_ram=std::move(next);
            snapshot_->stop_before_address=0x17236;
            return true;
        }
        if (snapshot_->menu_phase == DeuterosAtariMenuPhase::source_boundary
            && state_->reload_ram && snapshot_->stop_before_address==0x1cdb4) {
            // The original has requested a new palette and drawn its first
            // two resources. Keep the last complete frame until the remaining
            // foreground services and palette delivery are owned.
            auto next=*state_->reload_ram;
            if (!AtariStartupProductionGraphicsProjection::project_palette_request(next)
                || !AtariStartupProductionGraphicsProjection::project_prefix(next)) return false;
            state_->reload_ram=std::move(next);
            snapshot_->stop_before_address=0x1cdd2;
            // Setpalette retains the table until the next 50 Hz VBL.
            state_->next_tick=now+std::chrono::milliseconds(20);
            return true;
        }
        if (snapshot_->menu_phase == DeuterosAtariMenuPhase::source_boundary
            && state_->reload_ram && snapshot_->stop_before_address==0x1cdd2) {
            auto next=*state_->reload_ram;
            if (!AtariStartupProductionGraphicsProjection::project_initial_sprite(next)
                || !AtariStartupProductionGraphicsProjection::project_next_resource(next)) return false;
            state_->reload_ram=std::move(next);
            snapshot_->stop_before_address=0x1cdf6;
            return true;
        }
        if (snapshot_->menu_phase == DeuterosAtariMenuPhase::source_boundary
            && state_->reload_ram && snapshot_->stop_before_address==0x1cdf6) {
            if (!AtariStartupProductionGraphicsProjection::project_record_marker(*state_->reload_ram))
                return false;
            snapshot_->stop_before_address=0x1ce2e;
            return true;
        }
        if (snapshot_->menu_phase == DeuterosAtariMenuPhase::source_boundary
            && state_->reload_ram && snapshot_->stop_before_address==0x1ce2e) {
            if (!AtariStartupProductionGraphicsProjection::project_record_clear_and_panel(*state_->reload_ram))
                return false;
            snapshot_->stop_before_address=0x1ce5c;
            return true;
        }
        if (snapshot_->menu_phase == DeuterosAtariMenuPhase::source_boundary
            && state_->reload_ram && snapshot_->stop_before_address==0x1ce5c) {
            if (!AtariStartupProductionGraphicsProjection::project_default_panel(*state_->reload_ram))
                return false;
            snapshot_->stop_before_address=0x1cef0;
            return true;
        }
        if (snapshot_->menu_phase == DeuterosAtariMenuPhase::source_boundary
            && state_->reload_ram && snapshot_->stop_before_address==0x1cef0) {
            const auto occupied=state_->reload_ram->read(0x11dc6,2);
            if (!occupied) return false;
            const auto label=(*occupied)[0] || (*occupied)[1]
                ? AtariStartupProductionGraphicsProjection::project_occupied_label(*state_->reload_ram)
                : AtariStartupProductionGraphicsProjection::project_default_label(*state_->reload_ram);
            if (!label)
                return false;
            snapshot_->stop_before_address=0x1d268;
            return true;
        }
        if (snapshot_->menu_phase == DeuterosAtariMenuPhase::source_boundary
            && state_->reload_ram && snapshot_->stop_before_address==0x1d268) {
            if (!AtariStartupProductionGraphicsProjection::project_default_return(*state_->reload_ram))
                return false;
            snapshot_->stop_before_address=0x1d29a;
            return true;
        }
        if (snapshot_->menu_phase == DeuterosAtariMenuPhase::source_boundary
            && state_->reload_ram && snapshot_->stop_before_address==0x1d29a) {
            if (!AtariStartupProductionGraphicsProjection::project_default_resume(*state_->reload_ram))
                return false;
            snapshot_->stop_before_address=0x1a552;
            return true;
        }
        if (snapshot_->menu_phase == DeuterosAtariMenuPhase::source_boundary
            && state_->reload_ram && snapshot_->stop_before_address==0x1a552) {
            if (!state_->menu_machine || snapshot_->presentation_revision==UINT64_MAX) return false;
            const auto selection=state_->menu_machine->selection_25d8;
            if (selection<1 || selection>3) return false;
            constexpr const char* empty_ids[]={"deuteros.atari.production.none-en",
                "deuteros.atari.production.none-fr","deuteros.atari.production.none-de"};
            constexpr const char* occupied_ids[]={"deuteros.atari.production.apprentice-en",
                "deuteros.atari.production.apprentice-fr","deuteros.atari.production.apprentice-de"};
            const auto count=state_->reload_ram->read(0x11dc6,2);
            if (!count) return false;
            const bool occupied=(*count)[0] || (*count)[1];
            const auto& ids=occupied ? occupied_ids : empty_ids;
            const auto token=std::find_if(state_->menu_tokens.begin(),state_->menu_tokens.end(),
                [&](const auto& t){return t.id==ids[selection-1];});
            const auto palette=AtariStartupProductionGraphicsProjection::display_palette(*state_->reload_ram);
            const auto screen=state_->reload_ram->read(0x71100,32000);
            if (token==state_->menu_tokens.end() || !palette || !screen) return false;
            auto frame=decode_atari_st_colour_frame(AtariStColourMode::low,*screen,*palette);
            if (!frame) return false;
            snapshot_->frame=std::move(*frame);
            const auto obsolete=[&](const auto& t) {
                return occupied ? t.id.starts_with("deuteros.atari.production.none-")
                    : t.id.starts_with("deuteros.atari.production.apprentice-");
            };
            std::erase_if(snapshot_->menu_text,obsolete);
            std::erase_if(snapshot_->menu_labels,[&](const auto& l) {
                return occupied ? l.id.starts_with("deuteros.atari.production.none-")
                    : l.id.starts_with("deuteros.atari.production.apprentice-");
            });
            if (std::none_of(snapshot_->menu_text.begin(),snapshot_->menu_text.end(),
                    [&](const auto& t){return t.id==token->id;})) {
                snapshot_->menu_labels.push_back(occupied
                    ? DeuterosAtariMenuLabel{token->id,232,164,selection==1 ? 80U : 64U,8}
                    : DeuterosAtariMenuLabel{token->id,248,156,selection==1 ? 64U : 40U,8});
                snapshot_->menu_text.push_back(*token);
            }
            ++snapshot_->presentation_revision;
            state_->startup_display_palette=*palette;
            snapshot_->stop_before_address=0x16e78;
            state_->next_tick=now+std::chrono::milliseconds(20);
            return true;
        }
        if (snapshot_->menu_phase == DeuterosAtariMenuPhase::source_boundary
            && state_->reload_ram && snapshot_->stop_before_address==0x1a4f8) {
            if (!state_->menu_machine || snapshot_->presentation_revision==UINT64_MAX) return false;
            const auto selection=state_->menu_machine->selection_25d8;
            if (selection<1 || selection>3) return false;
            const std::string_view language=selection==1 ? "en" : selection==2 ? "fr" : "de";
            const auto token=std::find_if(state_->menu_tokens.begin(),state_->menu_tokens.end(),
                [&](const auto& t) { return t.id.starts_with("deuteros.atari.status.earth-")
                    && t.source_language==language; });
            const auto city=std::find_if(state_->menu_tokens.begin(),state_->menu_tokens.end(),
                [&](const auto& t) { return t.id.starts_with("deuteros.atari.status.city-")
                    && t.source_language==language; });
            if (token==state_->menu_tokens.end() || city==state_->menu_tokens.end()) return false;
            auto next=*state_->reload_ram;
            if (!AtariStartupSidebarModalProjection::earth_status(next)) return false;
            const auto screen=next.read(0x71100,32000);
            if (!screen) return false;
            auto frame=decode_atari_st_colour_frame(
                AtariStColourMode::low,*screen,state_->startup_display_palette);
            if (!frame) return false;
            // The sidebar dispatch has already cleared the startup credit
            // cells. Only the two status labels remain visible here.
            std::vector<DeuterosAtariMenuLabel> labels;
            std::vector<AdmittedGameText> tokens;
            labels.push_back({token->id,176,188,selection==3 ? 32U : 40U,8});
            tokens.push_back(*token);
            labels.push_back({city->id,selection==3 ? 216U : 224U,188,selection==2 ? 40U : 32U,8});
            tokens.push_back(*city);
            snapshot_->frame=std::move(*frame);
            snapshot_->menu_labels=std::move(labels);
            snapshot_->menu_text=std::move(tokens);
            ++snapshot_->presentation_revision;
            snapshot_->stop_before_address=0x16e78;
            state_->reload_ram=std::move(next);
            return true;
        }
        if (snapshot_->menu_phase == DeuterosAtariMenuPhase::source_boundary
            && state_->reload_ram && snapshot_->stop_before_address==0x16e78) {
            auto next=*state_->reload_ram;
            if (state_->startup_production_wait) {
                if (state_->startup_mouse_position) {
                    const auto [x,y]=*state_->startup_mouse_position;
                    if (!AtariStartupSidebarModalProjection::position(next,x,y)) return false;
                }
                const auto [left,right]=state_->startup_status_buttons;
                if (!AtariStartupProductionGraphicsProjection::wait_input(next,left,right)) return false;
                if (!left && !right) {
                    if (!AtariStartupProductionGraphicsProjection::project_wait_release(next)
                        || snapshot_->presentation_revision==UINT64_MAX) return false;
                    const auto screen=next.read(0x71100,32000);
                    if (!screen) return false;
                    auto frame=decode_atari_st_colour_frame(
                        AtariStColourMode::low,*screen,state_->startup_display_palette);
                    if (!frame) return false;
                    snapshot_->frame=std::move(*frame);
                    ++snapshot_->presentation_revision;
                    snapshot_->stop_before_address=0x17230;
                    state_->startup_production_wait=false;
                }
                state_->startup_mouse_position.reset();
                state_->reload_ram=std::move(next);
                state_->next_tick=now+std::chrono::milliseconds(20);
                return true;
            }
            if (!AtariStartupMapToCursorProjection::project_foreground_clock_tick(next)) return false;
            const auto [left,right]=state_->startup_status_buttons;
            if (!left && !right) {
                if (!AtariStartupSidebarModalProjection::release_earth_status(next)
                    || snapshot_->presentation_revision==UINT64_MAX) return false;
                const auto screen=next.read(0x71100,32000);
                if (!screen) return false;
                auto frame=decode_atari_st_colour_frame(
                    AtariStColourMode::low,*screen,state_->startup_display_palette);
                if (!frame) return false;
                snapshot_->frame=std::move(*frame);
                ++snapshot_->presentation_revision;
                snapshot_->sidebar_text.reset();
                snapshot_->stop_before_address=0x17236;
            }
            state_->reload_ram=std::move(next);
            state_->next_tick=now+std::chrono::milliseconds(20);
            return true;
        }
        if (snapshot_->menu_phase == DeuterosAtariMenuPhase::source_boundary
            && state_->reload_ram && snapshot_->stop_before_address==0x17230) {
            auto next=*state_->reload_ram;
            if (!AtariStartupProductionGraphicsProjection::project_after_wait(next)) return false;
            state_->reload_ram=std::move(next);
            snapshot_->stop_before_address=0x1722a;
            return true;
        }
        if (snapshot_->menu_phase == DeuterosAtariMenuPhase::source_boundary
            && state_->reload_ram && snapshot_->stop_before_address==0x18342) {
            auto next=*state_->reload_ram;
            if (!AtariStartupSidebarModalProjection::stationary_mouse(next)) return false;
            state_->reload_ram=std::move(next);
            snapshot_->stop_before_address=0x1a4f8;
            return true;
        }
        if (snapshot_->menu_phase == DeuterosAtariMenuPhase::source_boundary
            && state_->reload_ram && snapshot_->stop_before_address==0x1c12a) {
            auto next=*state_->reload_ram;
            if (!AtariStartupSidebarModalProjection::confirm_prefix(next)
                || snapshot_->presentation_revision==UINT64_MAX) return false;
            const auto screen=next.read(0x71100,32000);
            if (!screen) return false;
            auto frame=decode_atari_st_colour_frame(
                AtariStColourMode::low,*screen,state_->startup_display_palette);
            if (!frame) return false;
            snapshot_->frame=std::move(*frame);
            ++snapshot_->presentation_revision;
            snapshot_->stop_before_address=0x18342;
            state_->reload_ram=std::move(next);
            return true;
        }
        if (snapshot_->menu_phase == DeuterosAtariMenuPhase::source_boundary
            && state_->reload_ram && (snapshot_->stop_before_address==0x1c10c
                || snapshot_->stop_before_address==0x1c110)) {
            auto next=*state_->reload_ram;
            if (!AtariStartupSidebarModalProjection::timer_tick(next)) return false;
            const auto expiry=next.read(0x1885d,1);
            if (!expiry) return false;
            if ((*expiry)[0]) {
                if ((!AtariStartupSidebarModalProjection::service_first_time_step(next)
                        && !AtariStartupSidebarModalProjection::service_second_time_step(next)
                        && !AtariStartupSidebarModalProjection::service_third_time_step(next)
                        && !AtariStartupSidebarModalProjection::service_fourth_time_step(next)
                        && !AtariStartupSidebarModalProjection::service_following_time_step(next))
                    || snapshot_->presentation_revision==UINT64_MAX) return false;
                const auto screen=next.read(0x71100,32000);
                if (!screen) return false;
                auto frame=decode_atari_st_colour_frame(
                    AtariStColourMode::low,*screen,state_->startup_display_palette);
                if (!frame) return false;
                snapshot_->frame=std::move(*frame);
                ++snapshot_->presentation_revision;
            }
            if (state_->startup_mouse_position) {
                const auto [x,y]=*state_->startup_mouse_position;
                if (!AtariStartupSidebarModalProjection::position(next,x,y)) return false;
            }
            if (!state_->startup_modal_buttons.empty()) {
                const bool left=state_->startup_modal_buttons.front();
                if (!AtariStartupMapToCursorProjection::project_foreground_left_state(next,left))
                    return false;
                if (snapshot_->stop_before_address==0x1c10c && !left) {
                    if (!AtariStartupSidebarModalProjection::release(next)) return false;
                    snapshot_->stop_before_address=0x1c110;
                } else if (snapshot_->stop_before_address==0x1c110 && left) {
                    if (!AtariStartupSidebarModalProjection::next_press(next)) return false;
                    // The next selection routine begins at $1c12a.
                    snapshot_->stop_before_address=0x1c12a;
                    state_->startup_status_buttons={state_->startup_modal_buttons.back(),false};
                }
                state_->startup_modal_buttons.pop_front();
                if (snapshot_->stop_before_address==0x1c12a)
                    state_->startup_modal_buttons.clear();
            }
            state_->startup_mouse_left.reset();
            state_->startup_mouse_position.reset();
            state_->reload_ram=std::move(next);
            state_->next_tick=now+std::chrono::milliseconds(20);
            return true;
        }
        if (snapshot_->menu_phase == DeuterosAtariMenuPhase::source_boundary
            && state_->reload_ram && snapshot_->stop_before_address == 0x17236) {
            auto next=*state_->reload_ram;
            if (!state_->startup_pending_keys.empty()) {
                const auto waiting=AtariStartupMapToCursorProjection::project_foreground_console_key(
                    next,state_->startup_pending_keys.front(),false);
                if (!waiting) return false;
                state_->startup_pending_keys.pop_front();
                snapshot_->stop_before_address=*waiting ? 0x172ee : 0x1722a;
            } else {
                if (!AtariStartupMapToCursorProjection::project_foreground_idle_poll(next,true)) return false;
                snapshot_->stop_before_address=0x1722a;
            }
            state_->reload_ram=std::move(next);
            state_->next_tick=now+std::chrono::milliseconds(20);
            return true;
        }
        if (snapshot_->menu_phase == DeuterosAtariMenuPhase::source_boundary
            && state_->reload_ram && snapshot_->stop_before_address == 0x172ee) {
            auto next=*state_->reload_ram;
            if (!AtariStartupMapToCursorProjection::project_foreground_clock_tick(next)) return false;
            if (!state_->startup_pending_keys.empty()) {
                const auto waiting=AtariStartupMapToCursorProjection::project_foreground_console_key(
                    next,state_->startup_pending_keys.front(),true);
                if (!waiting) return false;
                state_->startup_pending_keys.pop_front();
                snapshot_->stop_before_address=*waiting ? 0x172ee : 0x1722a;
            }
            state_->reload_ram=std::move(next);
            state_->next_tick=now+std::chrono::milliseconds(20);
            return true;
        }
        return false;
    }
    if (state_->state0_left_pending) {
        // $151a2 is zero in selection 0. $139c8 skips the sound fade,
        // waits one VBL, removes $14a8e and restores the IKBD at $13790.
        // $137ae remains zero, so $13c48 skips the secondary-screen clear.
        // The $17706 return precedes selector 5's reload.
        auto& irq = state_->interrupt_memory;
        if (state_->vbl.slot_4 != 0x14a8e || !irq.active_13560
            || irq.vector_118 != 0x135a6 || irq.sequence == UINT64_MAX
            || snapshot_->presentation_revision == UINT64_MAX) return false;
        // $1f52 reads $b400 bytes to $b000, then $1f70 copies live
        // $57a00 RAM to $b006. This runtime does not yet own that RAM.
        const auto prefix = read_deuteros_atari_physical_raw_range(state_->disk, 0x55800, 0xb400);
        if (!prefix || to_hex(sha256(*prefix)) !=
            "1c42e16455e63f5085253d65ead2e209a086cb07f084760010e6466899f9d391"
            || state_->back_screen.size() != 32000) return false;
        auto back = state_->back_screen;
        std::copy_n(prefix->begin(), back.size(), back.begin());
        const auto& visible = state_->video.physical_screen == 0xb000 ? back : state_->front_screen;
        auto frame = decode_atari_st_colour_frame(AtariStColourMode::low, visible,
            state_->palette_memory.display_palette);
        if (!frame) return false;
        state_->back_screen = std::move(back);
        state_->left_reload_prefix = *prefix;
        state_->state0_left_pending.reset();
        state_->vbl.slot_4 = 0;
        state_->clock_200hz += 4U;
        irq.vector_118 = irq.saved_vector_13556;
        irq.active_13560 = 0;
        irq.keyboard_commands = {0x80, 0};
        ++irq.sequence;
        snapshot_->frame = std::move(*frame);
        snapshot_->stop_before_address = 0x1f70;
        snapshot_->required_workspace_address = 0x57a00;
        snapshot_->required_workspace_bytes = 0x9392;
        ++snapshot_->presentation_revision;
        return true;
    }
    auto publish_post_frame = [&](std::uint16_t counter, std::vector<std::uint8_t> screen,
                                  DeuterosAtariState0VirtualVideo video,
                                  DeuterosAtariVirtualPaletteMemory palette) {
        if (video.sequence == UINT64_MAX) return false;
        const auto address = counter & 1U ? 0xb000U : 0x71100U;
        video.logical_screen = video.physical_screen = address;
        video.waiting_vsync = true;
        ++video.sequence;
        const auto resume = complete_deuteros_atari_state0_vsync(
            {video.generation, video.sequence, 0x155d0}, true, video);
        auto frame = decode_atari_st_colour_frame(AtariStColourMode::low, screen, palette.display_palette);
        if (!resume || !frame) return false;
        if (counter & 1U) state_->back_screen = std::move(screen);
        else state_->front_screen = std::move(screen);
        state_->video = video;
        state_->palette_memory = palette;
        snapshot_->frame = std::move(*frame);
        snapshot_->sequence = counter;
        ++snapshot_->presentation_revision;
        snapshot_->stop_before_address = *resume;
        snapshot_->display_palette = palette.display_palette;
        state_->clock_200hz += 4U;
        state_->next_tick = now + std::chrono::milliseconds(20);
        return true;
    };
    if (state_->post_wait_active) {
        if (state_->post_wait_reload || !state_->psg_control) return false;
        const auto advance_exit = [&]() {
            if (!state_->post_wait_exit || state_->vbl.slot_4 != 0x14a8e) return false;
            auto progress = *state_->post_wait_exit;
            auto sound = *state_->psg_control;
            if (!progress.remaining_vbl || !sound.tick_vbl()) return false;
            const auto clock = static_cast<std::uint32_t>(state_->clock_200hz + 4U);
            auto palette = state_->palette_memory;
            --progress.remaining_vbl;
            if (!progress.remaining_vbl && !progress.final_wait) {
                progress.sound_after_wait.push_back(sound.playing() ? 1 : 0);
                if (progress.sound_after_wait.size() > 256 || palette.sequence == UINT64_MAX) return false;
                for (auto& colour : palette.display_palette) {
                    if (colour & 0xf888U) return false;
                    std::uint16_t faded = 0;
                    for (unsigned shift : {0U, 4U, 8U}) {
                        const auto component = (colour >> shift) & 7U;
                        if (component) faded |= static_cast<std::uint16_t>((component - 1U) << shift);
                    }
                    colour = faded;
                }
                ++palette.sequence;
                progress.final_wait = !sound.playing();
                progress.remaining_vbl = progress.final_wait ? 1U : 3U;
            }
            if (!progress.remaining_vbl && progress.final_wait) {
                if (state_->interrupt_memory.generation != progress.dispatch.generation
                    || !state_->interrupt_memory.active_13560
                    || state_->interrupt_memory.vector_118 != 0x135a6
                    || state_->interrupt_memory.sequence == UINT64_MAX) return false;
                auto secondary = state_->front_screen;
                const auto exit = project_atari_post_wait_exit(progress.dispatch,
                    {progress.dispatch.generation, progress.clock_before, state_->vbl.slot_4,
                     state_->interrupt_memory.saved_vector_13556, !progress.sound_after_wait.empty(),
                     progress.sound_after_wait}, progress.initial_palette, secondary);
                if (!exit || exit->clock_200hz_after != clock || exit->palette != palette.display_palette)
                    return false;
                auto reload = reload_atari_post_wait_intro(state_->disk, *exit, 0xb000, 0x71100);
                if (!reload) return false;
                auto back = state_->back_screen;
                if (back.size() != 32000) return false;
                std::copy_n(reload->intro.begin(), back.size(), back.begin());
                const auto& visible = state_->video.physical_screen == 0xb000 ? back : secondary;
                auto frame = decode_atari_st_colour_frame(AtariStColourMode::low, visible, palette.display_palette);
                if (!frame) return false;
                state_->front_screen = std::move(secondary);
                state_->back_screen = std::move(back);
                state_->post_wait_reload = std::move(reload);
                state_->vbl.slot_4 = 0;
                state_->interrupt_memory.vector_118 = exit->restored_ikbd_vector;
                state_->interrupt_memory.active_13560 = 0;
                state_->interrupt_memory.keyboard_commands = {exit->ikbd_command, 0};
                ++state_->interrupt_memory.sequence;
                snapshot_->frame = std::move(*frame);
                snapshot_->stop_before_address = 0xb000;
            } else {
                const auto& visible = state_->video.physical_screen == 0xb000
                    ? state_->back_screen : state_->front_screen;
                auto frame = decode_atari_st_colour_frame(AtariStColourMode::low, visible, palette.display_palette);
                if (!frame) return false;
                snapshot_->frame = std::move(*frame);
                snapshot_->stop_before_address = progress.final_wait ? 0x139f2 : 0x1563e;
            }
            state_->psg_control = std::move(sound);
            state_->post_wait_exit = std::move(progress);
            state_->clock_200hz = clock;
            state_->palette_memory = palette;
            snapshot_->display_palette = palette.display_palette;
            ++snapshot_->presentation_revision;
            state_->next_tick = now + std::chrono::milliseconds(20);
            return true;
        };
        if (state_->post_wait_exit) return advance_exit();
        if (state_->post_wait_clock >= 7000) return false;
        // $13914 latches input on odd counters. Selection 1 enters
        // $15618 without a right-button release wait.
        const auto buttons = snapshot_->mouse_buttons.status_1356c;
        auto latch = state_->mouse_latch;
        if (buttons & 2U) latch |= 1U;
        if (buttons & 1U) latch |= 0x100U;
        if (latch && !(snapshot_->sequence & 1U)) {
            const auto dispatch = dispatch_atari_post_wait_exit(state_->game, *state_->initial_payload,
                static_cast<std::uint16_t>(snapshot_->sequence), buttons, state_->mouse_latch,
                1, state_->input_gate != 0, false);
            if (!dispatch) return false;
            auto sound = *state_->psg_control;
            sound.request_fade();
            state_->post_wait_exit = State::PostWaitExitProgress{*dispatch,
                state_->palette_memory.display_palette, state_->clock_200hz, {},
                sound.playing() ? 3U : 1U, !sound.playing()};
            state_->psg_control = std::move(sound);
            return advance_exit();
        }
        const auto counter = static_cast<std::uint16_t>(snapshot_->sequence + 1);
        auto slots = state_->post_wait_slots;
        auto palette = state_->palette_memory;
        auto scratch = state_->post_wait_scratch;
        auto cache = state_->sprite_cache;
        auto background = state_->post_wait_background;
        std::vector<std::uint8_t> screen(32000);
        const auto effects = advance_post_wait_scripts(*state_->initial_payload, slots,
            static_cast<std::uint16_t>(state_->post_wait_clock + 1));
        if (!effects) return false;
        for (std::size_t n = 0; n < effects->count; ++n) {
            const auto& effect = effects->entries[n];
            if (effect.kind != AtariPostWaitScriptEffectKind::palette) return false;
            const auto& bytes = state_->initial_payload->payload_read;
            const auto offset = 0x1f4cU + static_cast<unsigned>(effect.first) * 32U;
            if (offset > bytes.size() - 32 || palette.sequence == UINT64_MAX) return false;
            for (std::size_t n = 0; n < 16; ++n) {
                const auto colour = static_cast<std::uint16_t>((bytes[offset + n*2] << 8U) | bytes[offset + n*2+1]);
                if (colour & 0xf888U) return false;
                palette.display_palette[n] = colour;
            }
            ++palette.sequence;
        }
        auto sound = *state_->psg_control;
        if (!sound.tick_vbl() || !render_atari_post_wait_general(*state_->initial_payload, slots, scratch, cache,
                background, screen)) return false;
        if (!publish_post_frame(counter, std::move(screen), state_->video, palette)) return false;
        state_->mouse_latch = latch;
        state_->psg_control = std::move(sound);
        state_->post_wait_slots = slots;
        state_->post_wait_scratch = scratch;
        state_->sprite_cache = cache;
        state_->post_wait_background = background;
        ++state_->post_wait_clock;
        return true;
    }
    if (snapshot_->sequence == 83) {
        const auto dispatch = project_atari_post_wait_dispatch(state_->game, 83,
            snapshot_->mouse_buttons.status_1356c, state_->mouse_latch, false);
        if (!dispatch || dispatch->address != 0x1390e) return false;
        auto slots = state_->slots;
        auto screen = state_->front_screen;
        const auto frame = advance_atari_post_wait_84(state_->game, *state_->initial_payload,
            state_->video, state_->english_wait_text, slots, state_->back_screen, screen);
        if (!frame || !publish_post_frame(84, std::move(screen), state_->video, state_->palette_memory))
            return false;
        state_->slots = slots;
        state_->mouse_latch = dispatch->latch;
        snapshot_->wait_text = frame->text_visible ? std::optional(state_->wait_token) : std::nullopt;
        return true;
    }
    if (snapshot_->sequence == 84) {
        const auto buttons = snapshot_->mouse_buttons.status_1356c;
        if (!state_->post_wait_pending) {
            const auto dispatch = project_atari_post_wait_dispatch(state_->game, 84, buttons, state_->mouse_latch, false);
            if (dispatch && dispatch->address == 0x13a96) {
                const auto selection = select_atari_state0_left(state_->game, *state_->initial_payload,
                    *dispatch, 84, 0, state_->input_gate != 0, state_->disk);
                if (!selection || state_->vbl.slot_4 != 0x14a8e) return false;
                state_->state0_left_pending = *selection;
                state_->mouse_latch = dispatch->latch;
                snapshot_->stop_before_address = 0x139f2;
                state_->next_tick = now + std::chrono::milliseconds(20);
                return true;
            }
            if (!dispatch || dispatch->address != 0x139c8 || !(dispatch->latch & 1U)) return false;
            auto workspace = state_->sprite_workspace;
            auto slot4 = state_->vbl.slot_4;
            auto pending = project_atari_post_wait_right(state_->game, state_->disk,
                *state_->initial_payload, *dispatch, 84, 85, slot4,
                std::span(workspace).first(0x358), (buttons & 2U) != 0);
            if (!pending) return false;
            state_->sprite_workspace = workspace;
            state_->vbl.slot_4 = slot4;
            state_->clock_200hz += 4U;
            state_->mouse_latch = dispatch->latch;
            state_->post_wait_pending = std::move(pending);
        }
        if (buttons & 2U) return false;
        // $13a80 has released. $138e8 and $151ae initialize the new payload.
        // A simultaneous left button requires the source's different D0 path.
        if (buttons) return false;
        auto palette = state_->palette_memory;
        const auto& payload = state_->post_wait_pending->payload;
        auto sound = DeuterosAtariPsgControl::create(state_->game, payload);
        // The first $155c4 Vsync delivers the newly installed $14a8e.
        if (!sound || !sound->tick_vbl()) return false;
        const auto trap = advance_deuteros_atari_state0_palette_header(payload, palette);
        if (!trap || !complete_deuteros_atari_state0_palette_xbios6(payload, *trap, true, palette)
            || state_->vbl.sequence == UINT64_MAX || palette.sequence == UINT64_MAX) return false;
        auto vbl = state_->vbl;
        // $14ad8 installs the owned VBL callback after the source sound setup.
        vbl.slot_4 = 0x14a8e;
        vbl.saved_clock_14a28 = 0;
        ++vbl.sequence;
        ++palette.sequence;
        auto slots = state_->post_wait_slots;
        std::copy_n(state_->slots.begin(), state_->slots.size(), slots.begin());
        std::copy_n(palette.objects.begin() + 2 + state_->slots.size(),
            slots.size() - state_->slots.size(), slots.begin() + state_->slots.size());
        const auto counter = static_cast<std::uint16_t>(snapshot_->sequence + 1);
        std::vector<std::uint8_t> screen(32000);
        const auto first = project_atari_post_wait_first_frame(payload, true,
            static_cast<std::uint16_t>(snapshot_->sequence), 0xb000, 0x71100,
            counter & 1U ? 0xb000 : 0x71100, slots, screen);
        if (!first || !publish_post_frame(counter, std::move(screen), state_->video, palette)) return false;
        state_->initial_payload = std::move(state_->post_wait_pending->payload);
        state_->post_wait_pending.reset();
        state_->post_wait_slots = slots;
        state_->vbl = vbl;
        state_->post_wait_active = true;
        state_->psg_control = std::move(sound);
        state_->post_wait_clock = 0;
        state_->mouse_latch = 0;
        state_->input_gate = 0;
        snapshot_->wait_text.reset();
        return true;
    }
    if (snapshot_->sequence > 83) return false;
    auto latch = state_->mouse_latch;
    const auto buttons = snapshot_->mouse_buttons.status_1356c;
    if (state_->input_gate) {
        if (buttons & 2U) latch |= 1U;
        if (buttons & 1U) latch |= 0x100U;
    } else if (snapshot_->sequence == 1 && buttons) {
        // The ungated mouse action enters an unprojected service.
        return false;
    }
    if (snapshot_->sequence >= 81) {
        auto video = state_->video;
        auto slots = state_->slots;
        auto scratch = state_->interactive_scratch;
        if (snapshot_->sequence == 81)
            std::copy(state_->sprite_scratch.begin(), state_->sprite_scratch.end(), scratch.begin());
        auto cache = state_->sprite_cache;
        auto gate = state_->input_gate;
        const auto pass = static_cast<unsigned>(snapshot_->sequence + 1);
        auto screen = (pass & 1U) ? state_->back_screen : state_->front_screen;
        const auto frame = advance_deuteros_atari_state0_wait_frame(state_->game, *state_->initial_payload,
            video, pass, latch, static_cast<std::uint16_t>(pass), state_->english_wait_text,
            slots, scratch, cache, gate, screen);
        if (!frame) return false;
        const auto vsync = advance_deuteros_atari_state0_wait_setscreen(frame->tick, video);
        if (!vsync) return false;
        const auto resume = complete_deuteros_atari_state0_vsync(*vsync, true, video);
        auto rgba = decode_atari_st_colour_frame(AtariStColourMode::low, screen, state_->palette_memory.display_palette);
        if (!resume || !rgba) return false;
        if (pass & 1U) state_->back_screen = std::move(screen);
        else state_->front_screen = std::move(screen);
        state_->video = video; state_->slots = slots; state_->interactive_scratch = scratch;
        state_->sprite_cache = cache; state_->input_gate = gate; state_->mouse_latch = latch;
        state_->clock_200hz += 4U;
        snapshot_->frame = std::move(*rgba); snapshot_->sequence = pass; snapshot_->stop_before_address = *resume;
        ++snapshot_->presentation_revision;
        snapshot_->wait_text = frame->text_visible ? std::optional(state_->wait_token) : std::nullopt;
        snapshot_->display_palette = state_->palette_memory.display_palette;
        state_->next_tick += std::chrono::milliseconds(20);
        if (state_->next_tick <= now) state_->next_tick = now + std::chrono::milliseconds(20);
        return true;
    }
    auto video = state_->video;
    auto palette = state_->palette_memory;
    auto slots = state_->slots;
    auto sprites = state_->sprite_workspace;
    const bool second = snapshot_->sequence == 1;
    const bool fourth = snapshot_->sequence == 3;
    const bool pass43 = snapshot_->sequence == 42;
    const bool pass44 = snapshot_->sequence == 43;
    const bool pass45_46 = snapshot_->sequence >= 44 && snapshot_->sequence < 46;
    const bool pass47_50 = snapshot_->sequence >= 46 && snapshot_->sequence < 50;
    const bool scripted = snapshot_->sequence >= 50;
    const bool movement = snapshot_->sequence >= 4 && snapshot_->sequence < 42;
    const bool front = second || fourth || (snapshot_->sequence >= 4 && (snapshot_->sequence & 1U));
    auto scratch = state_->sprite_scratch;
    auto cache = state_->sprite_cache;
    auto gate = state_->input_gate;
    auto screen = front ? state_->front_screen : state_->back_screen;
    const auto tick = second
        ? advance_deuteros_atari_state0_second_tick(state_->game, *state_->initial_payload,
            video, palette, true, 1, 0xb000, 0x71100, 0x71100, slots, std::span(sprites).first(0x3e6), screen)
        : scripted
            ? advance_deuteros_atari_state0_scripted_frame(*state_->initial_payload, video,
                static_cast<unsigned>(snapshot_->sequence), true, true, slots, sprites,
                scratch, cache, palette, gate, screen)
        : pass47_50
            ? advance_deuteros_atari_state0_pass47_50(*state_->initial_payload, video,
                static_cast<unsigned>(snapshot_->sequence + 1), true, slots, sprites,
                front ? state_->back_screen : state_->front_screen, screen, scratch, cache)
        : pass45_46
            ? advance_deuteros_atari_state0_pass45_46(state_->game, *state_->initial_payload,
                video, static_cast<unsigned>(snapshot_->sequence + 1), slots,
                front ? state_->back_screen : state_->front_screen, screen, scratch, cache)
        : pass44
            ? advance_deuteros_atari_state0_pass44(state_->game, *state_->initial_payload,
                video, slots, std::span(sprites).first(0x3e6), state_->back_screen, screen, scratch, cache)
        : pass43
            ? advance_deuteros_atari_state0_pass43(state_->game, *state_->initial_payload,
                video, slots, state_->front_screen, screen, scratch, cache)
        : movement
            ? advance_deuteros_atari_state0_movement(state_->game, *state_->initial_payload,
                video, static_cast<std::uint16_t>(snapshot_->sequence), 0xb000, 0x71100,
                front ? 0x71100 : 0xb000, slots,
                front ? state_->back_screen : state_->front_screen, screen, scratch, cache)
        : fourth
            ? advance_deuteros_atari_state0_fourth_tick(state_->game, *state_->initial_payload,
                video, 0xb000, 0x71100, 0x71100, slots, state_->back_screen, screen, scratch, cache)
            : advance_deuteros_atari_state0_third_tick(state_->game, *state_->initial_payload,
                video, 2, 0xb000, 0x71100, 0xb000, slots, screen);
    if (!tick) return false;
    if (!scripted) {
    // The source script interpreter independently checks every slot write
    // before the rendering and service projections are committed.
    auto interpreted_slots = state_->slots;
    const auto effects = advance_deuteros_atari_state0_scripts(*state_->initial_payload, interpreted_slots);
    if (!effects || interpreted_slots != slots) return false;
    using Effect = AtariState0ScriptEffectKind;
    if (snapshot_->sequence == 1) {
        if (effects->count != 3 || effects->entries[0].kind != Effect::set_gate
            || effects->entries[1].kind != Effect::sprite_descriptors
            || effects->entries[1].first != 1 || effects->entries[1].second != 1
            || effects->entries[2].kind != Effect::palette || effects->entries[2].first != 1)
            return false;
        gate = 1;
    } else if (pass44 || snapshot_->sequence == 49) {
        const auto first = pass44 ? 2 : 18;
        const auto count = pass44 ? 1 : 3;
        if (effects->count != 1 || effects->entries[0].kind != Effect::sprite_descriptors
            || effects->entries[0].first != first || effects->entries[0].second != count) return false;
    } else if (effects->count) return false;
    // Render from the verified slot state. Compare the source-specific
    // projection before committing either screen or virtual sprite cache.
    auto rendered_scratch = scratch;
    auto rendered_cache = cache;
    std::array<std::uint8_t, 32000> rendered{};
    if (!render_deuteros_atari_state0(*state_->initial_payload, slots,
            rendered_scratch, rendered_cache, rendered)
        || !std::equal(rendered.begin(), rendered.end(), screen.begin(), screen.end())
        || rendered_scratch != scratch
        || rendered_cache.key != cache.key || rendered_cache.width != cache.width
        || rendered_cache.height != cache.height) return false;
    }
    const auto vsync = scripted
        ? advance_deuteros_atari_state0_scripted_setscreen(*tick, true, video)
        : pass47_50
        ? advance_deuteros_atari_state0_pass47_50_setscreen(*tick, true, video)
        : pass45_46
        ? advance_deuteros_atari_state0_pass45_46_setscreen(*tick, true, video)
        : pass44 ? advance_deuteros_atari_state0_pass44_setscreen(*tick, true, video)
        : pass43
        ? advance_deuteros_atari_state0_pass43_setscreen(*tick, true, video)
        : movement
        ? advance_deuteros_atari_state0_movement_setscreen(*tick, true, video)
        : fourth ? advance_deuteros_atari_state0_fourth_setscreen(*tick, true, video)
                 : advance_deuteros_atari_state0_tick_setscreen(*tick, true, video);
    if (!vsync) return false;
    const auto resume = complete_deuteros_atari_state0_vsync(*vsync, true, video);
    if (!resume) return false;
    auto frame = decode_atari_st_colour_frame(AtariStColourMode::low, screen, palette.display_palette);
    if (!frame) return false;
    if (front) state_->front_screen = std::move(screen);
    else state_->back_screen = std::move(screen);
    state_->video = video;
    state_->clock_200hz += 4U;
    state_->palette_memory = palette;
    state_->slots = slots;
    state_->sprite_workspace = sprites;
    state_->sprite_scratch = scratch;
    state_->sprite_cache = cache;
    state_->input_gate = gate;
    state_->mouse_latch = latch;
    snapshot_->frame = std::move(*frame);
    snapshot_->sequence = tick->frame_counter;
    ++snapshot_->presentation_revision;
    snapshot_->stop_before_address = *resume;
    // Virtual Vsync runs at 50 Hz. Drop backlog after a long host pause.
    state_->next_tick += std::chrono::milliseconds(20);
    if (state_->next_tick <= now) state_->next_tick = now + std::chrono::milliseconds(20);
    return true;
}

bool DeuterosAtariNativeRuntime::observe_mouse_buttons(const bool left, const bool right) {
    if (!snapshot_) return false;
    if (snapshot_->menu_phase == DeuterosAtariMenuPhase::source_boundary) {
        if (state_ && (snapshot_->stop_before_address==0x1c12a
            || snapshot_->stop_before_address==0x18342 || snapshot_->stop_before_address==0x1a4f8)) {
            state_->startup_status_buttons={left,right};
            return true;
        }
        if (state_ && state_->startup_production_wait) {
            state_->startup_status_buttons={left,right};
            return true;
        }
        if (state_ && snapshot_->stop_before_address==0x16e78) {
            state_->startup_status_buttons={left,right};
            return true;
        }
        if (!state_ || right || (snapshot_->stop_before_address!=0x1722a
            && snapshot_->stop_before_address!=0x17236
            && snapshot_->stop_before_address!=0x1c10c
            && snapshot_->stop_before_address!=0x1c110)) return false;
        if (snapshot_->stop_before_address==0x1c10c || snapshot_->stop_before_address==0x1c110) {
            const bool previous=state_->startup_modal_buttons.empty()
                ? snapshot_->stop_before_address==0x1c10c
                : state_->startup_modal_buttons.back();
            if (left==previous) return true;
            if (state_->startup_modal_buttons.size()>=32) return false;
            state_->startup_modal_buttons.push_back(left);
            return true;
        }
        state_->startup_mouse_left=left;
        return true;
    }
    const auto header = static_cast<std::uint8_t>(0xf8U | (left ? 2U : 0U) | (right ? 1U : 0U));
    const auto buttons = project_deuteros_atari_mouse_buttons(header, snapshot_->mouse_buttons.flags_13574);
    if (!buttons) return false;
    snapshot_->mouse_buttons = *buttons;
    return true;
}

bool DeuterosAtariNativeRuntime::observe_mouse_position(std::uint16_t x,std::uint16_t y) {
    if (!state_ || !snapshot_ || snapshot_->menu_phase!=DeuterosAtariMenuPhase::source_boundary
        || (x&1U)) return false;
    const auto pc=snapshot_->stop_before_address;
    if (state_->startup_teams_active) {
        if (x>638 || y<7 || y>191 || (x<82 && !(x<33 && ((y>=88 && y<104) || (y>=152 && y<168)))))
            return false;
        state_->startup_mouse_position=std::pair{x,y};
        return true;
    }
    if (state_->startup_production_wait) {
        if (!AtariStartupMapToCursorProjection::foreground_position_supported(x,y)) return false;
        state_->startup_mouse_position=std::pair{x,y};
        return true;
    }
    const bool modal=pc==0x1c10c || pc==0x1c110;
    if (modal ? (x>638 || y<7 || y>191)
        : ((pc!=0x1722a && pc!=0x17236)
            || !AtariStartupMapToCursorProjection::foreground_position_supported(x,y))) return false;
    state_->startup_mouse_position=std::pair{x,y};
    return true;
}

bool DeuterosAtariNativeRuntime::observe_console_key(unsigned ascii) {
    if (!state_ || !snapshot_ || snapshot_->menu_phase != DeuterosAtariMenuPhase::source_boundary
        || (snapshot_->stop_before_address != 0x1722a && snapshot_->stop_before_address != 0x17236
            && snapshot_->stop_before_address != 0x172ee)
        || ascii == 0 || ascii > 0x7f || state_->startup_pending_keys.size() >= 32) return false;
    state_->startup_pending_keys.push_back(ascii);
    return true;
}

bool DeuterosAtariNativeRuntime::observe_key(unsigned make_code) {
    if (!state_ || !snapshot_ || !state_->menu) return false;
    auto& menu = *state_->menu;
    if (snapshot_->menu_phase == DeuterosAtariMenuPhase::language) {
        if (make_code && (make_code < 2 || make_code > 4)) return false;
        menu.menu().set_number_make(make_code);
        menu.menu().poll();
        return true;
    }
    if (snapshot_->menu_phase != DeuterosAtariMenuPhase::disk_prompt
        || (make_code && make_code != 0x1c)) return false;
    auto load = menu.poll_disk_key(make_code != 0);
    if (load) state_->menu_load = std::move(load);
    return true;
}

bool DeuterosAtariNativeRuntime::select_disk2(std::span<const std::uint8_t> disk) {
    const bool selected = state_ && state_->menu && snapshot_
        && snapshot_->menu_phase == DeuterosAtariMenuPhase::disk_prompt
        && state_->menu->select_disk2(disk);
    if (state_) state_->selected_disk2 = selected ? disk : std::span<const std::uint8_t>{};
    return selected;
}

const std::optional<DeuterosAtariNativeRuntimeSnapshot>&
DeuterosAtariNativeRuntime::snapshot() const {
    return snapshot_;
}

} // namespace eon
