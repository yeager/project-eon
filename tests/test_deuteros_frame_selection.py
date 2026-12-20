from pathlib import Path
import unittest


SOURCE = (Path(__file__).resolve().parents[1] / "src/main.cpp").read_text()
RUNTIME_SOURCE = (Path(__file__).resolve().parents[1] / "src/engine/release_runtime.cpp").read_text()


class DeuterosFrameSelectionTest(unittest.TestCase):
    def test_palette_publication_advances_generation_before_commit(self):
        # SDL caches textures by generation. Both native palette routes must
        # prepare the replacement frame and reject exhaustion before mutating
        # their session or owned memory.
        first = RUNTIME_SOURCE.split(
            "ReleaseRuntimeCoordinator::execute_deuteros_amiga_main_stage_first_load_rgb4(", 1
        )[1].split("ReleaseRuntimeCoordinator::observe_deuteros_amiga_main_stage_loop_service_return(", 1)[0]
        command = RUNTIME_SOURCE.split(
            "ReleaseRuntimeCoordinator::observe_deuteros_amiga_command_palette_return(", 1
        )[1].split("ReleaseRuntimeCoordinator::observe_deuteros_amiga_view_wait(", 1)[0]
        for route, commit in ((first, "execute_native_main_stage_first_load_rgb4(a1,a6)"),
                              (command, "observe_main_stage_command_palette_return(o,library,fade_remaining)")):
            with self.subTest(commit=commit):
                self.assertIn("std::numeric_limits<std::uint64_t>::max()", route)
                self.assertIn("deuteros_amiga_main_stage_frame_generation_+1U", route)
                self.assertLess(route.index("recolor_deuteros_display_frame"),
                                route.rindex(commit))
                self.assertIn("++deuteros_amiga_main_stage_frame_generation_", route)

    def test_selected_view_recolor_uses_its_own_palette(self):
        helper = RUNTIME_SOURCE.split("recolor_deuteros_display_frame(", 1)[1].split(
            "}\n}\n\nstd::string_view", 1
        )[0]
        self.assertIn("receipt->viewport == frame.selected_view + 0x12U", helper)
        self.assertIn("recolor_deuteros_amiga_partial_view_snapshot_eon", helper)
        self.assertIn("recolor_deuteros_amiga_main_stage_frame", helper)

    def test_optional_resource_initializer_is_driven(self):
        driver = RUNTIME_SOURCE.split(
            "checkpoint->main_stage_state == DeuterosAmigaMainStageState::awaiting_optional_resource_cia", 1
        )[1].split("checkpoint->main_stage_loop_graphics->next_instruction_address == 0x12800", 1)[0]
        self.assertIn("next_call_address == 0x2133c", driver)
        self.assertIn("advanced=observe_deuteros_amiga_optional_resource_cia({", driver)
        self.assertIn("0x22330,0xbfe001,1,0x40", driver)
    def test_initial_resource_and_service_are_driven(self):
        driver = RUNTIME_SOURCE.split(
            "checkpoint->main_stage_state == DeuterosAmigaMainStageState::awaiting_initial_resource_load", 1
        )[1].split("checkpoint->main_stage_state == DeuterosAmigaMainStageState::awaiting_loop_prepare_body", 1)[0]
        self.assertIn("advance_deuteros_amiga_eon_resource_load(0x04)", driver)
        self.assertIn("advance_deuteros_amiga_eon_initial_loop_service_return()", driver)
        self.assertIn("checkpoint->main_stage_loop_graphics->next_instruction_address == 0x21926", RUNTIME_SOURCE)
        self.assertIn("advance_deuteros_amiga_eon_resource_load(0x04)", driver)
    def test_graphics_reopen_uses_owned_capability(self):
        driver = RUNTIME_SOURCE.split("if(call==0x20074){", 1)[1].split(
            "advanced=observe_deuteros_amiga_outer_service({", 1
        )[0]
        self.assertIn('name="graphics.library"', driver)
        self.assertIn("read_linear_range(0x20006,name.size()+1U)", driver)
        self.assertIn("checkpoint().library_token", driver)
        self.assertIn("call+4,service_result,", RUNTIME_SOURCE)

    def test_initial_cia_prefix_is_driven(self):
        self.assertIn("advanced=observe_deuteros_amiga_outer_input({", RUNTIME_SOURCE)
        self.assertIn("checkpoint->last_command_sequence+1U,0x217e4,0xbfe001,1,", RUNTIME_SOURCE)
        self.assertEqual(RUNTIME_SOURCE.count("fire_held ? 0x00 : 0x40"), 2)
        self.assertIn("drive_deuteros_amiga_main_stage(1, fire_held, right_held)", RUNTIME_SOURCE)
        self.assertIn("drive_deuteros_amiga_session(step_limit, deuteros_fire_held, deuteros_right_held)", RUNTIME_SOURCE)
        self.assertIn("drive_active_native_session(64, deuteros_gameplay_input.fire(),", SOURCE)
        self.assertIn("if(right_held) deterministic=false;", RUNTIME_SOURCE)
        driver = RUNTIME_SOURCE.split("checkpoint->main_stage_state == DeuterosAmigaMainStageState::awaiting_cia_a_bit_set", 1)[1][:900]
        self.assertIn("read_linear_range(0x21704,2)", driver)
        self.assertIn("observe_deuteros_amiga_main_stage_cia_a_bit_set({", driver)
        self.assertIn("0x217e4,0xbfe001,1,", driver)
        self.assertIn("fire_held ? 0x00 : 0x40),0x21704,value", driver)
    def test_main_reentry_calls_are_driven(self):
        driver = RUNTIME_SOURCE.split("const auto call=graphics.next_instruction_address==0x20000", 1)[1][:1200]
        for site in ("0x2174a", "0x2099e", "0x21746", "0x21754", "0x20070", "0x200ac", "0x2099a"):
            self.assertIn(site, driver)
        self.assertIn("advanced=observe_deuteros_amiga_outer_service({", RUNTIME_SOURCE)
    def test_disk_choice_requires_explicit_input_at_disk_boundary(self):
        choice = SOURCE.split("&& (event.key.key == SDLK_1 || event.key.key == SDLK_2)", 1)[1].split(
            "&& screen == Screen::launching && selected == eon::Game::millennium", 1
        )[0]
        self.assertIn("== 0x219f8", choice)
        self.assertIn("== 0x21a02", choice)
        self.assertIn("runtime.begin_deuteros_amiga_disk_transition(", choice)
        self.assertIn("eon::AmigaDiskKind::dos : eon::AmigaDiskKind::deuteros_data", choice)
        self.assertIn('tr("1: DOS   2: DEUTEROS")', SOURCE)
        for catalog in (Path(__file__).resolve().parents[1] / "po").glob("*.po"):
            self.assertIn('msgid "1: DOS   2: DEUTEROS"', catalog.read_text(encoding="utf-8"))

    def test_disk_retry_reuses_inserted_media_and_reaches_shared_tail(self):
        retry = RUNTIME_SOURCE.split("&& checkpoint->main_stage_loop_graphics->next_instruction_address == 0x21a02", 1)[1][:450]
        self.assertIn("deuteros_amiga_inserted_disk_", retry)
        self.assertIn("begin_deuteros_amiga_disk_transition(*deuteros_amiga_inserted_disk_)", retry)
        self.assertIn("|| checkpoint->main_stage_loop_graphics->next_instruction_address == 0x21a56", RUNTIME_SOURCE)
        owner = (Path(__file__).resolve().parents[1] / "src/engine/deuteros_amiga_title_service_batch_boundary_session.hpp").read_text()
        self.assertIn("plan.next_instruction_address==0x21a4c||plan.next_instruction_address==0x21a56", owner)
        self.assertIn("if(plan.next_instruction_address==0x21a4c)", owner)
        self.assertIn("select_deuteros_amiga_inserted_disk(", SOURCE)

    def test_profile_five_reenters_loaded_title_program(self):
        entry = RUNTIME_SOURCE.split("if(current->next_call_address==0x12b0a&&plan.next_instruction_address==0x13000", 1)[1].split(
            "if(!deuteros_amiga_->observe_main_stage_outer_service", 1)[0]
        self.assertIn("==1||(plan.d0_value&0xffffU)==5", entry)
        self.assertIn("static_cast<std::uint16_t>(plan.d0_value)", entry)
        self.assertIn("opcode!=0x4ef9||target!=0x40426", entry)
        self.assertIn("advance_deuteros_amiga_title_program_entry()", RUNTIME_SOURCE)

    def test_title_reentry_revokes_previous_startup_services(self):
        entry = RUNTIME_SOURCE.split("ReleaseRuntimeCoordinator::advance_deuteros_amiga_title_program_entry()", 1)[1].split("#define EON_DEUTEROS_TITLE_ADVANCE", 1)[0]
        commit, cleanup = entry.split("deuteros_amiga_title_program_entry_.reset();", 1)
        self.assertIn("*native_runtime_memory_=std::move(memory)", commit)
        for service in ("exec_compatibility", "graphics_eon_compatibility", "post_exec_graphics_eon_compatibility",
                        "title_startup_eon_compatibility", "input_device_eon_compatibility",
                        "find_task_eon_compatibility", "add_port_eon_compatibility",
                        "trackdisk_eon_compatibility", "trackdisk_eon_checkpoint"):
            self.assertIn("deuteros_amiga_" + service + "_.reset()", cleanup)

    def test_title_response_color_reaches_presentation(self):
        surface = RUNTIME_SOURCE.split("ReleaseRuntimeCoordinator::deuteros_amiga_title_planar_surface() const", 1)[1].split("ReleaseRuntimeCoordinator::deuteros_atari_bootstrap_checkpoint", 1)[0]
        self.assertIn("checkpoint().eon_color00_rgb4", surface)
        self.assertIn("if (color) palette[0]", surface)
        self.assertIn("->snapshot(", surface)
        self.assertIn("RuntimeSessionKind::deuteros_amiga_title_stage", surface)

    def test_detached_title_dispatcher_return_follows_command_end(self):
        driver = RUNTIME_SOURCE.split("void ReleaseRuntimeCoordinator::advance_deuteros_amiga_title_planar_candidate()", 1)[1][:5000]
        self.assertIn("advance_initializer_dispatcher_return(", driver)
        self.assertIn("initializer_dispatcher_return_reached = true", driver)
        self.assertIn("initializer_next_d0 = returned.next_d0", driver)

    def test_bootstrap_reentry_calls_are_driven(self):
        driver = RUNTIME_SOURCE.split("const auto call=graphics.next_instruction_address==0x12800", 1)[1][:2400]
        for site in ("0x12806", "0x12814", "0x128ba", "0x128e6", "0x1290c",
                     "0x1294c", "0x12a8e", "0x12ace", "0x12aea", "0x12af8", "0x12b06",
                     "0x12b5c", "call-4U"):
            self.assertIn(site, driver)
        for call in ("0x12b98", "0x12bce", "0x12c0a"):
            self.assertIn("next_call_address == " + call, RUNTIME_SOURCE)
        self.assertIn("advanced=observe_deuteros_amiga_outer_service({", driver)
    def test_disk_message_palette_and_input_are_driven(self):
        self.assertIn("advanced=observe_deuteros_amiga_disk_transition_palette_return({", RUNTIME_SOURCE)
        self.assertIn("instruction == 0x21a40", SOURCE)
        self.assertIn("runtime.observe_deuteros_amiga_disk_transition_input({", SOURCE)
        handoff = RUNTIME_SOURCE.split("const bool first=graphics.next_instruction_address==0x21a4c", 1)[1]
        self.assertIn("first?0x21a7cU:0x21a8aU", handoff[:900])
        self.assertIn("advanced=observe_deuteros_amiga_outer_service({", handoff[:900])
    def test_resource_restart_reenters_prepare_lifecycle(self):
        source = (Path(__file__).resolve().parents[1] /
                  "src/engine/deuteros_amiga_title_service_batch_boundary_session.hpp").read_text()
        observed = source.split("observe_main_stage_resource_load(", 1)[1].split(
            "advance_main_stage_eon_resource_load(", 1)[0]
        native = source.split("advance_main_stage_eon_resource_load(", 1)[1].split(
            "observe_main_stage_loop_service_return(", 1)[0]
        for route in (observed, native):
            self.assertIn("reset_main_stage_loop_continuations();", route)
            self.assertIn("main_stage_state_=DeuterosAmigaMainStageState::awaiting_loop_prepare_body;", route)
        prepare = source.split("advance_main_stage_loop_prepare_body(", 1)[1].split(
            "advance_main_stage_loop_graphics_return(", 1)[0]
        self.assertIn("awaiting_first_loop_graphics_return", prepare)
        self.assertIn("main_stage_loop_graphics_plan_=std::move(graphics)", prepare)
        self.assertIn("0x21310,0x21314,0x12e12", prepare)
        self.assertNotIn("if(restarted){", prepare)

    def test_vblank_registration_accepts_reached_restart(self):
        registration = RUNTIME_SOURCE.split(
            "ReleaseRuntimeCoordinator::register_deuteros_amiga_main_stage_vblank_server()", 1
        )[1].split("ReleaseRuntimeCoordinator::deuteros_amiga_vblank_registration_generation()", 1)[0]
        self.assertIn("plan->next_call_address!=0x208b4", registration)
        self.assertIn("to_hex(sha256(*code))!=code_sha256", registration)
        self.assertNotIn("==active_runtime_generation_){\n        result.error=\"Deuteros native AddIntServer is inactive or already registered", registration)

    def test_primary_input_uses_instruction_boundary(self):
        section = SOURCE.split("const auto host_input = eon::deuteros_amiga_outer_host_input(", 1)[1].split(
            "if (!deuteros_fade_waiting)", 1
        )[0]
        self.assertIn("graphics.next_instruction_address, graphics.pending_read_instruction", section)
        self.assertIn("deuteros_gameplay_input.fire(), deuteros_gameplay_input.right()", section)
        self.assertIn("deuteros_gameplay_input.update(deuteros_fire_held, deuteros_right_mouse_held", SOURCE)
        self.assertIn("input_instruction = host_input->instruction", section)
        self.assertIn("runtime.observe_deuteros_amiga_outer_input", section)

    def test_secondary_gamepad_ownership(self):
        self.assertIn("event.gbutton.button == SDL_GAMEPAD_BUTTON_EAST", SOURCE)
        self.assertIn("deuteros_gamepad_secondary_devices.insert(event.gbutton.which)", SOURCE)
        self.assertIn("deuteros_gamepad_secondary_devices.erase(event.gdevice.which)", SOURCE)
        self.assertGreaterEqual(SOURCE.count("deuteros_gamepad_secondary_devices.clear()"), 2)

    def test_fade_wait_uses_a_fresh_applied_vblank(self):
        section = SOURCE.split("} else if (instruction == 0x222ac) {", 1)[1].split(
            "if (!deuteros_fade_waiting)", 1
        )[0]
        self.assertIn("DeuterosAmigaVblankTickStatus::tick_applied", section)
        self.assertIn("deuteros_fade_vblank_gate.sample(generation, applied_tick)", section)
        self.assertIn("port = 0xdff01f", section)
        self.assertIn("instruction == 0x222ac && observed.accepted", section)

    def test_native_fade_palette_calls_are_driven_without_observed_returns(self):
        drive = RUNTIME_SOURCE.split("advanced = advance_deuteros_amiga_command_palette();", 1)[1]
        command = drive.split("advanced=observe_deuteros_amiga_command_palette_return(", 1)[0]
        self.assertIn("0x21514", command)
        self.assertIn("0x2152a", command)
        drive = RUNTIME_SOURCE.split("advanced = advance_deuteros_amiga_command_palette();", 1)[1]
        self.assertIn("advanced = execute_deuteros_amiga_fade_rgb4();", drive)
        service = RUNTIME_SOURCE.split(
            "ReleaseRuntimeCoordinator::execute_deuteros_amiga_fade_rgb4()", 1
        )[1].split("ReleaseRuntimeCoordinator::observe_deuteros_amiga_command_palette_return", 1)[0]
        self.assertIn("execute_native_main_stage_fade_rgb4(library, remaining)", service)
        self.assertIn("Deuteros fade palette is not RGB4", service)
        self.assertNotIn("observe_main_stage_command_palette_return", service)

    def test_missing_deuteros_frame_still_reaches_present_and_modal(self):
        section = SOURCE.split("if (!opening && !title_stage && !title_surface", 1)[1]
        fallback, rest = section.split("const auto source_tick = opening ?", 1)
        self.assertIn("ESC: BACK TO MENU", fallback)
        self.assertIn("} else {", fallback)
        self.assertNotIn("continue;", fallback)
        self.assertLess(rest.index("if (show_modern_graphics_settings)"), rest.index("SDL_RenderPresent(renderer)"))

    def test_native_texture_requires_successful_current_upload(self):
        section = SOURCE.split("const bool title_uploaded =", 1)[1].split(
            "if (modern && !title_surface", 1
        )[0]
        self.assertIn("deuteros_title_planar_generation == title_surface->last_command_generation", section)
        self.assertIn("deuteros_title_planar_memory_checksum == title_surface->runtime_memory_checksum", section)
        self.assertIn("deuteros_bootstrap_frame_generation == frame.generation", section)
        self.assertIn("deuteros_native_frame_rgba_identity == frame.rgba_sha256", section)
        self.assertIn("native_frame_uploaded(*main_stage_frame", section)
        self.assertIn("native_frame_uploaded(*bootstrap_frame", section)

    def test_modern_reconstruction_prefers_main_stage_over_bootstrap(self):
        section = SOURCE.split("const auto reconstruction_tick = title_surface", 1)[1].split(
            "const auto* enhanced =", 1
        )[0]
        for expression in ("main_stage_frame->generation", "main_stage_frame->runtime_memory_revision",
                           '"deuteros.amiga.main-stage"', "main_stage_frame->rgba",
                           "main_stage_frame->width", "main_stage_frame->height"):
            position = section.index(expression)
            self.assertLess(position, section.index("bootstrap_frame", position))


class MillenniumFrameSelectionTest(unittest.TestCase):
    def test_texture_retry_is_outside_deuteros_opening(self):
        section = SOURCE.split("// Advance the currently admitted deterministic native path", 1)[1]
        retry = section.index("create_millennium_textures();")
        opening = section.index("== eon::NativeSessionState::deuteros_amiga_opening")
        self.assertLess(retry, opening)
        opening_start = section.index("if (advance.opening_started)", opening)
        audio = section.index("start_deuteros_audio();", opening_start)
        self.assertNotIn("if (screen", section[opening_start:audio])

    def test_ega_overlay_does_not_require_a_title_texture(self):
        section = SOURCE.split(
            "} else if (selected == eon::Game::millennium && millennium_assets) {", 1
        )[1].split("} else if (selected == eon::Game::millennium && active_platform", 1)[0]
        self.assertIn("runtime.millennium_dos_ega_presentation_state()", section)
        self.assertIn("else if (texture) {\n                    SDL_RenderTexture", section)
        self.assertIn("if (const auto& ega = ega_presentation)", section)
        self.assertIn("millennium_assets && !millennium_preview_texture", SOURCE)


if __name__ == "__main__":
    unittest.main()
