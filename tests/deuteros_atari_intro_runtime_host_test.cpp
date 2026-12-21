#include "engine/runtime_host.hpp"
#include "platform/game_data.hpp"

#include <algorithm>
#include <cassert>
#include <cstdio>
#include <chrono>
#include <thread>

int test_deuteros_atari_intro_runtime_host(const std::filesystem::path& root) {
    using namespace eon;
    for (unsigned header = 0xf8; header <= 0xfb; ++header) {
        const auto buttons = project_deuteros_atari_mouse_buttons(
            static_cast<std::uint8_t>(header), 0x55);
        assert(buttons && buttons->status_1356c ==
            (((header & 1U) << 1U) | ((header & 2U) >> 1U)));
        assert(buttons->flags_13574 == (header == 0xf8 ? 0x55 : 0xd5));
    }
    assert(!project_deuteros_atari_mouse_buttons(0xf7, 0));
    assert(!project_deuteros_atari_mouse_buttons(0xfc, 0));
    ReleaseScanner scanner(root);
    while (!scanner.advance(64)) {}
    const auto release = std::find_if(scanner.releases().begin(), scanner.releases().end(),
        [](const auto& r) {
            return r.game == Game::deuteros && r.platform == Platform::atari_st
                && r.sha256 == "c6856d0a7ccda925289c60f0675e7aaed616f8a0289c74698e87e1ee11e6c653";
        });
    if (release == scanner.releases().end()) return 77;
    RuntimeHost host;
    assert(!host.deuteros_atari_native_snapshot());
    assert(!host.begin_deuteros_atari_native());
    LaunchRequest request;
    request.game = release->game;
    request.platform = release->platform;
    request.release_language = release->language;
    request.release_sha256 = release->sha256;
    const auto launch = host.launch_direct(request, scanner.releases());
    if (!launch.accepted()) std::fprintf(stderr, "Atari launch rejected at %s\n",
        release_runtime_rejection_label(launch.rejection).data());
    assert(launch.accepted());
    const auto drive = host.drive_active_native_session();
    assert(drive.driver == ActiveNativeSessionDriver::deuteros_atari && drive.error.empty());
    assert(!host.deuteros_atari_native_snapshot());
    host.set_input_suppressed(true);
    assert(!host.begin_deuteros_atari_native());
    host.set_input_suppressed(false);
    assert(host.begin_deuteros_atari_native());
    const auto initial = host.deuteros_atari_native_snapshot();
    assert(initial && initial->sequence > 0 && initial->entry.entry == 0x13200
        && initial->entry.target == 0x1387e && initial->entry.trap_address == 0x1346a
        && initial->stop_before_address == 0x1390e);
    assert(initial->frame.width == 320 && initial->frame.height == 200
        && initial->frame.rgba.size() == 320U * 200U * 4U);
    assert(eon::to_hex(eon::sha256(initial->frame.rgba)) ==
        "846f860302bb0486601324e073c35fb69c413b5c9237cf1152bf151a055d3f90");
    std::this_thread::sleep_for(std::chrono::milliseconds(25));
    host.set_input_suppressed(true);
    static_cast<void>(host.drive_active_native_session());
    assert(host.deuteros_atari_native_snapshot()->sequence == 1);
    host.set_input_suppressed(false);
    static_cast<void>(host.drive_active_native_session());
    assert(host.deuteros_atari_native_snapshot()->sequence == 2);
    std::this_thread::sleep_for(std::chrono::milliseconds(25));
    static_cast<void>(host.drive_active_native_session());
    const auto drawn = host.deuteros_atari_native_snapshot();
    assert(drawn && drawn->sequence == 3 && drawn->stop_before_address == 0x1390e
        && drawn->frame.rgba != initial->frame.rgba);
    for (unsigned pass = 3; pass < 81; ++pass) {
        std::this_thread::sleep_for(std::chrono::milliseconds(25));
        const auto step = host.drive_active_native_session();
        assert(step.error.empty());
        const auto frame = host.deuteros_atari_native_snapshot();
        assert(frame && frame->sequence == pass + 1U);
    }
    // The last loop iteration already drove pass 81. A further drive may
    // legitimately reach pass 82 if the host was descheduled for a tick.
    assert(host.deuteros_atari_native_snapshot()->sequence == 81);
    assert(host.observe_deuteros_atari_mouse_buttons(true, false));
    assert(host.deuteros_atari_native_snapshot()->mouse_buttons.status_1356c == 1);
    assert(host.observe_deuteros_atari_mouse_buttons(false, true));
    assert(host.deuteros_atari_native_snapshot()->mouse_buttons.status_1356c == 2);
    assert(host.observe_deuteros_atari_mouse_buttons(true, true));
    assert(host.deuteros_atari_native_snapshot()->mouse_buttons.status_1356c == 3);
    // The source's gated button latch admits the wait-text slot on pass 82.
    assert(host.observe_deuteros_atari_mouse_buttons(true, false));
    std::this_thread::sleep_for(std::chrono::milliseconds(25));
    static_cast<void>(host.drive_active_native_session());
    const auto wait = host.deuteros_atari_native_snapshot();
    assert(wait && wait->sequence == 82 && wait->wait_text
        && wait->wait_text->id == "deuteros.atari.prompt.please-wait");
    assert(host.observe_deuteros_atari_mouse_buttons(false, false));
    std::this_thread::sleep_for(std::chrono::milliseconds(25));
    static_cast<void>(host.drive_active_native_session());
    assert(host.deuteros_atari_native_snapshot()->sequence == 83);
    assert(!host.begin_deuteros_atari_native());
    host.set_input_suppressed(true);
    assert(host.deuteros_atari_native_snapshot());
    assert(host.deuteros_atari_native_snapshot()->mouse_buttons.status_1356c == 0);
    assert(!host.observe_deuteros_atari_mouse_buttons(true, false));
    host.set_input_suppressed(false);
    // The left latch from pass 82 survives release until the source's
    // even-clock input dispatch at pass 84.
    std::this_thread::sleep_for(std::chrono::milliseconds(25));
    static_cast<void>(host.drive_active_native_session());
    const auto at_input = host.deuteros_atari_native_snapshot();
    assert(at_input && at_input->sequence == 84);
    std::this_thread::sleep_for(std::chrono::milliseconds(25));
    static_cast<void>(host.drive_active_native_session());
    const auto exiting = host.deuteros_atari_native_snapshot();
    assert(exiting && exiting->sequence == 84 && exiting->stop_before_address == 0x139f2);
    std::this_thread::sleep_for(std::chrono::milliseconds(25));
    static_cast<void>(host.drive_active_native_session());
    const auto blocked = host.deuteros_atari_native_snapshot();
    assert(blocked && blocked->sequence == 84 && blocked->stop_before_address == 0x1f70
        && blocked->required_workspace_address == 0x57a00
        && blocked->required_workspace_bytes == 0x9392
        && blocked->presentation_revision > exiting->presentation_revision);
    std::this_thread::sleep_for(std::chrono::milliseconds(25));
    static_cast<void>(host.drive_active_native_session());
    const auto still_blocked = host.deuteros_atari_native_snapshot();
    assert(still_blocked && still_blocked->stop_before_address == 0x1f70
        && still_blocked->presentation_revision == blocked->presentation_revision);
    host.begin_source_revocation();
    assert(!host.deuteros_atari_native_snapshot() && !host.begin_deuteros_atari_native());
    host.finish_source_revocation();
    assert(!host.deuteros_atari_native_snapshot());

    // Exercise the same admitted media through the host, including the
    // right-button release, explicit Disk 2 selection and a fresh Return.
    for (unsigned language = 1; language <= 3; ++language) {
        RuntimeHost right;
        assert(right.launch_direct(request, scanner.releases()).accepted());
        assert(right.drive_active_native_session().error.empty());
        assert(right.begin_deuteros_atari_native());
        const auto tick = [&] {
            std::this_thread::sleep_for(std::chrono::milliseconds(25));
            assert(right.drive_active_native_session().error.empty());
            return right.deuteros_atari_native_snapshot();
        };
        for (unsigned attempt = 0; attempt < 100
            && right.deuteros_atari_native_snapshot()->sequence < 83; ++attempt) assert(tick());
        assert(right.deuteros_atari_native_snapshot()->sequence == 83);
        assert(right.observe_deuteros_atari_mouse_buttons(false, true));
        assert(tick()->sequence == 84);
        assert(right.observe_deuteros_atari_mouse_buttons(false, false));
        assert(tick()->sequence == 85);
        // The first right click selects the next scene. A second click exits it.
        assert(right.observe_deuteros_atari_mouse_buttons(false, true));
        assert(tick()->sequence == 86);
        assert(right.observe_deuteros_atari_mouse_buttons(false, false));
        unsigned attempts = 0;
        while (right.deuteros_atari_native_snapshot()->stop_before_address != 0xb000 && attempts++ < 769)
            assert(tick());
        if (right.deuteros_atari_native_snapshot()->stop_before_address != 0xb000)
            std::fprintf(stderr, "right exit stopped at %x sequence %llu attempts %u\n",
                right.deuteros_atari_native_snapshot()->stop_before_address,
                static_cast<unsigned long long>(right.deuteros_atari_native_snapshot()->sequence), attempts);
        assert(right.deuteros_atari_native_snapshot()->stop_before_address == 0xb000);
        const auto menu = tick();
        assert(menu && menu->menu_phase == DeuterosAtariMenuPhase::language
            && menu->menu_labels.size() == 3 && menu->stop_before_address == 0x27b28);
        assert(!right.select_deuteros_atari_disk2());
        assert(right.observe_deuteros_atari_key(language + 1));
        const auto prompt = tick();
        assert(prompt && prompt->menu_phase == DeuterosAtariMenuPhase::disk_prompt
            && prompt->menu_text.size() == 3 && prompt->stop_before_address == 0x279aa);
        assert(right.observe_deuteros_atari_key(0x1c)); // No disk inserted.
        assert(tick()->menu_phase == DeuterosAtariMenuPhase::disk_prompt);
        assert(right.select_deuteros_atari_disk2());
        assert(right.observe_deuteros_atari_key(0x1c)); // Still held at insertion.
        assert(tick()->menu_phase == DeuterosAtariMenuPhase::disk_prompt);
        right.set_input_suppressed(true);
        assert(!right.select_deuteros_atari_disk2() && !right.observe_deuteros_atari_key(0x1c));
        right.set_input_suppressed(false);
        assert(right.observe_deuteros_atari_key(0));
        assert(right.observe_deuteros_atari_key(0x1c));
        const auto loaded = tick();
        assert(loaded && loaded->menu_phase == DeuterosAtariMenuPhase::source_boundary
            && loaded->stop_before_address == 0x171a2 && !loaded->vbl_projection);
        assert(!right.select_deuteros_atari_disk2());
        assert(!right.observe_deuteros_atari_key(0x1c));
        assert(!right.observe_deuteros_atari_mouse_buttons(true, false));
        const auto projected = tick();
        assert(projected && projected->stop_before_address == 0x171a2
            && projected->vbl_projection
            && projected->vbl_projection->stop_before_address == 0x188f4
            && projected->vbl_projection->d1_low == 0x0504
            && projected->vbl_projection->game_clock_200hz == 4
            && !projected->vbl_projection->palette
            && projected->presentation_revision == loaded->presentation_revision);
        const auto still_stopped = tick();
        assert(still_stopped && still_stopped->stop_before_address == 0x18fd6
            && still_stopped->vbl_projection
            && still_stopped->vbl_projection->game_clock_200hz == 4);
        const auto boundary = tick();
        assert(boundary && boundary->stop_before_address == 0x29fe2
            && boundary->startup_palette_pending && !boundary->startup_palette_delivered
            && boundary->presentation_revision == still_stopped->presentation_revision);
        const auto palette_vbl = tick();
        assert(palette_vbl && palette_vbl->stop_before_address == 0x29fe2
            && !palette_vbl->startup_palette_pending && palette_vbl->startup_palette_delivered
            && palette_vbl->presentation_revision == boundary->presentation_revision);
        const auto sound_tables = tick();
        assert(sound_tables && sound_tables->stop_before_address == 0x18eaa
            && sound_tables->startup_palette_delivered
            && sound_tables->presentation_revision == boundary->presentation_revision);
        const auto repeated_score = tick();
        assert(repeated_score && repeated_score->stop_before_address == 0x18f58
            && repeated_score->presentation_revision == boundary->presentation_revision);
        const auto numeric = tick();
        assert(numeric && numeric->stop_before_address == 0x171e4
            && numeric->presentation_revision == boundary->presentation_revision);
        right.begin_source_revocation();
        assert(!right.observe_deuteros_atari_key(0) && !right.select_deuteros_atari_disk2());
        right.finish_source_revocation();
    }
    return 0;
}
